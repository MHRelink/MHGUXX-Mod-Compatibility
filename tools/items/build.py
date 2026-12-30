"""Create a local Runtime Mods overlay for two specific, expanded releases."""
import argparse
from configparser import ConfigParser
import json
from pathlib import Path
import struct
import tempfile
import zlib

if __package__:
    from .levels import encode, read_tables
else:
    from levels import encode, read_tables

OLD, NEW = 3180, 3510
ENEMY = "romfs/nativeNX/arc/enemy/em180_00.arc"
QUEST = "romfs/nativeNX/loc/arc/quest/q12000100.arc"
PROVIDERS = ("frontier-sdk", "gu-song-tickets", "secret-beads")
PROVIDER = b'{"provider":"secret-beads"}'
RANGE = ">=0.9.21, <0.9.22"


def check(ok, message):
    if not ok:
        raise ValueError(message)


def put(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as out:
        out.write(data)


def module(src, ident, version, key, entry):
    cfg = ConfigParser(interpolation=None)
    cfg.read(src / "mod.ini", encoding="utf-8-sig")
    info = cfg["mod"]
    check(tuple(info[k] for k in ("id", "version", "game", "api", "kind", key)) ==
          (ident, version, "1.4.0", "1", key, entry), f"Unexpected {ident} build")
    return cfg


def relocate(value):
    check(OLD <= value < OLD+8, "Unrecognized material")
    return NEW + value - OLD


def monster_graph(content):
    check([m["id"] for m in content["monsters"]] == [180] and
          [q["quest_id"] for q in content["quests"]] == [12000100] and
          [v["id"] for v in content["items"]] == list(range(OLD, OLD+8)),
          "Expected Anjanath 1.1.0")
    for row in content["items"]:
        check(row["id"] == row["sort_id"], "Unexpected sort order")
        row["id"] = row["sort_id"] = relocate(row["id"])
    rewards = content["monsters"][0]["controller"]["rewards"]
    check([len(r["items"]) for r in rewards] == [6, 3, 1], "Unexpected capture/break rewards")
    for lot in rewards:
        for item in lot["items"]:
            item[2] = relocate(item[2])
    return json.dumps(content, separators=(",", ":"), ensure_ascii=False).encode()


def change_lot(raw, carve, verify=False):
    # rHagi and rRem store item_id at different positions in four-byte records.
    check(len(raw) == (346 if carve else 184), "Unknown reward record")
    buf = bytearray(raw)
    start = 28 if carve else 24
    changed = 0
    for at in range(start, len(raw)-1, 4):
        value, = struct.unpack_from("<H", raw, at)
        if value in (0, 2129):  # terminator / stock Large Wyvern Tear
            continue
        if verify:
            check(NEW <= value < NEW + 8, "Unexpected installed material")
        else:
            struct.pack_into("<H", buf, at, relocate(value))
        changed += 1
    check(changed == (12 if carve else 6), "Unexpected material count")
    return bytes(buf)


def archive(data, carve, verify=False):
    magic, ver, count = struct.unpack_from("<4sHH", data)
    check((magic, ver) == (b"ARC\0", 17), "Expected ARC v17")
    end = 12+count*80
    check(end <= len(data), "Truncated ARC")
    out = bytearray(data[:end])
    out.extend(bytes(-end % 32768))
    names = ({fr"enemy\hagi\hagi_s{i}_em180_00" for i in range(5)} if carve
             else {r"quest\rem\rem_791180"})
    for i in range(count):
        at = 12+i*80
        key, kind, size, flags, pos = struct.unpack_from("<64s4I", data, at)
        name = key.split(b"\0", 1)[0].decode("ascii")
        check(pos >= end and size and pos+size <= len(data), "Invalid ARC record")
        packed = data[pos:pos+size]
        if name in names:
            names.remove(name)
            check(kind == (0x33A84E14 if carve else 0x5B3C302D), "Unexpected record type")
            reader = zlib.decompressobj()
            plain = reader.decompress(packed, 347)
            check(reader.eof and not reader.unused_data, "Invalid reward data")
            check(flags == 0x40000000 | len(plain), "Unknown ARC flags")
            lot = change_lot(plain, carve, verify)
            if not verify:
                packed = zlib.compress(lot, 4)
        if verify:
            continue
        struct.pack_into("<3I", out, at+68, len(packed), flags, len(out))
        out.extend(packed)
    check(not names, "Missing reward records")
    return out


def leb(n, signed=False):
    b = bytearray()
    while n >= (64 if signed else 128):
        b.append(n & 127 | 128)
        n >>= 7
    return bytes(b) + bytes([n])


def registrar(items):
    """A single rmod_init() -> i32 returning rm_register_content(1024, length)."""
    body = encode(items)
    check(0 < len(body) <= 1048576, "Unexpected batch size")

    def blob(s):
        return leb(len(s)) + s

    def section(i, s):
        return bytes([i]) + blob(s)

    register = blob(b"rm") + blob(b"rm_register_content") + b"\0\0"
    call = b"\0\x41" + leb(1024, True) + b"\x41" + leb(len(body), True) + b"\x10\0\x0b"
    return (b"\0asm\1\0\0\0" +
            section(1, b"\2\x60\2\x7f\x7f\1\x7f\x60\0\1\x7f") +
            section(2, b"\1" + register) + section(3, b"\1\1") +
            section(5, b"\1\0" + leb((len(body)+1024+65535)//65536)) +
            section(7, b"\2" + blob(b"memory") + b"\2\0" + blob(b"rmod_init") + b"\0\1") +
            section(10, b"\1" + blob(call)) +
            section(11, b"\1\0\x41" + leb(1024, True) + b"\x0b" + blob(body)))


def discovery(data, verify=False):
    """Use the loaded RM catalogs for provider discovery in the four-part edition."""
    check(len(data) == 204045 and data.startswith(b"\0asm\1\0\0\0") and
          all(s in data for s in (b"rm_mod_loaded", b"rm_romfs_exists", b"frontier-sdk",
                                  b"secret-beads", b"gu-song-tickets")), "Wrong points.wasm edition")

    def probe(ptr, length, fn):
        # LLVM object uses padded LEB immediates. Both imports take (ptr, len).
        return bytes([0x41, ptr & 127 | 128, ptr >> 7 & 127 | 128, ptr >> 14 | 128, 128, 0,
                      0x41, length, 0x10, fn | 128, 128, 128, 128, 0])

    # The mod loader requires all three catalogs. Leave every table, row,
    # recipe and asset validation in the original module intact.
    for old, length, new in [(267652, 29, 268301), (267713, 37, 267294)]:
        source, target = probe(old, length, 21), probe(new, 12, 31)
        offset = 117102 if length == 29 else 117121
        expected = target if verify else source
        check(data[offset:offset+len(expected)] == expected, "Unknown provider discovery code")
        if not verify:
            data = data[:offset] + target + data[offset+len(source):]
    return data


def catalogs(gu):
    stored, secret, extra = read_tables(gu)
    batches = {"frontier-sdk": [r for r in stored if r["id"] < 16201] + extra,
               "gu-song-tickets": [r for r in stored if r["id"] >= 16201],
               "secret-beads": secret}
    ids = {r["id"] for batch in batches.values() for r in batch}
    check([len(b) for b in batches.values()] == [508, 35, 170] and len(ids) == 713 and
          ids.isdisjoint(range(NEW, NEW+8)), "Catalog overlap or missing entry")
    return batches


def create(anja, gu, out):
    anja, gu, out = anja.resolve(), gu.resolve(), out.resolve()
    check(not out.exists() and not any(out.is_relative_to(src) for src in (anja, gu)),
          "Choose a new directory outside your inputs")
    cfg = module(anja, "anjanath-lab", "1.1.0", "native", "anjanath.dll")
    check(all((anja / cfg["mod"][key]).is_file() for key in
              ("native_windows_x86_64", "native_android_aarch64")), "Both Anjanath libraries required")
    cfg = module(gu, "gu-levels", "0.9.21", "wasm", "points.wasm")
    check("dependencies" not in cfg and (gu / "secret.json").read_bytes() == b'{"items":[]}',
          "Start with the standalone points edition")
    batches = catalogs(gu)
    code = discovery((gu / "points.wasm").read_bytes())
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        root = Path(temp) / "overlay"
        rt = root / "runtime_mods"
        for name in ("content.json", "actions.json"):
            put(rt/"anjanath-lab"/name, monster_graph(json.loads((anja/name).read_bytes())))
        for path in (ENEMY, QUEST):
            put(rt/"anjanath-lab"/path, archive((anja/path).read_bytes(), path == ENEMY))
        ini = (gu/"mod.ini").read_text("utf-8-sig") + "\n[dependencies]\n"
        for key, items in batches.items():
            text = (f"[mod]\nid = {key}\nname = Relink catalog {key}\nversion = 0.9.21\n"
                    "game = 1.4.0\napi = 1\nkind = wasm\nwasm = shared.wasm\n")
            put(rt/key/"mod.ini", text.encode())
            put(rt/key/"shared.wasm", registrar(items))
            ini += f"{key} = {RANGE}\n"
        put(rt/"gu-levels"/"mod.ini", ini.encode())
        put(rt/"gu-levels"/"points.wasm", code)
        put(rt/"gu-levels"/"secret.json", PROVIDER)
        put(rt/"gu-levels"/"LICENSE", (gu/"LICENSE").read_bytes())
        put(root/"Anjanath-Levels-Relink.md", Path(__file__).with_name("USAGE.md").read_bytes())
        root.rename(out)
    print("Created local overlay", out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("anjanath", type=Path)
    parser.add_argument("levels", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    create(args.anjanath, args.levels, args.out)
