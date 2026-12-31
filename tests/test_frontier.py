"""Checks for the frontier-five 2.0.0 metadata and shared GU sites."""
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
        self.assertEqual((self.mod["version"], self.mod["kind"]), ("2.0.0", "wasm"))
        actual = {}
        for c in self.mod["claims"]:
            actual.setdefault(c["type"], set()).update(range(c["first"], c.get("last", c["first"])+1))
        self.assertEqual(actual, {
            "style": {*range(10, 19), *range(50033, 50040), 51002, 51003, 51212},
            "weapon_type": {16, 17, 18},
            "weapon_icon": {253, 254, 255},
            "equipment": {4097, 4098, 4353, 4354, 4609, 4610, 4611, 4865, 4866, 4867},
        })
        self.assertEqual(len(set(map(resource, self.mod["files"]))), 26)
        self.assertEqual(len(set(map(resource, self.mod["motion_banks"]))), 36)

    def test_registrations(self):
        hooks = self.mod["hooks"]
        self.assertEqual(Counter((h.kind, h.size) for h in hooks),
                         {("hook", 4): 14, ("patch", 8): 46, ("vtable", 4): 1})
        shared = {0x28BBC, 0x28CF8, 0xE1FE4, 0x178B00, 0x268818, 0x2F0670, 0x308B3C, 0x64571C}
        group = {h.start: h.phase for h in hooks if h.start in shared}
        self.assertEqual(set(group), shared)
        self.assertEqual({offset for offset in group if group[offset] == "after"},
                         {0xE1FE4, 0x178B00, 0x64571C})
        self.assertTrue(all(group[k] in ("around", "after") for k in shared))
        # These service sites are enabled by the GU adapter, not owned by the mod.
        for start in (0x177290, 0x177334, 0x16C2F4):
            self.assertFalse(any(h.start < start+8 and start < h.end for h in hooks))

    def test_competing_controller_and_mid_patch_are_blocked(self):
        peer = self.mods["rise-hammer"]
        peer["claims"].extend([dict(type="equipment", first=4866), dict(type="style", first=17)])
        peer["hooks"].append(Hook(0x281EFC, "hook", "before", 0, 4))
        pair = {"frontier-five": self.mod, "rise-hammer": peer}
        issues = [f for f in scan(pair) if f["level"] == "block"]
        self.assertEqual({f["target"] for f in issues if f["rule"] == "id"},
                         {"equipment:4866", "style:17"})
        self.assertEqual(len(issues), 3, issues)
