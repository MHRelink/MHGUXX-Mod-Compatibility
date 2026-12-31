import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"tools"))
from checks import scan
from compat import run
from items import build
from ports import attach
from registry import load, registry
from solutions import apply, selected


def projection():
    mods = registry()
    attach(mods, load(ROOT/"catalog/monster-ports.json"))
    return mods


class Solutions(unittest.TestCase):
    def test_sword_quest_sample(self):
        mods = projection()
        rise = mods["rise-ls"]
        self.assertEqual((rise["version"], len(rise["hooks"])), ("3.8", 73))
        offsets = {h.start for h in rise["hooks"]}
        self.assertTrue({0x2A1D8C, 0x268818} <= offsets)
        self.assertFalse({0x174D028, 0x17520B0} & offsets)
        self.assertFalse([i for i in scan({k: mods[k] for k in ("rise-ls", "4200-HS-Blade")})
                          if i["level"] == "block"])

    def test_baseline_and_overlay(self):
        for args, expected in [([], 2), (["--patched"], 0)]:
            out = io.StringIO()
            with redirect_stdout(out):
                status = run(["--json", *args, "--mods", "rise-hammer", "frontier-five",
                              "anjanath-lab", "gu-levels", "rise-ls", "4200-HS-Blade"])
            report = json.loads(out.getvalue())
            self.assertEqual((status, report["blocks"]), (int(bool(expected)), expected))
            self.assertEqual(len(report["modules"]), 6)
            self.assertEqual(report["overlays"], ["items", "hammer-private"] if args else [])

    def test_no_blanket_waiver(self):
        base = projection()
        mods = {k: base[k] for k in ("rise-hammer", "frontier-five", "anjanath-lab",
                                     "gu-levels", "rise-ls")}
        apply(mods)
        mods["rise-ls"]["claims"].append({"type":"item", "first":3517})
        path = "romfs/nativeNX/arc/player/quest/w02.arc"
        for key in ("frontier-five", "rise-hammer"):
            mods[key]["archives"][path].append("other/member")
        findings = scan(mods)
        self.assertFalse(any(f["rule"] == "arc-shared" for f in findings))
        self.assertEqual({f["target"] for f in findings if f["level"] == "block"},
                         {"item:3517", "arc/player/quest/w02.arc#other/member"})

    def test_integrated_hammer_still_checks_the_other_mod(self):
        base = projection()
        mods = {k: base[k] for k in ("rise-hammer", "frontier-five")}
        self.assertEqual(apply(mods), ["hammer-private"])
        self.assertFalse(any(f["level"] == "block" for f in scan(mods)))
        path = "romfs/nativeNX/arc/player/quest/w02.arc"
        private = "player/mot/fz19_hammer"
        mods["rise-hammer"]["archives"][path].append(private)
        self.assertEqual(apply(mods), ["hammer-private"])
        self.assertEqual([f["rule"] for f in scan(mods) if f["level"] == "block"], ["arc-entry"])
        mods["frontier-five"]["archives"][path].append("player/mot/w02/w02")
        with self.assertRaises(ValueError):
            apply(mods)

    def test_private_hammer_does_not_hide_active_exclusions(self):
        ids = ["frontier-five", "rise-hammer", "gu-levels", "mhfz-em140"]
        for order in (ids, ids[::-1]):
            with self.subTest(order=order), redirect_stdout(io.StringIO()) as out:
                self.assertEqual(run(["--json", "--patched", "--mods", *order]), 1)
                report = json.loads(out.getvalue())
                self.assertEqual(report["overlays"], ["hammer-private"])
                blocked = [f for f in report["findings"] if f["level"] == "block"]
                self.assertEqual({tuple(f["mods"]) for f in blocked}, {("gu-levels", "mhfz-em140")})
                self.assertEqual({f["rule"] for f in blocked}, {"declared", "stock-table"})

    def test_historical_hammer_overlay(self):
        base = projection()
        mods = {k: base[k] for k in ("rise-hammer", "frontier-five")}
        path = "romfs/nativeNX/arc/player/quest/w02.arc"
        mods["frontier-five"].update(version="1.2.0", motion_banks=[],
                                     archives={path: ["player/mot/w02/w02"]})
        self.assertEqual([f["rule"] for f in scan(mods) if f["level"] == "block"], ["arc-entry"])
        self.assertEqual(apply(mods), ["hammer"])
        self.assertTrue(any(f["rule"] == "arc-shared" for f in scan(mods)))

    def test_wrong_inputs(self):
        mods = projection()
        mods["frontier-five"]["version"] = "1.2.1"
        with self.assertRaises(ValueError):
            apply(mods)
        with self.assertRaises(ValueError):
            selected(["gu-levels", "anjanath-lab", "secret-beads"])
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):
                apply(projection(), Path(tmp), ["gu-levels", "anjanath-lab"])

    def test_item_lots(self):
        for carve, length, offset, count in [(True, 346, 28, 12), (False, 184, 24, 6)]:
            raw = bytearray(length)
            for i in range(count):
                struct.pack_into("<H", raw, offset + 4*i, 3180+i % 8)
            if carve:
                struct.pack_into("<H", raw, 100, 2129)
            result = build.change_lot(bytes(raw), carve)
            self.assertEqual(build.change_lot(result, carve, True), result)
            if carve:
                self.assertEqual(struct.unpack_from("<H", result, 100)[0], 2129)
            with self.assertRaises(ValueError):
                build.change_lot(result, carve)
            with self.assertRaises(ValueError):
                build.change_lot(raw, carve, True)

    def test_builder_rejects_unrelated_modules(self):
        with self.assertRaises(ValueError):
            build.discovery(b"\x00asm" + bytes(204041))
        with self.assertRaises(ValueError):
            build.archive(bytes(12), True)
        self.assertIn(b"rm_register_content", build.registrar([{"id": 3501}]))
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):
                build.create(Path(tmp), Path(tmp), Path(tmp)/"existing-input")
