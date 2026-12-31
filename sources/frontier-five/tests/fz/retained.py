"""Read the W02 and W03 particle data directly from the final game archives."""

from collections import defaultdict
import struct
from . import particles as origin, reference as s

BANKS = {
    4024: (2, "hm", (0, 6, 10, 19, 27, 37, 50, 55, 60, 74)),
    4001: (3, "la", (0, 6, 9, 19, 25, 35, 44, 49, 54, 58, 62, 66, 82, 98)),
}

ANGLES = (0.06283185631036758, -0.5410521030426025, -3.0473451614379883)


def original():
    s.checked(s.FZ / "effect.bin", origin.EFFECT)
    from .horn import DLL

    pc = s.checked(s.FZ.parent / "mhfo.dll", DLL)
    assert s.get("<3f", pc, 0x119CA40C - 0x10001A00) == ANGLES
    assert s.get("<3f", pc, 0x119A8448 - 0x10001A00) == (0, 200, 150)
    phases = [s.get("<IfIIffI", pc, 0x119A84B8 - 0x10001A00 + 28 * i) for i in range(4)]
    assert phases == [
        (1421, 12, 152, 1, 0, -1, 0),
        (1421, 12, 178, 5, 0, -1, 1),
        (1429, 24, 152, 1, 26, 0, 0),
        (1429, 24, 178, 5, 26, 3, 1),
    ]
    src = defaultdict(list)
    tables = {}
    for (bank, k, _, delay, count, wide, key), row, v in s.particle_definitions(tables, BANKS):
        if v:
            assert s.get("<H", v, 4)[0] == key
            src[bank, k].append((delay, count, wide, row, v))
    report = []
    for bank, (w, tag, starts) in BANKS.items():
        pel = rf"effect\twinsmod_{tag}\particles"
        files = s.contents(f"player/quest/w{w:02}")
        # W02 is an ARC delta. Its public PEL also points at retail-only files.
        # The private PEL being tested here must resolve entirely in the delta.
        files = {key: v for key, v in files.items() if key[1] != s.PEL or key[0] == pel}
        actual = list(origin.compiled(files, None, path=pel))
        assert len(actual) == starts[-1]
        for k, (a, b) in enumerate(zip(starts, starts[1:])):
            expected = list(origin.expected(tables, src, bank, k, 0, 0))
            assert len(expected) == b - a
            for i, row in enumerate(expected, a):
                assert row[:5] == actual[i], (w, bank, k, i)
                mesh, life, n, delay, xyz = actual[i]
                report.append([f"w{w:02}", bank, k, i, mesh, life, n, delay, *struct.unpack("<3f", xyz)])
        print(f"PC w{w:02} {bank}: {len(actual)} mesh/lifetime/count/delay/origin matches")
    s.csvout("锤枪特效逐层核验", "武器 特效组 子号 PEL 模型 寿命 数量 延迟 X Y Z", report)


def streams():
    for bank, (w, tag, starts) in BANKS.items():
        routes = {j: (bank, [j], a) for j, a in enumerate(starts[:-1])}
        yield "大锤" if w == 2 else "长枪", 0, f"player/quest/w{w:02}", f"twinsmod_{tag}", routes
