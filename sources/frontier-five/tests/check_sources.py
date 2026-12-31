"""Recheck the published WASM against local archives and reject in-memory damage."""

from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import csv
import json
import os
import sys
import unittest

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build import toolchain
from tools import audit, controllers, inputs, source_check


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
        inputs.stage(ARGS.packs, work, work / "mod", work / "readme")
        cls.plugins = work / "plugins"
        cls.bridge = controllers.build(cls.plugins, work)
        cls.audit = out / "audit"
        cls.index = cls.audit / "controllers.json"
        cls.entries = json.loads(cls.index.read_bytes())
        assert cls.entries == json.loads((work / "controllers.json").read_bytes())
        cls.wasm = mod / "mod.wasm"
        cls.raw = cls.wasm.read_bytes()
        cls.guest = (work / "guest.bin").read_bytes()
        assert cls.raw.count(cls.guest) == 1

    def test_reference_reports(self):
        summary = source_check.check(self.plugins, self.index, self.wasm, self.bridge)
        dest = self.work / "tables"
        dest.mkdir()
        source_check.write_reports(self.plugins, summary, dest)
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
        file = self.plugins / (row["controller"] + ".nro")
        start = row["offset"]
        chunk = bytearray(self.guest[start : start + row["length"]])
        chunk[position] ^= 1
        with self.assertRaises(ValueError):
            source_check.verify_segment(file.read_bytes(), chunk, row, self.entries[0]["offset"], self.bridge)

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

    def test_wrong_bridge_target(self):
        wrong = {**self.bridge, "gu_log": self.bridge["gu_level"]}
        with self.assertRaises(ValueError):
            source_check.check(self.plugins, self.index, self.wasm, wrong)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--packs", type=Path, default=Path("INPUT_PATH" if os.name == "nt" else "INPUT_PATH"))
    parser.add_argument("--llvm-bin", type=Path)
    ARGS = parser.parse_args()
    if not __debug__:
        parser.error("Run without Python optimization")
    unittest.main(argv=[sys.argv[0]], verbosity=2)
