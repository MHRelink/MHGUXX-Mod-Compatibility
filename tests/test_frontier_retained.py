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
from registry import Hook, load, read_hooks, read_manifest, registry, resource, validate_data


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
        self.assertNotIn("conflicts", manifest)
        self.assertNotIn("soft_conflicts", manifest)
        self.assertFalse(self.mod.get("conflicts"))
        self.assertEqual(dict(manifest["optional_dependencies"]), {"mhfz-em140": ">=0.8.0"})
        self.assertNotIn("dependencies", manifest)
        self.assertFalse(self.mod.get("requires"))
        self.assertEqual(load(SOURCE / "整合包.json"), {
            "title": "边境极之型", "version": self.mod["version"], "id": "frontier-five",
            "kind": "wasm", "optional_dependencies": dict(manifest["optional_dependencies"]),
        })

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
            "equipment": {1586, 1587, 4097, 4098, 4353, 4354},
            "trait": {671, 672},
        })
        self.assertEqual([(s["id"], len(s["moves"])) for s in styles],
                         [(51002, 30), (51003, 28), (51212, 41)])
        inputs = [path for path, _, _ in load(SOURCE / "sources.json")]
        self.assertEqual(sum(p.endswith(".nro") for p in inputs), 8)
        resources = {resource(p.split("/romfs/")[1]) for p in inputs if not p.endswith(".nro")}
        resources.update(f"arc/player/quest/w{w:02}.arc" for w in (2, 3, 12))
        armor = {f"arc/player/com/hzx/{gender}/{model}/{part}.arc"
                 for gender in ("f", "m") for model in (2247, 2248)
                 for part in ("helm", "body", "arm", "wst", "leg")}
        self.assertEqual(resources | armor, set(map(resource, self.mod["files"])))
        arcs = {resource(k): set(map(resource, v)) for k, v in self.mod["archives"].items()}
        self.assertEqual(sum(len(arcs[k]) for k in armor), 68)
        for key in armor:
            self.assertTrue(all("hzx/" in v for v in arcs[key]), key)

    def test_sites(self):
        sites = load(SOURCE / "guest/sites.json")
        offsets = {row[1] for row in sites}
        self.assertEqual((len(sites), len(offsets)), (36, 36))
        self.assertEqual(offsets, {int(s, 0) for s in load(SOURCE / "guest/gates.json")})
        hooks = self.mod["hooks"]
        self.assertEqual(Counter((h.kind, h.size) for h in hooks),
                         {("hook", 4): 22, ("patch", 8): 35})
        self.assertEqual({h.start for h in hooks if h.kind == "patch"}, offsets - {0x308b3c})
        self.assertEqual({h.start for h in hooks if h.kind == "hook"}, {
            0x308b3c, 0x2b8178, 0x2f0670, 0x11cac78, 0xb8692c, 0xa9958c, 0xa9a280, 0xc90380,
            0x9d6f8, 0xcf4f0, 0xdf824, 0xe0e54, 0xe0e7c, 0x17885c, 0x2ad288,
            0x2d6634, 0x3da8fc, 0x5801a8, 0x580520, 0x6307c4, 0x63136c, 0xb84114,
        })

    def test_zx_ownership_and_shared_writes(self):
        mods = registry()
        attach(mods, load(ROOT / "catalog/monster-ports.json"), ownership=True)
        pair = {key: mods[key] for key in ("frontier-five", "mhfz-em140")}
        self.assertEqual(scan(pair), [])
        self.assertEqual(scan({"frontier-five": self.mod}), [])
        peer = deepcopy(mods["mhfz-em140"])
        peer["claims"].extend([dict(type="equipment", first=1587), dict(type="trait", first=671)])
        peer["hooks"].append(Hook(0x2ad288, "hook", "around", 30, 4, "r1"))
        path = "romfs/nativeNX/arc/player/com/hzx/f/2247/arm.arc"
        entry = self.mod["archives"][path][0]
        peer["files"].append(path)
        peer["archives"][path] = [entry]
        for order in [(peer, self.mod), (self.mod, peer)]:
            issues = scan({m["id"]: m for m in order})
            self.assertEqual({f["target"] for f in issues if f["level"] == "block"}, {
                "equipment:1587", "trait:671", "+0x2ad288:r1", resource(path) + "#" + resource(entry),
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
