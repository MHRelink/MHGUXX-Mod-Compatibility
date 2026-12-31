"""Read the other six FZ motion files plus the mechanism in w13w.

Use FZ keyframes as the reference. The event-specific adjustments below
follow the source port's hunter motion conversion at c630b163. Nothing here
is called by the game or by the package writer.
"""

from math import acos, ceil, sin, cos, pi, isfinite
from struct import unpack_from as get
from . import reference as ref, motion as mo

FILES = (
    (10, "大剑", "gs", "w00", "eeb7c2e9f8bf763fcaced56e3896e3c0b8a77fef5e846c265107fe3da191e548"),
    (11, "双剑", "db", "w06", "f1368420f0c8cde56892f3f06679ea4f3277b9446678931955987382d37427de"),
    (12, "太刀", "ls", "w07", "50f07aa245ffd7ef8966b04e093d07a73bc46b2c4ad8af1aa69f51a48d742de9"),
    (13, "斩斧", "sa", "w12", "ce33744ea984124c9352953187371017cdaadb6fd2498c5dff6bf14900e3d16a"),
    (14, "片手剑", "sns", "w04", "d984b744677865c9c07d3fa76c3cfaf35a84d79634b6457768243fb5a436f497"),
    (15, "铳枪", "gl", "w09", "c39c2255e1e41d0498393c0a6d5d4fcbc714cb7e547fd33ef24f58f3de7d121b"),
)
MECHANISM = "292c8cee57b7e61def63d9f80f3705177e99bbc87a7f79b5ea95f52672db213c"
ROOT = 255, 4
MOTION = 0x76820D81
# Measured FZ travel points from the existing long-sword-extreme port
# regression, plugins/long-sword-extreme/tests/verify_port.py lines 182-185.
# These are independent of the GU LMT under comparison. The root gain is
# inferred from those reference points, not read from the missing parameter file.
TRAVEL = {28: 80.194, 44: 1376.312, 46: 1422.160}


def dot(a, b):
    return sum(x * y for x, y in zip(a, b, strict=True))


def product(a, b):
    x, y, z, w = a
    i, j, k, t = b
    return (
        w * i + t * x + y * k - z * j,
        w * j + t * y + z * i - x * k,
        w * k + t * z + x * j - y * i,
        t * w - x * i - y * j - z * k,
    )


def turn(q, vector):
    return product(product(q, (*vector, 0)), (-q[0], -q[1], -q[2], q[3]))[:3]


def axes(channels, n, joint, first):
    return list(zip(*(mo.samples(n, *channels[joint, first << k]) for k in range(3)), strict=True))


def pose(data, clip, rig):
    n, loop, tracks = mo.body(data, clip, rig)
    channels = data[clip][1] | data[clip + 100][1]
    # Only the two newer weapons force wrist bind translations when their
    # source has no channel. Preserve any actual translations in the other six.
    tracks.pop((2, 1))
    for bone in (9, 10):
        if (bone, 64) in channels:
            tracks[mo.BONES[bone - 2], 1] = axes(channels, n, bone, 64)
    if (1, 8) in channels:
        q = [mo.quat(*angle) for angle in axes(channels, n, 1, 8)]
        tracks[0, 0] = list(map(product, q, tracks[0, 0]))
        tracks[0, 1] = list(map(turn, q, tracks[0, 1]))
    return n, loop, tracks


def lerp(a, b, t, rotation):
    left = 1 - t
    right = t
    if rotation:
        d = dot(a, b)
        if d < 0:
            d = -d
            b = tuple(-x for x in b)
        if d < 0.999999:
            theta = acos(d)
            left = sin(theta * left) / sin(theta)
            right = sin(theta * right) / sin(theta)
    return tuple(x * left + y * right for x, y in zip(a, b, strict=True))


def aim(data, ix, rig):
    # Four charge pose blends and two sets of nineteen shot elevations.
    if ix < 4:
        hi, lo = [(18, 19), (18, 20), (44, 43), (43, 44)][ix]
    else:
        hi, lo = (52, 51) if ix < 23 else (72, 71)
    n, _, a = pose(data, 1400 + hi, rig)
    m, _, b = pose(data, 1400 + lo, rig)
    if ix < 4:
        n = 84
    else:
        assert n == m
    tracks = {}
    for k in a.keys() | b.keys():
        if k not in a or k not in b:
            assert k in ((1, 1), (2, 1)), k
            bind = [rig[mo.BONES.index(k[0]) + 2][1]] * n
            a.setdefault(k, bind)
            b.setdefault(k, bind)
        if ix < 4:
            tracks[k] = [lerp(a[k][0], b[k][0], (frame // 4) / 20, not k[1]) for frame in range(n)]
        else:
            t = ((ix - 4) % 19 + 1) / 20
            tracks[k] = [lerp(x, y, t, not k[1]) for x, y in zip(a[k], b[k], strict=True)]
    return n, -1, tracks, f"瞄准 {1400 + hi}/{1400 + lo}"


def slash(source):
    gains = [(pos - source[t][2]) / (source[min(t, 44)][2] - source[26][2]) for t, pos in TRAVEL.items()]
    gain = round(gains[0], 1)
    assert all(abs(x - gain) < 0.00001 for x in gains) and gain == 2.8
    result = []
    for frame, (x, y, z) in enumerate(source):
        idx = max(26, min(frame, 44))
        result.append(
            (x + gain * (source[idx][0] - source[26][0]), y, z + gain * (source[idx][2] - source[26][2]))
        )
    return result


def body(data, common, code, group, slot, rig):
    label = ""
    clip = 1000 + 100 * group + slot
    if code == "gl" and group == 2 and slot >= 15:
        return aim(data, slot - 15, rig)
    if code == "gl" and clip == 1099:
        data = common
        clip = 1204
        label = "plcom "
    step = code == "ls" and clip == 1460
    advance = code == "sns" and 1465 <= clip <= 1468
    if step:
        clip = 1401
    if advance:
        clip -= 11
    n, loop, tracks = pose(data, clip, rig)
    if step or advance:
        gate = 0 if step else (16, 12, 14, 20)[clip - 1454]
        for i, (x, y, z) in enumerate(tracks[ROOT]):
            extra = 3.75 * min(16, max(0, i - 38)) if step else 2 * min(i, gate)
            tracks[ROOT][i] = (x, y, z + extra)
        label = "前移 "
    if code == "ls" and clip == 1451:
        tracks[ROOT] = slash(tracks[ROOT])
        label = "瞬斩 3 点实测约束 "
    if code == "gl" and clip in (1447, 1450) and loop >= 0:
        mo.finish_loop(tracks, loop, n)
        n += 2
        label = "循环 "
    elif (code == "gl" and clip in (1005, 1031, 1406, 1416, 1448, 1449)) or (code == "gs" and clip == 1465):
        for values in tracks.values():
            values.extend([values[-1]] * 2)
        n += 2
        label = "末帧保持 "
    return n, loop, tracks, label + str(clip)


def part(data, ident):
    loop, channels = data[ident]
    n = 1 + ceil(max(keys[-1][1] for scale, keys in channels.values()))
    tracks = {ROOT: [(0, 0, 0)] * n}
    for joint, bit in sorted(channels):
        if bit not in (1, 8, 64):
            continue
        key = joint, {1: 2, 8: 0, 64: 1}[bit]
        values = axes(channels, n, joint, bit)
        if bit == 8:
            values = [mo.quat(*v) for v in values]
        tracks[key] = values
    assert 3 * (len(tracks) - 1) == len(channels)
    if loop >= 0:
        mo.finish_loop(tracks, loop, n)
        n += 2
    return n, loop, tracks, str(ident)


def reload_track(slot):
    key = (1, 0), (3, 1), (4, 2)
    rows = []
    for i in range(181):
        half = i * pi / 360
        rows.append(
            ((sin(half), 0, 0, cos(half)), (0, 0, 70 * (1 - i / 180)), (1, 1, 1 - 0.55 * i / 180))[slot]
        )
    return 181, -1, {key[slot]: rows}, "GU 机构角度 0–180°"


def read(v, head):
    base, count, frames, loop = get("<IIIi", v, head)
    decoded = dict(mo.read_track(v, base + 36 * i, frames) for i in range(count))
    assert len(decoded) == count
    if ROOT in decoded:
        track = decoded[ROOT]
        decoded[ROOT] = [tuple(x - y for x, y in zip(row, track[0])) for row in track]
    return frames, loop, decoded


def check():
    rows = []
    slash_rows = []
    rigs = [mo.skeleton(sex) for sex in "mf"]
    common = mo.decode("plcom", mo.COMMON, {1204, 1304})
    for sid, name, code, source, digest in (*FILES, (16, "磁斩锤本体", "magnet_spike", "w13w", MECHANISM)):
        parts = code == "magnet_spike"
        data = mo.decode(source, digest, part_bones=11 if parts else 0)
        reach = set()
        for (bank, kind), blob in sorted(ref.contents("frontier/" + code).items()):
            if kind != MOTION or parts != bank.startswith("weapon\\"):
                continue
            key = bank.rsplit("\\", 1)[1]
            heads = get("<%dI" % get("<H", blob, 6)[0], blob, 8)
            for slot, head in enumerate(heads):
                if not head:
                    continue
                if parts:
                    ident = 1000 + 100 * int(key) + slot
                    reach.add(ident)
                    expected = part(data, ident)
                elif key == "reload":
                    expected = reload_track(slot)
                else:
                    expected = body(data, common, code, int(key), slot % 128, rigs[slot // 128])
                n, loop, tracks, label = expected
                f, lp, actual = read(blob, head)
                assert (n, loop) == (f, lp) and tracks.keys() == actual.keys(), (
                    bank,
                    slot,
                    n,
                    loop,
                    f,
                    lp,
                    tracks.keys() ^ actual.keys(),
                )
                if key == "4" and code == "ls" and slot % 128 == 51:
                    terminal = get("<3f", blob, head + 16)
                    assert max(abs(x - y) for x, y in zip(terminal, tracks[ROOT][-1])) < 0.001
                    for frame, xyz in enumerate(actual[ROOT]):
                        target = tracks[ROOT][frame]
                        if frame in TRAVEL:
                            assert abs(xyz[2] - TRAVEL[frame]) < 0.025
                        slash_rows.append(
                            [
                                frame,
                                *target,
                                *xyz,
                                TRAVEL.get(frame, ""),
                                max(abs(i - j) for i, j in zip(xyz, target)),
                            ]
                        )
                errors = [0.0, 0.0, 0.0, 0.0, 0.0]
                for k, track in tracks.items():
                    mode = k[1]
                    for a, b in zip(track, actual[k], strict=True):
                        error = (
                            mo.angle(a, b)
                            if mode == 0
                            else max(abs(x - y) for x, y in zip(a, b, strict=True))
                        )
                        errors[mode] = max(errors[mode], error)
                assert all(
                    isfinite(x) and 0 <= x < limit
                    for x, limit in zip(errors, (0.075, 0.002, 0.000005, 0.000005, 0.014), strict=True)
                ), (bank, slot, label, errors)
                origin = "plcom" if label.startswith("plcom") else "GU" if key == "reload" else source
                rows.append(
                    [sid, name, origin, key, slot, label, n, loop, errors[0], errors[1], errors[2], errors[4]]
                )
        if parts:
            assert set(data) == reach
        summary = [r for r in rows if r[0] == sid]
        print(
            sid,
            len(summary),
            "slots",
            sum(x[6] for x in summary),
            "frames",
            *[max(x[i] for x in summary) for i in range(8, 12)],
            flush=True,
        )
    print("count", len(rows), sum(x[6] for x in rows), len(slash_rows))
    assert len(rows) == 801 and sum(x[6] for x in rows) == 69727 and len(slash_rows) == 137
    assert max(x[-1] for x in slash_rows) < 0.012
    assert len({(x[0], x[3], x[4]) for x in rows}) == len(rows)
    ref.csvout(
        "其余六武器和磁斩锤本体采样",
        "风格ID 武器 主源 库 槽 来源片段与处理 GU帧数 循环起点 最大旋转差度 最大局部位移差 最大缩放差 最大根位移差",
        rows,
    )
    ref.csvout(
        "太刀瞬斩位移对照",
        "帧号 参考X 参考Y 参考Z NewtypeX NewtypeY NewtypeZ 原移植记录Z 最大分量差",
        slash_rows,
    )
