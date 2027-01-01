"""Test the six Frontier declarations and two controller builds without game inputs."""
from copy import deepcopy
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from capture_draft import build
from checks import scan
from compat import check_install
from diagnose import diagnose
from observed import capture, preview
from ports import attach, project
from ports_diff import compare
from registry import load, registry, validate_data

GROUPS = {"hypnoc-forest": (3, 53, 130), "mhfz-em140": (2, 32, 24), "mhfz-em150": (1, 16, 12)}


class FrontierHunts(unittest.TestCase):
    def setUp(self):
        self.table = load(ROOT / "catalog/monster-ports.json")
        self.mods = registry()
        attach(self.mods, self.table)
        self.hunts = {k: self.mods[k] for k in GROUPS}
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)

    def manifests(self, native):
        for name in GROUPS:
            target = self.folder / name
            target.mkdir(exist_ok=True)
            relative = "windows/mod.ini" if native else "mod.ini"
            (target / "mod.ini").write_bytes((ROOT / "sources" / name / relative).read_bytes())

    def test_source_declarations_project_exactly_once(self):
        items, paths = set(), set()
        for key, (count, quantity, files) in GROUPS.items():
            module = self.hunts[key]
            self.assertEqual(len(module["port_members"]), count)
            self.assertEqual(len(module["files"]), files)
            self.assertEqual(module["hooks"], [])
            paths.update(p.casefold() for p in module["files"])
            group_items = []
            for name in module["port_members"]:
                data = load(ROOT / "sources" / key / "ports" / name / "port.json")
                self.assertEqual(project(data), self.table[name])
                self.assertEqual((data["ranks"], data["state"]), (list(range(5)), "active"))
                group_items.extend(data["items"])
            self.assertEqual(len(set(group_items)), quantity)
            self.assertCountEqual(group_items, [i for c in module["claims"] if c["type"] == "item"
                                  for i in range(c["first"], c.get("last", c["first"]) + 1)])
            items.update(group_items)
        self.assertEqual(items, set(range(23140, 23172)) | set(range(23200, 23242)) | set(range(23249, 23276)))
        self.assertEqual(len(paths), 166)
        toa = self.table["mhfz-em150"]
        self.assertEqual(toa["quest_maps"], {"11915001": 3})
        self.assertEqual({c["first"] for c in toa["claims"] if c["type"] == "reward"},
                         {715001, 815001, 915001})

    def test_port_delta_from_before_toa_still_catches_new_conflicts(self):
        before = deepcopy(self.table)
        del before["mhfz-em150"]
        self.assertEqual(compare(before, self.table), [])
        self.assertNotIn("mhfz-em150", before)
        self.table["mhfz-em150"]["claims"].append({"type": "item", "first": 23145})
        self.assertTrue(any(i["target"] == "item:23145" and i["level"] == "block"
                            for i in compare(before, self.table)))
        with self.assertRaisesRegex(ValueError, "deleting"):
            compare(self.table, before)

    def test_manifest_variants_preserve_claims_and_apply_native_requirements(self):
        for native in (True, False):
            self.manifests(native)
            installed = check_install(self.folder, self.hunts)
            for key, mod in installed.items():
                self.assertEqual(mod["kind"], "native" if native else "wasm")
                self.assertEqual(self.hunts[key]["kind"], "wasm")
                self.assertEqual(mod["claims"], self.hunts[key]["claims"])
            for order in (list(installed), list(reversed(installed))):
                mods = {k: installed[k] for k in order}
                self.assertEqual(scan(mods), [])
                issues = scan(mods, abi=16, exports=set())
                self.assertEqual({i["rule"] for i in issues}, {"abi", "export"} if native else set())
            rows = preview(self.mods, folder=self.folder, ids=list(installed))["modules"]
            self.assertFalse(any(row["changes"] for row in rows))

    def test_inexact_native_manifest_rejected(self):
        self.manifests(True)
        ini = self.folder / "mhfz-em150/mod.ini"
        original = ini.read_text(encoding="utf8")
        for wrong in ("native_windows_x86_64 = wrong.dll", "native = other.dll", "native_abi_min = 16",
                      "native_abi_max = 18", "version = 0.1.1", "kind = lua", "api = 2"):
            field = wrong.split(" = ")[0]
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, "differs from catalog"):
                ini.write_text("\n".join(wrong if line.startswith(field + " = ") else line
                                         for line in original.splitlines()), encoding="utf8")
                check_install(self.folder, self.hunts)
        ini.write_text(original + "wasm = toa.wasm\n", encoding="utf8")
        with self.assertRaisesRegex(ValueError, "differs from catalog"):
            check_install(self.folder, self.hunts)

    def test_native_snapshot_needs_the_corresponding_manifest(self):
        key = "mhfz-em150"
        self.manifests(True)
        path = self.folder / "capture.json"
        path.write_text(json.dumps(dict(
            format="mhguxx-rm-compat", schema=1, platform="windows", launcher="1.1-preview",
            game="1.4.0", api=1, native_abi=17, hook_stats=False, registrations=[], claims=[], conflicts=[],
            modules=[dict(id=key, version="0.1.0", state="loaded", order=1, kind="native",
                          hooks_disabled=False, batch="none", native_abi=17)])), encoding="utf8")
        self.assertIn("kind", preview(self.mods, snapshot=path)["modules"][0]["changes"])
        verified = capture(path, self.folder)
        result = diagnose(self.mods, {}, [], verified)
        self.assertFalse(any(i["rule"] == "identity" for i in result["findings"]))
        candidate, _, report = build(verified, key, registry(), self.table)
        self.assertEqual(candidate["kind"], "wasm")
        self.assertEqual(candidate["windows_native"]["entry"], "toa.dll")
        self.assertNotIn("previous_windows_native", report["review"])
        unknown, _, report = build(capture(path), key, registry(), self.table)
        self.assertEqual(unknown["kind"], "native")
        self.assertNotIn("windows_native", unknown)
        self.assertIn("previous_windows_native", report["review"])

    def test_reject_invalid_alternate_metadata(self):
        for change in (dict(abi=True), dict(abi=0), dict(entry="../x.dll"), dict(exports=["a", "a"]),
                       dict(exports=["/"]), dict(unknown=22)):
            m = load(ROOT / "mods/mhfz-em150/mod.json")
            m["windows_native"].update(change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_data(m)
