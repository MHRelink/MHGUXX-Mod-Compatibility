"""Integration tests for the public port snapshot, without game files."""
import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from copy import deepcopy
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from checks import scan
from compat import run
from ports import attach, project
from ports_diff import compare, retired_conflicts
from registry import load, registry
from reservations import check_plans


class Bridge(unittest.TestCase):
    def setUp(self):
        self.table = load(ROOT / "catalog/monster-ports.json")

    def mounted(self, **kwargs):
        mods = registry()
        attach(mods, self.table, **kwargs)
        return mods

    def profile(self, *args):
        with redirect_stdout(io.StringIO()) as output:
            code = run(["--json", *args])
        return code, json.loads(output.getvalue())

    def test_form_bundle_and_birds(self):
        mods = self.mounted()
        dragon = mods["mhfz-em140"]
        self.assertEqual((dragon["kind"], dragon["version"]), ("wasm", "0.6.1"))
        self.assertNotIn("mhfz-em140-zenith", mods)
        self.assertEqual({q: m for p in dragon["port_members"].values()
                          for q, m in p["quest_maps"].items()}, {"11914001": 3, "11914002": 16})
        birds = mods["hypnoc-forest"]
        self.assertEqual((birds["kind"], birds["version"]), ("wasm", "0.3.0"))
        self.assertEqual(len(birds["port_members"]), 3)
        self.assertNotIn("hypnoc-forest", birds.get("requires", []))

    def test_independent_retirement_and_reservation(self):
        self.table["mhfz-em078"]["state"] = "retired"
        birds = self.mounted()["hypnoc-forest"]
        self.assertNotIn("mhfz-em078", birds["port_members"])
        self.assertNotIn("arc/enemy/em174_01.arc", birds["files"])
        self.assertIn("arc/enemy/em174_02.arc", birds["files"])
        plan = dict(schema=1, id="other", owner="team", purpose="test",
                    claims=[dict(type="species", first=430)])
        self.assertTrue(any(i["rule"] == "id" and i["level"] == "block"
                            for i in check_plans({"other": plan}, ports=self.table)))

    def test_retired_primary_supplies_map_only_while_siblings_survive(self):
        self.table["hypnoc-forest"]["state"] = "retired"
        birds = self.mounted()["hypnoc-forest"]
        self.assertIn("arc/stage/m78d/a00.arc", birds["files"])
        self.assertNotIn("arc/enemy/em174_00.arc", birds["files"])
        self.assertIn({"type": "map", "first": 78}, birds["claims"])
        for member in ("mhfz-em078", "mhfz-em082"):
            self.table[member]["state"] = "retired"
        self.assertNotIn("hypnoc-forest", self.mounted())
        self.assertIn("hypnoc-forest", self.mounted(ownership=True))

    def test_external_map_disabled_and_missing(self):
        self.table["anjanath-lab"]["quest_maps"]["12000100"] = 178
        mods = self.mounted()
        self.assertEqual(mods["anjanath-lab"]["requires"], ["hypnoc-forest"])
        self.assertFalse(scan({k: mods[k] for k in ("hypnoc-forest", "anjanath-lab")}))
        issue, = scan({"anjanath-lab": mods["anjanath-lab"]})
        self.assertEqual((issue["rule"], issue["target"]), ("requires", "hypnoc-forest"))
        for member in ("hypnoc-forest", "mhfz-em078", "mhfz-em082"):
            self.table[member]["state"] = "retired"
        with self.assertRaisesRegex(ValueError, "missing active map provider 78"):
            self.mounted()

    def test_pr_delta_and_plans(self):
        self.assertEqual(compare(self.table, self.table), [])
        candidate = deepcopy(self.table)
        candidate["example"] = project(dict(module="example", state="reserved", items=[2991, 60001]))
        plan = dict(schema=1, id="other", owner="team", purpose="test",
                    claims=[dict(type="item", first=60001)])
        with patch("ports_diff.read_plans", return_value={"other": plan}):
            issues = compare(self.table, candidate)
        self.assertEqual({i["target"] for i in issues if i["level"] == "block"},
                         {"item:2991", "item:60001"})
        with self.assertRaisesRegex(ValueError, "deleting"):
            compare(candidate, self.table)

    def test_retired_claim_cannot_be_released(self):
        candidate = deepcopy(self.table)
        record = candidate["mhfz-em078"]
        record["state"] = "retired"
        record["claims"] = [c for c in record["claims"] if c["type"] != "species"]
        with self.assertRaisesRegex(ValueError, "lost retired species"):
            compare(self.table, candidate)

    def test_direct_registration_cannot_use_retired_id(self):
        self.table["example"] = project(dict(module="example", state="retired", items=[2991]))
        self.assertTrue(any("item:2991" in key for key in retired_conflicts(self.table)))

    def test_manifest_order_off_and_version(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            for name, version in (("gu-levels", "0.9.21"), ("mhfz-em140", "0.6.1"),
                                  ("hypnoc-forest", "0.3.0")):
                (folder / name).mkdir()
                (folder / name / "mod.ini").write_text(
                    f"[mod]\nid={name}\nversion={version}\nkind=wasm\napi=1\ngame=1.4.0\n", "utf8")
            for first, last in (("gu-levels", "mhfz-em140"), ("mhfz-em140", "gu-levels")):
                (folder / "enabled.txt").write_text(f"{first}\n{last}\n", "utf8")
                code, data = self.profile("--installed", tmp)
                self.assertEqual(code, 1)
                self.assertEqual({i["rule"] for i in data["findings"]}, {"stock-table", "declared"})
                (folder / "enabled.txt").write_text(f"# off: {last}\n", "utf8")
                self.assertEqual(self.profile("--installed", tmp)[0], 0)
            (folder / "hypnoc-forest/mod.ini").write_text("[mod]\nid=hypnoc-forest\nversion=0.1\n", "utf8")
            with self.assertRaisesRegex(ValueError, "version"):
                self.profile("--installed", tmp)
