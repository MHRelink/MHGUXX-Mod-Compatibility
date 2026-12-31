"""Build the standalone 0.9.28 release from one of three pinned 0.9.27 WASM ZIPs.

Only compound jewels move. Preserve the Relink shared item table contract, the
separate 3331..3500 secret range, and the original ZIP root and license layout.
"""
import argparse
import csv
import hashlib
import io
import json
from pathlib import Path
import struct
import zipfile
import zlib

PREFIX = "runtime_mods/gu-levels/"
NX = PREFIX + "romfs/nativeNX/"
ITEMS = PREFIX + "secret.json"
CATALOG = PREFIX + "gu_levels_rm.json"
LEVELS = PREFIX + "levels.bin"
RECIPES = PREFIX + "recipes.bin"
WASM = PREFIX + "points.wasm"
RUNTIME_FILES = (WASM, LEVELS, RECIPES, CATALOG, ITEMS)
REGISTRY = "对照清单/模组注册表.csv"
SMITH = "对照清单/工房与珠子.csv"
DIRECTORY = "对照清单/RM跨模组目录.csv"
DECO = NX + "table/decoData.deco"
RESIDENT = NX + "loc/arc/resident.arc"
BLACKSMITH = NX + "arc/facility/blacksmith.arc"
MOVE = dict(zip(range(3180, 3188), range(3501, 3509)))
POINT_RECIPES = {3180, 3181, 3183, 3184, 3186, 3187}
LEVEL_RECIPES = {3181, 3184, 3187}
INPUT_SHA256 = {
    "MHGU1.4-WASM-秘传珠兼容12-点数制-允许免素材.zip":
        "7d788456344a89c1f700d44cbda73f5c0609e8b3f8fbd44ed388a03c82c0316b",
    "MHGU1.4-WASM-秘传珠兼容12-点数制-限制免素材.zip":
        "36d7099131dc23400952a5c4c2236c8b3be7d90b87d032a79374cf7801c9ae64",
    "MHGU1.4-WASM-秘传珠兼容12-等级制-允许免素材.zip":
        "42deed1a0c4f68958a4142f61c57595d1a58e3846203ac958c0b8172e5d050a5",
}

# Hash the uncompressed runtime contents, independent of the local zlib encoder.
RUNTIME_DIGESTS = {
    "MHGU1.4-WASM-秘传珠兼容12-点数制-允许免素材.zip":
        "5325dc798b0e72c55f4b7ba273b21c84e02909b17e8678323107b3ab681168e3",
    "MHGU1.4-WASM-秘传珠兼容12-点数制-限制免素材.zip":
        "7ac7945aee0278d113beaf976078e752c6608bbeb9f4f1f5f83d401efc74e430",
    "MHGU1.4-WASM-秘传珠兼容12-等级制-允许免素材.zip":
        "64ebcb99454897c7094a9cdfd349fb0dcb4961278519c68d9e85ee7733273918",
}


def require(condition, error):
    if not condition:
        raise ValueError(error)


def compact(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode()


def read_csv(data):
    return list(csv.reader(io.StringIO(data.decode("utf-8-sig"), newline="")))


def write_csv(rows):
    stream = io.StringIO(newline="")
    csv.writer(stream).writerows(rows)
    return stream.getvalue().encode("utf-8-sig")


def check_ids(actual, expected, name):
    require(sorted(actual) == sorted(expected), f"{name}: unexpected IDs {actual}")


def update_lists(files, recipes):
    def change(path, column, expected, group=None):
        rows = read_csv(files[path])
        found = []
        for row in rows[1:]:
            if group and row[1] != group:
                continue
            old = int(row[column])
            if old not in MOVE:
                continue
            found.append(old)
            new = str(MOVE[old])
            row[column] = new
            if path == REGISTRY:
                require(int(row[4]) == old, "Unexpected legacy alias")
                row[4] = new
            elif path == DIRECTORY:
                require(row[3] == f"gu-levels:{group}_{old}" and int(row[5]) == old, path)
                row[3] = f"gu-levels:{group}_{new}"
                row[5] = new
        check_ids(found, expected, path)
        files[path] = write_csv(rows)

    change(REGISTRY, 0, MOVE)
    change(SMITH, 1, recipes)
    change(DIRECTORY, 2, MOVE, "item")
    change(DIRECTORY, 2, recipes, "recipe")


def update_json(files, recipes):
    batch = json.loads(files[ITEMS])
    found = []
    for row in batch["items"]:
        old = row["id"]
        if old in MOVE:
            require(row["sort_id"] == old + 1, "Unexpected item sort key")
            row.update(id=MOVE[old], sort_id=MOVE[old] + 1)
            found.append(old)
    check_ids(found, MOVE, ITEMS)
    require(len({r["id"] for r in batch["items"]}) == 684, "Duplicate inventory ID")
    files[ITEMS] = compact(batch)

    catalog = json.loads(files[CATALOG])
    for kind, ids in (("item", MOVE), ("recipe", recipes)):
        found = []
        for row in catalog[kind + "s"]:
            old = row["content_id"]
            if old not in MOVE:
                continue
            found.append(old)
            require(row["kind"] == kind and row["id"] == f"gu-levels:{kind}_{old}", kind)
            row.update(content_id=MOVE[old], id=f"gu-levels:{kind}_{MOVE[old]}")
            if kind == "item":
                require(row["item_id"] == old and row["smithy"] == (old in recipes), kind)
                row["item_id"] = MOVE[old]
            else:
                require(row["target"] == f"gu-levels:item_{old}", kind)
                row["target"] = f"gu-levels:item_{MOVE[old]}"
        check_ids(found, ids, kind)
    # One compact object per line. The WASM indexes byte slices, including UTF-8.
    groups = [compact(key) + b":[\n" + b",\n".join(map(compact, rows)) + b"\n]"
              for key, rows in catalog.items()]
    files[CATALOG] = b"{" + b",".join(groups) + b"}"


def update_levels(data):
    require(data[:6] == struct.pack("<4sH", b"FRM2", 713)
            and zlib.crc32(data[:-4]) == int.from_bytes(data[-4:], "little"), "Bad FRM2")
    buf = bytearray(data)
    pos, found = 6, []
    for _ in range(713):
        old, = struct.unpack_from("<I", data, pos + 4)
        if old in MOVE:
            found.append(old)
            require(struct.unpack_from("<H", data, pos + 12)[0] == old + 1, "Bad sort ID")
            struct.pack_into("<I", buf, pos + 4, MOVE[old])
            struct.pack_into("<H", buf, pos + 12, MOVE[old] + 1)
        pos += 52
        for _ in range(4):
            pos = data.index(0, pos) + 1
    require(pos == len(data) - 4, "FRM2 row boundary")
    check_ids(found, MOVE, LEVELS)
    struct.pack_into("<I", buf, pos, zlib.crc32(buf[:pos]))
    return bytes(buf)


def update_recipes(data, expected, *, smithy=False):
    # recipes.bin is headerless. decoCreate has eight header bytes and 16-byte rows.
    start, fmt = (8, "<HHHBHBHBHB") if smithy else (0, "<HHI8H")
    stride = struct.calcsize(fmt)
    if smithy:
        require(struct.unpack_from("<I", data, 4)[0] * stride + start == len(data), "decoCreate size")
    buf, found = bytearray(data), []
    for i, row in enumerate(struct.iter_unpack(fmt, data[start:])):
        if not smithy:
            require(row[1] == 242 + i, "Unexpected forge index")
        old = row[0]
        if old in MOVE:
            found.append(old)
            struct.pack_into("<H", buf, start + stride * i, MOVE[old])
    check_ids(found, expected, "decoCreate" if smithy else RECIPES)
    return bytes(buf)


def update_decorations(data):
    require(len(data) == 8 + 7513 * 5, "Wrong decoration table")
    buf = bytearray(data)
    for old, new in MOVE.items():
        src, dst = (8 + (i - 2638) * 5 for i in (old, new))
        require(data[dst:dst + 5] == bytes(5) and data[src] != 0, "Occupied or missing decoration")
        buf[dst:dst + 5] = data[src:src + 5]
        buf[src:src + 5] = bytes(5)
    return bytes(buf)


def update_language(data):
    # The destination slots are empty in these two pinned GMDs. Swap complete
    # name/description pairs, retaining every other byte and the original length.
    require(data[40:49] == b"itemData\0" and struct.unpack_from("<I", data, 32)[0] == len(data) - 49,
            "Wrong item GMD")
    text = data[49:].split(b"\0")
    for old, new in MOVE.items():
        i, j = old * 2, new * 2
        require(text[j:j + 2] == [b"dummy", b"dummy"], "Occupied localization")
        text[i:i + 2], text[j:j + 2] = text[j:j + 2], text[i:i + 2]
    return data[:49] + b"\0".join(text)


def update_arc(data, name, kind, edit):
    """Preserve the archive header, ordering and other compressed payloads."""
    magic, version, count, reserved = struct.unpack_from("<4sHHI", data)
    require((magic, version, reserved) == (b"ARC\0", 17, 0), "Wrong ARC format")
    out = bytearray(data[:32768])
    end, changed = len(out), 0
    for i in range(count):
        offset = 12 + i * 80
        key, tag, size, flags, pos = struct.unpack_from("<64s4I", data, offset)
        require(pos == end and pos + size <= len(data), "Unexpected ARC offsets")
        end = pos + size
        packed = data[pos:end]
        if (key.rstrip(b"\0"), tag) == (name.encode(), kind):
            raw = zlib.decompress(packed)
            value = edit(raw)
            require(flags == 0x40000000 | len(raw) and len(value) == len(raw), "ARC member size")
            packed = zlib.compress(value, 9)
            changed += 1
        struct.pack_into("<III", out, offset + 68, len(packed), flags, len(out))
        out.extend(packed)
    require(end == len(data) and changed == 1, f"Expected one ARC member {name}")
    return bytes(out)


def registry_table(files):
    rows = read_csv(files[REGISTRY])[1:]
    require(len(rows) == 698, "Expected 684 items and 14 legacy aliases")
    return b"".join(struct.pack("<HHB", int(r[0]), int(r[4]), 3 if r[5] else 0) for r in rows)


def catalog_index(files):
    data = files[CATALOG]
    groups = json.loads(data)
    require(list(groups) == ["items", "recipes", "traits"], "RM group order")
    index = bytearray()
    pos = 0
    for rows in groups.values():
        for row in rows:
            blob = compact(row)
            start = data.index(blob, pos)
            pos = start + len(blob)
            index.extend(struct.pack("<IHH", start, len(blob), row["content_id"]))
    return bytes(index)


def crc_instruction(data):
    """i32.const with the original compiler's five-byte signed LEB encoding."""
    crc, = struct.unpack("<i", struct.pack("<I", zlib.crc32(data)))
    return bytes([0x41, *((crc >> shift & 127) | 128 for shift in (0, 7, 14, 21)),
                  (crc >> 28) & 127])


def replace_once(data, before, after, label):
    require(before and len(before) == len(after) and data.count(before) == 1,
            f"Expected one fixed-size match for {label}")
    return data.replace(before, after, 1)


def update_wasm(original, files):
    # Reconstruct whole tables. Arbitrary u16 matches also occur in unrelated
    # managed patch records, and changing them prevents the module from mounting.
    data = original[WASM]
    for table in (registry_table, catalog_index):
        data = replace_once(data, table(original), table(files), table.__name__)

    # shop.h accepts id - 2991 < 518. Leave all secret-only 3331..3500
    # comparisons intact, including the separate material waiver rule.
    order = bytes.fromhex("41d1686a41ffff037141fe03490d0041002100200141c4b17f6a41ffff037141ea004b0d010b")
    data = replace_once(data, order, order[:10] + b"\x86\x04" + order[12:], "order")
    for site, before, after in (
        ("0x195258", "ca530013", "d2530013"),                  # 970 -> 978
        ("0x63233c", "ac1d00e3010054e1", "b41d00e3010054e1"),  # 3500 -> 3508
    ):
        data = replace_once(data, bytes.fromhex(before), bytes.fromhex(after), site)
    for path in (CATALOG, RECIPES, ITEMS):
        require(len(original[path]) == len(files[path]), f"Unexpected size change in {path}")
        data = replace_once(data, crc_instruction(original[path]), crc_instruction(files[path]), path)
    return data


def relocate(original, recipes):
    files = original.copy()
    update_json(files, recipes)
    update_lists(files, recipes)
    files[LEVELS] = update_levels(files[LEVELS])
    files[RECIPES] = update_recipes(files[RECIPES], recipes)
    files[DECO] = update_decorations(files[DECO])

    def mirror(data):
        require(data == original[DECO], "Loose and archived decorations differ")
        return files[DECO]

    files[RESIDENT] = update_arc(files[RESIDENT], r"table\decoData", 0x0A7DB17E, mirror)
    files[BLACKSMITH] = update_arc(files[BLACKSMITH], r"table\decoCreate", 0x2229D051,
                                  lambda raw: update_recipes(raw, recipes, smithy=True))
    for lang in ("chS", "chT"):
        path = NX + f"{lang}/arc/resident_{lang}.arc"
        files[path] = update_arc(files[path], rf"{lang}\table\itemData_{lang}", 0x242BB29A,
                                 update_language)
    files[WASM] = update_wasm(original, files)
    for path in (PREFIX + "mod.ini", "安装与使用.txt"):
        files[path] = replace_once(files[path], b"0.9.27", b"0.9.28", path)
    note = ("gu-levels 0.9.28｜八颗复合珠从 3180–3187 移至 3501–3508，旧号留给蛮颚龙素材。\n"
            "旧存档中的珠子不会自动换号。请先完整备份模组与存档，在隔离环境用新角色测试。"
            "不要混用旧档，回退时一并恢复原版模组和对应存档。\n\n")
    heading, body = files["安装与使用.txt"].split(b"\n\n", 1)
    files["安装与使用.txt"] = heading + b"\n\n" + note.encode() + body
    return files


def runtime_digest(files):
    """Fingerprint the gameplay files. Hash unpacked members so zlib versions can vary."""
    digest = hashlib.sha256()

    def add(value):
        digest.update(struct.pack("<I", len(value)))
        digest.update(value)

    for path in sorted(files):
        if path not in RUNTIME_FILES and not path.startswith(NX):
            continue
        add(path.encode())
        data = files[path]
        if not path.endswith(".arc"):
            add(data)
            continue
        require(len(data) >= 32768 and data[:6] == b"ARC\0\x11\0", f"Wrong archive: {path}")
        count, = struct.unpack_from("<H", data, 6)
        require(0 < count <= (32768 - 12) // 80, f"Wrong member count: {path}")
        pos = 32768
        for i in range(count):
            key, tag, size, flags, offset = struct.unpack_from("<64s4I", data, 12 + 80 * i)
            length = flags ^ 0x40000000
            require(pos == offset and pos + size <= len(data) and length <= 16 * 1024 * 1024,
                    f"Bad ARC bounds: {path}")
            stream = zlib.decompressobj()
            try:
                raw = stream.decompress(data[pos:pos + size], length + 1)
            except zlib.error as exc:
                raise ValueError(f"Corrupt ARC: {path}") from exc
            require(stream.eof and not stream.unused_data and len(raw) == length, f"Bad ARC: {path}")
            add(key + struct.pack("<I", tag))
            add(raw)
            pos += size
        require(pos == len(data), f"Unexpected trailing data: {path}")
    return digest.hexdigest()


def transform(src, out):
    expected = INPUT_SHA256.get(src.name)
    require(expected, f"Unknown input ZIP: {src.name}")
    raw = src.read_bytes()
    require(hashlib.sha256(raw).hexdigest() == expected, f"Unexpected SHA-256: {src.name}")
    with zipfile.ZipFile(io.BytesIO(raw)) as archive:
        original = {name: archive.read(name) for name in archive.namelist()}
        require(len(original) == len(archive.namelist()) == 41, "Unexpected ZIP layout")
    recipes = LEVEL_RECIPES if "等级制" in src.name else POINT_RECIPES
    files = relocate(original, recipes)
    require(runtime_digest(files) == RUNTIME_DIGESTS[src.name], "Unexpected 0.9.28 runtime contents")
    result = io.BytesIO()
    with zipfile.ZipFile(result, "w") as archive:
        for name, content in files.items():
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, content, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("xb") as target:
        target.write(result.getbuffer())
    return hashlib.sha256(result.getbuffer()).hexdigest()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("src", type=Path, help="Unmodified 0.9.27 ZIP")
    parser.add_argument("out", type=Path, help="New 0.9.28 ZIP (must not exist)")
    args = parser.parse_args()
    try:
        print(transform(args.src, args.out), args.out)
    except (ValueError, OSError, zipfile.BadZipFile) as exc:
        parser.error(str(exc))
