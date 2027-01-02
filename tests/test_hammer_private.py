"""Tiny local GU containers with no game data."""
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from compat import run
from hammer import build as hammer


def varint(value):
    out = bytearray()
    while value > 127:
        out.append((value & 127) | 128)
        value >>= 7
    return out + bytes([value])


def example(folder, *, extra=(), count=69, ref=8000, last=42, bad=False, version="2.2.1"):
    (folder / "mod.ini").write_text(
        f"[mod]\nid = frontier-five\nversion = {version}\ngame = 1.4.0\nkind = wasm\napi = 1\nwasm = mod.wasm\n")
    batch = {"icons": [], "styles": [{"weapon": 2, "id": 51002, "motion_banks": [hammer.INTEGRATED],
             "moves": [{"id": k, "motion": ref+k % 15, "end": last} for k in range(30)]}]}
    text = json.dumps(batch).encode() + b"\0"
    payload = b"\1\0\x41\0\x0b" + varint(len(text)) + text
    (folder / "mod.wasm").write_bytes(b"\0asm\1\0\0\0\x0b" + varint(len(payload)) + payload)
    data = bytearray(8 + 4 * 256)
    struct.pack_into("<4sHH", data, 0, b"LMT\0", 67, 256)
    for i in range(count):
        off = len(data)
        struct.pack_into("<I", data, 8+4*i, off)
        data += struct.pack("<III52x36x", 0 if bad and i == 60 else off+64, 1, 60)
    names = [hammer.INTEGRATED, *extra]
    arc = bytearray(12 + 80 * len(names))
    struct.pack_into("<4sHH", arc, 0, b"ARC\0", 17, len(names))
    packed = zlib.compress(data)
    for i, name in enumerate(names):
        struct.pack_into("<64s4I", arc, 12 + 80*i, name.encode(), 0x76820d81,
                         len(packed), len(data) | 0x40000000, len(arc))
        arc.extend(packed)
    (folder / hammer.ARC).parent.mkdir(parents=True, exist_ok=True)
    (folder / hammer.ARC).write_bytes(arc)


class HammerPrivate(unittest.TestCase):
    def test_installed_pair_uses_relink_manifest_rules_in_both_orders(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            frontier = root / "frontier-five"
            rise = root / "rise-hammer"
            frontier.mkdir()
            rise.mkdir()
            example(frontier, version="v2.2.1 ; current")
            (rise / "mod.ini").write_text(
                "[mod]\nid=rise-hammer\nversion=0.8.9\nkind=native\ngame=1.4.0\napi=1\n")
            ids = [frontier.name, rise.name]
            for order in (ids, ids[::-1]):
                (root / "enabled.txt").write_text("\n".join(order))
                with self.subTest(order=order), redirect_stdout(io.StringIO()) as out:
                    self.assertEqual(run(["--installed", temp, "--patched", "--json"]), 0)
                    report = json.loads(out.getvalue())
                    self.assertEqual(report["modules"], order)
                    self.assertEqual(report["overlays"], ["hammer-private"])
                    self.assertEqual(report["blocks"], 0)
                    self.assertTrue(any(f["rule"] == "arc" and f["level"] == "review"
                                        for f in report["findings"]))
            example(frontier, extra=[hammer.W02])
            with self.assertRaisesRegex(ValueError, "private LMT"):
                run(["--installed", temp, "--patched"])

    def test_integrated(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            example(folder)
            hammer.verify_integrated(folder)
            with self.assertRaises(ValueError):
                hammer.build(folder, folder.parent / "unused", folder, folder, folder)

    def test_exact_version_and_legacy_integrated_releases(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            for version in ("2.0.1", "2.2.0"):
                with self.subTest(version=version):
                    example(folder, version=version)
                    hammer.verify_integrated(folder, version)
                    with self.assertRaises(ValueError):
                        hammer.verify_integrated(folder, "2.2.1")
            example(folder, version="2.2.2")
            with self.assertRaises(ValueError):
                hammer.verify_integrated(folder, "2.2.2")

    def test_no_other_shared_motion_or_hit_shapes(self):
        with tempfile.TemporaryDirectory() as temp:
            for other in [hammer.W02, hammer.HIT, hammer.PRIVATE, hammer.INTEGRATED]:
                with self.subTest(entry=other):
                    example(Path(temp), extra=[other.upper().replace("\\", "/")])
                    with self.assertRaises(ValueError):
                        hammer.verify_integrated(Path(temp))

    def test_missing_slots_invalid_tracks_and_wrong_release(self):
        with tempfile.TemporaryDirectory() as temp:
            for kwargs in [dict(count=68), dict(count=70), dict(ref=5000), dict(ref=8070),
                           dict(last=60), dict(bad=True), dict(version="1.2.0")]:
                with self.subTest(**kwargs):
                    example(Path(temp), **kwargs)
                    with self.assertRaises(ValueError):
                        hammer.verify_integrated(Path(temp))
