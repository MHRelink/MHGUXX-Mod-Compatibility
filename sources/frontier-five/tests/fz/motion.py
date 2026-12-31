"""Compare the supplied FZ A/B body tracks to the decoded GU LMT samples."""

from math import pi, cos, sin, sqrt, degrees, acos
from struct import unpack_from as get, iter_unpack
from . import reference as s
from tools.banks import u32

# Source A/B is a single skeleton. Slot allocation skips every retail GU
# record. The first 19 source rotations follow the FZ hierarchy, not GU IDs.
BONES = (0, 14, 15, 16, 17, 18, 19, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12, 3, 4)
TRIO = (
    (
        "大锤",
        "w02",
        "w02",
        "2d4d1fc92734dcd422a80e31c7eb15824f7801a636ed0ab79b18ef5f3b3d7712",
        19,
        94,
        {51, 52, 61, 80, 90, 91, 92},
    ),
    (
        "长枪",
        "w03",
        "w03",
        "cec64b35ed4f9f8f3d5e286e0ebdc80cc198c784cffd9462cc4ef9b5afcaf401",
        19,
        86,
        {51, 52, 60, 61, 80},
    ),
    (
        "狩猎笛",
        "w08",
        "w12",
        "b3096f8b6dfc211e95e0560fc6382a363e667344178408dc0c2f7fd09f7b2340",
        20,
        83,
        {51, 52, 61, 80},
    ),
)


NEWTYPE = (
    ("磁斩锤", "w13", "ms", "2a2f2171eb4134994687d5ca913e22bca0eb5ff940a6ff016f378589b3f79634"),
    ("穿龙棍", "w11goku", "tf", "bf5ab32b31a419189f262f8b5fd74e80097deef03db20f29627a5636fa1f84be"),
)
COMMON = "ce0485c69aa869c1a437ab62e835bcfec784c39d51a2c7a3aec665f4c8d3a96f"


def decode(name, digest, only=None, *, part_bones=0):
    d = s.decompress(s.checked(s.FZ / "motion" / (name + ".mot"), digest))
    result = {}
    for group in range(u32(d, 4) // 8):
        n, table = get("<II", d, 8 * group)
        for index in range(n):
            head = u32(d, table + 4 * index)
            if head == 0xFFFFFFFF:
                continue
            mid = 1000 + 100 * group + index
            if only is not None and mid not in only:
                continue
            tag, count, length, flag, loop = get("<IIIIf", d, head)
            assert count == (part_bones or (9 if group % 2 == 0 else 12)) and flag in (0, 1)
            assert tag in (0x80000001, 0x80000002)
            p = head + 20
            channels = {}
            for bone in range(count):
                mask, num, size = get("<3I", d, p)
                end = p + size
                p += 12
                for _ in range(num):
                    bits, kind, m, bytes_ = get("<HHII", d, p)
                    assert bits and mask & bits and bits & (bits - 1) == 0
                    mask ^= bits
                    fmt = {0x8012: "<hHhh", 0x8013: "<IhHhh", 0x8022: "<4f", 0x8023: "<I4f"}[kind]
                    keys = [v[-4:] for v in iter_unpack(fmt, d[p + 12 : p + bytes_])]
                    assert m and len(keys) == m and all(y[1] >= x[1] for x, y in zip(keys, keys[1:]))
                    scale = 1 if tag == 0x80000001 else pi / 8192 if 8 <= bits < 64 else 1 / 16
                    offset = 9 if group % 2 and not part_bones else 0
                    channels[bone + offset, bits] = scale, keys
                    p += bytes_
                assert p == end and mask == 0x80000000
            assert p == head + length
            result[mid] = (int(loop) if flag else -1, channels)
    return result


def samples(n, scale, keys):
    left = 0
    for frame in range(n):
        while left + 1 < len(keys) and frame >= keys[left + 1][1]:
            left += 1
        a, t, _, d = keys[left]
        if left + 1 == len(keys) or frame <= t:
            yield scale * a
            continue
        b, last, c, _ = keys[left + 1]
        u = (frame - t) / (last - t)
        yield scale * (a + (b - a) * u * u * (3 - 2 * u) + (last - t) * u * (1 - u) * ((1 - u) * d - u * c))


def quat(x, y, z):
    a, b, c = cos(0.5 * x), cos(0.5 * y), cos(0.5 * z)
    x, y, z = sin(0.5 * x), sin(0.5 * y), sin(0.5 * z)
    return (x * b * c - a * y * z, a * y * c + x * b * z, a * b * z - x * y * c, a * b * c + x * y * z)


def body(data, mid, rig=None):
    loop, a = data[mid]
    _, b = data[mid + 100]
    n = 1 + int(max(k[-1][1] for _, k in a.values()))
    assert n == 1 + max(k[-1][1] for _, k in b.values())
    channels = {k: list(samples(n, *v)) for k, v in {**a, **b}.items()}

    def xyz(i, bit):
        default = rig[i][bit == 64] if rig else (0, 0, 0)
        return list(zip(*(channels.get((i, bit << j), [default[j]] * n) for j in range(3))))

    tracks = {}
    for j, bone in enumerate(BONES, 2):
        tracks[bone, 0] = [quat(*v) for v in xyz(j, 8)]
    move = xyz(1, 64)
    tracks[255, 4] = [tuple(x - a for x, a in zip(v, move[0])) for v in move]
    tracks[0, 1] = xyz(2, 64)
    if rig:
        tracks[2, 1] = xyz(10, 64)
    return n, loop, tracks


def read_track(v, p, n):
    kind, mode, _, bone, rate, size, offset, *info = get("<4BfII4fI", v, p)
    if not size:
        assert (kind == 1 and mode in (1, 2, 4)) or (kind == 2 and mode == 0)
        return (bone, mode), [tuple(info[: 3 if mode else 4])] * n
    assert size == 8 * n and rate == 1 and (kind, mode) in {(4, 4), (4, 2), (4, 1), (6, 0)}, (
        kind,
        mode,
        rate,
        size,
        n,
    )
    values = []
    if kind == 6:
        for (raw,) in iter_unpack("<Q", v[offset : offset + size]):
            vals = [(raw >> shift) & 16383 for shift in (42, 28, 14, 0)]
            values.append(tuple((u - 16384 if u >= 8192 else u) / 4096 for u in vals))
            assert raw >> 56 == int(len(values) < n)
    else:
        c = get("<8f", v, info[-1])
        for row in iter_unpack("<4H", v[offset : offset + size]):
            values.append(tuple(c[j + 4] + c[j] * row[j] / 65535 for j in range(3)))
            assert row[-1] == int(len(values) < n)
    return (bone, mode), values


def angle(a, b):
    dot = sum(x * y for x, y in zip(a, b))
    return degrees(2 * acos(min(1, abs(dot) / sqrt(sum(x * x for x in a) * sum(y * y for y in b)))))


def finish_loop(bones, loop, n):
    # GU's end is exclusive. hunter.rs / finish_loop retain the inclusive
    # FZ end pose, then add a half-tick and the next restart sample.
    for (bone, mode), values in bones.items():
        a = values[-1]
        if loop < 0:
            values.extend([a, a])
            continue
        z = values[loop]
        if not mode and sum(x * y for x, y in zip(a, z)) < 0:
            z = tuple(-x for x in z)
        if mode == 4 and bone == 255 and n > 1:
            full = zip(a, values[min(max(loop, 2), n - 1)], values[max(loop - 2, 0)])
            z = tuple(x + y - b for x, y, b in full)
            half = zip(z, values[min(max(loop, 1), n - 1)], values[max(loop - 1, 0)])
            mid = tuple(x - y + b for x, y, b in half)
        else:
            mid = tuple((x + y) * 0.5 for x, y in zip(a, z))
        values.extend((mid, z))
        assert len(values) == n + 2


def compare(v, slot, tracks, pad=False):
    head = u32(v, 8 + 4 * slot)
    ref, loop, bones = tracks
    start, count, n, lp = get("<IIIi", v, head)
    assert head and n == ref + 2 * pad and count == len(bones) and loop == lp, (slot, ref, n, count, loop, lp)
    if pad:
        finish_loop(bones, loop, ref)
    decoded = dict(read_track(v, start + i * 36, n) for i in range(count))
    assert decoded.keys() == bones.keys()
    # Some banks retain the absolute carrier origin. GU uses differences.
    raw = decoded[255, 4]
    decoded[255, 4] = [tuple(a - b for a, b in zip(row, raw[0])) for row in raw]
    if (2, 1) in bones:
        assert decoded[2, 1] == bones[2, 1]
    errors = []
    for key, expected in bones.items():
        if key[1]:
            continue
        errors.extend(angle(a, b) for a, b in zip(expected, decoded[key]))
    pos = [
        max(abs(i - j) for a, b in zip(bones[key], decoded[key]) for i, j in zip(a, b))
        for key in ((255, 4), (0, 1))
    ]
    assert max(pos) < 0.05 and max(errors) < 0.1, (slot, max(pos), max(errors))
    return ref, n, loop, *pos, max(errors)


def skeleton(sex):
    digest = {
        "m": "33e6d7255e04582664e1e7bba090fbbf3f071500751b4ba688c3abe513b7d59f",
        "f": "d8d7194c913cc13bf8859a8c10e02421b2f1f9dde5004ccc9c00dab30c07eacc",
    }[sex]
    f = s.checked(s.FZ / "parts" / (sex + "00") / (sex + "_editpl.bin"), digest)
    nodes = s.member(f, 1)
    assert len(nodes) == 28 + 268 * 21
    result = []
    for i in range(21):
        off = 28 + i * 268
        assert get("<III", nodes, off + 4) == (1, 268, i)
        result.append((get("<3f", nodes, off + 44), get("<3f", nodes, off + 60)))
    return result
