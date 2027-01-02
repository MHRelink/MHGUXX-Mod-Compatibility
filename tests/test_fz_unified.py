"""Check the linked FZ release using real manifests and no game assets."""
from contextlib import redirect_stdout
from copy import deepcopy
from io import StringIO
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from capture_draft import build
from checks import scan
from compat import check_install, run
from diagnose import diagnose
from observed import capture, preview
from ports import attach
from registry import installed_build, load, read_manifest, registry, validate_data

MOD, PUB, WEAPON = "mhfz-em140", "hunt-collections", "frontier-five"
LEGACY = ("hypnoc-forest", "mhfz-em150")
SOURCE = ROOT / "shared/fz-monters"
VERSION = "1.2.0"


class UnifiedHunts(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.catalog = registry()
        self.table = load(ROOT / "catalog/monster-ports.json")
        attach(self.catalog, self.table)
        self.ini = (SOURCE / "src/combat/mod.ini").read_text("utf8")
        self.install(MOD, self.ini)
        self.install(WEAPON, (ROOT / "sources" / WEAPON / "mod.ini").read_text("utf8"))
        self.install(PUB, f"[mod]\nid={PUB}\nversion=1.3.0\nkind=native\ngame=1.4.0\napi=1\n")

    def install(self, key, text):
        folder = self.root / key
        folder.mkdir(exist_ok=True)
        (folder / "mod.ini").write_text(text, "utf8")

    def profile(self, order, *args):
        (self.root / "enabled.txt").write_text("\n".join(order) + "\n", "utf8")
        with redirect_stdout(StringIO()) as out:
            status = run(["--installed", str(self.root), "--json", *args])
        return status, json.loads(out.getvalue())

    def combined(self):
        return check_install(self.root, {MOD: self.catalog[MOD]})[MOD]

    def test_guest_and_existing_weapon_dependency(self):
        manifest = read_manifest(self.root / MOD / "mod.ini")
        weapon = read_manifest(self.root / WEAPON / "mod.ini")
        self.assertEqual(dict(weapon["optional_dependencies"]), {MOD: ">=0.8.0"})
        self.assertEqual(manifest["mod"]["wasm"], "fz-monters.wasm")
        self.assertEqual(dict(manifest["conflicts"]), dict.fromkeys((*LEGACY, "fz-monters"), "*"))
        guest = self.combined()
        self.assertEqual((guest["version"], guest["kind"], guest["name"]),
                         (VERSION, "wasm", manifest["mod"]["name"]))
        self.assertNotIn("windows_native", guest)
        self.assertEqual(guest["hooks"], [])
        self.assertEqual(len(guest["port_members"]), 6)
        self.assertEqual(len(guest["files"]), 166)
        self.assertEqual(len(guest["archives"]), 12)
        self.assertEqual(sum(map(len, guest["archives"].values())), 136)
        self.assertEqual(self.catalog[MOD]["version"], "0.8.0")
        self.assertEqual(len(self.catalog[MOD]["files"]), 24)
        self.assertEqual({c["first"] for c in guest["claims"] if c["type"] == "species"},
                         {174, 430, 686, 330, 586, 150})
        items = [i for c in guest["claims"] if c["type"] == "item"
                 for i in range(c["first"], c.get("last", c["first"]) + 1)]
        self.assertEqual(len(items), 101)
        self.assertTrue(set(range(23140, 23172)) <= set(items))
        # Check the replacement against every unrelated release. Leave
        # reservations with their historical owners in the catalog itself.
        profile = {k: v for k, v in self.catalog.items() if k not in LEGACY}
        profile[MOD] = guest
        self.assertFalse([i for i in scan(profile) if MOD in i["mods"] and i["level"] == "block"])

    def test_effects_stay_local_to_the_unified_guest(self):
        inputs = load(SOURCE / "inputs.json")
        assets = {name.removeprefix("assets/vfx/"): digest for name, digest in inputs.items()
                  if name.startswith("assets/vfx/effects/")}
        expected = load(SOURCE / "tests/expected-vfx.json")
        self.assertEqual(assets, {k: v for k, v in expected.items() if k.startswith("effects/")})
        self.assertEqual(set(expected) - set(assets), {"silver.bin", "frost.bin", "frost.rgba"})
        self.assertEqual(len(assets), 20)
        self.assertEqual(sorted(k.split("/")[1] for k in assets if k.endswith(".efkefc")),
                         list("012345"))
        for name in assets:
            local = self.root / MOD / name
            local.parent.mkdir(parents=True, exist_ok=True)
            local.touch()
        row, = preview(self.catalog, folder=self.root, ids=[MOD])["modules"]
        self.assertEqual(row["files"]["added"], [])
        self.assertEqual(row["changes"], {})

    def test_order_discovery_off_and_selection(self):
        for order in ((MOD, PUB, WEAPON), (WEAPON, PUB, MOD)):
            status, result = self.profile(order)
            self.assertEqual((status, result["blocks"], result["modules"]), (0, 0, list(order)))
        for key in LEGACY:
            self.install(key, (ROOT / "sources" / key / "mod.ini").read_text("utf8"))
        for order in ((MOD,), (*LEGACY, MOD), (MOD, *LEGACY)):
            status, result = self.profile(order)
            self.assertEqual(status, 1)
            for key in LEGACY:
                rules = {i["rule"] for i in result["findings"] if set(i["mods"]) == {MOD, key}}
                self.assertTrue({"declared", "id", "file", "arc-entry"} <= rules)
        self.assertEqual(self.profile([f"# off: {key}" for key in LEGACY])[0], 0)
        self.assertEqual(self.profile([], "--mods", WEAPON, MOD)[0], 0)
        self.assertEqual(self.profile([], "--mods", MOD, LEGACY[0])[0], 1)
        self.assertEqual(self.profile([f"# off: {MOD}"])[0], 0)
        self.install("fz-monters", self.ini.replace("id = mhfz-em140", "id = fz-monters"))
        with self.assertRaisesRegex(ValueError, "unknown modules.*fz-monters"):
            self.profile([MOD])

    def test_frontier_rebuild_accepts_legacy_windows_entry(self):
        # frontier-five/check_compat.py checks both standalone backends.
        original = self.catalog[MOD]
        win = original["windows_native"]
        entry = (win["entry"], str(win["abi"]))
        native = installed_build(original, entry)
        self.assertEqual(native, installed_build(original, {"_windows_entry": entry}))
        self.assertEqual((native["kind"], native["version"]), ("native", "0.8.0"))
        self.assertEqual(native["abi"], [win["abi"], win["abi"]])
        self.assertEqual(scan({MOD: native, WEAPON: self.catalog[WEAPON]}), [])
        for other in (None, (win["entry"], "0"), ("other.dll", entry[1])):
            self.assertIs(installed_build(original, other), original)
        self.assertEqual((original["kind"], original["version"]), ("wasm", "0.8.0"))
        self.assertEqual(self.combined()["version"], VERSION)

    def test_wrong_build_is_never_promoted(self):
        for change in ("version = 1.2.1", "version = 1.0.0", "version = 0.8.0",
                       "wasm = shiginryu.wasm", "kind = native", "game = 1.3.0",
                       "api = 2", "hypnoc-forest = 0.4.0"):
            key = change.partition(" = ")[0]
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.install(MOD, "\n".join(change if line.startswith(key + " = ") else line
                                            for line in self.ini.splitlines()))
                self.combined()
        self.install(MOD, self.ini.replace("kind = wasm", "kind = wasm\nnative = old.dll"))
        with self.assertRaisesRegex(ValueError, "entry or conflicts"):
            self.combined()
        self.install(MOD, self.ini.replace(f"version = {VERSION}", f"version = v{VERSION}"))
        self.assertEqual(self.combined()["version"], VERSION)

    def test_external_conflict_evidence(self):
        guest = self.combined()
        arc = "arc/enemy/em150_00.arc"
        peer = dict(self.catalog[PUB], claims=[dict(type="item", first=23200)],
                    files=[arc], archives={arc: [guest["archives"][arc][0]]})
        for order in ((guest, peer), (peer, guest)):
            rows = scan({m["id"]: m for m in order})
            self.assertEqual({i["rule"] for i in rows}, {"id", "arc-entry"})
            self.assertTrue(all(i["level"] == "block" and f"{MOD}@{VERSION}" in i["key"] for i in rows))

    def test_invalid_declarations_and_retired_forms(self):
        original = load(ROOT / "mods" / MOD / "mod.json")
        for change in (dict(version="v0.8.0"), dict(entry="../x.wasm"), dict(conflicts=[]),
                       dict(components={MOD: "0.8.0"}), dict(components={MOD: "0.7.0", LEGACY[0]: "0.4.0"}),
                       dict(conflicts=[*LEGACY, MOD]), dict(other=1)):
            meta = deepcopy(original)
            meta["unified_wasm"].update(change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                validate_data(meta)
        self.table["mhfz-em078"]["state"] = "retired"
        self.catalog = registry()
        attach(self.catalog, self.table)
        with self.assertRaisesRegex(ValueError, "version"):
            self.combined()

    def test_preview_diagnosis_and_draft_keep_component_ownership(self):
        payload = load(SOURCE / "tests/expected-files.json")
        for path in payload:
            key, _, name = path.partition("/")
            if key in (*LEGACY, MOD) and name.startswith("romfs/"):
                dest = self.root / MOD / name
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.touch()
        row, = preview(self.catalog, folder=self.root, ids=[MOD])["modules"]
        self.assertEqual((row["catalog_version"], row["changes"]), (VERSION, {}))
        self.assertEqual(row["files"], {"added": [], "not_seen": []})
        content = [dict(type=c["type"], id=n) for c in self.combined()["claims"]
                   if c["type"] in {"species", "item", "quest", "map"}
                   for n in range(c["first"], c.get("last", c["first"]) + 1)]
        self.assertEqual(len(content), 114)
        raw = dict(format="mhguxx-rm-compat", schema=1, platform="windows", launcher="1.1",
                   game="1.4.0", api=1, native_abi=17, hook_stats=False, registrations=[],
                   claims=[], conflicts=[], modules=[
                       dict(id=MOD, version=VERSION, state="loaded", order=1, kind="wasm",
                            hooks_disabled=False, batch="registered", batch_rc=0,
                            accepted_batches=1, notes_incomplete=False, content=content)])
        path = self.root / "capture.json"
        path.write_text(json.dumps(raw), "utf8")
        for folder in (None, self.root):
            data = capture(path, folder)
            row, = preview(self.catalog, snapshot=path, folder=folder)["modules"]
            self.assertEqual(row["changes"], {})
            self.assertEqual(row["claims"], {"added": [], "not_seen": []})
            result = diagnose(self.catalog, {}, [], data)
            self.assertFalse([i for i in result["findings"] if i["rule"] == "identity"])
        content.append(dict(type="item", id=61000))
        raw["modules"].append(dict(id=LEGACY[0], version="0.4.0", state="loaded", order=2,
                                   kind="wasm", hooks_disabled=False, batch="none"))
        path.write_text(json.dumps(raw), "utf8")
        data = capture(path)
        result = diagnose(self.catalog, {}, [], data)
        self.assertTrue(any(i["rule"] == "declared" for i in result["findings"]))
        meta, hooks, report = build(data, MOD, registry(), self.table)
        self.assertEqual(meta, load(ROOT / "mods" / MOD / "mod.json"))
        self.assertFalse(hooks)
        self.assertEqual(report["review"]["claims"]["added"], [["item", 61000, 61000]])
