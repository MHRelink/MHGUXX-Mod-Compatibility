"""Relink v1 interoperability. All inputs are synthetic and stay in temporary folders."""

import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from copy import deepcopy
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from capture_draft import build, write_candidate
from compat import check_install, run
from observed import read_snapshot
from register import main as register
from registry import Hook, load, registry
from test_observed import fixture


def jewel_capture():
    data = fixture()
    data.update(registrations=[], conflicts=[], claims=[], modules=[
        dict(id="dianshu-rm", version="v3.2.0", state="loaded", order=2, kind="wasm",
             hooks_disabled=False, batch="rejected", accepted_batches=0, batch_rc=2,
             notes_incomplete=False, content=[]),
        dict(id="gu-levels", version="0.9.21", state="loaded", order=1, kind="wasm",
             hooks_disabled=False, batch="registered", accepted_batches=1, batch_rc=0,
             notes_incomplete=False, content=[{"type": "item", "id": 2991}]),
    ])
    return data


def loader_rejection():
    data = jewel_capture()
    # A manifest conflict fails planning, before an order or GU batch exists.
    data["modules"][0] = dict(id="dianshu-rm", version="v3.2.0", state="failed",
                              kind="wasm", batch="none")
    return data


def material_capture():
    data = jewel_capture()
    jewel, monster = data["modules"]
    items = [*range(2991, 3180), 16000, *range(16101, 16132), *range(16201, 16236)]
    jewel.update(batch="registered", accepted_batches=1, batch_rc=0,
                 content=[dict(type="item", id=n) for n in items])
    monster.update(id="anjanath-lab", version="1.1.0", kind="native", native_abi=17,
                   content=[dict(type="item", id=n) for n in range(3180, 3188)])
    return data


class RuntimeCase(unittest.TestCase):
    def setUp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        self.home = Path(d.name)
        self.first = self.home / "a.json"
        self.second = self.home / "b.json"
        self.out = self.home / "draft"

    def write(self, data, path=None):
        (path or self.first).write_text(json.dumps(data), encoding="utf8")

    def cli(self, *args, status=0):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(run([*map(str, args), "--json"]), status)
        return json.loads(out.getvalue())

    def disk(self, name, version, kind="wasm"):
        folder = self.home / name
        folder.mkdir(exist_ok=True)
        (folder / "mod.ini").write_text(
            f"[mod]\nid={name}\nversion={version}\nkind={kind}\ngame=1.4.0\n", encoding="utf8")
        return folder


class Diagnostics(RuntimeCase):
    def test_installed_manifests_do_not_prove_runtime_yield(self):
        self.disk("anjanath-lab", "1.1.0", "native")
        self.disk("dianshu-rm", "3.2.0")
        result = self.cli("--patched", "--installed", self.home, status=1)
        self.assertNotIn("dianshu-yield", result["overlays"])
        self.assertEqual([f["target"] for f in result["findings"] if f["level"] == "block"],
                         ["item:3180-3187"])

    def test_partial_or_conflicting_yield_evidence_cannot_clear_item_risk(self):
        for mode in ("truncated", "rejected", "missing", "swapped", "overlap", "reserved", "host"):
            with self.subTest(mode=mode):
                data = material_capture()
                jewel, monster = data["modules"]
                if mode == "truncated":
                    monster["notes_incomplete"] = True
                elif mode == "rejected":
                    jewel.update(batch="rejected", batch_rc=2)
                elif mode == "missing":
                    monster["content"].pop()
                elif mode == "swapped":
                    jewel["content"][0]["id"] = 9999  # Still 256 distinct IDs.
                elif mode == "overlap":
                    jewel["content"].append(dict(type="item", id=3180))
                elif mode == "reserved":
                    data["claims"].append(dict(owner="dianshu-rm", type="item", id=3180))
                else:
                    data["conflicts"].append(dict(kind="content_claim", owner="dianshu-rm",
                                                  earlier="anjanath-lab", type="item", id=3180))
                self.write(data)
                result = self.cli("--diagnose", self.first, status=int(mode in {"rejected", "overlap", "host"}))
                findings = result["findings"]
                self.assertTrue(any(f["rule"] == "id" and f["level"] == "risk" for f in findings))
                self.assertFalse(any(f["rule"] == "dianshu-yield" for f in findings))
                if mode == "overlap":
                    self.assertTrue(any(f["source"] == "snapshot" and f["level"] == "block"
                                        and f["target"] == "item:3180" for f in findings))

    def test_exclusion_survives_loader_failure_and_either_filter(self):
        self.write(loader_rejection())
        for selection in ([], ["--mods", "gu-levels"], ["--mods", "dianshu-rm"]):
            with self.subTest(selection=selection):
                preview = self.cli("--snapshot", self.first, *selection)
                self.assertEqual(len(preview["catalog_exclusions"]), 1)
                result = self.cli("--diagnose", self.first, *selection, status=1)
                self.assertEqual(result["catalog_exclusions"], preview["catalog_exclusions"])
                blocks = {f["rule"]: f for f in result["findings"] if f["level"] == "block"}
                self.assertEqual(set(blocks), {"exclusive"} if "gu-levels" in selection
                                 else {"exclusive", "load_failed"})
                self.assertEqual(blocks["exclusive"]["mods"], ["dianshu-rm", "gu-levels"])
                self.assertEqual(blocks["exclusive"]["source"], "catalog")
                self.assertIn("dianshu-rm", blocks["exclusive"]["reason"])
                self.assertFalse(result["overlaps"])
                self.assertFalse(result["events"])

    def test_disabled_or_unmatched_peer_does_not_create_exact_exclusion(self):
        data = loader_rejection()
        peer = data["modules"][0]
        for state, version in [("disabled", "3.2.0"), ("failed", ""), ("failed", "3.2.0-rc1")]:
            peer.update(state=state, version=version)
            self.write(data)
            view = self.cli("--diagnose", self.first, "--mods", "gu-levels")
            self.assertFalse(view["catalog_exclusions"])
            self.assertEqual("exclusive_version" in {f["rule"] for f in view["findings"]},
                             state == "failed")

    def test_base_catalog_evidence_is_versioned_and_separate_from_host_events(self):
        data = jewel_capture()
        data["modules"][0] = dict(id="anjanath-lab", version="1.1.0", state="loaded",
                                  order=2, kind="native", native_abi=17, hooks_disabled=False, batch="none")
        self.write(data)
        result = self.cli("--diagnose", self.first)
        self.assertFalse(result["events"])
        base = {i["rule"]: i for i in result["findings"] if i["source"] == "catalog"}
        self.assertEqual(base["stock-table"]["level"], "risk")
        self.assertEqual(base["id"]["target"], "item:3180-3187")
        self.assertIn("保存", base["stock-table"]["action"])
        data["modules"][0]["version"] = "1.1.1"
        self.write(data)
        result = self.cli("--diagnose", self.first)
        self.assertNotIn("stock-table", {i["rule"] for i in result["findings"]})
        self.assertIn("identity", {i["rule"] for i in result["findings"]})

    def test_filter_preserves_resource_and_counter_evidence_from_a_peer(self):
        data = fixture()
        data["hook_stats"] = True
        data["registrations"][0]["stats"] = dict(calls=0, next=0, skip=0, no_next=0, errors=0,
                                                  missed=2, last=dict(owner="b", handle=2))
        self.write(data)
        for name, version, kind in (("a", "2.0", "wasm"), ("b", "1.0", "native")):
            folder = self.disk(name, version, kind) / "romfs"
            folder.mkdir()
            (folder / "same.bin").touch()
        result = self.cli("--diagnose", self.first, "--installed", self.home, "--mods", "b")
        self.assertEqual([m["id"] for m in result["modules"]], ["b"])
        related = [f for f in result["findings"] if f["mods"] == ["a", "b"]]
        self.assertTrue({"file", "hook_stats", "hook_write"} <= {f["rule"] for f in related})

    def test_prefix_equivalence_is_narrow(self):
        data = jewel_capture()
        mod = data["modules"][0]
        self.disk("dianshu-rm", "V3.2.0")
        self.disk("gu-levels", "v0.9.21")
        self.write(data)
        catalog = registry()
        check_install(self.home, {m["id"]: catalog[m["id"]] for m in data["modules"]})
        result = self.cli("--snapshot", self.first, "--installed", self.home)
        self.assertEqual([m["changes"] for m in result["modules"]], [{}, {}])
        self.assertEqual(result["modules"][1]["version"], "v3.2.0")
        for version in ("3.2", "v3.2.0-rc1", "3.2.0+build"):
            mod["version"] = version
            self.write(data)
            self.assertEqual(self.cli("--snapshot", self.first)["catalog_exclusions"], [])
            with self.assertRaisesRegex(ValueError, "does not match"):
                run(["--snapshot", str(self.first), "--installed", str(self.home)])
        for version in ("vv1", "v", "v-1", "Vx.0"):
            mod["version"] = version
            self.write(data)
            with self.assertRaisesRegex(ValueError, "invalid loaded"):
                read_snapshot(self.first)

    def test_reservation_cannot_confirm_a_rejected_item(self):
        data = jewel_capture()
        data["claims"].append(dict(owner="dianshu-rm", type="item", id=2991))
        self.write(data)
        result = self.cli("--diagnose", self.first, status=1)
        self.assertEqual({f["rule"] for f in result["findings"] if f["level"] == "block"},
                         {"exclusive", "batch_rejected"})
        self.assertEqual(result["overlaps"], [])
        row = result["modules"][1]
        self.assertEqual(row["reservations"], [["item", 2991]])
        self.assertIn(["item", 2991, 3187], row["claims"]["not_seen"])
        self.assertEqual(row["claims"]["added"], [])
        data["modules"][0].update(accepted_batches=1, content=[dict(type="item", id=2991)])
        self.write(data)
        result = self.cli("--diagnose", self.first, status=1)
        self.assertTrue(any(f["rule"] == "id" and f["source"] == "snapshot"
                            and f["level"] == "block" for f in result["findings"]))

    def test_filter_keeps_counterpart_and_honors_real_boot_state(self):
        self.write(jewel_capture())
        self.disk("dianshu-rm", "3.2.0")
        self.disk("gu-levels", "0.9.21")
        for flag, value, status in [("--snapshot", self.first, 0), ("--diagnose", self.first, 1),
                                    ("--diff-installed", self.home, 0)]:
            view = self.cli(flag, value, "--mods", "gu-levels", status=status)
            self.assertEqual([m["id"] for m in view["modules"]], ["gu-levels"])
            self.assertEqual(len(view["catalog_exclusions"]), 1)
        (self.home / "enabled.txt").write_text("# off: dianshu-rm\n", encoding="utf8")
        self.assertFalse(self.cli("--diff-installed", self.home, "--mods", "gu-levels")["catalog_exclusions"])
        view = self.cli("--snapshot", self.first, "--mods", "gu-levels", "--installed", self.home)
        self.assertTrue(view["catalog_exclusions"])

    def test_host_events_and_static_overlap_are_distinct(self):
        data = fixture()
        self.write(data)
        result = self.cli("--diagnose", self.first, "--mods", "a")
        self.assertEqual(result["overlaps"][0]["rule"], "scoped")
        self.assertTrue(any(i["rule"] == "hook_write" and i["level"] == "risk"
                            and i["mods"] == ["a", "b"] for i in result["findings"]))
        data["conflicts"] += [dict(kind="short_circuit", owner="a", handle=1, region="sdk", offset="0x80"),
                              dict(kind="content_claim", owner="c", earlier="b", type="item", id=432)]
        self.write(data)
        result = self.cli("--diagnose", self.first, status=1)
        levels = {i["rule"]: i["level"] for i in result["findings"]}
        self.assertEqual(levels["short_circuit"], "review")
        self.assertEqual(levels["load_failed"], "block")
        self.assertEqual(levels["content_claim"], "block")
        self.assertNotIn("d", {k for i in result["findings"] for k in i["mods"]})

    def test_report_modes_and_missing_data(self):
        data = fixture()
        data["modules"][0].update(batch="unavailable", batch_rc=2**32-1, accepted_batches=0,
                                  content=[], hooks_disabled=True, notes_incomplete=True)
        data["modules"][1]["batch"] = "pending"
        self.write(data)
        report = self.home / "diagnosis.md"
        result = self.cli("--diagnose", self.first, "--report", report, status=1)
        self.assertIn("内容适配器不可用", report.read_text("utf8"))
        self.assertTrue({"batch_unavailable", "hooks_disabled", "incomplete", "pending"}
                        <= {i["rule"] for i in result["findings"]})
        with self.assertRaises(FileExistsError):
            run(["--diagnose", str(self.first), "--report", str(report)])
        for args in (["--ci"], ["--patched"], ["--snapshot", str(self.first)], ["--set", "a:x=y"]):
            with self.assertRaises(ValueError):
                run(["--diagnose", str(self.first), *args])


class Drafts(RuntimeCase):
    def test_write_failure_leaves_no_partial_output_and_can_retry(self):
        self.write(fixture())
        with patch("capture_draft.write_hooks", side_effect=OSError("simulated failure")):
            with self.assertRaisesRegex(OSError, "simulated failure"):
                write_candidate(self.first, "a", self.out, group="team", owner="tester")
        self.assertEqual(list(self.home.iterdir()), [self.first])
        write_candidate(self.first, "a", self.out, group="team", owner="tester")
        self.assertEqual(list(registry(self.out)), ["a"])

    def test_new_registration_is_isolated_and_readable(self):
        data = fixture()
        data["modules"][0]["version"] = "V2.0"
        data["claims"].append(dict(type="item", id=104, owner="a"))
        data["registrations"].append(dict(owner="a", kind="patch", handle=2, seq=4, region="main",
                                          phase="exclusive", priority=0, size=13, offset="0xABC"))
        self.write(data)
        folder = self.disk("a", "2.0")
        (folder / "romfs").mkdir()
        (folder / "romfs/sample.arc").touch()
        args = ["--snapshot", str(self.first), "--id", "a", "--out", str(self.out),
                "--installed", str(self.home), "--group", "team", "--owner", "tester", "--json"]
        with redirect_stdout(io.StringIO()) as out:
            register(args)
        review = load(self.out / "review.json")
        self.assertEqual(review, json.loads(out.getvalue()))
        self.assertEqual(review["review"]["reservations"], [["item", 104], ["style_id", 500]])
        self.assertTrue(review["new_module"])
        self.assertNotIn(str(self.home), out.getvalue())
        meta = registry(self.out)["a"]
        self.assertEqual((meta["owner"], meta["kind"], meta["version"]), ("tester", "wasm", "V2.0"))
        self.assertEqual(meta["motion_banks"], ["player/mot/sprint"])
        self.assertEqual(meta["files"], ["romfs/sample.arc"])
        self.assertEqual(meta["claims"], [{"type": "item", "first": 103}, {"type": "style", "first": 500}])
        self.assertEqual(meta["hooks"], [Hook(256, "hook", "around", -2, 4, scope="style:500:r0"),
                                         Hook(0xABC, "patch", "exclusive", 0, 13)])
        with redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as cm:
            register(args)
        self.assertEqual(cm.exception.code, 2)
        self.assertEqual(registry(self.out)["a"], meta)

    def test_additions_preserve_annotations_ranges_and_multiplicity(self):
        data = fixture()
        data["modules"][0].update(batch="rejected", batch_rc=3, notes_incomplete=True)
        data["registrations"].append(dict(data["registrations"][0], handle=3))
        data["modules"][0]["content"].extend(
            dict(type="item", id=i) for i in [99, 100, 101, 102, 104, 105])
        self.write(data)
        capture = read_snapshot(self.first)
        meta, _, _ = build(capture, "a", {}, {}, group="team", owner="tester")
        annotated = Hook(256, "hook", "around", -2, 4, "r1", "species:257", "Mode.Fast=1")
        retained = Hook(800, "vtable", "exclusive", 0, 8)
        meta.update(version="1.9", claims=[dict(type="item", first=100, last=103)],
                    hooks=[annotated, retained], files=["old.arc"], archives={"old.arc": ["mot/a"]})
        original = deepcopy(meta)
        draft, hooks, report = build(capture, "a", {"a": meta}, {})
        self.assertEqual(original, meta)
        self.assertEqual(draft["version"], "2.0")
        self.assertEqual(draft["claims"][:3], [*original["claims"], dict(type="item", first=99),
                                               dict(type="item", first=104, last=105)])
        self.assertEqual(draft["archives"], original["archives"])
        self.assertEqual(hooks[:2], [annotated, retained])
        self.assertEqual(len(hooks), 3)
        self.assertEqual(len(report["appended_hooks"]), 1)
        self.assertEqual(report["review"]["batch"], "rejected")
        self.assertTrue(report["review"]["notes_incomplete"])
        again, repeated, review = build(capture, "a", {"a": dict(draft, hooks=hooks)}, {})
        self.assertFalse(review["appended_hooks"])
        self.assertEqual((again, repeated), (draft, hooks))

    def test_port_projection_is_not_copied_to_owner(self):
        self.write(fixture())
        ports = {"a": dict(runtime="a", claims=[dict(type="item", first=103)],
                           files=[], hooks=[["0x100", "hook", "around", -2, 4, "", "", ""]])}
        meta, hooks, _ = build(read_snapshot(self.first), "a", {}, ports, group="team", owner="tester")
        self.assertEqual(meta["port"], "a")
        self.assertNotIn(dict(type="item", first=103), meta["claims"])
        self.assertEqual(hooks, [])

    def test_missing_owner_disabled_and_protected_output(self):
        self.write(fixture())
        for name in ("a", "c", "d", "unseen"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                write_candidate(self.first, name, self.out)
            self.assertFalse(self.out.exists())
        from registry import ROOT
        with self.assertRaisesRegex(ValueError, "outside the registry"):
            write_candidate(self.first, "a", ROOT / "mods" / "draft", owner="a", group="team")

    def test_existing_rejected_provider_keeps_its_own_metadata(self):
        data = jewel_capture()
        data["claims"] = [dict(owner="dianshu-rm", type="item", id=9200)]
        self.write(data)
        original = registry()["dianshu-rm"]
        report = write_candidate(self.first, "dianshu-rm", self.out)
        result = registry(self.out)["dianshu-rm"]
        self.assertFalse(report["new_module"])
        self.assertEqual(report["review"]["reservations"], [("item", 9200)])
        for key in ("claims", "hooks", "conflicts", "archives", "files", "owner", "version"):
            self.assertEqual(result[key], original[key])


class OrderComparison(RuntimeCase):
    def test_loader_failure_is_a_policy_block_but_has_no_order(self):
        a = loader_rejection()
        b = deepcopy(a)
        b["modules"].reverse()
        result = self.compare(a, b, "--mods", "gu-levels", status=1)
        self.assertEqual(result["blocks"], 2)
        self.assertEqual(result["order_a"], ["gu-levels"])
        self.assertFalse(result["comparable"])
        self.assertFalse(result["reversed_pairs"])

    def test_exact_item_yield_in_both_load_orders(self):
        a = material_capture()
        b = deepcopy(a)
        b["modules"][0]["order"], b["modules"][1]["order"] = 1, 2
        result = self.compare(a, b, "--mods", "dianshu-rm")
        self.assertTrue(result["comparable"])
        for view in (result["a"], result["b"]):
            self.assertFalse(view["counts"]["risk"])
            self.assertTrue(any(f["rule"] == "dianshu-yield" and f["source"] == "snapshot"
                                and f["level"] == "change" for f in view["findings"]))

    def test_requested_pair_ignores_unrelated_swaps(self):
        a = jewel_capture()
        a["modules"].append(dict(id="other", state="loaded", kind="lua", version="1.0",
                                 order=3, batch="none", hooks_disabled=False))
        b = deepcopy(a)
        for m in b["modules"]:
            m["order"] = (m["order"] % 3) + 1
        result = self.compare(a, b, "--mods", "dianshu-rm", "gu-levels", status=1)
        self.assertFalse(result["comparable"])
        self.assertEqual(result["reversed_pairs"], [])
        self.assertEqual(len(self.compare(a, b, status=1)["reversed_pairs"]), 2)

    def compare(self, first, second, *args, status=0):
        self.write(first)
        self.write(second, self.second)
        return self.cli("--compare-orders", self.first, self.second, *args, status=status)

    def test_relative_order_and_ephemeral_handles(self):
        a = fixture()
        a["modules"] = a["modules"][:2]
        a["conflicts"].append(dict(kind="short_circuit", owner="a", handle=1,
                                   region="main", offset="0x100"))
        b = deepcopy(a)
        b["modules"][0].update(order=1, version="V2.0")
        b["modules"][1]["order"] = 2
        b["registrations"].reverse()
        for registration in b["registrations"]:
            registration["seq"] += 100
            registration["handle"] += 9
        b["conflicts"][1]["handle"] = 10
        result = self.compare(a, b)
        self.assertTrue(result["comparable"])
        self.assertEqual(result["reversed_pairs"], [["b", "a"]])
        self.assertEqual(result["modules"], [])
        self.assertEqual(result["events"], [])
        self.assertEqual(self.compare(b, a, "--mods", "a")["reversed_pairs"], [["a", "b"]])
        self.assertFalse(self.compare(a, a)["comparable"])

    def test_order_dependent_rejection_and_claims(self):
        a = jewel_capture()
        b = deepcopy(a)
        d, g = b["modules"]
        d.update(order=1, batch="registered", accepted_batches=1, content=g["content"], batch_rc=0)
        g.update(order=2, batch="rejected", accepted_batches=0, content=[], batch_rc=2)
        b["claims"] = [dict(owner="gu-levels", type="item", id=2991)]
        report = self.home / "orders.md"
        result = self.compare(a, b, "--report", report, status=1)
        self.assertEqual(result["reversed_pairs"], [["gu-levels", "dianshu-rm"]])
        self.assertEqual(result["blocks"], 4)
        changed = {i["id"]: i["changes"] for i in result["modules"]}
        self.assertEqual(changed["dianshu-rm"]["batch"], ["rejected", "registered"])
        self.assertEqual(changed["gu-levels"]["claims"]["only_a"], [["item", 2991, 2991]])
        self.assertEqual(changed["gu-levels"]["reservations"]["only_b"], [["item", 2991]])
        self.assertIn("相对顺序反转 1 对", report.read_text("utf8"))

    def test_missing_failure_and_different_host_are_not_proof(self):
        a = fixture()
        b = deepcopy(a)
        b.update(launcher="v2", platform="android", registrations=[], claims=[], conflicts=[])
        b["modules"] = [dict(id="a", state="failed", version="2.1", kind="wasm", batch="none")]
        result = self.compare(a, b, status=1)
        self.assertFalse(result["comparable"])
        self.assertEqual(result["reversed_pairs"], [])
        self.assertEqual(result["order_b"], [])
        self.assertIn("platform", result["host_changes"])
        self.assertIn("a", result["changed_inputs"])
        self.assertEqual(result["modules"][0]["changes"]["state"], ["loaded", "failed"])
        selected = self.compare(a, b, "--mods", "b")
        self.assertEqual(selected["modules"][0]["changes"]["state"], ["loaded", None])
        with self.assertRaisesRegex(ValueError, "absent"):
            self.compare(a, b, "--mods", "never")

    def test_direction_counts_and_gated_callbacks(self):
        a = fixture()
        a["modules"] = a["modules"][:2]
        a["hook_stats"] = True
        a["registrations"][0]["stats"] = dict(calls=10, next=10, skip=0, no_next=0,
                                               errors=0, missed=3, last=dict(owner="b", handle=2))
        b = deepcopy(a)
        b["modules"][0]["hooks_disabled"] = True
        b["registrations"][0]["stats"]["last"]["handle"] = 55
        b["conflicts"][0]["occurrences"] = 7
        b["conflicts"].append(dict(b["conflicts"][0], region="other", offset=None, occurrences=1))
        result = self.compare(a, b)
        changes = result["modules"][0]["changes"]
        self.assertIn("effective", changes)
        self.assertNotIn("hooks", changes)
        self.assertNotIn("observed", changes)
        self.assertCountEqual([(e["count_a"], e["count_b"]) for e in result["events"]], [(2, 7), (0, 1)])
        b["registrations"][0]["stats"]["missed"] = 6
        self.assertIn("observed", self.compare(a, b)["modules"][0]["changes"])
        b["hook_stats"] = False
        del b["registrations"][0]["stats"]
        result = self.compare(a, b)
        self.assertFalse(result["stats_compared"])
        self.assertNotIn("observed", result["modules"][0]["changes"])

    def test_reject_mixed_operations(self):
        for flags in (["--ci"], ["--patched"], ["--diagnose", "another.json"], ["--snapshot", "a.json"],
                      ["--installed", "mods"], ["--enabled", "enabled.txt"]):
            with self.assertRaises(ValueError):
                run(["--compare-orders", "a.json", "b.json", *flags])
