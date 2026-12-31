"""Verify supplied FZ data against the installed conversion. No game code is run."""

from collections import defaultdict
from hashlib import sha256
from math import ceil
import struct
from . import reference as s, strips

EFFECT = "16906745b8fc12172806a4c6877fac2ac11b0440a8c3fc8410dfe79277480d6b"
PIERCE = "26d23777253f9dde91a414d6e8dae308c68fdbca0055a7d0b28f0eaf4287a293"


def tf_offsets(nro):
    # 4010:10 carries one xyz per child. The EFL translations were cleared in
    # the conversion. The NRO data contains the 33 original offsets in order.
    data = nro[0x33FAA : 0x33FAA + 33 * 12]
    assert sha256(data).hexdigest() == PIERCE
    return data


def ms_index(nro):
    index = {(b, k): r for b, k, r in struct.iter_unpack("<3H", nro[0x7000F:0x702EB])}
    assert index[4037, 11] == 0 and index[4037, 14] == 1
    return index


def compiled(files, t, *, path=None):
    pels = s.particles(files)[path or rf"effect\frontier_{s.TOKENS[t]}\particles", 0]
    for i in range(len(pels)):
        e = files[pels[i], s.EFL]
        commons, model, life = [48 + (j >> 8) for j in s.get("<3I", e, 48)]
        joint = 48 + s.u32(e, 64)
        path = e[model + 80 : model + 128].split(b"\0")[0].decode().split("\\")[-1]
        yield (
            int(path[1:]),
            s.u32(e, life + 4),
            s.get("<H", e, commons + 12)[0],
            s.u32(e, joint + 100),
            e[joint + 32 : joint + 44],
        )


# The fixed routes and the order of their selectors are recorded in
# mhfz-weapon-port/src/hunter_fx.rs. The intermediate motion rows only
# retain the bank and a remapped route, so match those by layer signatures.
TF_FIXED = (
    (3, 4010, (14, 15, 16, 18, 19, 20, 23, 27, 32, 33)),
    (29, 4012, (9, 7, 2, 3, 4, 0)),
    (35, 4010, (57, 0, 49, 50, 51, 58, 59, 60)),
    (43, 4011, (0, 3, 6)),
    (46, 4010, (31, 43)),
    (98, 4010, (39,)),
    (101, 4010, (10, 38, 38)),
    (104, 4012, (17, 18, 19, 30, 31)),
    (109, 4011, (1,)),
    (110, 4012, (13, 14, 15, 16)),
    (114, 4010, (0, 1, 2, 4, 5, 17, 21, 52, 53, 54, 55, 56)),
)


def fp32(v):
    return struct.unpack("<f", struct.pack("<f", v))[0]


def mesh_windows(integers, track, initial, life, rate):
    # The end key remains active on its own tick. One Frontier tick
    # represents two units in the converted weapon timeline.
    keys = [
        (int(fp32(s.u32(k, 0) * rate)), s.u32(k, 8), k[4] & 1)
        for k in integers
        if track and s.get("<H", k, 6)[0] == track
    ]
    windows = [(0, initial)]
    if keys:
        assert all(l[0] <= r[0] for l, r in zip(keys, keys[1:]))
        end = keys[-1][0]
        for frame in range(0, life, 2):
            age = frame % max(1, end) if keys[0][2] else min(frame, end)
            mesh = next(m for time, m, _ in keys if time >= age)
            if mesh > 65535:
                continue
            if not frame:
                windows[0] = 0, mesh
            elif mesh != windows[-1][1]:
                windows.append((frame, mesh))
    return [(mesh, windows[i + 1][0] if i + 1 < len(windows) else life) for i, (_, mesh) in enumerate(windows)]


# Two guard-spark providers in hunter_fx.rs repeat 4037:21. The offsets
# and delays belong to the provider, not to the two source definitions.
GUARD_SPARKS = {
    7: ((8, (30, 0, -100)), (12, (60, 0, 10)), (16, (30, 0, 100))),
    8: ((0, (0, 0, 40)), (12, (0, 0, 100)), (24, (0, 0, 170))),
}


def expected(tables, src, bank, sub, r, t):
    if bank == 4037 and r in GUARD_SPARKS:
        assert sub == 21 and not t
        for mesh, life, n, delay, pos, wait, start, meta in expected(tables, src, bank, sub, None, t):
            assert n == 1 and delay == wait
            for d, offset in GUARD_SPARKS[r]:

                def translate(data):
                    return struct.pack("<3f", *(a + b for a, b in zip(s.get("<3f", data), offset)))

                yield mesh, life, n, delay + d, translate(pos), wait + d, translate(start), meta
        return
    vectors, _, integers = tables[bank][1:4]
    for delay, count, wide, row, v in src[bank, sub]:
        if t and ((r == 102 and delay >= 2) or (r == 103 and delay < 2)):
            continue
        if t and r == 103:
            delay -= 2
        _, source, initial, track, life, move = s.get("<6H", v, 4)
        if source:
            continue
        scale = s.get("<f", row, 92)[0]
        rate = scale if scale >= 0.01 else 1.0
        life = max(1, ceil(fp32(life * rate)))
        windows = mesh_windows(integers, track, initial, life, rate)
        # Some GU banks encode the initial wait as a hidden leading
        # envelope. PEL-delayed routes instead start the curves at birth.
        native = (
            not t
            or len(windows) > 1
            or r in (98, 101, 102, 103, 107)
            or bank == 4031
            and sub <= 4
            or bank == 4012
            and 32 <= sub <= 39
        )
        pos = s.get("<3f", row, 0)
        if not wide:
            delta = next((s.get("<3f", v, 0) for v in vectors if v[18] == move), (0, 0, 0))
            pos = tuple(fp32(x + y) for x, y in zip(pos, delta))
        for _ in range(count if len(windows) > 1 else 1):
            begin = 0
            for mesh, end in windows:
                yield (
                    mesh,
                    end + (0 if native else delay),
                    1 if len(windows) > 1 else count,
                    delay if native else 0,
                    struct.pack("<3f", *pos),
                    delay,
                    row[:12],
                    (row, v, wide, rate, life, begin, len(windows)),
                )
                begin = end


def tf_curve_match(files, first, n, src, vectors, bank, sub):
    # Skin colour and movement alone cannot tell the paired hand lights
    # apart. Compare the first scale key of the short 433 layer. The two
    # rotation variants of 4010 use a zero local key and a different yaw.
    def vector(key):
        return next(s.get("<3f", v) for v in vectors if v[18] == key)

    def first_key(i, field):
        pel = s.particles(files)[r"effect\frontier_tf\particles", 0]
        e = files[pel[i], s.EFL]
        model = 48 + (s.u32(e, 52) >> 8)
        curve = model + s.get("<H", e, model + field)[0]
        assert s.u32(e, curve) & 255 and s.u32(e, curve + 4) == 0
        cells = s.get("<6f", e, curve + 8)
        return tuple(a + b * 0.5 for a, b in zip(cells[::2], cells[1::2]))

    if bank == 4012 and sub in (*range(32, 40), 20, 21, 23, 24, 25, 26, 28, 29):
        _, _, wide, row, v = src[bank, sub][-1]
        assert not wide and s.get("<H", v, 8)[0] == 433
        raw = [a * b for a, b in zip(s.get("<3f", row, 48), vector(s.get("<H", v, 18)[0]))]
        gu = first_key(first + n - 1, 306)
    elif bank == 4010 and sub in (42, 44):
        _, _, wide, row, v = src[bank, sub][0]
        assert not wide and vector(s.get("<H", v, 38)[0]) == (0.0, 0.0, 0.0)
        raw = s.get("<3f", row, 24)
        gu = first_key(first, 304)
    else:
        return True
    return all(abs(x - y) < 0.00001 for x, y in zip(raw, gu))


def check():
    s.checked(s.FZ / "effect.bin", EFFECT)
    source = defaultdict(list)
    tables = {}
    for (bank, sub, _, delay, count, wide, key), row, v in s.particle_definitions(tables):
        if v is None:
            continue
        assert s.get("<H", v, 4)[0] == key
        # FZ 81F4F9B6 expires the two zero-duration combinations at birth.
        if bank == 4037 and sub in (45, 93) and not s.get("<H", v, 12)[0]:
            continue
        source[bank, sub].append((delay, count, wide, row, v))
    report = []
    streams = []
    for t, name in enumerate(s.NAMES):
        files, data, routes, banks = s.routes(t)
        converted = list(compiled(files, t))
        index = (
            {r: (b, k) for first, b, keys in TF_FIXED for r, k in enumerate(keys, first)}
            if t
            else {r: (b, k) for (b, k), r in ms_index(data).items()}
        )
        if not t:
            assert not set(index).intersection(GUARD_SPARKS)
            index.update({r: (4037, 21) for r in GUARD_SPARKS})
        candidates = {}
        if t:
            for r in range(48, 90):
                # A remapped selector can match several source subnumbers.
                # Keep all matching subnumbers rather than guessing one.
                (b,) = banks[r]
                a, n = routes[r]
                choices = []
                for bank, k in sorted(source):
                    if bank != b:
                        continue
                    layers = list(expected(tables, source, b, k, r, t))
                    if len(layers) == n and all(x[:5] == y for x, y in zip(layers, converted[a : a + n])):
                        if tf_curve_match(files, a, n, source, tables[b][1], b, k):
                            choices.append(k)
                assert choices, (b, r)
                candidates[r] = choices
                index[r] = b, choices[0]
        selected = {}
        total = 0
        for r, (bank, sub) in sorted(index.items()):
            a, n = routes[r]
            layers = list(expected(tables, source, bank, sub, r, t))
            assert n == len(layers), (bank, sub, r, n, len(layers))
            if t and r == 101:
                assert b"".join(row[4] for row in layers) == tf_offsets(data)
            selected[r] = (bank, candidates.get(r, [sub]), a)
            ids = " / ".join(map(str, candidates.get(r, [sub])))
            for j, (raw, gu) in enumerate(zip(layers, converted[a : a + n], strict=True)):
                assert raw[:4] == gu[:4], (bank, sub, j, raw[:4], gu[:4])
                assert gu[4] == (bytes(12) if t and r == 101 else raw[4]), (
                    bank,
                    sub,
                    r,
                    j,
                    s.get("<3f", raw[4]),
                    s.get("<3f", gu[4]),
                )
                report.append(
                    (
                        name,
                        r,
                        bank,
                        ids,
                        j,
                        a + j,
                        *gu[:4],
                        *s.get("<3f", raw[6]),
                        raw[5],
                        *s.get("<3f", raw[4]),
                        "分次发射"
                        if not t and r in GUARD_SPARKS
                        else "动态匹配"
                        if r in candidates
                        else "固定表",
                    )
                )
            total += n
        assert (len(index), total) == ((124, 1338), (97, 801))[t]
        streams.append((name, t, "frontier/" + s.ASSETS[t], "frontier_" + s.TOKENS[t], selected))
        if t:
            strips.check(files)
        same = sum(len(v) > 1 for v in candidates.values())
        if t:
            assert {r: v for r, v in candidates.items() if len(v) > 1} == {
                r: [10, 12, 22, 27] for r in (70, 74, 77, 81)
            }
        print(
            name,
            len(index),
            "routes,",
            total,
            "layers matched (mesh, lifetime, count, delay, origin),",
            same,
            "non-unique subnumbers",
        )
    s.csvout(
        "原包磁斩锤穿龙棍特效实测",
        "武器 路线 家族 子号或候选 层 选择器 模型 转换寿命 数量 原生延迟 原点X 原点Y 原点Z 源延迟 采样X 采样Y 采样Z 依据",
        report,
    )
    return streams
