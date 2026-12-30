import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from compat import args_for, check_install, profile, run
from register import draft
from registry import MODULE_ID


class Manifests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.home = Path(temp.name)
        self.order = self.home / "enabled.txt"

    def add(self, name, extra=""):
        folder = self.home / name
        folder.mkdir(exist_ok=True)
        (folder / "mod.ini").write_text(
            f"[mod]\nid={name}\nversion=1.0.14 ; current\ngame=1.4.0\nlua=main.lua\n{extra}",
            encoding="utf-8-sig",
        )
        return folder

    def preview(self):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(run(["--diff-installed", str(self.home), "--json"]), 0)
        return json.loads(out.getvalue())["modules"]

    def test_drop_ins_explicit_ids_and_disabled_precedence(self):
        for name in ("qtan", "_new", "-other", ".listed", ".hidden", "shared"):
            self.add(name)
        self.assertEqual(profile(self.order)[0], ["-other", "_new", "qtan"])
        self.order.write_text(".listed ; first\n.\n..\nstale\n# off: _new\n_new\n", encoding="utf8")
        enabled = [".listed", "-other", "qtan"]
        self.assertEqual(profile(self.order)[0], enabled)
        self.assertEqual([m["id"] for m in self.preview()], enabled)
        with self.assertRaisesRegex(ValueError, r"unknown modules: .*'-other'.*'\.listed'"):
            run(["--installed", str(self.home)])
        self.order.write_text("# off: -other\n", encoding="utf8")
        with self.assertRaisesRegex(ValueError, "_new"):
            run(["--enabled", str(self.order)])
        self.order.write_text("# off: -other\n# off: _new\n# off: .listed\n.listed\n", encoding="utf8")
        with redirect_stdout(io.StringIO()):
            self.assertEqual(run(["--installed", str(self.home)]), 0)

    def test_only_explicit_directory(self):
        self.add(".listed")
        self.assertEqual(profile(self.order, self.home)[0], [])
        self.order.write_text(".listed\n", encoding="utf8")
        self.assertEqual(profile(self.order, self.home)[0], [".listed"])
        with self.assertRaisesRegex(ValueError, r"unknown modules: .*\.listed"):
            run(["--installed", str(self.home)])

    def test_runtime_ids_in_registration_and_selection(self):
        for ident in ("-other", "_new", ".listed", "a" * 48):
            with self.subTest(ident=ident):
                meta, _ = draft(self.add(ident), "team", "author")
                check_install(self.home, {ident: meta})
        for ident in ("", ".", "..", "a" * 49, "../a", "dir\\a", "bad id", "foo:bar"):
            self.assertIsNone(MODULE_ID.fullmatch(ident))
        self.assertEqual(args_for(["--mods=-other", "--mods", "qtan"]).mods, ["-other", "qtan"])

    def test_lua_defaults_shared_by_all_readers(self):
        folder = self.add("qtan", "[dependencies]\n_Base=*\n[conflicts]\nOtherCase=*\n")
        meta, _ = draft(folder, "team", "author")
        self.assertEqual((meta["kind"], meta["api"]), ("lua", 1))
        self.assertEqual((meta["requires"], meta["conflicts"]), (["_Base"], ["OtherCase"]))
        self.assertEqual(self.preview()[0]["changes"], {})
        with redirect_stdout(io.StringIO()):
            self.assertEqual(run(["--installed", str(self.home)]), 0)

    def test_explicit_invalid_or_changed_fields_never_default(self):
        for extra in ("kind=wasm", "kind=", "api=2", "api=", "api=1\napi=2", "kind=lua\nkind=wasm"):
            with self.subTest(extra=extra), self.assertRaises(ValueError):
                self.add("qtan", extra)
                run(["--installed", str(self.home)])
