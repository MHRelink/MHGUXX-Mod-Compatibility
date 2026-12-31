"""Check Fz bank routes for the six Newtype styles on GU weapons.

The reference table follows hunter_fx.rs (c630b163). Only routes backed
by original Fz effect.bin entries are counted. The remaining routes include
bespoke emitters, trail buffers, and glows implemented by the source port.
"""

from collections import defaultdict
from math import ceil, isqrt
from struct import iter_unpack
from . import reference as s, particles, curves, direct, models
from .strips import MOD, MRL, TEX

# Original controller byte offset and total route count. This table is read
# from each pinned Newtype controller, not recovered from the expected layers.
ROUTES = ((0x2BEFA, 36), (0x2F336, 36), (0x2D61F, 83), (0x58D28, 216), (0x1C450, 24), (0x37A5C, 74))
# First route, bank, and subnumbers in emission order.
GROUPS = {
    "gs": (
        (0, 4006, range(7)),
        (7, 4022, [5, 21]),
        (19, 4022, [10, 16, 6, 4, 9, 11, 12, 13]),
        (27, 4035, [3, 4, 14]),
        (30, 4036, [4, 14]),
        (32, 4022, [15, 17]),
        (34, 4035, [15]),
        (35, 4036, [15]),
    ),
    "db": (
        (0, 4021, [1]),
        (15, 4021, [2, 3]),
        (17, 4035, [2, 5, 6, 12, 13]),
        (22, 4036, [2, 5, 6, 12, 13]),
        (29, 4002, [2]),
        (30, 4021, [0]),
        (31, 4035, [4]),
        (32, 4036, [4]),
    ),
    "ls": (
        (0, 4007, range(15)),
        (15, 4023, range(19)),
        (59, 4035, [2, 6]),
        (61, 4036, [2, 6]),
        (72, 4035, [11, 13, 14]),
        (80, 4036, [11, 13, 14]),
    ),
    "sa": (
        (0, 4013, range(28)),
        (28, 4014, [i for i in range(27) if i not in [9, 14, 15]]),
        (52, 4015, [0, 1, 2, 3, 4, 13]),
        (58, 4035, [0, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17]),
        (71, 4036, [0, 5, 6, 7, 8, 10, 11, 12, 13, 14, 15, 16, 17]),
        *((84 + i * 32, b, range(32)) for i, b in enumerate([4019, 4018, 4016, 4017])),
    ),
    "sns": (
        (0, 3013, [10]),
        (1, 4020, [0, 4, 5, 9, 11, 12, 13, 17, 18]),
        (10, 4035, [2, 3, 7]),
        (13, 4036, [2, 7]),
    ),
    "gl": (
        (0, 4027, [0, 1, 2, 3, 4, 5, 6, 7, 11, 13, 14, 15, 16, 17, 18, 22, 23, 24, 25]),
        (19, 4035, [2, 4, 11, 16]),
        (23, 4036, [2, 4, 11, 16]),
        (60, 4004, [5, 0, 1, 2, 3, 4]),
        (73, 4006, [3]),
    ),
}


def check_sheet(files, root, i, mesh, age, wait, e):
    path = root + "r" + str(i)
    src = files[root + "m" + str(mesh), MOD]
    atlas = files[path, MOD]
    assert files[path, MRL][40:104].split(b"\0")[0].decode() == path
    assert len(files[path, TEX]) > 24
    assert s.u32(src, 12) == s.u32(atlas, 12) and s.u32(atlas, 24) == 24 * s.u32(src, 12)
    # The sheet models use the same positions, colours and triangles but
    # different UV coordinates from the world-space source model.
    for addr in range(0, s.u32(src, 24), 24):
        a, b = (s.u32(m, 52) + addr for m in (src, atlas))
        assert src[a : a + 16] + src[a + 20 : a + 24] == atlas[b : b + 16] + atlas[b + 20 : b + 24]
    assert src[s.u32(src, 56) :] == atlas[s.u32(atlas, 56) :]
    model = 48 + (s.u32(e, 52) >> 8)
    uv = model + curves.half(e, model + 308)
    width = isqrt(age) + 1
    height = ceil((age + 1) / width)
    for axis, dim in enumerate((width, height)):
        p = model + s.u32(e, uv + 48 + axis * 4)
        assert s.u32(e, p) == 0x18000000 + age + 1
        for j in range(age + 1):
            frame, offset, spread = s.get("<Iff", e, p + 4 + j * 12)
            assert (frame, offset, spread) == (
                j + wait,
                particles.fp32((j % width if axis == 0 else j // width) / dim),
                0.0,
            )


def check():
    s.checked(s.FZ / "effect.bin", particles.EFFECT)
    tables = {}
    src = defaultdict(list)
    banks = {b for groups in GROUPS.values() for _, b, _ in groups}
    for (b, k, _, d, n, wide, key), row, v in s.particle_definitions(tables, banks):
        if v:
            assert s.get("<H", v, 4)[0] == key and not s.get("<H", v, 6)[0]
            src[b, k].append((d, n, wide, row, v))
    report = []
    ref = models.check()
    sheets = []
    for (sid, name, code, *_), controller, (offset, n) in zip(direct.FILES, s.EXTREME, ROUTES, strict=True):
        raw = s.controllers[controller + "_extreme"]
        routes = list(iter_unpack("<HH", raw[offset : offset + n * 4]))
        files = s.contents("frontier/" + code)
        root = "effect\\frontier_" + code + "\\"
        pel = s.particles(files)[root + "particles", 0]
        assert routes[0][0] == 0 and all(a + b == c for (a, b), (c, _) in zip(routes, routes[1:]))
        assert sum(routes[-1]) == len(pel) and set(pel) == set(range(len(pel)))
        used = set()
        before = len(report)
        for first, b, ids in GROUPS[code]:
            for r, k in enumerate(ids, first):
                assert r not in used
                used.add(r)
                a, num = routes[r]
                # GL chambered fire uses native delay. All other regular
                # banks use hidden leading keys except during mesh switches.
                layers = list(particles.expected(tables, src, b, k, None, b != 4004))
                assert num == len(layers) > 0, (code, r, b, k, num, len(layers))
                for i, row in enumerate(layers, a):
                    mesh, life, count, delay, origin, wait, _, meta = row
                    e = files[pel[i], s.EFL]
                    common, model, end = [48 + (v >> 8) for v in s.get("<3I", e, 48)]
                    joint = 48 + s.u32(e, 64)
                    sheet = b == 4022 and k in (5, 6, 10, 16, 21)
                    key = root + (f"r{i}" if sheet else f"m{mesh}")
                    assert e[model + 80 : model + 128].split(b"\0")[0].decode() == key
                    assert (key, MOD) in files and (key, MRL) in files
                    assert (life, count, delay, origin) == (
                        s.u32(e, end + 4),
                        curves.half(e, common + 12),
                        s.u32(e, joint + 100),
                        e[joint + 32 : joint + 44],
                    ), (code, r, b, k, i)
                    if sheet:
                        check_sheet(files, root, i, mesh, meta[4], wait, e)
                        sheets.append(models.sheet(ref, files, key, mesh, meta, tables[b][2]))
                    try:
                        stats = curves.verify(e, tables, b, k, row, tick_rotation=code == "sa", sheet=sheet)
                    except AssertionError as exc:
                        raise AssertionError((code, r, b, k, i, exc.args)) from exc
                    report.append(
                        [
                            sid,
                            name,
                            r,
                            b,
                            k,
                            i,
                            mesh,
                            key.split("\\")[-1],
                            life,
                            count,
                            wait,
                            delay,
                            *s.get("<3f", origin),
                            *stats[1:7],
                        ]
                    )
        rows = report[before:]
        print(
            name,
            len(used),
            "of",
            len(routes),
            "FZ bank routes,",
            len(rows),
            "of",
            len(pel),
            "layers, keys",
            [sum(x[i] for x in rows) for i in (-3, -2, -1)],
        )
    print("All", len(report), [sum(x[i] for x in report) for i in (-3, -2, -1)])
    s.csvout(
        "六武器特效逐层核验",
        "风格ID 武器 路线 组号 子号 PEL Fz模型 GU模型 转换寿命 数量 源延迟 原生延迟 采样X 采样Y 采样Z 源混合 GU混合 场景色 EFL颜色键 尺寸键 旋转键",
        report,
    )
    assert len(report) == 5544 and [sum(x[i] for x in report) for i in (-3, -2, -1)] == [26873, 47907, 26145]
    assert len(sheets) == 48 and sum(x[3] for x in sheets) == 1160 and sum(x[-1] for x in sheets) == 9227792
    print(
        len(sheets), "baked sheets", sum(x[3] for x in sheets), "frames", sum(x[-1] for x in sheets), "texels"
    )
    s.csvout("大剑逐帧特效贴图", "GU图集 源模型 源图号 动画帧 颜色键 UV模式 宽 高 像素", sheets)
