"""Keep the installed frontier-five release aligned with the retained 11-style footprint."""
from collections import Counter
from copy import deepcopy
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "sources/frontier-five"
sys.path.insert(0, str(ROOT / "tools"))
from checks import scan
from ports import attach
from registry import load, read_hooks, read_manifest, registry, resource, validate_data


def footprint(folder):
    data = load(folder / "footprint.json")
    validate_data(data)
    data["hooks"] = read_hooks(folder / "hooks.csv")
    return data


class RetainedVariant(unittest.TestCase):
    def setUp(self):
        self.mod = footprint(SOURCE)

    def test_registered_release_matches_sources(self):
        release = ROOT / "mods/frontier-five"
        self.assertEqual(load(SOURCE / "footprint.json"), load(release / "mod.json"))
        self.assertEqual((SOURCE / "hooks.csv").read_bytes(), (release / "hooks.csv").read_bytes())
        manifest = read_manifest(SOURCE / "mod.ini")
        self.assertEqual(manifest["load_order"]["after"], "gu-levels")
        self.assertEqual(set(manifest["conflicts"]), set(self.mod["conflicts"]))

    def test_content(self):
        meta = read_manifest(SOURCE / "mod.ini")["mod"]
        for key in ("id", "version", "api", "kind", "game", "name"):
            self.assertEqual(str(self.mod[key]), meta[key])
        ids = {}
        for c in self.mod["claims"]:
            ids.setdefault(c["type"], set()).update(range(c["first"], c.get("last", c["first"]) + 1))
        styles = load(SOURCE / "trio/styles.json")["styles"]
        self.assertEqual(ids, {
            "style": {*range(10, 18), *(s["id"] for s in styles)},
            "weapon_type": {16, 17}, "weapon_icon": {254, 255},
            "equipment": {4097, 4098, 4353, 4354},
        })
        self.assertEqual([(s["id"], len(s["moves"])) for s in styles],
                         [(51002, 30), (51003, 28), (51212, 41)])
        inputs = [path for path, _, _ in load(SOURCE / "sources.json")]
        self.assertEqual(sum(p.endswith(".nro") for p in inputs), 8)
        resources = {resource(p.split("/romfs/")[1]) for p in inputs if not p.endswith(".nro")}
        resources.update(f"arc/player/quest/w{w:02}.arc" for w in (2, 3, 12))
        self.assertEqual(resources, set(map(resource, self.mod["files"])))

    def test_sites(self):
        sites = load(SOURCE / "guest/sites.json")
        offsets = {row[1] for row in sites}
        self.assertEqual((len(sites), len(offsets)), (36, 36))
        self.assertEqual(offsets, {int(s, 0) for s in load(SOURCE / "guest/gates.json")})
        hooks = self.mod["hooks"]
        self.assertEqual(Counter((h.kind, h.size) for h in hooks),
                         {("hook", 4): 8, ("patch", 8): 35})
        self.assertEqual({h.start for h in hooks if h.kind == "patch"}, offsets - {0x308b3c})
        self.assertEqual({h.start for h in hooks if h.kind == "hook"}, {
            0x308b3c, 0x2b8178, 0x2f0670, 0x11cac78, 0xb8692c, 0xa9958c, 0xa9a280, 0xc90380,
        })

    def test_private_motion_banks(self):
        release = registry()["frontier-five"]
        self.assertFalse((ROOT / "reservations/frontier-five.json").exists())
        arcs = {resource(k): set(map(resource, v)) for k, v in self.mod["archives"].items()}
        for w, name in (("w02", "hammer"), ("w12", "horn")):
            path = f"arc/player/quest/{w}.arc"
            bank = "player/mot/fz19_" + name
            self.assertIn(bank, arcs[path])
            self.assertIn(bank, set(map(resource, self.mod["motion_banks"])))
            self.assertNotIn(f"player/mot/{w}/{w}", arcs[path])
        # The active release uses the private W12 bank and no longer declares the public bank.
        self.assertNotIn("player/mot/w12/w12", set(map(resource, release["archives"][
            "romfs/nativeNX/arc/player/quest/w12.arc"])))

    def test_against_releases_ports_and_full_development_footprints(self):
        mods = registry()
        attach(mods, load(ROOT / "catalog/monster-ports.json"), ownership=True)
        mods["frontier-five"] = self.mod
        for development in (False, True):
            if development:
                for name in ("rise-ig", "rise-hh", "rise-hammer"):
                    mods[name] = footprint(ROOT / "sources" / name / "relink")
            blocked = [i for i in scan(mods) if "frontier-five" in i["mods"] and i["level"] == "block"]
            self.assertEqual(blocked, [])
        # Regression control. Reintroducing the public W12 LMT must fail in both orders.
        old = deepcopy(self.mod)
        old["archives"]["romfs/nativeNX/arc/player/quest/w12.arc"].append("player/mot/w12/w12")
        for left, right in ((old, mods["rise-hh"]), (mods["rise-hh"], old)):
            blocked = [i["target"] for i in scan({m["id"]: m for m in (left, right)})
                       if i["level"] == "block"]
            self.assertEqual(blocked, ["arc/player/quest/w12.arc#player/mot/w12/w12"])
