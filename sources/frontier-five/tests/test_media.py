"""Regression tests for the paired, read-only trace comparison."""

from pathlib import Path
from tempfile import TemporaryDirectory
import csv
import unittest
from check_media import choices, compare, HEADING

ORIGINAL = "loaded tonfa.nro at 03630000 size 00093000 syms 13"
RELINK = "[rm:frontier-five] frontier-five: 8 source controllers bound, 36 requests at 36 sites"
ACTION = r"sample cmd=16 action=32768 clip=3348 take=20 frame=0.00 name=player\mot\frontier_tf\4"
PEL = r"trace PEL effect\frontier_tf\particles/18 action=32768 clip=3348 frame=24.000"
DRAWN = r"PEL drawn effect\frontier_tf\m175"
VOICE = r"trace SFX sound\se\pl\frontier_tf\voice_f/4131 action=32768 clip=3348 frame=27.005"
STOCK = r"trace SFX stock/6021 action=32768 clip=3348 frame=32.008"
FREED = "PEL freed 18"
DONE = "[exit] code 0 (closed normally)"


class TraceComparison(unittest.TestCase):
    def setUp(self):
        storage = TemporaryDirectory()
        self.addCleanup(storage.cleanup)
        root = Path(storage.name)
        table = root / "options.csv"
        with table.open("x", encoding="utf-8-sig", newline="") as f:
            out = csv.writer(f)
            out.writerow("style name clip frame bank options silent total".split())
            out.writerow([17, "tonfa", 1420, 28, 2, "35×3 255×1", 1, 4])
            out.writerow([17, "tonfa", 1420, 32, 2, "36×2 37×1", 0, 3])
        self.options = choices(table)
        self.logs = [root / name / "test.log" for name in ("original", "relink")]
        for path, header in zip(self.logs, (ORIGINAL, RELINK), strict=True):
            path.parent.mkdir()
            path.with_name("test.ctl").write_text("depart 1009\nX 6 10\nshot end\nsdlquit\n")
            path.write_text(
                "\n".join([header, ACTION, PEL, DRAWN, VOICE, STOCK, FREED, DONE]), encoding="utf-8"
            )

    def result(self):
        return dict(zip(HEADING, compare(17, *self.logs, self.options), strict=True))

    def change(self, old, new):
        path = self.logs[1]
        text = path.read_text(encoding="utf-8")
        self.assertIn(old, text)
        path.write_text(text.replace(old, new), encoding="utf-8")

    def reject(self, replacements):
        p = self.logs[1]
        data = p.read_bytes()
        for old, new in replacements:
            with self.subTest(old=old, new=new):
                self.change(old, new)
                with self.assertRaises(ValueError):
                    self.result()
                p.write_bytes(data)

    def test_matching_and_original_silence(self):
        self.assertEqual(self.result()["新版多选语音"], 1)
        self.change(VOICE, "")
        self.change("24.000", "24.033")
        got = self.result()
        self.assertEqual(got["原包多选语音"], 1)
        self.assertEqual(got["新版多选语音"], 0)
        self.assertEqual(got["相同固定请求数"], 2)
        self.assertEqual(got["固定请求最大采样帧差"], "0.033")

    def test_voice_requires_clip_bank_frame_and_silent_choice(self):
        self.reject(
            [
                (VOICE, VOICE.replace(a, b))
                for a, b in (
                    ("4131", "4137"),
                    ("3348", "3347"),
                    ("27.005", "29.005"),
                    ("frontier_tf", "frontier_ms"),
                    ("voice_f", "weapon"),
                )
            ]
        )
        self.assertNotIn((17, 1420, 32), self.options)
        self.change(VOICE, VOICE.replace("4131", "4132").replace("27.005", "32.008"))
        with self.assertRaises(ValueError):
            self.result()

    def test_sound_order_and_effect_identity(self):
        self.reject(
            [
                (STOCK, ""),
                (STOCK, STOCK.replace("6021", "6022")),
                (PEL, PEL.replace("/18 ", "/19 ")),
                (DRAWN, ""),
                (FREED, ""),
                (FREED, FREED + "\n" + FREED),
                (PEL, PEL.replace("frontier_tf", "frontier_ms")),
                (STOCK, STOCK.replace("3348", "3347")),
            ]
        )
        self.change(STOCK, "")
        self.change(PEL, STOCK + "\n" + PEL)
        with self.assertRaises(ValueError):
            self.result()

    def test_motion_and_cursor_drift(self):
        self.reject(
            [
                ("24.000", "24.101"),
                ("frame=0.00 name", "frame=0.10 name"),
                ("take=20", "take=21"),
                (ACTION, ACTION.replace("32768", "32769")),
            ]
        )

    def test_same_source_or_bad_log(self):
        self.reject(
            [
                (RELINK, ORIGINAL),
                (DONE, ""),
                (DONE, "FATAL\n" + DONE),
                ("frame=24.000", "frame=bad"),
                (DONE, "PEL invalid\n" + DONE),
            ]
        )
        with self.assertRaises(ValueError):
            compare(17, self.logs[1], self.logs[0], self.options)
        with self.assertRaises(ValueError):
            compare(16, *self.logs, self.options)

    def test_plan_must_be_available_and_equal(self):
        path = self.logs[1].with_name("test.ctl")
        path.write_text("depart 1009\nX 6 11\n")
        with self.assertRaises(ValueError):
            self.result()
        for path in self.logs:
            path.with_name("test.ctl").unlink()
        with self.assertRaises(ValueError):
            self.result()


if __name__ == "__main__":
    unittest.main(verbosity=2)
