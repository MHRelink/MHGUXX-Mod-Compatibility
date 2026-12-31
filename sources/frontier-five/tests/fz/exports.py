"""Read independently converted GU LMTs and compare sampled tracks and structure."""

from collections import Counter
from struct import unpack_from as unpack
from tools.banks import records
from .motion import read_track, angle
from .reference import csvout


def check(src, dst):
    report = []
    total = Counter()
    for ident, (code, name) in enumerate(
        zip(
            ["gs", "db", "ls", "sa", "sns", "gl", "ms", "tf"],
            "大剑 双剑 太刀 斩斧 片手剑 铳枪 磁斩锤 穿龙棍".split(),
        ),
        10,
    ):

        def entries(p):
            return {(k, n): v for n, k, v, _ in records(p.read_bytes()) if v.startswith(b"LMT\0")}

        content = entries(dst / ({"tf": "tonfa", "ms": "magnet_spike"}.get(code, code) + ".arc"))
        derived = entries(src / code / "gu-motion.arc")
        for (k, n), v in derived.items():
            raw = content[k, n]
            count = unpack("<H", v, 6)[0]
            pairs = unpack("<%dI" % count, v, 8)
            assert raw[: 8 + count * 4] == v[: 8 + count * 4] and len(v) == len(raw)
            norm = bytearray(raw)
            nr = 0
            ma = mp = 0.0
            skip = 0
            frames = 0
            for slot, head in enumerate(pairs):
                if head == 0:
                    continue
                tr, num, nf = unpack("<3I", v, head)
                frames += nf
                for i in range(num):
                    p = tr + i * 36
                    assert raw[p : p + 16] == v[p : p + 16] and raw[p + 32 : p + 36] == v[p + 32 : p + 36]
                    kind, bone = v[p + 1], v[p + 3]
                    size, data = unpack("<II", v, p + 8)
                    (table,) = unpack("<I", v, p + 32)
                    slices = [(p + 16, p + 32)]
                    if size:
                        slices.append((data, data + size))
                    if table:
                        slices.append((table, table + 32))
                    changes = sum(raw[a:b] != v[a:b] for a, b in slices)
                    if not changes:
                        continue
                    nr += 1
                    for a, b in slices:
                        norm[a:b] = v[a:b]
                    if code == "ls" and n.endswith("4") and (kind, bone, slot) == (4, 255, 51):
                        # end_translation stores the last sample of that same root channel.
                        norm[head + 16 : head + 28] = v[head + 16 : head + 28]
                        skip += 1
                        continue
                    a = read_track(v, p, nf)[1]
                    b = read_track(raw, p, nf)[1]
                    if not kind:
                        err = max(angle(x, y) for x, y in zip(a, b))
                        ma = max(ma, err)
                    else:
                        err = max(abs(xx - yy) for x, y in zip(a, b) for xx, yy in zip(x, y))
                        mp = max(mp, err)
                    assert err <= 0.1, (code, slot, i, bone, kind, err)
            gaps = [i for i, (a, b) in enumerate(zip(v, norm)) if a != b]
            print(
                ident,
                n.split("\\")[-1],
                sum(map(bool, pairs)),
                frames,
                nr,
                round(ma, 6),
                round(mp, 6),
                skip,
                "extra",
                len(gaps),
                gaps[:3],
            )
            assert not gaps and ma < 0.03 and mp < 0.001
            report.append([ident, name, n, sum(map(bool, pairs)), frames, nr, ma, mp, skip])
            total["slots"] += sum(map(bool, pairs))
            total["frames"] += frames
            if n.startswith("player"):
                total["body"] += sum(map(bool, pairs))
    print("covered", len(report), total, "max", max(x[6] for x in report), max(x[7] for x in report))
    assert len(report) == 29 and total == dict(slots=1092, frames=92802, body=929)
    assert sum(row[-1] for row in report) <= 1
    csvout(
        "边境八武器动作库对照",
        "风格ID 武器 资源 非空槽 帧数 有差异的轨道 最大旋转角误差度 位移或缩放最大分量差 受缺表影响未纳入误差计算的根轨数",
        report,
    )
