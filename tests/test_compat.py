import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from unittest.mock import patch
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from checks import assess, scan
from compat import profile, run
from ports import attach, project
from registry import (
    Hook,
    import_trace,
    load,
    parse_hook,
    registry,
    resource,
    validate_data,
)


def mod(k, **changes):
    v = {
        "schema": 1,
        "id": k,
        "version": "1.0",
        "name": k,
        "owner": "team",
        "group": "team",
        "kind": "native",
        "game": "1.4.0",
        "api": 1,
        "hooks": [],
        "claims": [],
        "files": [],
        "archives": {},
        "evidence": {"hooks": "fixture", "resources": "fixture", "content": "fixture"},
    }
    v.update(changes)
    return v


def pair(a, b, **options):
    return scan({"a": mod("a", **a), "b": mod("b", **b)}, **options)


def match(a, b, **options):
    return [v["rule"] for v in pair({"hooks": [a]}, {"hooks": [b]}, **options)]


def hook(phase="before", start=0x20, **kw):
    return Hook(start, "hook", phase, 0, 4, **kw)


class Rules(unittest.TestCase):
    def test_patch_second_word_and_boundary(self):
        p = Hook(0x20, "patch", "exclusive", 0, 8)
        self.assertEqual(match(p, hook(start=0x24)), ["patch"])
        self.assertEqual(match(p, hook(start=0x28)), [])
        self.assertEqual(match(p, Hook(0x1F, "patch", "exclusive", 0, 2)), ["patch"])

    def test_shared_and_replace(self):
        self.assertEqual(match(hook("around"), hook("after")), ["hook"])
        self.assertEqual(match(hook("replace"), hook("replace")), ["exclusive"])
        self.assertEqual(match(hook("replace"), hook("before")), ["hook"])

    def test_changes_and_filters(self):
        h = hook("around", writes="r1|r2", scope="style:100:r0")
        self.assertEqual(match(h, hook(writes="r1", scope="style:101:r0")), ["scoped"])
        self.assertEqual(match(h, hook(writes="r1", scope="style:101:r1")), ["write"])
        self.assertEqual(match(h, hook(writes="r2", scope="style:100:r0")), ["write"])
        self.assertEqual(match(h, hook(writes="r3")), ["hook"])

    def test_species_scope(self):
        self.assertEqual(match(hook(scope="species:257"), hook(scope="species:258")), ["scoped"])
        self.assertEqual(
            match(hook("around", scope="species:257"), hook(scope="species:258")), ["hook"]
        )

    def test_invalid_scope_cannot_lower_severity(self):
        for kind, phase, s in [
            ("insn", "before", "style:10:r0"),
            ("hook", "replace", "style:10:r0"),
            ("hook", "before", "style:9:r0"),
            ("hook", "before", "style:010:r0"),
            ("hook", "before", "species:0257"),
            ("hook", "before", "style:12:r4"),
        ]:
            with self.subTest(scope=s), self.assertRaises(ValueError):
                parse_hook(["0x24", kind, phase, 0, 4, "", s, ""])

    def test_invalid_ranges(self):
        for start, length in [("0x10", 0), ("0xfffffffc", 8), ("1234", 4)]:
            with self.assertRaises(ValueError):
                parse_hook([start, "patch", "exclusive", 0, length, "", "", ""])

    def test_same_arc_vs_same_member(self):
        a = {"files": ["romfs/nativeNX/a.arc"], "archives": {"a.arc": ["p/m"]}}
        b = {"files": ["A.ARC"]}
        self.assertEqual(pair(a, b)[0]["level"], "review")
        b["archives"] = {"a.arc": ["P\\M"]}
        self.assertEqual(pair(a, b)[0]["rule"], "arc-entry")
        b["archives"] = {"a.arc": ["other"]}
        self.assertEqual(pair(a, b)[0]["level"], "review")

    def test_loose_paths(self):
        self.assertEqual(pair({"files": ["a.tex"]}, {"files": ["nativeNX\\A.tex"]})[0]["rule"], "file")
        for path in ("../a", "/abc", "c:/file", "x//y"):
            with self.assertRaises(ValueError):
                resource(path)

    def test_motion(self):
        result = pair({"motion_banks": ["player\\mot\\mine"]}, {"files": ["player/mot/mine.lmt"]})
        self.assertEqual(result[0]["rule"], "motion-bank")

    def test_id_boundary_and_namespace(self):
        a = {"claims": [{"type": "item", "first": 3000, "last": 3999}]}
        self.assertEqual(
            pair(a, {"claims": [{"type": "item", "first": 3999}]})[0]["target"], "item:3999"
        )
        self.assertFalse(pair(a, {"claims": [{"type": "item", "first": 4000}]}))
        self.assertFalse(pair(a, {"claims": [{"type": "style", "first": 3999}]}))
        self.assertEqual(pair(a, {"original_tables": ["item"]})[0]["rule"], "stock-table")

    def test_profile_constraints(self):
        result = pair(
            {"requires": ["z"], "conflicts": ["b"], "exports": ["rm_foo"], "abi": [17, 17]},
            {},
            abi=16,
            exports=set(),
        )
        self.assertEqual({v["rule"] for v in result}, {"requires", "declared", "export", "abi"})

    def test_version_pinned_waiver(self):
        m = {x: mod(x, hooks=[hook("replace")]) for x in ("a", "b")}
        known = [{"key": scan(m)[0]["key"], "action": "hold", "evidence": "fixture"}]
        self.assertFalse(assess(scan(m), known))
        m["a"]["version"] = "1.1"
        self.assertTrue(assess(scan(m), known, full=False))
        with self.assertRaises(ValueError):
            assess(scan(m), known)

    def test_bad_metadata(self):
        for extra in [
            {"abi": [17, 16]},
            {"versoin": "1.1"},
            {"claims": [{"type": "style", "first": 9}]},
        ]:
            v = mod("a", **extra)
            del v["hooks"]
            with self.assertRaises(ValueError):
                validate_data(v)

    def test_ports(self):
        m = project(
            {
                "module": "anjanath-lab",
                "species": 180,
                "icon": {"code": 12000100, "path": "GUI/icon/anjanath_mr"},
                "maps": [78],
                "quests": [{"id": 12000100, "rem": 91180}],
            }
        )
        self.assertEqual(
            [r["first"] for r in m["claims"] if r["type"] == "reward"], [791180, 891180, 991180]
        )
        self.assertIn({"type": "map", "first": 78}, m["claims"])
        self.assertIn("arc/enemy/em180_00.arc", m["files"])
        self.assertIn("loc/arc/quest/q12000100.arc", m["files"])

    def test_shared_runtime(self):
        a = project({"module": "a"})
        b = project({"module": "b", "runtime_module": "a", "items": [3000]})
        mods = {}
        attach(mods, {"a": a, "b": b})
        self.assertEqual(list(mods), ["a"])
        self.assertEqual(mods["a"]["claims"], [{"type": "item", "first": 3000}])

    def test_dropin(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ["a", "b", "c", "shared", ".tmp"]:
                (root / name).mkdir()
                (root / name / "mod.ini").touch()
            p = root / "enabled.txt"
            self.assertEqual(profile(p)[0], ["a", "b", "c"])
            p.write_text("b ; first\nstale\n# off: c\nc\nb\n", encoding="utf8")
            self.assertEqual(profile(p)[0], ["b", "a"])

    def test_hook_import(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "sample.csv"
            header = "type,address,offset,phase,priority,seq,owner\n"
            path.write_text(header + "patch,00200010,000010,0,8,0,a\n", encoding="utf8")
            self.assertEqual(import_trace(path, "a"), [Hook(16, "patch", "exclusive", 0, 8)])
            path.write_text(header + "patch,00200011,000010,0,8,0,a\n", encoding="utf8")
            with self.assertRaises(ValueError):
                import_trace(path, "a")


class Catalog(unittest.TestCase):
    def test_inventory(self):
        data = registry()
        self.assertGreaterEqual(sum(m["group"] == "team" for m in data.values()), 28)
        self.assertGreaterEqual(sum(m["group"] == "rm-api" for m in data.values()), 9)
        attach(data, load(ROOT / "catalog/monster-ports.json"))
        self.assertTrue(
            any(c["type"] == "map" and c["first"] == 78 for c in data["hypnoc-forest"]["claims"])
        )

    def test_draft_copies_only_metadata(self):
        from register import draft

        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp) / "MyMod"
            (folder / "romfs/nativeNX").mkdir(parents=True)
            (folder / "romfs/nativeNX/sample.arc").touch()
            (folder / "mod.ini").write_text(
                "[mod]\nid=MyMod\nkind=lua\nversion=2.0 # note\napi=1\ngame=1.4.0\n[conflicts]\nOtherCase=*\n",
                encoding="utf8",
            )
            meta, h = draft(folder, "team", "author")
            self.assertEqual(meta["files"], ["romfs/nativeNX/sample.arc"])
            self.assertEqual(meta["conflicts"], ["OtherCase"])
            self.assertFalse(h)

    def test_released_pairs(self):
        out = io.StringIO()
        with redirect_stdout(out):
            code = run(["--json", "--mods", "anjanath-lab", "gu-levels"])
        self.assertEqual(code, 0)
        self.assertEqual(json.loads(out.getvalue())["blocks"], 0)

    def test_conditional_override(self):
        a = hook(writes="r1", disabled_by="Mode.Speed=1")
        b = hook(writes="r1")
        self.assertEqual(match(a, b), ["write"])
        self.assertFalse(match(a, b, settings={("a", "Mode.Speed"): "1"}))
        with self.assertRaises(ValueError):
            match(a, b, settings={("a", "typo"): "1"})

    def test_planned_ids_remain_unknown_to_the_release_check(self):
        # A released ID may also have an incremental reservation.
        with patch("reservations.read_plans", return_value={"pilot": {}, "rise-ls": {}}):
            with self.assertRaises(ValueError) as rejected:
                run(["--mods", "rise-ls", "pilot", "typo", "--json"])
            self.assertIn("unknown modules: ['pilot', 'typo']", str(rejected.exception))
            self.assertIn("Development reservations only: ['pilot'].", str(rejected.exception))
            with self.assertRaisesRegex(ValueError, r"^unknown modules: .+typo'\]$"):
                run(["--mods", "typo"])

            with tempfile.TemporaryDirectory() as tmp:
                folder = Path(tmp)
                (folder / "pilot").mkdir()
                (folder / "pilot/mod.ini").touch()
                order = folder / "enabled.txt"
                order.write_text("pilot\n", encoding="utf8")
                with self.assertRaisesRegex(ValueError, "Development reservations only"):
                    run(["--enabled", str(order)])

    def test_disabled_profile(self):
        with tempfile.TemporaryDirectory() as tmp, redirect_stdout(io.StringIO()) as out:
            folder = Path(tmp)
            (folder / "rise-ls").mkdir()
            (folder / "rise-ls/mod.ini").touch()
            (folder / "enabled.txt").write_text("# off: rise-ls\n", encoding="utf8")
            self.assertEqual(run(["--installed", tmp, "--json"]), 0)
            self.assertEqual(json.loads(out.getvalue())["modules"], [])

    def test_install_detects_stale_or_missing_modules(self):
        with tempfile.TemporaryDirectory() as tmp, redirect_stdout(io.StringIO()):
            folder = Path(tmp)
            (folder / "rise-ls").mkdir()
            (folder / "rise-ls/mod.ini").write_text("[mod]\nid=rise-ls\nversion=0.0\n", encoding="utf8")
            with self.assertRaisesRegex(ValueError, "version"):
                run(["--installed", tmp])

    def test_invalid_selection(self):
        for args in [
            ["--mods", "unknown"],
            ["--mods", "rise-ls", "rise-ls"],
            ["--ci", "--mods", "rise-ls"],
        ]:
            with self.assertRaises(ValueError):
                run(args)

    def test_engine_module_validation_and_scan(self):
        eng = mod(
            "eng-visual",
            group="engine",
            kind="engine-module",
            api=0,
            files=["romfs/nativeNX/arc/stage/m01d/a00.arc"],
            archives={"romfs/nativeNX/arc/stage/m01d/a00.arc": ["stage/m01d/m01a00d/m01a00d"]},
        )
        eng_raw = {k: v for k, v in eng.items() if k != "hooks"}
        validate_data(eng_raw)
        other = mod(
            "stage-mod",
            files=["romfs/nativeNX/arc/stage/m01d/a00.arc"],
            archives={"romfs/nativeNX/arc/stage/m01d/a00.arc": ["stage/m01d/m01a00d/m01a00d"]},
        )
        issues = scan({"eng-visual": eng, "stage-mod": other})
        self.assertFalse(any(i["rule"] == "game" for i in issues))
        self.assertTrue(any(i["rule"] == "arc-entry" for i in issues))
        # Game version mismatch still blocks engine-module
        wrong_game = scan({"eng-visual": eng}, game="1.3.0")
        self.assertTrue(any(i["rule"] == "game" for i in wrong_game))
        # Markdown summary separates engine modules from Runtime MODs
        from compat import markdown
        report = markdown({"eng-visual": eng, "stage-mod": other}, issues, [])
        self.assertIn("引擎模块 1", report)
        self.assertIn("含 1 个 Runtime MOD", report)
        # Reject invalid combinations
        for bad in [
            dict(eng_raw, api=1),
            dict(eng_raw, group="team"),
            dict(eng_raw, kind="native"),
            dict(eng_raw, exports=["rm_host_x"]),
        ]:
            with self.assertRaises(ValueError):
                validate_data(bad)
