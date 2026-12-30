"""Compatibility report v1. Only synthetic rows and local temporary directories."""

import io
import json
import random
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from compat import run
from observed import groups, preview, subtract
from registry import Hook


def fixture():
    return {
        "format": "mhguxx-rm-compat", "schema": 1, "platform": "windows",
        "launcher": "1.0-preview", "game": "1.4.0", "api": 1, "native_abi": 17, "hook_stats": False,
        "modules": [
            {"id": "a", "version": "2.0", "state": "loaded", "order": 2, "kind": "wasm",
             "hooks_disabled": False, "batch": "registered", "batch_rc": 0, "accepted_batches": 1,
             "notes_incomplete": False, "content": [
                 {"type": "style", "id": 500},
                 {"type": "motion_bank", "id": 500, "path": "player/mot/sprint"},
                 {"type": "item", "id": 103},
             ]},
            {"id": "b", "version": "1.0", "state": "loaded", "order": 1, "kind": "native",
             "hooks_disabled": False, "batch": "none", "native_abi": 17},
            {"id": "c", "version": "", "state": "failed", "kind": "", "batch": "none"},
            {"id": "d", "version": "1", "state": "disabled", "kind": "lua", "batch": "none"},
        ],
        "registrations": [
            {"owner": "a", "kind": "hook", "handle": 1, "seq": 0, "region": "main",
             "offset": "0x100", "phase": "around", "priority": -2, "size": 4, "scope": "style:500:r0"},
            {"owner": "b", "kind": "hook", "handle": 2, "seq": 1, "region": "main",
             "offset": "0x100", "phase": "around", "priority": 0, "size": 4, "scope": "style:501:r0"},
            {"owner": "a", "kind": "insn", "handle": 1, "seq": 2, "region": "sdk",
             "offset": "0x104", "phase": "before", "priority": 0, "size": 4},
            {"owner": "b", "kind": "patch", "handle": 1, "seq": 3, "region": "other",
             "offset": None, "phase": "exclusive", "priority": 0, "size": 2},
        ],
        "claims": [{"owner": "a", "type": "style_id", "id": 500},
                   {"owner": "b", "type": "custom", "id": 35}],
        "conflicts": [{"kind": "hook_write", "owner": "a", "earlier": "b", "region": "main",
                       "offset": "0x100", "slot": "result.r1", "occurrences": 2}],
    }


class TestObserved(unittest.TestCase):
    def setUp(self):
        home = tempfile.TemporaryDirectory()
        self.addCleanup(home.cleanup)
        self.home = Path(home.name)
        self.file = self.home / "compatibility.json"
        self.sample = fixture()
        self.old = {"a": {"version": "1.0", "kind": "wasm", "files": ["romfs/nativeNX/old.lmt"],
                          "hooks": [Hook(256, "hook", "around", -2, 4, "r1", "", "HUD.Text=0"),
                                    Hook(260, "insn", "before", 0, 4)],
                          "claims": [{"type": "item", "first": 102, "last": 104},
                                     {"type": "style", "first": 500}]}}
        self.write()

    def write(self):
        self.file.write_text(json.dumps(self.sample), encoding="utf8")

    def read(self, **opts):
        self.write()
        return preview(self.old, snapshot=self.file, **opts)

    def manifest(self):
        root = self.home / "a"
        (root / "romfs").mkdir(parents=True)
        (root / "romfs/new.lmt").write_bytes(b"")
        ini = root / "mod.ini"
        ini.write_text("[mod]\nid=a\nversion=2.0\nkind=wasm\napi=1\ngame=1.4.0\n", encoding="utf8")
        return ini

    def test_changes_and_manual_evidence(self):
        result = self.read()
        b, a, c, d = result["modules"]
        self.assertEqual([b["id"], a["id"]], ["b", "a"])
        self.assertIsNone(b["catalog_version"])
        self.assertEqual(a["changes"]["version"], ["1.0", "2.0"])
        self.assertEqual(a["claims"], {"added": [], "not_seen": [["item", 102, 102], ["item", 104, 104]]})
        self.assertEqual(a["hooks"]["added"], [])
        self.assertEqual(a["hooks"]["not_seen"][0][0], "0x104")
        self.assertEqual(a["scopes"]["added"][0][-1], "style:500:r0")
        self.assertEqual(a["manual_review"][0][-3:], ["r1", "", "HUD.Text=0"])
        self.assertEqual(a["motion_banks"]["added"], ["player/mot/sprint"])
        self.assertEqual(a["other_sites"], 1)
        self.assertEqual(b["other_sites"], 1)
        self.assertEqual(b["host_only"], [("custom", 35)])
        self.assertNotIn("hooks", c)
        self.assertNotIn("claims", d)
        self.assertEqual(result["overlaps"][0]["rule"], "scoped")
        self.assertEqual(result["events"], self.sample["conflicts"])
        self.assertEqual(self.old["a"]["hooks"][0].writes, "r1")

    def test_partial_batch_is_not_total_failure(self):
        self.sample["modules"][0].update(batch="rejected", batch_rc=2, notes_incomplete=True)
        result = self.read()
        self.assertEqual(result["overlaps"], [])  # gated hook never enabled
        row = result["modules"][1]
        self.assertEqual(row["accepted_batches"], 1)
        self.assertTrue(row["notes_incomplete"])
        self.assertEqual(row["motion_banks"]["added"], ["player/mot/sprint"])
        del self.sample["registrations"][0]["scope"]
        self.assertEqual(self.read()["overlaps"][0]["rule"], "hook")  # unconditional
        self.sample["modules"][0]["hooks_disabled"] = True
        self.assertFalse(self.read()["overlaps"])

    def test_multiplicity_and_counters(self):
        r = self.sample["registrations"][0]
        self.sample["registrations"].append(dict(r, handle=3))
        self.sample["hook_stats"] = True
        r["stats"] = dict(calls=0, next=0, no_next=0, skip=0, errors=0, missed=2,
                          last={"owner": "b", "handle": 2})
        a = self.read(ids=["a"])["modules"][0]
        self.assertEqual(len(a["hooks"]["added"]), 1)
        self.assertEqual(a["observed"][0]["missed"], 2)
        self.assertNotIn("files", a)

    def test_disk_version_must_match_capture_only(self):
        ini = self.manifest()
        result = self.read(folder=self.home, ids=["a"])
        self.assertEqual(result["modules"][0]["files"], {"added": ["new.lmt"], "not_seen": ["old.lmt"]})
        ini.write_text(ini.read_text().replace("2.0", "2.1"), encoding="utf8")
        with self.assertRaisesRegex(ValueError, "disk does not match"):
            self.read(folder=self.home, ids=["a"])
        # A standalone directory comparison has no basis for inferring missing hooks.
        row = preview(self.old, folder=self.home, ids=["a"])["modules"][0]
        self.assertNotIn("hooks", row)
        self.assertEqual(row["version"], "2.1")

    def test_reject_ambiguous_rows(self):
        for field, value in (("owner", "c"), ("handle", 2), ("kind", "vtable"),
                             ("offset", "0x101"), ("priority", True), ("size", -1),
                             ("scope", "style:501:r4"), ("phase", "exclusive")):
            self.sample = fixture()
            self.sample["registrations"][0][field] = value
            with self.subTest(field=field), self.assertRaises((ValueError, KeyError)):
                self.read()
        self.sample = fixture()
        self.sample["modules"][0]["content"][1]["path"] = "player/mot/../outside"
        with self.assertRaises(ValueError):
            self.read()
        self.sample = fixture()
        self.sample["schema"] = True
        with self.assertRaises(ValueError):
            self.read()
        self.sample = fixture()
        self.sample["modules"][0]["order"] = 1
        with self.assertRaises(ValueError):
            self.read()
        self.sample = fixture()
        self.sample["modules"][0]["id"] = "../private"
        with self.assertRaises(ValueError):
            self.read(folder=self.home)
        self.file.write_text('{"format":1,"format":2}', encoding="utf8")
        with self.assertRaisesRegex(ValueError, "duplicate"):
            preview({}, snapshot=self.file)

    def test_inclusive_ranges_and_large_catalog(self):
        rand = random.Random(402)
        for _ in range(100):
            a, b = ({i for i in range(40) if rand.randrange(2)} for _ in range(2))
            left, right = (groups(("item", x, x) for x in values) for values in (a, b))
            self.assertEqual({i for _, x, y in subtract(left, right) for i in range(x, y+1)}, a-b)
        self.assertEqual(subtract(groups([("item", 0, 2**32-1)]), groups([("item", 1, 2**32-2)])),
                         [["item", 0, 0], ["item", 2**32-1, 2**32-1]])

    def test_discovery_defaults_and_disabled_entries(self):
        self.manifest()
        (self.home / "enabled.txt").write_text("# off: a\n", encoding="utf8")
        extra = self.home / "_new"
        extra.mkdir()
        (extra / "mod.ini").write_text("[mod]\nid=_new\nversion=2.0\ngame=1.4.0\n", encoding="utf8")
        buf = io.StringIO()
        with redirect_stdout(buf):
            self.assertEqual(run(["--diff-installed", str(self.home), "--json"]), 0)
        rows = json.loads(buf.getvalue())["modules"]
        self.assertEqual([(r["id"], r["kind"]) for r in rows], [("_new", "lua")])
        self.assertIsNone(rows[0]["catalog_version"])
        # An ordinary installed-version check still requires registered metadata.
        with self.assertRaises(ValueError):
            run(["--installed", str(self.home), "--mods", "a"])

    def test_empty_and_unavailable(self):
        a = self.sample["modules"][0]
        a.update(batch="unavailable", accepted_batches=0, batch_rc=2**32 - 1, content=[])
        self.assertEqual(self.read()["overlaps"], [])
        a.update(content=[{"type": "item", "id": 7}])
        with self.assertRaisesRegex(ValueError, "content notes"):
            self.read()
        self.sample.update(modules=[], registrations=[], claims=[], conflicts=[])
        self.assertEqual(self.read()["modules"], [])

    def test_cli_is_read_only(self):
        self.manifest()
        before = {p: p.read_bytes() for p in self.home.rglob("*") if p.is_file()}
        for argv in (["--diff-installed", str(self.home)], ["--snapshot", str(self.file), "--mods", "a"]):
            buf = io.StringIO()
            with redirect_stdout(buf):
                self.assertEqual(run(argv + ["--json"]), 0)
            self.assertIn("Preview only", json.loads(buf.getvalue())["notice"])
        for extra in (["--ci"], ["--report", str(self.file)], ["--patched"]):
            with self.assertRaises(ValueError):
                run(["--snapshot", str(self.file)] + extra)
        self.assertEqual(before, {p: p.read_bytes() for p in self.home.rglob("*") if p.is_file()})
