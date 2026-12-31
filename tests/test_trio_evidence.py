"""Use synthetic menu members and native placeholders, never game files."""
import hashlib
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "shared/sunbreak-weapons"))
import menu_evidence as menu
import ownership
from review import review


def delta(member, content=b"layout", kind=0x22948394, level=6):
    blob = zlib.compress(content, level)
    return struct.pack("<4sHHI64sIIII", b"ARC\0", 17, 1, 0, member.encode(), kind,
                       len(blob), len(content) | 0x40000000, 92) + blob


class TrioEvidence(unittest.TestCase):
    def test_payload_identity(self):
        a = b"layout" * 500
        self.assertEqual(menu.digest(delta("menu", a, level=1), "menu"),
                         menu.digest(delta("menu", a, level=9), "menu"))
        for data in [delta("other"), delta("menu", kind=2), delta("menu")[:-1],
                     delta("menu") + b"bad", delta("menu", b"x" * (menu.LIMIT + 1))]:
            with self.assertRaises(ValueError):
                menu.digest(data, "menu")

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.stage = Path(temp.name)
        self.pins = {}
        for key, folder in menu.FOLDERS.items():
            source = ROOT / "sources" / key / "relink"
            runtime = self.stage / "runtime_mods" / key
            runtime.mkdir(parents=True)
            ini, = source.glob("01_plugins/**/mod.ini")
            (runtime / "mod.ini").write_bytes(ini.read_bytes())
            for name in ("native_windows_x86_64", "native_android_aarch64"):
                (runtime / menu.read_manifest(ini)["mod"][name]).write_bytes(key.encode())
            self.pins[key] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in runtime.iterdir()}
            self.pins[key]["hooks.csv"] = hashlib.sha256((source / "hooks.csv").read_text("utf8").encode()).hexdigest()
            for lang in menu.LANGS:
                member = ("eng" if lang in ("chS", "chT") else lang) + "/gui/04_lobby/home/item_box/menu_style"
                arc = self.stage / "mods" / folder / f"romfs/nativeNX/{lang}/arc/village/common_{lang}.arc"
                arc.parent.mkdir(parents=True)
                arc.write_bytes(delta(member))
        self.arc = arc
        self.member = member
        self.runtime = runtime

    def test_menu_changed_or_missing(self):
        evidence = menu.inspect(self.stage, review()[0])
        self.arc.write_bytes(delta(self.member, b"changed"))
        self.assertNotEqual(evidence, menu.inspect(self.stage, review()[0]))
        self.assertEqual(sum(x["level"] == "info" and x["rule"] == "arc-entry"
                             for x in review(self.stage)[1]), 19)
        self.arc.unlink()
        with self.assertRaises(FileNotFoundError):
            review(self.stage)

    def test_menu_never_covers_release(self):
        issue = dict(level="block", rule="arc-entry", target="menu",
                     mods=["rise-hh", "rise-hammer"],
                     key="arc-entry|rise-hh@planned|rise-hammer@0.8.9|menu")
        menu.compare([issue], {(key, "menu"): (1, "same") for key in issue["mods"]})
        self.assertEqual(issue["level"], "block")

    def test_exact_build_only(self):
        def writes(stage):
            return [x for x in review(stage)[1] if x["rule"] == "write" and x["level"] == "block"]
        baseline = writes(None)
        self.assertEqual(len(baseline), 13)
        self.assertEqual(writes(self.stage), baseline)
        with patch.object(ownership, "load", return_value=self.pins):
            self.assertFalse(writes(self.stage))
            for ext in ("*.dll", "*.so"):
                path, = self.runtime.glob(ext)
                saved = path.read_bytes()
                path.write_bytes(saved + b"new")
                self.assertEqual(writes(self.stage), baseline)
                path.write_bytes(saved)

    def test_never_scope_unrelated_pairs(self):
        issues = [dict(level="block", rule="write", key="write|rise-ig@planned|rise-hh@planned|other",
                       mods=["rise-ig", "rise-hh"], target="other"),
                  dict(level="block", rule="write", key="write|rise-hh@planned|rise-hammer@0.8.9|x",
                       mods=["rise-hh", "rise-hammer"], target=ownership.MENU)]
        with patch.object(ownership, "load", return_value=self.pins):
            ownership.classify(issues, self.stage)
        self.assertTrue(all(i["level"] == "block" for i in issues))
