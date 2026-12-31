"""Exercise the release references and reject missing/altered links in memory."""

from collections import Counter
from pathlib import Path
from struct import pack_into, unpack_from
import json
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools import asset_refs, audit, banks, inputs


class SourceAssets(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mod = BUILD / "runtime_mods/frontier-five"
        cls.assets = {}
        cls.equipment = []
        cls.paths = []
        root = cls.mod / inputs.NX
        for entries in inputs.manifest().values():
            for name, size, digest in entries.values():
                cls.paths.append(name)
                if name.startswith("plugins/"):
                    continue
                raw = (root / name).read_bytes()
                if name.endswith(".json"):
                    cls.equipment.append(json.loads(raw))
                if name.endswith(".arc"):
                    for path, kind, chunk, _ in banks.records(raw):
                        cls.assets[path, kind] = chunk if kind in (banks.PEL, banks.SBKR, banks.SRQR) else None
        cls.programs = {
            name: asset_refs.program_zones(data, name, cls.assets)[0]
            for (name, kind), data in cls.assets.items()
            if kind == banks.SBKR
        }

    def test_approved_inputs(self):
        self.assertEqual(len(self.paths), 21)
        self.assertEqual(sum(n.endswith(".nro") for n in self.paths), 8)
        self.assertTrue(all("tarnished" not in k.lower() for k in self.paths))
        report = audit.inventory(self.mod)
        self.assertEqual(set(report["controllers"].values()), {*range(10, 18)})
        self.assertEqual(report["equipment"], {
            16: [4097, 4098], 17: [4353, 4354]
        })
        self.assertEqual(sum(len(e["levels"]) for t in self.equipment for e in t["equipments"]), 23)
        self.assertEqual([r[0] for r in report["retained"]], [51002, 51003, 51212])
        self.assertEqual(len(report["files"]), 18)
        self.assertEqual(report["references"], asset_refs.check(self.assets, self.equipment))

    def test_excluded_content(self):
        # Add a tiny valid custom section to an in-memory copy only.
        data = (self.mod / "mod.wasm").read_bytes()
        for name in (b"8-er-weapons", b"tarnished", "褪色者".encode(), b"fz_twins", b"twinsmod_ms", b"twinsmod_tf",
                     b"hagyoku", b"accel_axe", b"xr_ax", b"frontier_axe", b"frontier_hbg", b"frontier_hud"):
            section = bytes([0, len(name) + 1, len(name)]) + name
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, "Legacy input"):
                audit.interface(data + section)
        names = [*self.paths, *(k[0] for k in self.assets)]
        self.assertFalse(any("tarnished" in s.casefold() or "w100/" in s.replace(chr(92), "/") for s in names))

    def test_missing_wave(self):
        name, raw = next(
            (n, b) for (n, t), b in self.assets.items() if t == banks.SBKR and banks.u32(b, 12) > 0
        )
        start = 20 + 12 * banks.u32(raw, 8)
        wave = raw[start : raw.index(0, start)].decode()
        assets = self.assets.copy()
        del assets[wave, banks.DSP]
        with self.assertRaises(ValueError):
            asset_refs.program_zones(raw, name, assets)

    def test_missing_effect(self):
        name = next(p for tab in banks.particles(self.assets).values() for p in tab.values())
        assets = self.assets.copy()
        del assets[name, banks.EFL]
        with self.assertRaises(AssertionError):
            banks.particles(assets)

    def test_missing_model(self):
        item = next(t for t in self.equipment if t["weapon"] == 17)["equipments"][0]
        for field in ["model", "offhand_model"]:
            with self.subTest(field=field):
                assets = self.assets.copy()
                del assets[item[field], asset_refs.MODEL]
                with self.assertRaises(ValueError):
                    asset_refs.check(assets, self.equipment)

    def test_retained_banks(self):
        multi = []
        stop = []
        for (name, kind), raw in self.assets.items():
            if kind != banks.SRQR:
                continue
            counts = Counter()
            names = asset_refs.sound_routes(raw, name, self.programs, counts)
            if len(names) > 1:
                multi.append((name, len(names)))
            if counts["stop"]:
                stop.append((name, counts["stop"]))
        self.assertEqual(multi, [])
        self.assertEqual(sum(n for _, n in stop), 28)

    def test_bad_program_bank_and_cycle(self):
        name, raw, off = next(
            (n, b, 52 + 132 * i)
            for (n, t), b in self.assets.items()
            if t == banks.SRQR
            for i in range(banks.u32(b, 8))
            if b[60 + 132 * i] == 1 and unpack_from("<H", b, 52 + 132 * i)[0] != 65535
        )
        key = unpack_from("<H", raw, off)[0]
        for field, fmt, value in [(28, "<H", key), (30, "<H", 65535), (84, "<I", 0xFFFFFFFF), (8, "<B", 0)]:
            with self.subTest(offset=field):
                altered = bytearray(raw)
                pack_into(fmt, altered, off + field, value)
                with self.assertRaises(ValueError):
                    asset_refs.sound_routes(altered, name, self.programs, Counter())


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit("Usage: python tests/check_assets.py <build>")
    BUILD = Path(sys.argv.pop(1)).resolve(strict=True)
    unittest.main(verbosity=2)
