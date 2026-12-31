"""Recheck the published WASM against local archives and reject in-memory damage."""

from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import csv
import json
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build import toolchain
from tools import audit, controllers, inputs, linked, source_check


class Controllers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        toolchain(ARGS.llvm_bin)
        temp = TemporaryDirectory()
        cls.addClassCleanup(temp.cleanup)
        cls.work = work = Path(temp.name)
        out = ARGS.build
        mod = out / "runtime_mods/frontier-five"
        audit.inventory(mod)
        cls.plugins = work / "plugins"
        cls.segments = None
        if ARGS.from_release is not None:
            cls.segments = linked.stage(ARGS.from_release, work / "mod")
        else:
            inputs.stage(ARGS.packs, work, work / "mod", work / "readme")
        cls.bridge = controllers.build(cls.plugins, work, segments=cls.segments)
        cls.audit = out / "audit"
        cls.index = cls.audit / "controllers.json"
        cls.entries = json.loads(cls.index.read_bytes())
        assert cls.entries == json.loads((work / "controllers.json").read_bytes())
        cls.wasm = mod / "mod.wasm"
        cls.raw = cls.wasm.read_bytes()
        cls.guest = (work / "guest.bin").read_bytes()
        assert cls.raw.count(cls.guest) == 1

    def test_reference_reports(self):
        dest = self.work / "tables"
        dest.mkdir()
        if self.segments is None:
            summary = source_check.check(self.plugins, self.index, self.wasm, self.bridge)
            source_check.write_reports(self.plugins, summary, dest)
        else:
            summary = linked.check(self.segments, self.work, self.wasm, self.bridge)
            linked.write_reports(self.segments, summary, dest)
        self.assertEqual(len(list(dest.glob("*.csv"))), 2)
        for file in dest.glob("*.csv"):
            self.assertEqual(file.read_bytes(), (self.audit / file.name).read_bytes())

    def test_random_voice(self):
        table = self.audit / "原包随机声轨.csv"
        with table.open(encoding="utf-8-sig", newline="") as f:
            rows = list(csv.reader(f))[1:]
        choices = {(int(row[0]), int(row[2]), int(row[3]), int(row[4])): row[5] for row in rows}
        self.assertEqual(len(rows), 115)
        self.assertEqual(choices[17, 1401, 20, 2], "35×3 255×1")
        self.assertEqual(choices[17, 1426, 28, 2], "36×3 255×1")
        self.assertEqual(choices[16, 1050, 18, 2], "35×1 255×1")

    def reject(self, row, position):
        start = row["offset"]
        chunk = bytearray(self.guest[start : start + row["length"]])
        chunk[position] ^= 1
        with self.assertRaises(ValueError):
            if self.segments is None:
                source = (self.plugins / (row["controller"] + ".nro")).read_bytes()
                source_check.verify_segment(source, chunk, row, self.entries[0]["offset"], self.bridge)
            else:
                self.segments[row["controller"]].verify(chunk, start, self.bridge)

    def test_modified_actions(self):
        for row in self.entries:
            with self.subTest(controller=row["controller"]):
                self.reject(row, 0x1000)

    def test_modified_sound(self):
        for row in self.entries:
            if row["id"] in source_check.TRACKS:
                with self.subTest(controller=row["controller"]):
                    at, _ = source_check.TRACKS[row["id"]]
                    self.reject(row, at + 2004)

    def test_restored_loader_and_changed_init(self):
        for row in self.entries:
            with self.subTest(controller=row["controller"]):
                self.reject(row, 16)
                self.reject(row, row["length"] - 1)
                if self.segments is not None:
                    segment = self.segments[row["controller"]]
                    for p in (segment.bind, segment.local[0], next(iter(segment.services)), segment.game[0]):
                        self.reject(row, p)

    def test_wrong_bridge_target(self):
        wrong = {**self.bridge, "gu_log": self.bridge["gu_level"]}
        with self.assertRaises(ValueError):
            if self.segments is None:
                source_check.check(self.plugins, self.index, self.wasm, wrong)
            else:
                linked.check(self.segments, self.work, self.wasm, wrong)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--packs", type=Path)
    source.add_argument("--from-release", type=Path)
    parser.add_argument("--llvm-bin", type=Path)
    ARGS = parser.parse_args()
    if not __debug__:
        parser.error("Run without Python optimization")
    unittest.main(argv=[sys.argv[0]], verbosity=2)
