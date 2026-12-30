import os
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from checks import scan
from registry import Hook, registry, save, write_hooks
from reservations import check_plans, read_plans, save_plan


def plan(ident, **fields):
    return {"schema": 1, "id": ident, "owner": "team", "purpose": "开发预留", **fields}


def hook(**changes):
    return {"offset": "0x24", "kind": "hook", "phase": "before", **changes}


class Plans(unittest.TestCase):
    def test_released_and_shared_monster_ports(self):
        data = plan("example", claims=[{"type": "style", "first": 4002},
                                       {"type": "species", "first": 430},
                                       {"type": "species", "first": 586},
                                       {"type": "item", "first": 3180}])
        findings = check_plans({"example": data})
        self.assertTrue(all("example@planned" in issue["key"] for issue in findings))
        hits = {(issue["target"], key) for issue in findings if issue["level"] == "block"
                for key in issue["mods"]}
        self.assertTrue({("style:4002", "4002-Rise-Bow"), ("species:430", "hypnoc-forest"),
                         ("species:586", "mhfz-em140"), ("item:3180", "anjanath-lab")} <= hits)
        self.assertTrue(any(i["rule"] == "stock-table" and i["level"] == "review"
                            and "gu-levels" in i["mods"] for i in findings))

    def test_unrelated_baseline_findings_do_not_leak(self):
        self.assertEqual(check_plans({}), [])
        self.assertEqual(check_plans({"gu-levels": plan("gu-levels", files=["new/foo.tex"])}), [])

    def test_ambiguous_registry_and_shared_runtime_ids(self):
        for ident in ("RISE-HAMMER", "MHFZ-em140", "mhfz-em140-zenith"):
            with self.subTest(ident=ident), self.assertRaises(ValueError):
                check_plans({ident: plan(ident, files=["new/foo.tex"])})

    def test_invalid_metadata(self):
        for data in [
            None, {}, plan("a"), plan("a", files=[], claims=[], hooks=[]),
            plan("a", files=["x"], schema=True), plan("a", owner=" ", files=["x"]),
            plan("a", files=["x"], purpose=None), plan("a", files=["x"], conflicts=["b"]),
            plan("a", files=["x"], version="1"), plan("b", files=["x"]),
            plan("a", claims=[{"type": [], "first": 0}]),
            plan("a", claims=[{"type": "item", "first": False}]),
            plan("a", claims=[{"type": "model:01", "first": 1}]),
            plan("a", claims=[{"type": "quest", "first": 1, "last": 4},
                              {"type": "quest", "first": 4}]),
            plan("a", files=["../outside"]), plan("a", files=["x", "romfs/X"]),
            plan("a", archives={"a.arc": ["x"]}), plan("a", motion_banks=["x"]),
            plan("a", motion_banks=["player/mot/test", "PLAYER/MOT/test.lmt"]),
            plan("a", hooks={}), plan("a", hooks=[{}]), plan("a", hooks=[hook(), hook()]),
            *[plan("a", hooks=[hook(**kw)]) for kw in [
                {"phase": "unknown"}, {"offset": 12}, {"priority": False}, {"size": 4.5},
                {"writes": None}, {"scope": []}, {"typo": True}, {"disabled_by": "invalid"},
            ]],
        ]:
            with self.subTest(plan=data), self.assertRaises(ValueError):
                check_plans({"a": data})


class ReservationDirectory(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.folder = self.root / "reservations"
        release = self.root / "mods" / "live"
        release.mkdir(parents=True)
        save(release / "mod.json", {
            "schema": 1, "id": "live", "owner": "team", "name": "live", "version": "1.0",
            "kind": "native", "group": "team", "game": "1.4.0", "api": 1,
            "evidence": dict.fromkeys(("hooks", "resources", "content"), "fixture"),
            "files": ["one.tex", "a.arc", "player/mot/shared.lmt"], "archives": {"a.arc": ["x"]},
            "claims": [{"type": "quest", "first": 4}], "original_tables": ["item"],
            "conflicts": ["alternative"],
        })
        write_hooks(release / "hooks.csv", [Hook(0x24, "hook", "after", 0, 4, "r0")])
        (self.root / "catalog").mkdir()
        save(self.root / "catalog" / "monster-ports.json", {})

    def test_increment_keeps_released_ownership(self):
        before = registry(self.root)
        own = plan("live", claims=[{"type": "quest", "first": 4, "last": 5}],
                   files=["romfs/ONE.tex"], hooks=[hook(writes="r0")])
        self.assertEqual(check_plans({"live": own}, self.root), [])
        save_plan(own, self.root)
        other = plan("next", claims=[{"type": "quest", "first": 4, "last": 7}])
        hits = check_plans({"live": own, "next": other}, self.root)
        self.assertEqual({issue["key"] for issue in hits}, {
            "id|live@1.0|next@planned|quest:4", "id|live@planned|next@planned|quest:4-5",
        })
        self.assertEqual(registry(self.root), before)

    def test_table_requirement_is_a_review_only_for_reservations(self):
        claims = [{"type": "item", "first": 100}]
        data = plan("new", claims=claims)
        save_plan(data, self.root)
        [review] = check_plans(read_plans(self.root), self.root)
        self.assertEqual((review["rule"], review["level"]), ("stock-table", "review"))
        self.assertIn("still blocks release registration", review["reason"])
        with self.assertRaisesRegex(ValueError, "blocked reservation: id.*item:100"):
            save_plan(plan("other", claims=claims), self.root)
        self.assertEqual(read_plans(self.root), {"new": data})

        released = registry(self.root)
        released["new"] = dict(id="new", group="team", version="1", game="1.4.0", api=1,
                               hooks=[], files=[], archives={}, claims=claims)
        [issue] = scan(released)
        self.assertEqual((issue["rule"], issue["level"]), ("stock-table", "block"))

    def test_arc_paths_hooks_and_declarations(self):
        data = plan("alternative", files=["ROMFS/nativeNX/one.tex", "A.ARC"],
                    archives={"a.arc": ["X"]}, motion_banks=[r"Player\mot\shared"],
                    hooks=[hook(writes="r0|r1")])
        hits = check_plans({"alternative": data}, self.root)
        self.assertEqual({i["rule"] for i in hits if i["level"] == "block"},
                         {"arc-entry", "file", "write", "declared"})
        self.assertEqual([i["rule"] for i in hits if i["level"] == "review"], ["motion-bank"])
        with self.assertRaisesRegex(ValueError, "blocked"):
            save_plan(data, self.root)
        self.assertFalse(self.folder.exists())

    def test_review_round_trip_and_no_overwrite(self):
        self.assertEqual(read_plans(self.root), {})
        data = plan("new", files=["a.arc"], archives={"a.arc": ["y"]}, hooks=[hook()])
        path = save_plan(data, self.root)
        self.assertEqual(path, self.folder / "new.json")
        (self.folder / "README.md").touch()
        self.assertEqual(read_plans(self.root), {"new": data})
        hits = check_plans(read_plans(self.root), self.root)
        self.assertEqual([i["rule"] for i in hits], ["arc", "hook"])
        self.assertIn("new hook/before p0", hits[1]["reason"])
        for ident in ("new", "NEW", "Live", "../bad", "..", "con", "trailing."):
            with self.subTest(ident=ident), self.assertRaises(ValueError):
                save_plan(plan(ident, files=["two.tex"]), self.root)
        self.assertEqual(read_plans(self.root), {"new": data})

    def test_conflicting_plan_only_and_patch_boundary(self):
        patch = hook(offset="0x30", kind="patch", phase="exclusive", size=8)
        save_plan(plan("first", hooks=[patch]), self.root)
        with self.assertRaisesRegex(ValueError, "patch.*0x34"):
            save_plan(plan("second", hooks=[hook(offset="0x34")]), self.root)
        save_plan(plan("second", hooks=[hook(offset="0x38")]), self.root)
        self.assertEqual(set(read_plans(self.root)), {"first", "second"})

    def test_invalid_file_or_ambiguous_keys(self):
        self.folder.mkdir()
        path = self.folder / "a.json"
        path.write_text('{"id": "a", "id": "b"}', encoding="utf8")
        with self.assertRaisesRegex(ValueError, "duplicate JSON key"):
            read_plans(self.root)
        save(path, plan("A", files=["x"]))
        with self.assertRaisesRegex(ValueError, "filename mismatch"):
            read_plans(self.root)
        path.rename(self.folder / "a.txt")
        with self.assertRaisesRegex(ValueError, "unexpected"):
            read_plans(self.root)

    def test_linked_reservation_file(self):
        self.folder.mkdir()
        target = self.root / "source.json"
        save(target, plan("a", files=["x"]))
        os.link(target, self.folder / "a.json")
        with self.assertRaises(ValueError):
            read_plans(self.root)

    def test_linked_reservation_directory(self):
        target = self.root / "elsewhere"
        target.mkdir()
        if os.name == "nt":
            import _winapi

            _winapi.CreateJunction(str(target), str(self.folder))
            self.addCleanup(self.folder.rmdir)
        else:
            self.folder.symlink_to(target, target_is_directory=True)
        with self.assertRaises(ValueError):
            save_plan(plan("a", files=["x"]), self.root)
        self.assertEqual(list(target.iterdir()), [])
