"""Checks for the frontier-five 2.2.1 metadata and shared GU sites."""
from collections import Counter
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from checks import scan
from registry import Hook, registry, resource


class Frontier(unittest.TestCase):
    def setUp(self):
        self.mods = registry()
        self.mod = self.mods["frontier-five"]

    def test_identity_and_ownership(self):
        self.assertEqual((self.mod["version"], self.mod["kind"]), ("2.2.1", "wasm"))
        actual = {}
        for c in self.mod["claims"]:
            actual.setdefault(c["type"], set()).update(range(c["first"], c.get("last", c["first"])+1))
        self.assertEqual(actual, {
            "style": {*range(10, 18), 51002, 51003, 51212},
            "weapon_type": {16, 17},
            "weapon_icon": {254, 255},
            "equipment": {1586, 1587, 4097, 4098, 4353, 4354},
            "trait": {671, 672},
        })
        self.assertEqual(len(set(map(resource, self.mod["files"]))), 36)
        self.assertEqual(len(set(map(resource, self.mod["motion_banks"]))), 27)

    def test_registrations(self):
        hooks = self.mod["hooks"]
        self.assertEqual(Counter((h.kind, h.size) for h in hooks),
                         {("hook", 4): 22, ("patch", 8): 35})
        shared = {0x2F0670, 0x308B3C}
        group = {h.start: h.phase for h in hooks if h.start in shared}
        self.assertEqual(group, {offset: "around" for offset in shared})
        # These service sites are enabled by the GU adapter, not owned by the mod.
        for start in (0x177290, 0x177334, 0x16C2F4):
            self.assertFalse(any(h.start < start+8 and start < h.end for h in hooks))

    def test_competing_controller_and_mid_patch_are_blocked(self):
        peer = self.mods["rise-hammer"]
        peer["claims"].extend([dict(type="equipment", first=4354), dict(type="style", first=17)])
        peer["hooks"].append(Hook(0x281EFC, "hook", "before", 0, 4))
        pair = {"frontier-five": self.mod, "rise-hammer": peer}
        issues = [f for f in scan(pair) if f["level"] == "block"]
        self.assertEqual({f["target"] for f in issues if f["rule"] == "id"},
                         {"equipment:4354", "style:17"})
        self.assertEqual(len(issues), 3, issues)
