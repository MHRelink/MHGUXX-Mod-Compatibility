import io
import json
import os
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from registry import registry, save, write_hooks
from sources import projects
from team import impact, main


class TeamWorkflow(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = root = Path(tmp.name)
        release = root / "mods/live"
        release.mkdir(parents=True)
        save(release / "mod.json", {
            "schema": 1, "id": "live", "owner": "original", "name": "live", "version": "1",
            "kind": "lua", "group": "team", "game": "1.4.0", "api": 1,
            "evidence": dict.fromkeys(("hooks", "resources", "content"), "fixture"),
            "claims": [{"type": "item", "first": 10}], "files": [], "archives": {},
        })
        write_hooks(release / "hooks.csv", [])
        (root / "catalog").mkdir()
        save(root / "catalog/monster-ports.json", {})
        self.code = root / "curated"
        (self.code / "src").mkdir(parents=True)
        (self.code / "src/init.lua").write_text("return {}\n", encoding="utf8")
        (self.code / "BUILD.md").write_text("使用 Lua / Load Lua", encoding="utf8")
        self.local = ["--from", str(self.code), "--entry", "src/init.lua", "--build", "BUILD.md",
                      "--author", "creator", "--permission", "Author permits publication and team edits"]
        self.link = ["--repo", "example/mods", "--visibility", "private", "--entry", "src/main.rs",
                     "--build", "docs/BUILD.md"]
        self.reserve = ["reserve", "future", "--owner", "dev", "--purpose", "开发测试"]

    def invoke(self, *args, code=0):
        stdout, stderr = io.StringIO(), io.StringIO()
        with redirect_stdout(stdout), redirect_stderr(stderr):
            status = main([*args, "--json"], self.root)
        self.assertEqual(status, code, stdout.getvalue() + stderr.getvalue())
        if code == 2:
            self.assertTrue(stderr.getvalue().strip())
            return stderr.getvalue()
        return json.loads(stdout.getvalue())

    def test_preview_create_and_check_do_not_publish(self):
        release = registry(self.root)
        flags = ["--claim", "equipment:7:2-3", "--claim", "item:11", "--arc", "a.arc#x",
                 "--arc", "a.arc#y", "--bank", "player/mot/b", "--file", "one.tex",
                 "--hook", "0x24,hook,before,8,,r1|r2"]
        preview = self.invoke(*self.reserve, *flags, "--dry-run")
        self.assertNotIn("created", preview)
        self.assertFalse((self.root / "reservations").exists())
        self.assertEqual(self.invoke(*self.reserve, "--claim", "item:10", code=1)["findings"][0]["rule"], "id")
        self.assertFalse((self.root / "reservations").exists())
        self.invoke(*self.reserve, *flags)
        self.invoke(*self.reserve, "--claim", "item:99", code=2)
        row = self.invoke("list", "future")["modules"][0]
        self.assertNotIn("version", row)
        self.assertEqual(row["plan"]["archives"], {"a.arc": ["x", "y"]})
        self.assertEqual(row["plan"]["hooks"][0]["priority"], 8)
        self.assertEqual(self.invoke("check")["plans"], 1)
        self.assertEqual(registry(self.root), release)
        plan = row["plan"]
        plan["claims"].append({"type": "item", "first": 10})
        save(self.root / "reservations/future.json", plan)
        self.invoke("check", code=1)

    def test_source_preview_matches_import_without_staging(self):
        for ident, group, flags in [
            ("helpers", "shared", ["--shared", *self.local]),
            ("live", "sources", [*self.local, "--uses", "helpers"]),
        ]:
            with patch("sources.tempfile.TemporaryDirectory") as stage:
                preview = self.invoke("source", ident, *flags, "--dry-run")
                stage.assert_not_called()
            self.assertFalse((self.root / group).exists())
            self.assertNotIn("created", preview)
            self.assertNotIn(str(self.code), str(preview))
            self.assertNotIn("return {}", str(preview))
            created = self.invoke("source", ident, *flags)["created"]
            self.assertEqual(preview["target"], created)
            target = self.root / created
            self.assertEqual(preview["record"], json.loads((target / "source.json").read_text("utf8")))
            written = [p.relative_to(self.root).as_posix() for p in target.rglob("*") if p.is_file()]
            self.assertEqual(preview["files"], sorted(written))
            self.invoke("source", ident, *flags, "--dry-run", code=2)

    def test_source_preview_validates_ownership_files_and_links(self):
        self.invoke("source", "future", *self.link, "--dry-run", code=2)
        self.invoke("source", "live", *self.local, "--uses", "absent", "--dry-run", code=2)
        self.invoke("source", "live", *self.local[:-2], "--dry-run", code=2)
        (self.code / "compatibility.json").write_text("{}", encoding="utf8")
        self.invoke("source", "live", *self.local, "--dry-run", code=2)
        self.invoke("source", "live", *self.link, "--ref", "../bad", "--dry-run", code=2)
        preview = self.invoke("source", "live", *self.link, "--ref", "v1", "--dry-run")
        self.assertEqual(preview["files"], ["sources/live/source.json"])
        self.assertEqual(preview["record"]["visibility"], "private")
        self.assertEqual(preview["record"]["ref"], "v1")
        self.assertFalse((self.root / "sources").exists())

    def test_shared_code_and_cross_author_edits(self):
        self.invoke("source", "live", *self.local, "--uses", "helpers", code=2)
        self.invoke("source", "helpers", "--shared", *self.local)
        self.invoke("source", "live", *self.local, "--uses", "helpers")
        path = self.root / "sources/live/src/init.lua"
        path.write_text("return {updated=true}", encoding="utf8")
        self.invoke("source", "live", *self.local, code=2)
        self.assertIn("updated=true", path.read_text("utf8"))
        row = self.invoke("list", "live")["modules"][0]
        self.assertEqual((row["authors"], row["owner"]), (["creator"], "original"))
        self.assertEqual(row["source"], "sources/live/src/init.lua")
        self.assertEqual(row["build"], "sources/live/BUILD.md")
        with patch("team.changed_paths", return_value=["shared/helpers/src/init.lua"]):
            result = self.invoke("check", "--base", "a" * 40)
        self.assertEqual(result["impact"]["unchanged_declarations"], ["live"])
        self.assertEqual(impact(["sources/live/src/init.lua", "mods/live/hooks.csv"],
                                projects({"live"}, self.root))["unchanged_declarations"], [])
        path.unlink()
        self.invoke("check", code=2)

    def test_private_pointer_new_project_to_release(self):
        self.invoke("source", "future", *self.link, code=2)
        self.invoke(*self.reserve, "--file", "new.tex")
        self.invoke("source", "future", *self.link, "--ref", "work/next")
        row = self.invoke("list", "future")["modules"][0]
        self.assertEqual(row["source"], "https://github.com/example/mods/blob/work/next/src/main.rs")
        self.assertEqual(row["visibility"], "private")
        self.assertEqual([p.name for p in (self.root / "sources/future").iterdir()], ["source.json"])
        (self.root / "reservations/future.json").unlink()
        self.invoke("check", code=2)
        m = registry(self.root)["live"]
        del m["hooks"]
        m.update(id="future", claims=[], files=["new.tex"])
        target = self.root / "mods/future"
        target.mkdir()
        save(target / "mod.json", m)
        write_hooks(target / "hooks.csv", [])
        self.assertEqual(self.invoke("check")["sources"], 1)
        (self.root / "sources/future/extra.rs").touch()
        self.invoke("check", code=2)

    def test_project_build_inputs(self):
        config = self.code / ".cargo"
        config.mkdir()
        (config / "config.toml").write_text("[build]", encoding="utf8")
        (self.code / "exported.txt").write_text("entry", encoding="utf8")
        self.invoke("source", "live", *self.local)
        self.invoke("check")
        for name in ["credentials.toml", "settings.json"]:
            (self.root / "sources/live/.cargo" / name).touch()
            self.invoke("check", code=2)
            (self.root / "sources/live/.cargo" / name).unlink()

    def test_no_accidental_import(self):
        self.invoke("source", "live", *self.local[:-2], code=2)
        self.invoke("source", "live", *self.local, "--permission", r"见 C:\Users\author\grant.md", code=2)
        self.invoke("source", "live", *self.local, "--author", "/home/someone", code=2)
        self.invoke("source", "live", *self.local, "--entry", "../src/init.lua", code=2)
        self.invoke("source", "live", *self.link, "--repo", "https://github.com/user/repo", code=2)
        self.invoke("source", "live", *self.link, "--ref", "../hidden", code=2)
        self.invoke("source", "live", *self.link, "--entry", r"D:\private\file", code=2)
        for name, data in (("assets.arc", b"game"), ("binary.rs", b"\0"), ("file.c", b"\xff"),
                           ("user.md", b"C:\\Users\\dev"), ("compatibility.json", b"{}"), ("review.json", b"{}"),
                           ("private.md", b"-----BEGIN PRIVATE KEY-----")):
            with self.subTest(name=name):
                file = self.code / name
                file.write_bytes(data)
                self.invoke("source", "live", *self.local, code=2)
                file.unlink()
        os.link(self.root / "mods/live/mod.json", self.code / "linked.json")
        self.invoke("source", "live", *self.local, code=2)
        self.assertFalse((self.root / "sources").exists())

    def test_invalid_cli_reservations(self):
        for flag, spec in [("--claim", "item:foo"), ("--arc", "name"), ("--hook", "0x24")]:
            self.invoke(*self.reserve, flag, spec, code=2)
        self.invoke("list", "unknown", code=2)
        self.invoke(*self.reserve, "--claim", "quest:12", "--purpose", "参考 /Users/dev/code", code=2)
        self.invoke("check", "--base", "invalid", code=2)
        self.assertFalse((self.root / "reservations").exists())

    def test_port_runtime_owns_source_not_variant(self):
        port = dict(runtime="paired", claims=[], files=[], hooks=[])
        save(self.root / "catalog/monster-ports.json", {"paired": port, "variant": port})
        self.invoke("source", "variant", *self.link, code=2)
        self.invoke("source", "paired", *self.link)
        self.assertEqual(self.invoke("check")["ports_only"], 1)
        self.assertEqual(self.invoke("list", "paired")["modules"][0]["version"], "reserved")

    def test_failed_import_is_retryable_and_manual_metadata_is_checked(self):
        with patch("sources.save", side_effect=OSError("write failed")):
            self.invoke("source", "live", *self.local, code=2)
        self.assertNotIn("source", self.invoke("list", "live")["modules"][0])
        self.invoke("source", "live", *self.local)
        path = self.root / "sources/live/source.json"
        record = json.loads(path.read_text("utf8"))
        record["permission"] = "see /home/dev/grant.txt"
        save(path, record)
        self.invoke("check", code=2)

    def test_plan_new_release_increment_and_source_are_independent(self):
        new = self.invoke("plan", "future")
        self.assertIsNone(new["release"])
        self.assertIsNone(new["reservation"])
        self.assertIsNone(new["source"])
        self.assertFalse((self.root / "reservations").exists())
        self.assertFalse((self.root / "sources").exists())
        self.invoke(*self.reserve, "--file", "a.arc")
        self.invoke("source", "future", *self.link)
        future = self.invoke("plan", "future")
        self.assertIsNone(future["release"])
        self.assertEqual(future["reservation"]["owner"], "dev")
        self.assertEqual(future["source"]["visibility"], "private")
        self.assertIn("/blob/main/src/main.rs", future["source"]["entry"])
        self.assertIsNone(self.invoke("plan", "live")["source"])
        self.invoke("reserve", "live", "--owner", "dev", "--purpose", "extra", "--file", "a.arc")
        self.invoke("source", "helpers", "--shared", *self.local)
        self.invoke("source", "live", *self.local, "--uses", "helpers")
        live = self.invoke("plan", "live")
        self.assertEqual(live["release"]["version"], "1")
        self.assertEqual(live["reservation"]["path"], "reservations/live.json")
        self.assertEqual(live["source"]["build"], "sources/live/BUILD.md")
        self.assertEqual(live["related"], {"future": ["plan:review:arc"]})
        library = self.invoke("plan", "helpers")
        self.assertEqual(library["shared_library"]["consumers"], ["live"])

    def test_plan_exact_runtime_id_and_retired_ownership(self):
        (self.root / "retired/old").mkdir(parents=True)
        for name in ("old", "OLD", "LIVE", "..", "../oops", ""):
            self.invoke("plan", name, code=2)
        port = dict(runtime="paired", claims=[], files=[], hooks=[])
        snapshot = self.root / "catalog/monster-ports.json"
        save(snapshot, {"paired": dict(port, state="retired", quest_maps={}, map_file_count=0),
                        "variant": port})
        self.assertIn("paired", self.invoke("plan", "variant", code=2))
        summary = self.invoke("plan", "paired")
        self.assertIsNone(summary["release"])
        self.assertEqual(summary["ports"], {"paired": "retired", "variant": "active"})
        save(snapshot, {"paired": dict(port, state="retired", quest_maps={}, map_file_count=0)})
        self.assertIn("retired", self.invoke("plan", "paired", code=2))

    def test_plan_reports_release_blockers_and_dependency_direction(self):
        meta = json.loads((self.root / "mods/live/mod.json").read_text("utf8"))
        target = self.root / "mods/other"
        target.mkdir()
        save(target / "mod.json", dict(meta, id="other", requires=["live"]))
        write_hooks(target / "hooks.csv", [])
        self.assertEqual(self.invoke("plan", "live")["related"], {"other": ["block:id", "dependent"]})
        self.assertEqual(self.invoke("plan", "other")["related"], {"live": ["block:id", "requires"]})
        output = io.StringIO()
        with redirect_stdout(output):
            self.assertEqual(main(["plan", "live"], self.root), 0)
        self.assertIn("block:id", output.getvalue())
