"""Compare each static ARM controller in the final WASM to the pinned input.

This reader is independent of the linker. It compares every byte except for
loader metadata, the removed 32-byte version entry and explicit relocations.
The game sees the resulting controller tables without an external loader.
"""

from collections import Counter
from hashlib import sha256
from pathlib import Path
from struct import iter_unpack, unpack_from
import csv
import json

from .controllers import STYLES, GAME, EXTERNAL, require

# Offsets in the supplied Newtype files. Each timeline carries 500 clip spans.
TRACKS = {
    10: (0x1FC27, 411),
    11: (0x22FEF, 604),
    12: (0x36AF3, 367),
    13: (0x55084, 1048),
    14: (0x1AC6B, 335),
    15: (0x2C5E9, 694),
    16: (0x74789, 1325),
    17: (0x4A3EE, 1181),
}


def timeline(b, sid):
    start, count = TRACKS[sid]
    pos = 2000
    for clip in range(1000, 1500):
        off, size = unpack_from("<HH", b, start + (clip - 1000) * 4)
        require(off == pos, (sid, clip, pos, off))
        last = 0
        for n in range(size):
            frame, bank, variants, *pairs = unpack_from("<H10B", b, start + off + n * 12)
            choices = tuple(zip(pairs[0::2], pairs[1::2]))[:variants]
            require(1 <= variants <= 4 and all(w for c, w in choices), (sid, clip, frame))
            require(frame >= last, (sid, clip, frame))
            last = frame
            yield clip, frame, bank, choices
        pos += size * 12
    require(pos == 2000 + 12 * count, (sid, pos))


def word(b, p):
    return unpack_from("<I", b, p)[0]


def verify_segment(source, actual, entry, prefix, bridge):
    sid, name, offset = entry["id"], entry["controller"], entry["offset"]
    require((sid, entry["weapon"]) == (STYLES[name][0], STYLES[name][1] & 65535), name)
    size = len(source)
    code = word(source, 0x28)
    data = word(source, 0x30)
    require(0 < code == entry["code"] < data < size and size + word(source, 0x38) == len(actual), name)
    header = word(source, 4)
    dyn = header + word(source, header + 4)
    tags = {}
    stop = dyn
    while True:
        key, val = unpack_from("<II", source, stop)
        stop += 8
        if not key:
            break
        tags[key] = val
    names = []
    symbols = {}
    for i in range(word(source, tags[4] + 4)):
        key, val, nbytes = unpack_from("<III", source, tags[6] + i * 16)
        ptr = tags[5] + key
        symbol = source[ptr : source.index(0, ptr)].decode("ascii")
        names.append(symbol)
        symbols[symbol] = val, nbytes
    load, width = symbols["forge_onLoad"]
    require(width == 32 and 128 <= load < code - 32, name)
    drop = [(0, 128), (load, load + width), (header, header + 28), (tags[4], tags[23] + tags[2]), (dyn, stop)]
    # Compare without reproducing linker output. A list of permitted byte
    # ranges must be ordered, disjoint, strictly bounded and zeroed as specified.
    spans = []
    for begin, end in drop:
        require(actual[begin:end] == bytes(end - begin), (name, "loader metadata", begin))
        spans.append((begin, end))
    counts = Counter()
    for table, size_key in ((17, 18), (23, 2)):
        raw = source[tags[table] : tags[table] + tags[size_key]]
        for at, kind in iter_unpack("<II", raw):
            require(data <= at <= size - 4 and not at % 4, (name, at))
            to = word(actual, at)
            if kind & 255 == 23:
                require(to == word(source, at) + offset and offset <= to < offset + len(actual), (name, at))
                counts["local"] += 1
            else:
                require(kind & 255 == 22, name)
                symbol = names[kind >> 8]
                if symbol in GAME:
                    require(to == GAME[symbol], (name, at, symbol))
                    counts["gu"] += 1
                else:
                    require(
                        to == bridge[EXTERNAL[symbol]] and to < prefix and to % 4 == 0, (name, at, symbol)
                    )
                    counts["bridge"] += 1
                    counts["bridge_" + symbol] = to
            spans.append((at, at + 4))
    pos = 0
    for begin, end in sorted(spans) + [(size, size)]:
        require(pos <= begin <= end <= size, (name, pos, begin, end))
        require(actual[pos:begin] == source[pos:begin], (name, "source divergence", pos, begin))
        counts["matched_bytes"] += begin - pos
        pos = end
    nonzero = [v for (v,) in iter_unpack("<I", actual[size:]) if v]
    require(
        nonzero == [bridge["gu_hit"]] and nonzero[0] % 4 == 0 and nonzero[0] < prefix, (name, "hit cache")
    )
    counts["cache"] = nonzero[0]
    counts["instruction_bytes"] = code - 128 - width
    counts["source_bytes"] = size
    if sid in TRACKS:
        for clip, frame, bank, choices in timeline(source, sid):
            counts["sound_rows"] += 1
            counts["random_rows"] += len(choices) > 1
            counts["silence_options"] += any(cue == 255 for cue, _ in choices)
        start, n = TRACKS[sid]
        end = start + 2000 + 12 * n
        require(source[start:end] == actual[start:end], (name, "sound timeline"))
    return counts


def check(plugins: Path, index: Path, wasm: Path, bridge: dict):
    rows = json.loads(index.read_bytes())
    require([v["controller"] for v in rows] == sorted(STYLES), "controller order")
    raw = wasm.read_bytes()
    prefix = rows[0]["offset"]
    first = (plugins / (rows[0]["controller"] + ".nro")).read_bytes()
    anchor = first[0x4000:0x5000]
    require(len(anchor) == 4096 and raw.count(anchor) == 1, "unexpected controller copy")
    origin = raw.index(anchor) - 0x4000 - prefix
    require(origin > 0, origin)
    pos = prefix
    stamps = {}
    summary = []
    for entry in rows:
        name = entry["controller"]
        source = (plugins / (name + ".nro")).read_bytes()
        require(pos == entry["offset"] and not pos % 64, name)
        part = raw[origin + pos : origin + pos + entry["length"]]
        counts = verify_segment(source, part, entry, prefix, bridge)
        for k, v in counts.items():
            if k.startswith("bridge_") or k == "cache":
                require(stamps.setdefault(k, v) == v, (name, k))
        summary.append(
            [
                entry["id"],
                name,
                *[
                    counts[k]
                    for k in (
                        "source_bytes",
                        "matched_bytes",
                        "instruction_bytes",
                        "local",
                        "bridge",
                        "gu",
                        "sound_rows",
                        "random_rows",
                        "silence_options",
                    )
                ],
                sha256(source).hexdigest(),
                sha256(part).hexdigest(),
            ]
        )
        pos += entry["length"]
    require(len(stamps) == len(set(stamps.values())) == 6, "ambiguous service entry")
    totals = [sum(row[k] for row in summary) for k in range(2, 11)]
    require(all(v > 0 for v in totals[:3]) and totals[3] > 0 and totals[4] > 0 and totals[5] > 0, totals)
    print(
        f"Controller comparison: {len(rows)} inputs, {totals[1]} unchanged bytes, {totals[6]} Newtype sound events"
    )
    return sorted(summary)


def write_reports(plugins: Path, report, directory: Path):
    with (directory / "原控制器字节核验.csv").open("x", newline="", encoding="utf-8-sig") as f:
        out = csv.writer(f)
        out.writerow(
            "风格ID 控制器 原文件字节数 直接比对一致字节数 其中代码段比对字节数 内部重定位 服务桥重定位 GU重定位 Newtype声音事件数 多选事件数 含静音选项事件数 原文件SHA256 打包段SHA256".split()
        )
        out.writerows(report)
    write_tracks(report, directory, lambda name: (plugins / (name + ".nro")).read_bytes())


def write_tracks(report, directory, read_controller):
    with (directory / "原包随机声轨.csv").open("x", newline="", encoding="utf-8-sig") as f:
        out = csv.writer(f)
        out.writerow("风格ID 控制器 来源片段 事件帧 轨号 原始选项与权重 静音权重 总权重".split())
        for sid, name, *_ in report:
            if sid not in TRACKS:
                continue
            data = read_controller(name)
            for clip, frame, bank, choices in timeline(data, sid):
                if len(choices) > 1:
                    desc = " ".join(f"{cue}×{w}" for cue, w in choices)
                    out.writerow(
                        [
                            sid,
                            name,
                            clip,
                            frame,
                            bank,
                            desc,
                            sum(w for c, w in choices if c == 255),
                            sum(w for c, w in choices),
                        ]
                    )
