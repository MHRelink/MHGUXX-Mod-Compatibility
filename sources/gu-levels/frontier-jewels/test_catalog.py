"""Synthetic checks. No local client or mod asset files required."""
import sys
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

sys.dont_write_bytecode = True
import catalog
import frontier


class CatalogTests(unittest.TestCase):
    def test_destinations_come_from_item_subtype(self):
        item = dict(item_id=70, param_id=2, icon_index=43, name="示例珠", description="")
        for kind, codes in (("hunter", [0]), ("cuff", [1, 2, 8, 9, 11]),
                            ("palico", [3, 4]), ("tower", [5, 6, 7, 10])):
            for k in codes:
                with self.subTest(subtype=k):
                    self.assertEqual(frontier.classify(dict(item, subtype=k), {"family_17": 0})[0], kind)
        self.assertEqual(frontier.TARGETS["cuff"][1:], ("hunter", "hunter_cuff"))
        self.assertEqual(frontier.TARGETS["palico"][1:], ("palico", "palico_extension"))
        with self.assertRaises(ValueError):
            frontier.classify(dict(item, subtype=12), {})

    def test_candidates_and_placeholders(self):
        item = dict(item_id=200, param_id=0, icon_index=0, subtype=0, name="示例珠")
        self.assertTrue(frontier.candidate(item))
        self.assertEqual(frontier.classify(item, {})[0], "unbound")
        self.assertEqual(frontier.classify(dict(item, icon_index=43), {})[0], "related")
        self.assertEqual(frontier.classify(dict(item, param_id=1, name="C8"), {})[0], "excluded")
        self.assertEqual(frontier.classify(dict(item, param_id=1, name="測試硬幣"), {})[0], "excluded")
        self.assertTrue(frontier.candidate(dict(item, name="测试", param_id=1)))

    def test_all_slots_and_shared_parameters_survive(self):
        buf = bytearray(80)
        buf[28:36] = bytes((1, 255, 2, 128, 3, 127, 4, 3))
        fake = SimpleNamespace(raw=buf, count=lambda key: 4, table=lambda key, n: 0,
                               u16=lambda p: 0, u32=lambda p: 0)
        rows = [dict(item_id=i, param_id=idx, subtype=0, flag_30=0) for i, idx in enumerate([0, 1, 1, 2])]
        params = frontier.read_params(fake, rows)
        self.assertEqual(params[0]["item_ids"], [])
        self.assertEqual(params[1]["item_ids"], [1, 2])
        self.assertEqual(params[1]["slots"], 0)
        self.assertEqual(params[1]["pairs"], [(1, -1), (2, -128), (3, 127), (4, 3)])
        self.assertEqual(params[3]["item_ids"], [])
        rows[0]["param_id"] = 4
        with self.assertRaises(ValueError):
            frontier.read_params(fake, rows)

    def test_disjoint_skill_names_and_zenith(self):
        skills = dict(hunter=[{}, dict(name="H", thresholds=[])], palico=[{}, dict(name="P")],
                      zenith=[{}, dict(name="Z")])
        param = dict(pairs=[(1, -4), (0, 0)], zenith_id=0, param_id=1)
        for kind, name in (("hunter", "H"), ("cuff", "H"), ("palico", "P")):
            effects, bonus = frontier.decode_effects(param, kind, skills)
            self.assertEqual((effects[0]["name"], effects[0]["points"], bonus), (name, -4, None))
        z = dict(param, pairs=[(0, 0)], zenith_id=1)
        self.assertEqual(frontier.decode_effects(z, "cuff", skills), ([], {"name": "Z"}))
        self.assertEqual(frontier.decode_effects(param, "tower", skills), ([], None))
        for bad in (dict(param, pairs=[(2, 1)]), dict(param, zenith_id=99)):
            with self.assertRaises(ValueError):
                frontier.decode_effects(bad, "hunter", skills)

    def test_planning_keeps_original_values_separate(self):
        row = dict(item_id=9, name_cn="A", kind="cuff", source_slots=0, notes=[], skills=[], zenith=None)
        fields = dict(zip(catalog.PLAN_FIELDS, catalog.plan_line(row), strict=True))
        self.assertEqual(fields["原孔数"], 0)
        self.assertTrue(all(fields[k] == "" for k in catalog.PLAN_FIELDS[6:]))
        self.assertNotEqual(fields["目标"], frontier.TARGETS["palico"][0])

    def test_pick_preserves_identity_and_rejects_mixed_targets(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            rows = [dict(item_id=i, name="A", kind="palico", destination="palico_extension",
                         skills=[dict(domain="palico")]) for i in (7, 8)]
            catalog.write_json(folder / "palico.json", rows)
            picked = catalog.selection(folder, "palico", [8, 7])
            self.assertEqual([v["source"]["item_id"] for v in picked], [8, 7])
            for k in ("recipe", "cost", "item_id", "slots", "skills"):
                self.assertIsNone(picked[0]["target"][k])
            for ids in ([7, 7], [], [9], [7, 9]):
                with self.assertRaises(ValueError):
                    catalog.selection(folder, "palico", ids)
            rows[0]["skills"][0]["domain"] = "hunter"
            catalog.write_json(folder / "palico.json", rows)
            with self.assertRaises(ValueError):
                catalog.selection(folder, "palico", [7])

    def test_private_library_changes_are_detected(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            catalog.write_json(folder / "palico.json", [])
            catalog.write_json(folder / "manifest.json", dict(schema=1, files=catalog.inventory(folder)))
            catalog.check_library(folder)
            catalog.write_json(folder / "palico.json", [1])
            with self.assertRaises(ValueError):
                catalog.check_library(folder)


if __name__ == "__main__":
    unittest.main()
