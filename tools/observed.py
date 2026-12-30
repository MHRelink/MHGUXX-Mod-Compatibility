"""Read-only comparison of one local installation or F1 capture with the catalog.

A capture describes registrations in one session. Nothing absent from it is
treated as deleted. In particular it cannot replace manual ownership evidence.
"""

import json
import os
import re
import stat
from collections import Counter, defaultdict
from pathlib import Path

from checks import scan
from registry import (MODULE_ID, VERSION, check_claim, ensure, load, module_version, parse_hook,
                      read_manifest, resource, same_field)

HOST_KINDS = {
    "style_id": "style", "model_id": "model", "monster": "species",
    "item": "item", "quest": "quest", "map": "map", "trait": "trait",
    "equipment": "equipment", "weapon_type": "weapon_type",
}
GU_KINDS = {"style", "item", "quest", "map", "species", "weapon_icon"}
REVIEW = "Preview only. Unobserved registrations are not deletions. No compatibility verdict."


def integer(n, low=0, high=2**32 - 1):
    ensure(type(n) is int and low <= n <= high, "invalid report integer")
    return n


def array(o, key):
    ensure(isinstance(o[key], list) and all(isinstance(x, dict) for x in o[key]), f"invalid {key}")
    return o[key]


def regular(path):
    info = path.lstat()
    reparse = getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT
    ensure(not stat.S_ISLNK(info.st_mode) and not reparse, "linked files and directories are not supported")
    return info


def installed(folder, ident, *, include_files=True):
    # Only an explicitly supplied local directory is eligible. Match an exact
    # child name before reading its manifest. No resource path comes from JSON.
    path = folder / ident
    ensure(MODULE_ID.fullmatch(ident) and path.name == ident, "invalid ID")
    ensure(any(entry.name == ident for entry in folder.iterdir()), f"{ident}: no installed directory")
    ensure(stat.S_ISDIR(regular(path).st_mode), "invalid mod directory")
    ini = path / "mod.ini"
    ensure(stat.S_ISREG(regular(ini).st_mode), "invalid mod.ini")
    m = read_manifest(ini)["mod"]
    ensure(m["id"] == ident and VERSION.fullmatch(module_version(m["version"])),
           f"invalid manifest for {ident}")
    row = {"id": ident, "version": m["version"], "kind": m["kind"],
           "game": m["game"], "api": m.getint("api")}
    ensure(row["kind"] in {"native", "wasm", "lua"}, "bad installed mod kind")
    ensure(VERSION.fullmatch(row["game"]) and row["api"] > 0, "bad installed game/API")
    if not include_files:
        return row
    files = []

    def fail(error):
        raise error

    root = path / "romfs"
    if root.exists() or root.is_symlink():
        ensure(stat.S_ISDIR(regular(root).st_mode), "bad romfs root")
        for directory, dirs, names in os.walk(root, onerror=fail):
            for name in dirs:
                regular(Path(directory) / name)
            for name in names:
                f = Path(directory) / name
                ensure(stat.S_ISREG(regular(f).st_mode), "invalid resource")
                files.append(f.relative_to(path).as_posix())
    row["files"] = sorted(files)
    ensure(len({resource(p) for p in files}) == len(files), "duplicate normalized resource")
    return row


def locations(row):
    region, offset = row["region"], row["offset"]
    ensure(region in {"main", "sdk", "other"}, "invalid region")
    if region == "other":
        ensure(offset is None, "unmapped locations must be anonymous")
    else:
        ensure(re.fullmatch(r"0x[0-9a-fA-F]{1,8}", offset), "invalid relative offset")
    return {"region": region, "offset": offset}


def numeric_claim(row):
    name = row["type"]
    ensure(re.fullmatch(r"[a-z_]{1,32}", name), "invalid claim type")
    return name, integer(row["id"])


def content(row, source):
    entries = set()
    banks = set()
    row["bank_styles"] = set()
    for item in source:
        name, value = numeric_claim(item)
        if name == "motion_bank":
            check_claim({"type": "style", "first": value})
            ensure(re.fullmatch(r"player/mot/[A-Za-z0-9_-]+(?:/[A-Za-z0-9_-]+)*", item["path"])
                   and len(item["path"]) < 64, "invalid logical motion bank")
            banks.add(item["path"])
            row["bank_styles"].add((value, item["path"]))
        else:
            ensure(name in GU_KINDS, "unknown GU registration")
            check_claim({"type": name, "first": value})
            entries.add((name, value))
    row["claims"], row["banks"] = entries, banks


def read_snapshot(path):
    info = regular(path)
    ensure(stat.S_ISREG(info.st_mode) and info.st_size <= 32 * 1024 * 1024, "expected a snapshot file up to 32 MiB")
    try:
        data = load(path)
    except RecursionError as exc:
        raise ValueError("snapshot JSON exceeds the supported nesting depth") from exc
    ensure(data["format"] == "mhguxx-rm-compat" and integer(data["schema"]) == 1,
           "expected Relink compatibility report v1")
    ensure(re.fullmatch(r"[a-z]+", data["platform"]) and VERSION.fullmatch(data["game"])
           and re.fullmatch(r"[a-zA-Z0-9.+_-]{0,63}", data["launcher"]), "invalid host identity")
    ensure(type(data["hook_stats"]) is bool, "invalid hook_stats flag")
    host = {k: data[k] for k in ("launcher", "platform", "game", "api", "native_abi", "hook_stats")}
    integer(host["native_abi"], 1)
    integer(host["api"], 1)
    modules, active, orders = {}, {}, []
    for m in array(data, "modules"):
        ident, state, batch = m["id"], m["state"], m["batch"]
        ensure(MODULE_ID.fullmatch(ident) and ident not in modules,
               "invalid or duplicate module ID")
        ensure(state in {"loaded", "failed", "disabled"} and batch in
               {"none", "pending", "registered", "unavailable", "rejected"}, "bad module status")
        ensure(re.fullmatch(r"[a-zA-Z0-9_.+-]{0,48}", m["version"]) and
               re.fullmatch(r"[a-zA-Z0-9_.+-]{0,16}", m["kind"]), "bad module identity")
        row = modules[ident] = {k: m[k] for k in ("id", "version", "kind", "state", "batch")}
        if state != "loaded":
            ensure("order" not in m and batch == "none" and "content" not in m, "inactive registration")
            continue
        ensure(VERSION.fullmatch(module_version(m["version"])) and m["kind"] in {"native", "lua", "wasm"},
               "invalid loaded module")
        ensure(type(m["hooks_disabled"]) is bool, "bad hook status")
        row.update(order=integer(m["order"], 1), hooks_disabled=m["hooks_disabled"],
                   game=host["game"], api=host["api"], hooks=[], other_sites=0,
                   host_only=set(), reservations=set(), observed=[], effective=[])
        if "native_abi" in m:
            row["native_abi"] = integer(m["native_abi"], 1)
        orders.append(row["order"])
        active[ident] = row
        if batch in {"none", "pending"}:
            ensure("content" not in m and "accepted_batches" not in m, "unconfirmed registration")
            content(row, [])
        else:
            n, rc = integer(m["accepted_batches"], 0, 8), integer(m["batch_rc"])
            ensure((batch == "registered" and rc == 0 and n) or
                   (batch == "rejected" and rc > 0 and n < 8) or
                   (batch == "unavailable" and not n and rc == 2**32 - 1), "invalid batch result")
            ensure(type(m["notes_incomplete"]) is bool and (n or not m["content"]), "bad content notes")
            row.update(accepted_batches=n, batch_rc=rc, notes_incomplete=m["notes_incomplete"])
            content(row, array(m, "content"))
    ensure(sorted(orders) == list(range(1, len(active) + 1)), "invalid load order")
    for c in array(data, "claims"):
        row = active[c["owner"]]
        kind, value = numeric_claim(c)
        # A reservation survives independently of GU accepting a content submission.
        row["reservations"].add((kind, value))
        if kind in HOST_KINDS:
            name = HOST_KINDS[kind]
            check_claim({"type": name, "first": value})
        else:
            # The SDK's generic reservations do not all correspond to catalog namespaces.
            row["host_only"].add((kind, value))
    handles = set()
    for r in array(data, "registrations"):
        row = active[r["owner"]]
        kind, handle = r["kind"], integer(r["handle"], 1)
        ensure(kind in {"hook", "insn", "patch"} and (kind, handle) not in handles, "bad handle")
        handles.add((kind, handle))
        loc = locations(r)
        priority, size = integer(r["priority"], -(2**31), 2**31-1), integer(r["size"], 1, 64)
        integer(r["seq"], 0, 2**64-1)
        ensure((kind == "patch") == (r["phase"] == "exclusive") and
               (kind != "patch" or not priority), "invalid phase/priority")
        scope = r.get("scope", "")
        ensure(isinstance(scope, str) and (not scope or scope.startswith("style:")), "not an SDK style filter")
        h = parse_hook([r["offset"] or "0x0", kind, r["phase"], priority, size, "", scope, ""])
        if r["region"] == "main":
            row["hooks"].append(h)
            if kind == "patch" or (not row["hooks_disabled"] and
                                  (not h.scope or row["batch"] in {"none", "registered"})):
                row["effective"].append(h)
        else:
            row["other_sites"] += 1
        if "stats" in r:
            ensure(host["hook_stats"] and kind == "hook", "unexpected counters")
            s = r["stats"]
            counts = {k: integer(s[k], 0, 2**64-1) for k in ("calls", "next", "skip", "no_next", "errors", "missed")}
            if "last" in s:
                by = s["last"]
                ensure(by["owner"] in active, "unknown last blocker")
                counts["last"] = {"owner": by["owner"], "handle": integer(by["handle"], 1)}
            if any(counts[k] for k in ("missed", "errors", "skip", "no_next")):
                row["observed"].append(dict(loc, handle=handle, phase=h.phase, priority=h.priority,
                                            scope=h.scope, **counts))
    conflicts = []
    for c in array(data, "conflicts"):
        name = c["kind"]
        ensure(name in {"replace_multiple", "replace_detour", "short_circuit", "patch_bytes",
                        "hook_write", "content_claim"}, "unknown conflict")
        ensure("owner" in c, "missing conflict owner")
        event = {"kind": name}
        for k in ("owner", "earlier"):
            if k in c:
                ensure(c[k] in modules, "unknown conflict owner")
                event[k] = c[k]
        if name == "content_claim":
            event["type"], event["id"] = numeric_claim(c)
        else:
            event.update(locations(c))
        if name == "hook_write":
            ensure(re.fullmatch(r"r[0-3]|result(?:\.r[1-3])?|entry_sp\+\d+", c["slot"]), "bad slot")
            event.update(slot=c["slot"], occurrences=integer(c["occurrences"], 1, 2**64-1))
        if name == "short_circuit":
            event["handle"] = integer(c["handle"], 1)
        conflicts.append(event)
    return host, modules, conflicts


def groups(records):
    """Normalize inclusive ranges without expanding a catalog interval into individual IDs."""
    out = defaultdict(list)
    for name, lo, hi in sorted(records):
        seq = out[name]
        if seq and lo <= seq[-1][1] + 1:
            seq[-1][1] = max(seq[-1][1], hi)
        else:
            seq.append([lo, hi])
    return out


def subtract(left, right):
    result = []
    for kind, ranges in left.items():
        ref = right.get(kind, [])
        pos = 0
        for lo, hi in ranges:
            while pos < len(ref) and ref[pos][1] < lo:
                pos += 1
            while pos < len(ref) and ref[pos][0] <= hi:
                x, y = ref[pos]
                if x > lo:
                    result.append([kind, lo, x - 1])
                lo = max(lo, y + 1)
                if y >= hi:
                    break
                pos += 1
            if lo <= hi:
                result.append([kind, lo, hi])
    return result


def delta(before, now):
    baseline, current = Counter(before), Counter(now)
    return {"added": sorted((current - baseline).elements()),
            "not_seen": sorted((baseline - current).elements())}


def compare(row, old):
    info = {k: row[k] for k in ("id", "kind", "version", "state", "order", "batch", "accepted_batches",
                                "batch_rc", "notes_incomplete", "hooks_disabled", "native_abi",
                                "other_sites", "observed") if k in row}
    info["catalog_version"] = None if old.get("group") == "ports" else old.get("version")
    info["changes"] = {k: [old[k], row[k]] for k in ("version", "kind", "game", "api")
                       if k in old and k in row and not same_field(k, old[k], row[k])}
    if "files" in row:
        info["files"] = delta(map(resource, old.get("files", [])), map(resource, row["files"]))
    if "hooks" not in row:
        return info

    # Keep duplicate registrations. A manual writes/scope/disabled_by annotation
    # is not the same as an SDK filter and must never be inferred or erased.
    def key(h):
        return tuple(h.record()[:5])

    prior = old.get("hooks", [])
    info["hooks"] = delta(map(key, prior), map(key, row["hooks"]))
    info["scopes"] = delta((key(h) + (h.scope,) for h in prior if h.scope),
                           (key(h) + (h.scope,) for h in row["hooks"] if h.scope))
    info["manual_review"] = [h.record() for h in prior if h.writes or h.disabled_by or h.scope]
    catalog = groups(check_claim(c) for c in old.get("claims", []) if c["type"] in GU_KINDS)
    info["untracked_kinds"] = sorted({c["type"] for c in old.get("claims", [])} - GU_KINDS)
    actual = groups((name, value, value) for name, value in row["claims"])
    info["accepted_content"] = len(row["claims"])
    info["claims"] = {"added": subtract(actual, catalog), "not_seen": subtract(catalog, actual)}
    info["reservations"] = sorted(row["reservations"])
    info["bank_styles"] = sorted(row["bank_styles"])
    info["host_only"] = sorted(row["host_only"])
    info["motion_banks"] = delta((resource(v).removesuffix(".lmt") for v in old.get("motion_banks", [])),
                                 map(resource, row["banks"]))
    return info


def check_disk(row, disk):
    ensure(all(same_field(k, disk[k], row[k]) for k in ("id", "version", "kind", "game", "api")),
           f"{row['id']}: disk does not match capture, omit --installed or export again")


def capture(path, folder=None, ids=None):
    host, observed, events = read_snapshot(path)
    if folder:
        regular(folder)
        for ident, row in observed.items():
            if row["state"] != "loaded" or (ids is not None and ident not in ids):
                continue
            disk = installed(folder, ident)
            check_disk(row, disk)
            row["files"] = disk["files"]
    return host, observed, events


def preview(catalog, *, snapshot=None, folder=None, ids=None, pairs=None, enabled=None):
    if snapshot:
        data = capture(snapshot, folder, ids)
    else:
        regular(folder)
        enabled = list(ids or []) if enabled is None else enabled
        # Read the manifests of active counterparts, even for a single-module view.
        chosen = enabled if ids is None else ids
        required, active = set(chosen), set(enabled)
        for pair in pairs or {}:
            if set(chosen).intersection(pair) and set(pair) <= active:
                required.update(pair)
        observed = {}
        for ident in dict.fromkeys([*chosen, *sorted(required)]):
            row = installed(folder, ident, include_files=ident in chosen)
            observed[ident] = dict(row, state="installed" if ident in active else "disabled")
        data = None, observed, []
        ids = chosen
    return summarize(catalog, data, pairs, ids)


def enabled_exclusions(rows, pairs):
    # Relink marks an enabled module rejected during planning as failed. It
    # participates in enablement policy but has no live hooks, claims or order.
    for pair, row in (pairs or {}).items():
        if all(k in rows and rows[k]["state"] in {"loaded", "failed", "installed"} for k in pair):
            exact = all(same_field("version", rows[k]["version"], v) for k, v in row["versions"].items())
            yield pair, row, exact


def summarize(catalog, data, pairs=None, ids=None):
    """Find relationships across the session before filtering the displayed rows."""
    host, observed, events = data
    ids = list(observed) if ids is None else ids
    selected = set(ids)
    ensure(len(selected) == len(ids), "duplicate selected ID")
    ensure(selected <= observed.keys(), "module not present in snapshot")
    rows = [compare(observed[k], catalog.get(k, {})) for k in ids]
    exclusions = [row for pair, row, exact in enabled_exclusions(observed, pairs)
                  if exact and selected.intersection(pair)]
    view = {}
    for ident, m in observed.items():
        if "effective" not in m:
            continue
        # Compare only what was present. Do not apply another release's settings,
        # vtable claims, write annotations, content ranges or ARC members.
        spans = groups((k, n, n) for k, n in m["claims"])
        claims = [{"type": k, "first": start, "last": end} for k, seq in spans.items() for start, end in seq]
        view[ident] = dict(version=m["version"], group="observed", game=m["game"], api=m["api"],
                           files=m.get("files", []), archives={}, hooks=m["effective"],
                           claims=claims, motion_banks=m["banks"])
    shared = scan(view, game=host["game"], api=host["api"], abi=host["native_abi"]) if view else []
    # Policies for catalog ownership (e.g. exclusive patches) are conservative.
    # Never turn them into a claim that a real runtime conflict was observed.
    overlaps = [{"rule": i["rule"], "mods": i["mods"], "target": i["target"]} for i in shared
                if selected.intersection(i["mods"])]
    return {"notice": REVIEW, "host": host, "modules": sorted(rows, key=lambda r: r.get("order", 2**31)),
            "events": [e for e in events if {e.get("owner"), e.get("earlier")}.intersection(selected)],
            "overlaps": overlaps, "catalog_exclusions": exclusions}


def show(result, as_json, details):
    if as_json:
        print(json.dumps(result, indent=2, ensure_ascii=False))
        return
    print(result["notice"])
    for row in result.get("catalog_exclusions", []):
        print("Catalog warning: mutually exclusive", " + ".join(row["versions"]), row["action"])
    if host := result["host"]:
        print(f"{host['platform']}  {host['launcher']}  GU {host['game']}  API {host['api']}  ABI {host['native_abi']}")
    for row in result["modules"]:
        old = row["catalog_version"] or "unregistered"
        prefix = f"{row['order']}." if "order" in row else "-"
        print(f"{prefix} {row['id']}  {old} -> {row['version'] or '?'}  "
              f"{row['state']}  {row.get('batch', '')}")
        if "accepted_batches" in row:
            print(f"  accepted batches {row['accepted_batches']}  rc {row['batch_rc']}")
        for k, versions in row["changes"].items():
            if k != "version":
                print(f"  {k}  {versions[0]} -> {versions[1]}")
        for k in ("hooks_disabled", "notes_incomplete", "other_sites"):
            if row.get(k):
                print(f"  {k} = {row[k]}")
        for k in ("hooks", "scopes", "files", "claims", "motion_banks"):
            if k in row:
                change = row[k]
                print(f"  {k}  +{len(change['added'])}  not seen {len(change['not_seen'])}")
                if details:
                    for status, values in change.items():
                        for value in values:
                            print("   ", status, value)
        if details:
            for k in ("manual_review", "reservations", "host_only", "untracked_kinds", "bank_styles", "observed"):
                for value in row.get(k, []):
                    print("  ", k, value)
    if not host:
        print("No runtime capture. Hook and content differences were not checked.")
        return
    print(f"{len(result['events'])} runtime diagnostics | {len(result['overlaps'])} shared locations")
    if not details and (result["events"] or result["overlaps"]):
        print("Use --all for owners, locations and observations.")
    if details:
        for k in ("events", "overlaps"):
            for value in result[k]:
                print(k, value)
