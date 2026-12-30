import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from checks import assess, classify, exclusive_pairs, scan
from compat import run
from guard import changed_existing_pairs
from registry import Hook


def module(ident, **changes):
    return dict(id=ident, version="1", kind="lua", api=1, game="1.4.0", group="team",
                name=ident, claims=[], files=[], archives={}, hooks=[]) | changes


class ExclusivePairs(unittest.TestCase):
    def setUp(self):
        common = dict(claims=[{"type": "item", "first": 3000}], files=["table/item.itm"],
                      hooks=[Hook(0x30, "patch", "exclusive", 0, 4)])
        self.mods = {"a": module("a", conflicts=["b"], **common), "b": module("b", **common)}
        self.row = dict(versions={"a": "1", "b": "1"}, evidence="same provider", action="choose one")

    def check(self, *args):
        data = {"monster-ports.json": {}, "known.json": [], "exclusive.json": [self.row]}
        with patch("compat.registry", return_value=self.mods), \
                patch("compat.load", side_effect=lambda path: data[path.name]), \
                redirect_stdout(io.StringIO()) as out:
            code = run(["--json", *args])
        return code, json.loads(out.getvalue())

    def test_catalog_keeps_evidence_and_selection_blocks_both_orders(self):
        code, report = self.check("--ci")
        self.assertEqual((code, report["scope"], report["blocks"], report["new"]), (0, "catalog", 0, 0))
        pair, = report["exclusive_pairs"]
        self.assertEqual(pair["blockers_by_rule"], dict(declared=1, file=1, id=1, patch=1))
        self.assertEqual(pair["blocks"], 4)
        for order in (["a", "b"], ["b", "a"]):
            for flags in ([], ["--patched"]):
                code, selected = self.check(*flags, "--mods", *order)
                self.assertEqual((code, selected["scope"], selected["blocks"]), (1, "selection", 4))
                self.assertEqual(selected["new"], 0)
                self.assertEqual(selected["exclusive_pairs"], [])
                self.assertEqual(selected["findings"], pair["findings"])
            self.assertEqual(self.check("--mods", order[0])[0], 0)

    def test_profile_and_preview_respect_disabled_modules(self):
        with tempfile.TemporaryDirectory() as tmp:
            home = Path(tmp)
            for ident in self.mods:
                (home / ident).mkdir()
                (home / ident / "mod.ini").write_text(
                    f"[mod]\nid={ident}\nversion=1\ngame=1.4.0\n", encoding="utf8")
            order = home / "enabled.txt"
            for text, expected in (("b\na", 1), ("a", 1), ("# off: a\nb", 0), ("a\n# off: b", 0)):
                order.write_text(text, encoding="utf8")
                self.assertEqual(self.check("--installed", tmp)[0], expected)
                self.assertEqual(self.check("--enabled", str(order))[0], expected)
                code, preview = self.check("--diff-installed", tmp)
                self.assertEqual(code, 0)
                self.assertEqual(len(preview["catalog_exclusions"]), expected)

    def test_exclusion_is_not_transitive_or_a_blanket_waiver(self):
        self.mods["c"] = module("c", files=["table/item.itm"], conflicts=["a"])
        self.mods["a"]["api"] = 2
        code, report = self.check("--ci")
        self.assertEqual((code, report["new"]), (1, 4))
        self.assertEqual({tuple(i["mods"]) for i in report["findings"]},
                         {("a",), ("a", "c"), ("b", "c")})
        self.assertEqual([i["rule"] for i in report["findings"]].count("declared"), 1)
        self.assertEqual(len(report["exclusive_pairs"]), 1)

    def test_no_implicit_exemption_or_stale_acknowledgement(self):
        raw = scan(self.mods)
        self.assertEqual(classify(raw, {}, catalog=True), (raw, []))
        ordinary, _ = classify(raw, exclusive_pairs(self.mods, [self.row]), catalog=True)
        with self.assertRaisesRegex(ValueError, "stale"):
            assess(ordinary, [dict(key=raw[0]["key"], evidence="prior", action="fix")])

    def test_invalid_or_stale_policy(self):
        for bad in (dict(versions={"a": "1"}), dict(versions={"a": "1", "b": "2"}),
                    dict(versions={"a": "1", "missing": "1"}), dict(evidence=""), dict(action=" "),
                    dict(extra=True), dict(versions={"a": "1", "b": "1", "c": "1"})):
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                exclusive_pairs(self.mods, [dict(self.row, **bad)])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            exclusive_pairs(self.mods, [self.row, dict(self.row, versions={"b": "1", "a": "1"})])
        self.mods["a"].pop("conflicts")
        with self.assertRaisesRegex(ValueError, "declaration"):
            exclusive_pairs(self.mods, [self.row])

    def test_required_chain_cannot_force_both_alternatives(self):
        self.mods.update(c=module("c", requires=["a", "d"]), d=module("d", requires=["b"]))
        with self.assertRaisesRegex(ValueError, "c requires mutually exclusive"):
            exclusive_pairs(self.mods, [self.row])

    def test_guard_protects_existing_pairs(self):
        self.assertEqual(changed_existing_pairs({"a"}, [], [self.row]), [])
        self.assertEqual(changed_existing_pairs({"a", "b"}, [], [self.row]), [("a", "b")])
        self.assertEqual(changed_existing_pairs({"a", "b"}, [self.row], [self.row]), [])
        revised = dict(self.row, versions={"a": "2", "b": "1"})
        self.assertEqual(changed_existing_pairs({"a", "b"}, [self.row], [revised]), [("a", "b")])


class JewelProviders(unittest.TestCase):
    def check(self, status, *args):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(run(["--json", *args]), status)
        return json.loads(out.getvalue())

    def test_registered_pairs_and_independent_hud(self):
        for ident in ("dianshu-rm", "gu-levels", "anjanath-lab"):
            self.assertEqual(self.check(0, "--mods", ident, "fadongjineng-rm")["blocks"], 0)
        report = self.check(0, "--ci")
        separate = {tuple(row["mods"]): row for row in report["exclusive_pairs"]}
        for other, count in (("gu-levels", 389),):
            pair = sorted(("dianshu-rm", other))
            entry = separate[tuple(pair)]
            self.assertEqual(entry["blocks"], count)
            for order in (pair, pair[::-1]):
                active = self.check(1, "--mods", *order)
                self.assertEqual(active["blocks"], count)
                self.assertEqual(active["findings"], entry["findings"])
        base = self.check(1, "--mods", "anjanath-lab", "dianshu-rm")
        self.assertEqual({f["rule"] for f in base["findings"] if f["level"] == "block"}, {"id"})
        patched = self.check(0, "--patched", "--mods", "anjanath-lab", "dianshu-rm")
        self.assertEqual(patched["overlays"], ["dianshu-yield"])
        self.assertEqual(patched["blocks"], 0)

    def test_item_overlay_does_not_allow_a_second_jewel_provider(self):
        choices = ["gu-levels", "anjanath-lab"]
        self.assertEqual(self.check(0, "--patched", "--mods", *choices)["blocks"], 0)
        recipes = []
        for flags in ([], ["--patched"]):
            result = self.check(1, *flags, "--mods", *choices, "dianshu-rm")
            declared = [f["mods"] for f in result["findings"] if f["rule"] == "declared"]
            self.assertCountEqual(declared, [["dianshu-rm", "gu-levels"]])
            recipes.append({f["target"] for f in result["findings"]
                            if f["level"] == "block" and f["target"].startswith("forge_recipe:")})
        self.assertIn("forge_recipe:3180-3181", recipes[0])
        self.assertEqual(recipes[0], recipes[1])
