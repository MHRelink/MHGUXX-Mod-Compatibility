import io
import json
from pathlib import Path
import sys
import unittest
from contextlib import redirect_stdout

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"tools"))
from checks import scan
from compat import run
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
        for args in ([], ["--patched"]):
            out = io.StringIO()
            with redirect_stdout(out):
                status = run(["--json", *args, "--mods", "rise-hammer", "frontier-five",
                              "anjanath-lab", "gu-levels", "rise-ls", "4200-HS-Blade"])
            report = json.loads(out.getvalue())
            self.assertEqual((status, report["blocks"]), (0, 0))
            self.assertEqual(len(report["modules"]), 6)
            self.assertEqual(report["overlays"],
                             ["gu-levels-shared", "hammer-private"] if args else [])

    def test_no_blanket_waiver(self):
        base = projection()
        mods = {k: base[k] for k in ("rise-hammer", "frontier-five", "anjanath-lab",
                                     "gu-levels", "rise-ls")}
        apply(mods)
        mods["rise-ls"]["claims"].append({"type": "item", "first": 3508})
        path = "romfs/nativeNX/arc/player/quest/w02.arc"
        for key in ("frontier-five", "rise-hammer"):
            mods[key]["archives"][path].append("other/member")
        findings = scan(mods)
        self.assertFalse(any(f["rule"] == "arc-shared" for f in findings))
        self.assertEqual({f["target"] for f in findings if f["level"] == "block"},
                         {"item:3508", "arc/player/quest/w02.arc#other/member"})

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

    def test_private_hammer_and_shared_jewels_coexist_in_both_orders(self):
        ids = ["frontier-five", "rise-hammer", "gu-levels", "mhfz-em140"]
        for order in (ids, ids[::-1]):
            with self.subTest(order=order), redirect_stdout(io.StringIO()) as out:
                self.assertEqual(run(["--json", "--patched", "--mods", *order]), 0)
                report = json.loads(out.getvalue())
                self.assertEqual(report["overlays"], ["gu-levels-shared", "hammer-private"])
                blocked = [f for f in report["findings"] if f["level"] == "block"]
                self.assertEqual(blocked, [])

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
        with self.assertRaisesRegex(ValueError, "unknown modules"):
            run(["--patched", "--mods", "gu-levels", "anjanath-lab", "secret-beads"])
        mods = {"gu-levels": projection()["gu-levels"]}
        mods["gu-levels"]["version"] = "0.0.0"
        with self.assertRaisesRegex(ValueError, "unsupported gu-levels version"):
            apply(mods)
        self.assertEqual(selected(["gu-levels", "anjanath-lab"]), ["gu-levels", "anjanath-lab"])

    def test_selected_preserves_modules(self):
        self.assertEqual(selected(["anjanath-lab", "gu-levels"]), ["anjanath-lab", "gu-levels"])
