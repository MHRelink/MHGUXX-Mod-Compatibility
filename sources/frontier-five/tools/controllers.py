"""Static link of the supplied GU 1.4 controllers into one RM guest program.

The resulting WASM contains one position-independent ARM callback section
for rm_guest_exec. Only the fixed, hash-checked inputs are accepted. No
runtime NRO parsing, import lookup, external loader, or separate SDK.
"""

from pathlib import Path
import os, struct, json, subprocess, re
from hashlib import sha256

ROOT = Path(__file__).resolve().parents[1]
GUEST = ROOT / "guest"
TOOLS = dict(clang="clang", ld="ld.lld", nm="llvm-nm", objcopy="llvm-objcopy")


def tool(name):
    return os.environ.get("RM_" + name.upper(), TOOLS[name])


# Native GU type and independent-weapon key, as published in the provided data.
STYLES = {
    "great_sword_extreme": (10, 0),
    "dual_blades_extreme": (11, 11),
    "long_sword_extreme": (12, 7),
    "switch_axe_extreme": (13, 8),
    "sword_shield_extreme": (14, 1),
    "gunlance_extreme": (15, 9),
    "magnet_spike": (16, 0x10010),
    "tonfa": (17, 0x10011),
}

EXTERNAL = {
    "forge_mem_getMainTextAddr": "gu_base",
    "forge_log_getLevel": "gu_level",
    "forge_log": "gu_log",
    "forge_hook_create": "gu_route",
    "forge_hook_getContext": "gu_none",
}
GAME = {"malloc": 0x13B3580, "free": 0x13B35D4, "realloc": 0x13B366C}


def word(b, i):
    return struct.unpack_from("<I", b, i)[0]


def store(b, i, v):
    struct.pack_into("<I", b, i, v)


def align(n):
    return (n + 63) & ~63


def require(test, reason):
    if not test:
        raise ValueError(reason)


def bridge(out):
    obj, elf, raw = (out / ("bridge." + x) for x in ("o", "elf", "bin"))
    subprocess.run(
        [
            tool("clang"),
            "--target=arm-none-eabi",
            "-march=armv7-a",
            "-marm",
            "-mfpu=vfpv3",
            "-mfloat-abi=softfp",
            "-std=c17",
            "-Os",
            "-fpie",
            "-ffreestanding",
            "-fno-stack-protector",
            "-fno-strict-aliasing",
            "-fno-jump-tables",
            "-fvisibility=hidden",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-c",
            GUEST / "bridge.c",
            "-o",
            obj,
        ],
        check=True,
    )
    subprocess.run(
        [tool("ld"), "-T", GUEST / "controller.ld", "-static", "--no-undefined", obj, "-o", elf], check=True
    )
    subprocess.run([tool("objcopy"), "-O", "binary", elf, raw], check=True)
    syms = {
        n: int(a, 16)
        for a, k, n in re.findall(
            r"^([a-fA-F0-9]+) ([TtABb]) (\w+)$", subprocess.check_output([tool("nm"), elf], text=True), re.M
        )
    }
    b = bytearray(raw.read_bytes())
    b += bytes(align(syms["_end"]) - len(b))
    return b, syms


def hit_cache(b):
    """Resolve all HunterHitV1 releases to the same controller-local cache."""
    u = lambda p: word(b, p)
    matches = []
    for st in range(0, u(0x28) - 4, 4):
        if u(st) & 0xFFFF0FFF != 0xE3040948 or u(st + 4) & 0xFFFF0FFF != 0xE3430154:
            continue
        # HIT1 compared with provider magic, then STL r0,[Rx].
        k = next(k for k in range(st + 8, st + 72, 4) if u(k) & 0xFFF0FFF0 == 0xE180FC90)
        r = u(k) >> 16 & 15
        j = next(j for j in range(k - 4, st - 480, -4) if u(j) == 0xE08F0000 + r * 0x1000 + r)
        a = next(a for a in range(j - 4, st - 480, -4) if u(a) >> 12 == 0xE59F0 + r)
        addr = j + 8 + u(a + 8 + (u(a) & 4095))
        require(len(b) <= addr <= len(b) + u(0x38) - 4 and addr % 4 == 0, hex(addr))
        matches.append(addr)
    require(len(set(matches)) == 1, "Expected one private HunterHitV1 cache")
    return matches[0]


def controller(f, offset, symbols, fixups, game):
    b = bytearray(f.read_bytes())
    u = lambda i: word(b, i)
    name = f.stem
    sid, w = STYLES[name]
    mod = u(4)
    require(b[16:20] == b"NRO0" and b[mod : mod + 4] == b"MOD0" and u(0x18) == len(b), name)
    dyn = mod + u(mod + 4)
    dt = {}
    stop = dyn
    for pos in range(dyn, len(b), 8):
        tag, val = struct.unpack_from("<II", b, pos)
        stop = pos + 8
        if not tag:
            break
        dt[tag] = val
    require(dt[20] == 17 and dt[11] == 16 and dt[19] == 8 and not dt.get(27), name)
    names = []
    for i in range(u(dt[4] + 4)):
        ptr = dt[6] + 16 * i
        start = dt[5] + u(ptr)
        names.append((b[start : b.index(0, start)].decode("ascii"), u(ptr + 4)))
    syms = dict(names)
    cache = hit_cache(b)
    require(u(dt[6] + 16 * names.index(("forge_onLoad", syms["forge_onLoad"])) + 8) == 32, name)
    code, data, bss = u(0x28), u(0x30), u(0x38)
    require(len(b) == data + u(0x34) and bss <= 65536 and bss % 4096 == 0, name)
    desc = []
    for i in range(data, len(b) - 68, 4):
        if u(i) != sid or u(i + 4) != w:
            continue
        _, _, enc, dec, indep, slots, ctrl, request = struct.unpack_from("<4I2B2x2I", b, i)
        if (
            0 < enc < code
            and 0 < dec < code
            and indep in (0, 1)
            and slots == (2 if sid in (51002, 51003, 51212) else 3)
            and data <= ctrl < len(b)
            and request < code
        ):
            desc.append(i)
    require(len(desc) == 1, (name, "Style", desc))
    # The action bodies and Rust read-only tables keep their original relative layout.
    # Absolute addresses become offsets into a single combined guest section.
    for key, count in [(17, 18), (23, 2)]:
        for i in range(dt[key], dt[key] + dt[count], 8):
            p, info = struct.unpack_from("<II", b, i)
            typ = info & 255
            require(p % 4 == 0 and data <= p <= len(b) - 4, (name, hex(p)))
            if typ == 23:
                v = u(p)
                require(0 <= v < len(b) + bss, (name, hex(v)))
                store(b, p, offset + v)
                fixups.append(offset + p)
            elif typ == 22:
                kind = names[info >> 8][0]
                if kind in GAME:
                    store(b, p, GAME[kind])
                    game.append(offset + p)
                else:
                    store(b, p, symbols[EXTERNAL[kind]])
                    fixups.append(offset + p)
            else:
                raise ValueError((name, typ))
    # No container, dynamic symbol tables, TLS, plugin entry metadata, or
    # original plugin loader in the player file. Drop the version handshake.
    for start, end in [
        (0, 128),
        (mod, mod + 28),
        (dt[4], dt[23] + dt[2]),
        (dyn, stop),
        (syms["forge_onLoad"], syms["forge_onLoad"] + 32),
    ]:
        require(0 <= start < end <= len(b), name)
        b[start:end] = bytes(end - start)
    require(
        all(s not in b for s in [b"NRO0", b"MOD0", b"forge_hook_create", b"forge_onInit", b"forge_onLoad"]),
        name,
    )
    b += bytes(bss)
    store(b, cache, symbols["gu_hit"])
    fixups.append(offset + cache)
    return b, syms["forge_onInit"], desc[0], code


def ints(items):
    return ",".join("0x%xu" % n for n in items)


def build(src, out, *, segments=None):
    blob, syms = bridge(out)
    fixups, game, starts, entries = [], [], {}, []
    info = []
    allow = {
        Path(path).name: (size, dig)
        for path, size, dig in json.loads((ROOT / "sources.json").read_bytes())
        if path.endswith(".nro")
    }
    for name in sorted(STYLES):
        off = len(blob)
        if segments is None:
            f = src / (name + ".nro")
            require((f.stat().st_size, sha256(f.read_bytes()).hexdigest()) == allow[f.name], f)
            b, bind, style, n = controller(f, off, syms, fixups, game)
        else:
            b, bind, style, n = segments[name].link(off, syms, fixups, game)
        require(128 <= bind < n and off % 64 == 0, name)
        entries.append(off + bind)
        starts[name] = off
        info.append(
            dict(
                controller=name,
                id=STYLES[name][0],
                weapon=STYLES[name][1] & 65535,
                slots=3,
                descriptor=off + style,
                code=n,
                offset=off,
                length=len(b),
            )
        )
        blob += b
    require(len(set(fixups + game)) == len(fixups + game), "overlap")
    require(len(blob) < 6 * 1024 * 1024, "guest image budget")
    hooks = json.loads((GUEST / "sites.json").read_bytes())
    labels = sorted({addr for name, addr, fn, kind in hooks})
    require(len(hooks) == 36 and len(labels) == 36, "unexpected controller site list")
    rows = []
    for name, addr, fn, kind in hooks:
        k = sorted(STYLES).index(name)
        require(0 < fn < info[k]["code"] and fn % 4 == 0, name)
        rows.append("{" + ints([addr, starts[name] + fn, k + 1]) + "}")
    (out / "controllers.json").write_bytes((json.dumps(info, indent=2) + "\n").encode())
    (out / "guest.bin").write_bytes(blob)
    with (out / "link.h").open("w") as f:
        f.write("#define ARM_SIZE %du\n" % len(blob))
        for fn in ["gu_prepare", "gu_bind", "gu_forward", "gu_none"]:
            f.write("#define %s 0x%xu\n" % (fn.upper(), syms[fn]))
        for key, items in [
            ("internal", sorted(fixups)),
            ("retail", sorted(game)),
            ("setups", entries),
            ("sites", labels),
        ]:
            f.write("static const U %s[]={%s};\n" % (key, ints(items)))
        f.write("static const Request expected[]={%s};\n" % ",".join(rows))
        gates = json.loads((GUEST / "gates.json").read_bytes())
        f.write("static const U gates[]={%s};\n" % ints([int(gates[hex(a)], 16) for a in labels]))
        for n, a in enumerate(labels):
            f.write("#define SITE_%X %d\n" % (a, n))
    print(
        f"GU 1.4 controllers {len(entries)} | {len(blob)} bytes | {len(fixups)} local references | {len(game)} GU calls"
    )
    return syms


if __name__ == "__main__":
    import sys

    build(*map(Path, sys.argv[1:]))
