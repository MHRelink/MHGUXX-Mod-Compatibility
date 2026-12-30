import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from guard import check_retirement, review_retirements


class Retirement(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.folder = self.root / "retired" / "example"
        self.folder.mkdir(parents=True)
        self.original = dict(id="example", version="1.0", owner="author")
        self.request = dict(self.original, pr=12, reason="Development ended")
        self.event = dict(number=12, pull_request=dict(user=dict(login="Author")))
        self.pairs = [dict(versions={"example": "1.0", "b": "2"}), dict(versions={"c": "1", "b": "2"})]
        self.known = [dict(key="id|example@1.0|b@2|item:1")]
        self.write("mod.json", self.original)
        self.write("retirement.json", self.request)
        self.write("exclusive.json", self.pairs[:1])
        self.write("known.json", self.known)
        (self.folder / "hooks.csv").write_text("header\n", encoding="utf8")

    def write(self, name, obj):
        (self.folder / name).write_text(json.dumps(obj), encoding="utf8")

    def check(self):
        check_retirement(self.folder, self.original, "header\n", self.pairs, self.known, self.event)

    def test_owner_and_exact_history(self):
        self.check()

    def test_wrong_author(self):
        self.event["pull_request"]["user"]["login"] = "unrelated"
        with self.assertRaisesRegex(ValueError, "registered owner"):
            self.check()

    def test_wrong_request(self):
        for field, value in (("owner", "other"), ("id", "other"), ("pr", 13),
                             ("version", "1.1"), ("reason", " ")):
            with self.subTest(field=field), self.assertRaises(ValueError):
                self.write("retirement.json", dict(self.request, **{field: value}))
                self.check()

    def test_changed_evidence(self):
        for name, replacement in (("mod.json", {}), ("hooks.csv", ""), ("known.json", []),
                                  ("exclusive.json", []), ("exclusive.json", self.pairs)):
            path = self.folder / name
            data = path.read_bytes()
            with self.subTest(name=name), self.assertRaises(ValueError):
                self.write(name, replacement)
                self.check()
            path.write_bytes(data)

    def test_unrecorded_removal_and_unrelated_archive(self):
        with patch("guard.ROOT", self.root):
            for missing in ([], ["other"]):
                with self.assertRaisesRegex(ValueError, "folders"):
                    review_retirements(lambda *args: "", "base", set(), missing, [], [])

    def test_archive_preserved_and_id_reserved(self):
        def git(*args):
            return "example" if args[0] == "ls-tree" else "retired/example/hooks.csv"
        with patch("guard.ROOT", self.root):
            for active in (set(), {"EXAMPLE"}):
                with self.assertRaises(ValueError):
                    review_retirements(git, "base", active, [], [], [])
