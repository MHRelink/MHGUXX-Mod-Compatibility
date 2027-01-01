"""Offline regression tests for the two standalone WAT builds. No game files required."""

import configparser
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
import build


class SourceTests(unittest.TestCase):
    def test_standalone_variants(self):
        self.assertEqual(set(build.VARIANTS), {"points-free", "levels-free"})
        for variant, label in (("points-free", "点数制"), ("levels-free", "等级制")):
            with self.subTest(variant=variant):
                ini = configparser.ConfigParser()
                ini.read(build.ROOT / variant / "mod.ini", encoding="utf-8")
                mod = ini["mod"]
                self.assertEqual((mod["id"], mod["version"], mod["wasm"]),
                                 ("gu-levels", "0.9.28", "points.wasm"))
                self.assertIn("独立｜" + label + "-允许免素材", mod["name"])
                wat = build.assemble_source(variant)
                functions = re.findall(r"^  \(func \$(\S+)", wat, re.M)
                self.assertEqual(len(functions), 204)
                self.assertEqual(len(set(functions)), len(functions))
                exports = set(re.findall(r'\(export "([^"]+)" \(func', wat))
                self.assertEqual(len(exports), 88)
                self.assertTrue({"rmod_init", "registry", "weapon_order", "weapon_spend",
                                 "weapon_balance", "craft", "save_state"} <= exports)
                self.assertTrue(exports <= set(functions))

    def test_unsigned_lengths(self):
        for value in (0, 1, 127, 128, 16383, 16384, 2**32 - 1):
            data = build.uleb(value)
            self.assertEqual(build.read_size(data, 0), (value, len(data)))
        for bad in (b"\x80", b"\xff\xff\xff\xff\x10", b"\x80" * 5):
            with self.assertRaises(ValueError):
                build.read_size(bad, 0)

    def test_signed_and_unsigned_extension(self):
        self.assertEqual(build.pad_body(b"\x01\x7f", [[0, 1, 0], [1, 2, 127]]),
                         b"\x81\x00\xff\xff\x7f")
        for bad in ([[0, 0, 0]], [[0, 1, 1]], [[1, 1, 0]], [[0, 2, 0], [0, 2, 0]]):
            with self.assertRaises(ValueError):
                build.pad_body(b"\x01", bad)

    def test_bad_layout_and_truncated_body(self):
        wasm = b"\0asm\1\0\0\0\x0a\x04\x01\x02\x00\x0b"
        self.assertEqual(build.restore_release(wasm, [[]]), wasm)
        for data, layout in ((wasm, []), (wasm[:-1], [[]]), (wasm[:8], [])):
            with self.assertRaises(ValueError):
                build.restore_release(data, layout)

    def test_release_from_text_only(self):
        with tempfile.TemporaryDirectory() as temp:
            out = Path(temp) / "out"
            subprocess.run([sys.executable, "-B", build.ROOT / "build.py", "--out", out], check=True)
            self.assertEqual({p.name for p in out.iterdir() if p.is_dir()}, set(build.VARIANTS))
            for variant, release in build.VARIANTS.items():
                data = (out / variant / "points.wasm").read_bytes()
                self.assertEqual(hashlib.sha256(data).hexdigest(), release["wasm_sha256"])
            self.assertFalse((out / "packages").exists())

    def test_edited_wat_requires_dev_build(self):
        variant = "points-free"
        source = build.assemble_source(variant)
        changed = source.replace("    global.get $stack_pointer", "    nop\n    global.get $stack_pointer", 1)
        self.assertNotEqual(source, changed)
        with tempfile.TemporaryDirectory() as temp, patch.object(build, "assemble_source", return_value=changed):
            with self.assertRaisesRegex(ValueError, "use --dev"):
                build.compile_variant(variant, Path(temp) / "release", dev=False)
            with patch.object(build, "restore_release", side_effect=AssertionError):
                result = build.compile_variant(variant, Path(temp) / "dev", dev=True)
            self.assertNotEqual(hashlib.sha256(result[build.WASM]).hexdigest(),
                                build.VARIANTS[variant]["compact_sha256"])

    def test_resource_list_excludes_module_inputs(self):
        members = json.loads((build.ROOT / "members.json").read_text(encoding="utf-8"))
        self.assertEqual(len(members), len(set(members)))
        assets = set(members) - {build.WASM, build.MANIFEST}
        self.assertEqual(len(assets), 39)
        self.assertFalse(any(n.endswith((".wasm", ".ini")) for n in assets))
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "points-free"
            path.mkdir()
            (path / "example").write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "resources differ"):
                build.read_assets(path.parent, "points-free", ["example"], dev=False)


if __name__ == "__main__":
    unittest.main(verbosity=2)
