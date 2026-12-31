"""Offline smithy replay of the exact controller segment in the release WASM.

The external ARM interaction fixtures stub GUI rendering, files, available
materials and the wallet. GU trade logic, the published Relink adapter and
all eight control initializers run in Unicorn. There is no connection to a save.
"""

import argparse, csv, json, re, struct, sys, tempfile
from hashlib import sha256
from pathlib import Path
from collections import Counter

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build import toolchain
from tools import controllers, inputs, audit, linked

# Match the published Python source on both LF and CRLF checkouts.
FIXTURES = {
    "great-sword-extreme/tests/verify_menu.py": "e37e807a5528859d4cbc8dacaaea7951a21f9f6f9ccb4e6e002d3f52c997d1ab",
    "great-sword-extreme/tests/verify_style.py": "56c31c1271b0a5612b676f49f642ea906871d2987c7af776f272d7c3dd0e15be",
    "great-sword-extreme/tests/verify_trade.py": "a2f28da27e02026c85203e66bff35c7c175dbe3ba1f581fee44453f6e466b63c",
    "mhgu-sdk-runtime/tests/gu_replay.py": "86e60184fe7a3a269c2bb4fc25c5fff3537d7e19481aabfceb08563b70d304a9",
    "mhgu-sdk-runtime/tests/verify_equipment_registry.py": "6037b3b84c5946e76ae96ca6d5e547b64e944aa5cf8af5f77f1369d2ac841ddf",
    "mhgu-sdk-runtime/tests/verify_weapon_ids.py": "e2910569260228cde1b0e61fca9a199ec124671c13c3f77876e019b0b7476219",
}
SAVE = "save_0/relink-content-0.json"


def adapter(g, gu):
    raw = gu
    base = 0xF8100000
    version, start, apply, end, text_end, g.test_get, g.compat = struct.unpack_from("<7I", raw)
    assert version == 0x31475552 and base + len(raw) <= end <= 0xF9000000
    assert all(base < f < text_end for f in (start, apply, g.compat))
    g.cpu.mem_map(base, end - base)
    g.cpu.mem_write(base, raw)
    ret = g.alloc(24)

    def attach(addr, handler, previous, _):
        g.hook(ret, addr, handler, previous)
        return 1

    def log(addr, length, kind, _):
        g.logs.append(bytes(g.cpu.mem_read(addr, length)).decode())
        assert kind in (0, 2), g.logs[-5:]

    def load(slot, addr, size, _):
        assert slot == 0
        if SAVE not in g.files:
            return 0xFFFFFFFF
        blob = g.files[SAVE]
        if addr:
            assert size == len(blob)
            g.cpu.mem_write(addr, blob)
        return len(blob)

    def store(slot, addr, size, backup):
        assert slot == 0 and backup in (0, 1, 2)
        if not g.write_success:
            return 1
        g.files[(SAVE, backup) if backup else SAVE] = bytes(g.cpu.mem_read(addr, size))
        return 0

    # Match the RUG1 Services table in Relink runtime/gu/src/host.rs.
    # The last two entries are town_key and registration. Older adapters
    # use a prefix of this table.
    notes = []

    def registration(kind, ident, addr, size):
        path = bytes(g.cpu.mem_read(addr, size)).decode() if size else ""
        notes.append((kind, ident, path))

    callbacks = (
        lambda align, size, *_: g.alloc(size),
        lambda *_: 0,
        attach,
        log,
        load,
        store,
        lambda *_: 0xFFFFFFFF,
        lambda *_: 1,
        lambda *_: 0,
        lambda *_: 0,
        registration,
    )
    services = g.alloc(4 * len(callbacks))
    for i, fn in enumerate(callbacks):
        code = g.alloc(4)
        g.stub(code, fn)
        g.put(services + 4 * i, code)
    g.monster_callback = g.get(services + 24)
    assert g.run(start, 0, services, count=45000000) == 0
    return apply, notes


def replay(fixtures, elf, gu, mod, wire, img, header, ident, shop):
    sys.path.insert(0, str(fixtures / "plugins/mhgu-sdk-runtime/tests"))
    sys.path.insert(0, str(fixtures / "plugins/great-sword-extreme/tests"))
    from verify_equipment_registry import EQUIPMENT_HOOKS, install_fake_heap
    from verify_weapon_ids import HOOKS
    from verify_style import boot, save_character, select_character
    import verify_trade as trade
    from verify_trade import setup_items, Facility, A, B, DOWN

    PAD, GAUGE = 0x27EBBC, 0x2A2720
    rows = []
    const = lambda n: int(re.search("#define " + n + " (0x[0-9a-f]+)u", header)[1], 16)
    table = lambda n: [
        int(x, 16) for x in re.findall(r"0x[0-9a-f]+", re.search(r" " + n + r"\[\]=\{(.+)\}", header)[1])
    ]
    base = 0x9000000
    g = boot(elf, None, order=())
    install_fake_heap(g)
    g.inline_hooks.update(EQUIPMENT_HOOKS, HOOKS, [0x3B9B60, 0x3B9CCC, 0x3A3874, PAD, GAUGE])
    g.grid_hooks = g.grid_hooks | set(HOOKS) | {0x3A3874}
    g.put(0x1839618, 0x1732A68)
    for addr in g.get(0x1731E2C + 4 * 44), 0x18533F8:
        g.put(addr, g.alloc(16))
        g.put(addr + 24, 0x3000)
    for path in (mod / "romfs").rglob("*.json"):
        g.romfs["app:/" + path.relative_to(mod / "romfs").as_posix()] = path.read_bytes()
    for addr, fn in [(0x13B3580, g.alloc), (0x13B35D4, lambda *_: 0), (0x13B366C, g.resize)]:
        g.stub(addr, fn)

    def registry(name, magic):
        key = g.alloc(len(name) + 1)
        g.cpu.mem_write(key, name.encode() + b"\0")
        crc = g.run(0x7CBDB4, key, 0xFFFFFFFF) & 0x7FFFFFFF
        info = g.run(0x7AEF68, crc)
        assert info and g.get(info + 32) == magic, name
        return g.get(info + 36)

    apply, notes = adapter(g, gu)
    buf = g.alloc(len(wire))
    g.cpu.mem_write(buf, wire)
    assert g.run(apply, buf, len(wire), 0, 0, count=65000000) == 0, g.logs[-8:]
    if notes:
        assert Counter(notes) == Counter([
            (6, 255, ""), (6, 254, ""),
            (1, 51002, ""), (1, 51003, ""), (1, 51212, ""),
            (7, 51002, r"player\mot\fz19_hammer"), (7, 51212, r"player\mot\fz19_horn"),
        ]), notes
    g.cpu.mem_map(base, 0x400000)
    staged = bytearray(img)
    for offset in table("internal"):
        struct.pack_into("<I", staged, offset, struct.unpack_from("<I", img, offset)[0] + base)
    g.cpu.mem_write(base, bytes(staged))
    state = g.run(base + const("GU_PREPARE"), 0, g.compat, 0, 0, count=65000000)
    assert base < state < base + len(img)
    sites = table("sites")
    for i, s in enumerate(sites):
        g.put(state + 24 + 8 * i, s)
        g.put(state + 28 + 8 * i, base + const("GU_NONE"))
    for i, init in enumerate(table("setups"), 1):
        result = g.run(base + const("GU_BIND"), i, base + init, count=65000000)
        assert result == 0
    api = registry("mhgu::WeaponRegistryV9", 0x394E5057)
    for k in [4097, 4098, 4353, 4354]:
        addr = g.run(g.get(api + 24), k)
        assert addr and g.half(addr) == k
    assert len(sites) == g.get(state + 8) == 36
    assert list(struct.unpack("<108I", g.cpu.mem_read(state + 24 + 8 * len(sites), 36 * 12))) == [
        v + (base if i % 3 == 1 else 0) for i, v in enumerate(table("expected"))
    ]
    g.put(0x188C670, g.alloc(28000))
    pouch, box, _ = setup_items(g)
    wallet = g.get(0x1897F78) + 36
    g.stub(0xB84114, lambda *_: 0)
    mgr = g.alloc(40032)
    g.put(0x1885B58, mgr)
    g.stub(0x276278, lambda *_: 0)
    g.put(mgr + 124 + 28, 7 | (1 << 16))
    entry = g.get(g.get(0x18583A8) + 28)
    block = g.alloc(2000 * 56)
    g.put(entry + 100, 2000)
    g.put(entry + 108, block)
    for i in range(2000):
        g.cpu.mem_write(block + 56 * i + 14, b"\x63")
    data = [json.loads(v) for _, v in sorted(g.romfs.items())]
    all_items = {item["id"]: item for group in data for item in group["equipments"]}
    check = g.get(api + 16)
    result = g.alloc(12)

    def saved():
        save_character(g)
        return json.loads(g.files[SAVE])["data"]["equipment_box"]

    def instance(ident, level):
        assert g.run(check, 1, result) == 1
        assert struct.unpack("<IHH", g.cpu.mem_read(result, 8)) == (1, ident, level)

    def supply(mats):
        for i in range(12):
            g.put(pouch + 26 + i * 4, 0)
            g.put(box + 26 + i * 4, 0)
        for i, (k, n) in enumerate(mats):
            g.put(pouch + 26 + i * 4, (n << 16) | k)

    def inventory():
        return [g.get(pouch + 26 + i * 4) for i in range(12)] + [g.get(box + 26 + i * 4) for i in range(12)]

    select_character(g, 0)
    item = all_items[ident]
    w = ident >> 8
    supply([])
    smith = Facility(g, not shop)
    smith.connect()
    g.put(wallet, 9999999)
    smith.press()
    assert smith.page_counter() == (1, 3)
    smith.press(trade.LEFT)
    categories = smith.render_category()
    assert smith.page_counter() == (3, 3)
    assert categories == {0: "磁斩锤", 1: "穿龙棍"} and smith.icons[0, 11] == 255 and smith.icons[1, 11] == 254

    if w == 17:
        smith.press(DOWN)
    smith.press(A)
    assert set(smith.rows.values()) == {
        e["name"] for k, e in all_items.items() if k >> 8 == w and e.get("shop" if shop else "forge_recipe")
    }
    assert item["name"] in smith.rows.values()
    if ident % 256 == 2:
        smith.press(DOWN)
    mats = [] if shop else item["forge_recipe"]["materials"]
    fee = item["price"] * (3 if shop else 1.5)
    fee = int(fee)
    if not shop:
        smith.press(A)
        assert g.get(wallet) == 9999999 and (1, 117) not in smith.sounds and not g.run(check, 1, result)
    supply(mats)
    before = inventory()
    g.put(wallet, fee - 1)
    smith.press(A)
    assert (
        g.get(wallet) == fee - 1
        and inventory() == before
        and (1, 117) not in smith.sounds
        and not g.run(check, 1, result)
    )
    g.put(wallet, 9999999)
    smith.press(A)
    smith.press(A)
    assert g.get(wallet) == 9999999 - fee and not any(inventory())
    smith.answer_equip(True)
    persisted = saved()
    assert persisted["instances"]["1"]["equipment"] == ident and persisted["equipped"] == 1
    select_character(g, 0)
    assert g.run(g.get(api + 4)) == 0x10000 + w
    instance(ident, 0)

    def result_row(action, n, cost, materials):
        rows.append(
            [
                ident,
                item["name"],
                w,
                action,
                n,
                cost,
                " + ".join(f"{k}×{v}" for k, v in materials),
                item["levels"][n - 1]["attack"],
            ]
        )

    result_row("商店购买" if shop else "工房制作", 1, fee, mats)
    if not shop:
        smith.press(B)
        smith.press(B)
        total = Counter()
        for lvl in item["levels"][:-1]:
            for k, amount in lvl["upgrade_recipe"]["materials"]:
                total[k] += amount
        supply(total.items())
        smith.open_upgrades()
        for n, level in enumerate(item["levels"][:-1]):
            price = item["price"] * (n + 2)
            mats = level["upgrade_recipe"]["materials"]
            if not n:
                for z, stock in [(price - 1, mats), (9999999, [])]:
                    g.put(wallet, z)
                    supply(stock)
                    before = inventory()
                    for btn in (A, A, A, 0):
                        smith.press(btn)
                    assert inventory() == before and g.get(wallet) == z
                    instance(ident, n)
                    smith.press(B)
                g.put(wallet, 9999999 - fee)
                supply(total.items())
            z = g.get(wallet)
            for btn in (A, A, A, 0):
                smith.press(btn)
            for k, amount in mats:
                total[k] -= amount
            current = Counter()
            for word in inventory():
                if word:
                    current[word & 65535] += word >> 16
            assert g.get(wallet) == z - price and +current == +total
            instance(ident, n + 1)
            result_row("工房强化", n + 2, price, mats)
        z = g.get(wallet)
        for btn in (A, A, A, 0):
            smith.press(btn)
        assert g.get(wallet) == z
        instance(ident, len(item["levels"]) - 1)
        final = saved()
        select_character(g, 0)
        assert saved() == final
        instance(ident, len(item["levels"]) - 1)
    print("PASS", ident, "shop" if shop else "smith", len(rows), "transactions", flush=True)
    return rows


def run():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    for name in ("gu", "fixtures", "elf"):
        p.add_argument("--" + name, required=True, type=Path)
    source = p.add_mutually_exclusive_group(required=True)
    source.add_argument("--packs", type=Path)
    source.add_argument("--from-release", type=Path)
    p.add_argument("--llvm-bin", type=Path)
    p.add_argument("--report", type=Path, help="optional new CSV file")
    args = p.parse_args()
    if not __debug__:
        p.error("enable assertions")
    for name, h in FIXTURES.items():
        file = args.fixtures / "plugins" / name
        assert sha256(file.read_bytes().replace(b"\r\n", b"\n")).hexdigest() == h, file
    assert inputs.digest(args.elf) == "6ae9f7967fa27244a22b29b5b090d164fd5e3434595cf6200ed35254ae9d98e9"
    toolchain(args.llvm_bin)
    mod = args.build / "runtime_mods/frontier-five"
    audit.inventory(mod)
    raw = (mod / "mod.wasm").read_bytes()
    wire = (args.build / "audit/content.json").read_bytes()
    assert wire in raw
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        segments = None
        if args.from_release is None:
            inputs.stage(args.packs, work, work / "mod", work / "guides")
        else:
            segments = linked.stage(args.from_release, work / "mod")
        controllers.build(work / "plugins", work, segments=segments)
        img = (work / "guest.bin").read_bytes()
        header = (work / "link.h").read_text()
        assert raw.count(img) == 1, "guest segment differs from the released WASM"
    rows = []
    elf = args.elf.read_bytes()
    gu = args.gu.read_bytes()
    for shop, items in [(True, (4097, 4353)), (False, (4097, 4098, 4353, 4354))]:
        for ident in items:
            rows.extend(replay(args.fixtures, elf, gu, mod, wire, img, header, ident, shop))
    assert len(rows) == 25
    if args.report:
        with args.report.open("x", encoding="utf-8-sig", newline="") as stream:
            w = csv.writer(stream)
            w.writerow("装备ID 名称 武器类型 操作 完成等级 实扣金额 实扣材料ID×数量 原表攻击".split())
            w.writerows(rows)


if __name__ == "__main__":
    run()
