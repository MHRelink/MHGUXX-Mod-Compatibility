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
from ports import attach, project, release_snapshot, snapshot
from ports_diff import compare
from registry import load, registry, validate_data
from reservations import check_plans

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

    def test_integrated_payload_matches_registered_romfs_paths(self):
        payload = load(ROOT / "shared/fz-monters/tests/expected-files.json")
        for key, mod in self.hunts.items():
            with self.subTest(module=key):
                prefix = f"{key}/romfs/nativeNX/"
                actual = [path.removeprefix(prefix).casefold() for path in payload if path.startswith(prefix)]
                self.assertCountEqual(actual, [path.casefold() for path in mod["files"]])

    def test_old_toa_is_not_the_integrated_build(self):
        key = "mhfz-em150"
        for native in (False, True):
            with self.subTest(native=native):
                self.manifests(native)
                ini = self.folder / key / "mod.ini"
                current = ini.read_text(encoding="utf8")
                self.assertIn("version = 0.2.0", current.splitlines())
                ini.write_text(current.replace("version = 0.2.0", "version = 0.1.0"), encoding="utf8")
                with self.assertRaisesRegex(ValueError, "mhfz-em150: version"):
                    check_install(self.folder, self.hunts)

    def test_changed_arc_members_follow_each_form(self):
        for owner, expected in (("hypnoc-forest", 63), ("mhfz-em140", 50), ("mhfz-em150", 23)):
            mod = self.hunts[owner]
            arcs = mod["archives"]
            self.assertEqual(len(arcs), 2 * len(mod["port_members"]))
            self.assertEqual(sum(map(len, arcs.values())), expected)
            for name in mod["port_members"]:
                port = load(ROOT / "sources" / owner / "ports" / name / "port.json")
                variant, species = divmod(port["species"], 256)
                tag = f"em{species:03}_{variant:02}"
                enemy = arcs[f"arc/enemy/{tag}.arc"]
                self.assertIn(f"enemy/dt_base/{tag}_dtbparts", enemy)
                for rank in port["ranks"]:
                    self.assertIn(f"enemy/hagi/hagi_s{rank}_{tag}", enemy)
                quest, = port["quests"]
                members = arcs[f"loc/arc/quest/q{quest['id']}.arc"]
                self.assertEqual(len(members), 14)
                self.assertIn(f"quest/boss/setEmMain/b_m{quest['map']:02}{tag}", members)
                self.assertEqual({p for p in members if p.startswith("quest/rem/")},
                                 {f"quest/rem/rem_{n * 100000 + quest['rem']}" for n in (7, 8, 9)})

    def test_arc_overlap_and_retired_form_ownership(self):
        arc = "arc/enemy/em174_01.arc"
        member = "enemy/hagi/hagi_s4_em174_01"
        example = dict(schema=1, id="example", owner="team", purpose="test",
                       files=[arc], archives={arc: [member.upper()]})
        self.table["mhfz-em078"]["state"] = "retired"
        mods = registry()
        attach(mods, self.table)
        birds = mods["hypnoc-forest"]
        for name in (arc, "loc/arc/quest/q11974002.arc"):
            self.assertNotIn(name, birds["files"])
            self.assertNotIn(name, birds["archives"])
        self.assertIn("arc/enemy/em174_02.arc", birds["archives"])
        self.assertIn("arc/stage/m78d/a00.arc", birds["files"])
        issues = check_plans({"example": example}, ports=self.table)
        self.assertEqual([(i["rule"], i["target"]) for i in issues if i["level"] == "block"],
                         [("arc-entry", f"{arc}#{member}")])

    def release_records(self):
        return {name: load(ROOT / "sources" / key / "ports" / name / "port.json")
                for key, mod in self.hunts.items() for name in mod["port_members"]}

    def test_sync_keeps_all_six_hunts_during_upstream_registration(self):
        active = self.release_records()
        before = deepcopy(active)
        del before["mhfz-em150"]
        before["mhfz-em140"]["items"] = list(range(23140, 23145))
        before["mhfz-em140-zenith"]["items"] = [23145]
        for key in ("hypnoc-forest", "mhfz-em078", "mhfz-em082"):
            before[key].update(items=[], ranks=[])
        reserved = {**before, "mhfz-em150": dict(active["mhfz-em150"], state="reserved")}
        expected = {key: self.table[key] for key in active}
        for previous, entries in ((None, before), (before, reserved), (reserved, active), (before, active)):
            unchanged = deepcopy(entries)
            self.assertEqual(release_snapshot(entries, base=previous), expected)
            self.assertEqual(entries, unchanged)
        for entries in (before, reserved):
            with self.assertRaisesRegex(ValueError, "cannot revert"):
                release_snapshot(entries, base=active)
        retired = {**active, "mhfz-em150": dict(active["mhfz-em150"], state="retired")}
        self.assertEqual(release_snapshot(retired)["mhfz-em150"]["state"], "retired")

    def test_raw_projection_preserves_upstream_status_and_pr_deletion_fails(self):
        active = self.release_records()
        ident = "mhfz-em150"
        path = self.folder / "ports" / ident / "port.json"
        path.parent.mkdir(parents=True)
        path.write_text(json.dumps(dict(active[ident], state="reserved")), encoding="utf8")
        raw = snapshot(self.folder)
        self.assertEqual(set(raw), {ident})
        self.assertEqual(raw[ident]["state"], "reserved")
        missing = {key: value for key, value in active.items() if key != ident}
        with self.assertRaisesRegex(ValueError, "cannot revert"):
            release_snapshot(missing, base=active)

    def test_sync_rejects_drift_and_does_not_mask_collisions(self):
        rows = self.release_records()
        for key, change in (("mhfz-em150", dict(maintainer="other")), ("mhfz-em150", dict(species=151)),
                            ("mhfz-em078", dict(runtime_module="other")), ("mhfz-em140", dict(items=[23144]))):
            with self.subTest(key=key, change=change), self.assertRaisesRegex(ValueError, "unrecognized"):
                release_snapshot({**rows, key: dict(rows[key], **change)})
        del rows["mhfz-em150"]
        rows["example"] = dict(module="example", state="reserved", items=[23260])
        candidate = {**self.table, **release_snapshot(rows)}
        self.assertTrue(any(i["level"] == "block" and i["target"] == "item:23260"
                            for i in compare(self.table, candidate)))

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
            modules=[dict(id=key, version=self.hunts[key]["version"], state="loaded", order=1, kind="native",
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
