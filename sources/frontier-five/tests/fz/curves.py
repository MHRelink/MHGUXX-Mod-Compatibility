"""Read back final GU resources and check FZ blend, size, rotation and colour curves."""

from collections import Counter, defaultdict
import math
from struct import unpack_from
from . import particles as origin, reference as s

fp = origin.fp32
ZERO = (0.0, 0.0, 0.0)
ONE = (1.0, 1.0, 1.0)


def half(buf, off):
    return unpack_from("<H", buf, off)[0]


def xyz(buf, off):
    return unpack_from("<3f", buf, off)


def interpolate(keys, frame):
    if frame <= keys[0][0]:
        return keys[0][1]
    for (a, x), (b, y) in zip(keys, keys[1:]):
        if frame <= b:
            alpha = fp((frame - a) / (b - a))
            return tuple(fp(u + fp(alpha * fp(v - u))) for u, v in zip(x, y))
    return keys[-1][1]


def sample_vectors(tables, bank, key, rate, fallback):
    keys = [(int(fp(s.u32(v, 12) * rate)), xyz(v, 0)) for v in tables[bank][1] if v[18] == key]
    return keys or [(0, fallback)]


def visible(keys, delay, zero):
    if not delay:
        return keys
    base = [(0, zero)]
    if delay > 1:
        base.append((delay - 1, zero))
    if keys[0][0] != 0:
        base.append((delay, keys[0][1]))
    return base + [(time + delay, value) for time, value in keys]


def compare_vector(e, model, offset, expected, spread, scale):
    p = model + half(e, model + offset)
    assert model + 320 <= p < len(e) and e[p] == len(expected), (offset, e[p], len(expected))
    for i, (f, values) in enumerate(expected):
        t, *pairs = unpack_from("<I6f", e, p + 4 + i * 28)
        assert f == t, (offset, f, t)
        for j, (v, r) in enumerate(zip(values, spread)):
            amp = fp(r * v) if scale else r
            a, width = pairs[2 * j : 2 * j + 2]
            assert math.isclose(a, fp(v - amp), abs_tol=1e-5, rel_tol=2e-6), (offset, i, j, a, v - amp)
            assert math.isclose(width, 2 * amp, abs_tol=1e-5, rel_tol=2e-6), (offset, i, j, width, 2 * amp)


def tracks(tables, bank, sub, meta, tick_rotation=False):
    row, v, wide, rate, life, begin, windows = meta
    size, rot = xyz(row, 48), xyz(row, 24)
    key = half(v, 18)
    if wide:
        # Each 30 Hz step applies the current growth before sampling the multiplier.
        scale, angles = [(0, size)], [(0, rot)]
        growth, spin = xyz(v, 68), xyz(v, 44)
        factor = sample_vectors(tables, bank, key, rate, ONE)
        turn = sample_vectors(tables, bank, half(v, 16), rate, ONE)
        for f in range(0, life, 2):
            size = tuple(max(0.0, fp(x + y)) for x, y in zip(size, growth))
            scale.append((f + 2, size))
            rot = tuple(fp(x + y) for x, y in zip(rot, spin))
            if spin != ZERO or len(angles) > 1:
                angles.append((f + 2, rot))
            growth = tuple(fp(x * y) for x, y in zip(growth, interpolate(factor, f)))
            spin = tuple(fp(x * y) for x, y in zip(spin, interpolate(turn, f)))
    else:
        scale = [
            (f, tuple(fp(x * y) for x, y in zip(size, val)))
            for f, val in sample_vectors(tables, bank, key, rate, ONE)
        ]
        local = half(v, 38)
        key = local or half(v, 16)
        loops = local and next((k[16] & 1 for k in tables[bank][1] if k[18] == local), 0)
        if local and (tick_rotation or bank == 4010 and sub in (10, 12, 13, 38) or bank == 4038 and sub == 5):
            base = sample_vectors(tables, bank, key, 1, ZERO)
            period = max(1, int(fp(base[-1][0] * rate)))
            angles = [
                (f, interpolate(base, fp(((f & ~1) % period if loops else f & ~1) / rate)))
                for f in range(life + 1)
            ]
        else:
            angles = sample_vectors(tables, bank, key, rate, ZERO)
        if bank == 4037 and loops:
            (start, a), (period, b) = angles
            assert start == 0 and period
            cycles = fp(life / period)
            angles[1] = (life, tuple(fp(x + fp((y - x) * cycles)) for x, y in zip(a, b)))
        angles = [
            (f, tuple(fp(a + (fp(b * fp(math.pi / 180)) if local else b)) for a, b in zip(rot, val)))
            for f, val in angles
        ]
    if begin:
        # GU first draws at age 1. A mesh window must be invisible until then.
        assert windows > 1
        first = begin + 1
        scale = [(0, ZERO), (begin, ZERO), (first, interpolate(scale, first))] + [
            (t, v) for t, v in scale if t > first
        ]
    return scale, angles


def verify(e, tables, bank, sub, raw, *, tick_rotation=False, sheet=False):
    mesh, _, count, delay, _, wait, _, meta = raw
    row, v, wide, rate, life, begin, windows = meta
    common, model, end = [48 + (x >> 8) for x in unpack_from("<3I", e, 48)]
    assert s.u32(e, 8) + 48 == len(e) and unpack_from("<f", e, 12) == (60.0,)
    assert unpack_from("<4I", e, common + 72) == (count, 1, 1, 0)
    assert tuple(unpack_from("<f", e, common + 96 + j * 8)[0] for j in range(3)) == xyz(row, 12)
    mode = v[107 if wide else 21]
    blend = {1: 0, 2: 6}.get(mode, 1)
    assert e[model + 3] == blend
    hidden = wait - delay
    key = half(v, 110 if wide else 32)
    dust = bool(s.u32(v, 0) & 64)
    colors = [(int(fp(s.u32(k, 0) * rate)), k[8:12]) for k in tables[bank][2] if k[6] == key] or [
        (0, b"\xff" * 4)
    ]
    if sheet:
        # The original great-sword converter bakes the colour separately.
        assert bank == 4022 and sub in (5, 6, 10, 16, 21) and not dust
        colors = [(0, b"\xff" * 4)]
    colors = visible(colors, hidden, bytes(4))
    p = model + half(e, model + 66)
    assert model + 320 <= p and p + 4 + len(colors) * 12 <= end and s.u32(e, p) == 512 + len(colors)
    for i, (time, rgba) in enumerate(colors):
        t, low, high = unpack_from("<I4s4s", e, p + 4 + 12 * i)
        # Map dust takes its RGB from a separate palette, not the RGBA track.
        assert t == time and low == high
        if dust and time >= hidden:
            assert low[3] == rgba[3]
        else:
            assert low == rgba, (rgba, low)
    scale, angles = tracks(tables, bank, sub, meta, tick_rotation)
    rotations = [(t + hidden, val) for t, val in angles]
    scales = visible(scale, hidden, ZERO)
    spread = tuple(fp(r / a) if a else 0 for a, r in zip(xyz(row, 48), xyz(row, 60)))
    compare_vector(e, model, 304, rotations, xyz(row, 36), False)
    compare_vector(e, model, 306, scales, spread, True)
    return (mesh, mode, blend, int(dust), len(colors), len(scales), len(rotations), begin, windows)


def check(streams, banks):
    s.checked(s.FZ / "effect.bin", origin.EFFECT)
    base = s.ARC
    tables, src = {}, defaultdict(list)
    for (b, k, _, delay, count, wide, key), row, v in s.particle_definitions(
        tables, (*banks, 4010, 4011, 4012, 4031, 4035, 4036, 4037, 4038)
    ):
        if v and not (b == 4037 and k in (45, 93) and not half(v, 12)):
            src[b, k].append((delay, count, wide, row, v))
    out = []
    for name, t, path, tag, routes in streams:
        items = {(n, c): v for n, c, v, _ in s.records((base / (path + ".arc")).read_bytes())}
        key = rf"effect\{tag}\particles"
        selected = {k: v for k, v in items.items() if k[1] != s.PEL or k[0] == key}
        pel = s.particles(selected)[key, 0]
        seen = set()
        for r, (b, choices, a) in routes.items():
            alternatives = []
            for k in choices:
                report = []
                for i, raw in enumerate(origin.expected(tables, src, b, k, r, t), a):
                    try:
                        vals = verify(items[pel[i], s.EFL], tables, b, k, raw)
                    except AssertionError as exc:
                        raise AssertionError((name, b, k, r, i, exc.args)) from exc
                    report.append([name, b, " / ".join(map(str, choices)), r, i, *vals])
                    seen.add(i)
                alternatives.append(report)
            assert all(row == alternatives[0] for row in alternatives)
            out += alternatives[0]
        which = [v for v in out if v[0] == name]
        print(
            name,
            len(which),
            "layers",
            len(seen),
            "unique; blend",
            dict(Counter(v[7] for v in which)),
            "dust",
            sum(v[8] for v in which),
        )
    assert len(out) == 1338 + 801 + 74 + 98
    print("key counts (colour/size/rotation)", [sum(row[i] for row in out) for i in (9, 10, 11)])
    s.csvout(
        "特效曲线核验",
        "武器 特效组 子号或候选 路线 PEL 模型 源混合 GU混合 场景色 RGB或透明度键数 尺寸键数 旋转键数 模型窗起点 模型窗数",
        out,
    )
