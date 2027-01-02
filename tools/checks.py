"""Pure pairwise conflict rules. A shared address alone is not a proven failure."""

from collections import Counter, defaultdict
from itertools import combinations

from registry import check_claim, clean, ensure, resource


def exclusive_pairs(mods, rows):
    """Validate reviewed catalog boundaries, independently of the selected profile."""
    ensure(isinstance(rows, list), "expected a list of exclusive pairs")
    pairs = {}
    for row in rows:
        ensure(isinstance(row, dict) and set(row) == {"versions", "evidence", "action"}
               and clean(row["evidence"]) and clean(row["action"]),
               "each exclusive pair needs exact versions, evidence and an action")
        versions = row["versions"]
        ensure(isinstance(versions, dict) and len(versions) == 2, "expected two distinct modules")
        pair = tuple(sorted(versions))
        ensure(pair not in pairs, f"duplicate exclusive pair: {pair}")
        for k, version in versions.items():
            ensure(k in mods and mods[k]["group"] != "ports"
                   and mods[k]["version"] == version, f"unknown or stale exclusive pair: {k}@{version}")
        a, b = pair
        ensure(b in mods[a].get("conflicts", []) or a in mods[b].get("conflicts", []),
               f"missing conflicts declaration for {pair}")
        pairs[pair] = row

    # No module may pull both alternatives in through required dependencies.
    if pairs:
        for owner in mods:
            required, queue = set(), [owner]
            while queue:
                k = queue.pop()
                if k in required or k not in mods:
                    continue
                required.add(k)
                queue.extend(mods[k].get("requires", []))
            for a, b in pairs:
                ensure(not {a, b} <= required, f"{owner} requires mutually exclusive modules {a}, {b}")
    return pairs


def classify(findings, pairs, *, catalog):
    """Split only direct pair findings in catalog mode. Keep active profiles strict."""
    ordinary, grouped = [], defaultdict(list)
    for finding in findings:
        key = tuple(finding["mods"])
        if key in pairs:
            if finding["rule"] == "declared":
                finding = dict(finding, evidence=pairs[key]["evidence"], action=pairs[key]["action"])
            if catalog:
                grouped[key].append(finding)
                continue
        ordinary.append(finding)
    separate = []
    if catalog:
        for key, row in sorted(pairs.items()):
            details = grouped[key]
            counts = Counter(i["rule"] for i in details if i["level"] == "block")
            ensure(counts["declared"] == 1, f"missing declared blocker for {key}")
            separate.append(dict(row, mods=list(key), blocks=sum(counts.values()),
                                 blockers_by_rule=dict(sorted(counts.items())), findings=details))
    return ordinary, separate


def disjoint(a, b):
    if not a.scope or not b.scope:
        return False
    x, y = a.scope.split(":"), b.scope.split(":")
    if x[0] == y[0] == "style":
        return x[1] != y[1] and x[2] == y[2]
    return (
        x[0] == y[0] == "species"
        and x[1] != y[1]
        and a.kind == b.kind == "hook"
        and {a.phase, b.phase} <= {"before", "after"}
    )


def scan(mods, settings=None, *, game="1.4.0", api=1, abi=17, exports=None):
    settings = settings or {}
    known_settings = {
        (k, h.disabled_by.partition("=")[0])
        for k, m in mods.items()
        for h in m["hooks"]
        if h.disabled_by
    }
    ensure(
        settings.keys() <= known_settings,
        f"unregistered setting(s): {settings.keys() - known_settings}",
    )
    found = {}
    hooks, claims, files, banks = [], defaultdict(list), defaultdict(dict), defaultdict(set)
    required = defaultdict(set)
    names = {k: f"{k}@{m['version']}" for k, m in mods.items()}

    def emit(level, rule, actors, target, why):
        ids = sorted(set(actors))
        if all(mods[k]["group"] == "ports" for k in ids):
            return
        key = f"{rule}|" + "|".join(names[k] for k in ids) + "|" + target
        found[key] = {
            "level": level,
            "rule": rule,
            "mods": ids,
            "target": target,
            "reason": why,
            "key": key,
        }

    for ident, m in mods.items():
        if m["group"] != "ports":
            if m["game"] != game or (m.get("kind") != "engine-module" and m["api"] != api):
                emit("block", "game", [ident], f"{game}/{api}", f"requires {m['game']}/API {m['api']}")
            if "abi" in m:
                lo, hi = m["abi"]
                if abi < lo or hi is not None and abi > hi:
                    emit("block", "abi", [ident], str(abi), f"native ABI outside {lo}..{hi or '*'}")
            if exports is not None:
                for symbol in set(m.get("exports", [])) - exports:
                    emit("block", "export", [ident], symbol, "missing required host export")
            for dep in m.get("requires", []):
                if dep not in mods or mods[dep]["group"] == "ports":
                    emit("block", "requires", [ident], dep, "missing dependency")
            for other in m.get("conflicts", []):
                if other in mods and mods[other]["group"] != "ports":
                    emit("block", "declared", [ident, other], "manifest", "declared incompatibility")
        for kind in m.get("original_tables", []):
            required[kind].add(ident)
        for c in m["claims"]:
            kind, lo, hi = check_claim(c)
            claims[kind].append((lo, hi, ident))
        arcs = {resource(p): set(map(resource, entries)) for p, entries in m["archives"].items()}
        for name in m["files"]:
            path = resource(name)
            files[path][ident] = arcs.get(path, set())
        for path in m.get("motion_banks", []):
            banks[resource(path).removesuffix(".lmt")].add(ident)
        for h in m["hooks"]:
            key, sep, value = h.disabled_by.partition("=")
            if sep and settings.get((ident, key)) == value:
                continue
            hooks.append((h.start, h.end, ident, h))

    for kind, ranges in claims.items():
        for lo, hi, k in ranges:
            for owner in required[kind] - {k}:
                emit(
                    "review" if mods[k]["group"] == "ports" else "block",
                    "stock-table",
                    [k, owner],
                    kind,
                    f"{owner} requires the unextended {kind} table",
                )
        for (lo, hi, k), (x, y, j) in combinations(ranges, 2):
            start, end = max(lo, x), min(hi, y)
            if start > end:
                continue
            ensure(k != j, f"{k}: duplicate {kind} claim {start}..{end}")
            interval = str(start) if start == end else f"{start}-{end}"
            emit("block", "id", [k, j], f"{kind}:{interval}", "duplicate ID ownership")

    for path, owners in files.items():
        for a, b in combinations(sorted(owners), 2):
            if path.endswith(".arc"):
                common = owners[a] & owners[b]
                for entry in common:
                    same = any((path, entry, other) in mods[owner].get("_identical", ())
                               for owner, other in ((a, b), (b, a)))
                    if same:
                        emit("info", "arc-shared", [a, b], f"{path}#{entry}",
                             "both deltas carry the same member from Rise Hammer")
                    else:
                        emit("block", "arc-entry", [a, b], f"{path}#{entry}", "same changed ARC member")
                if not common:
                    emit("review", "arc", [a, b], path, "shared ARC, member lists may be incomplete")
            else:
                emit("block", "file", [a, b], path, "same loose resource path")
        if path.endswith(".lmt"):
            banks[path[:-4]].update(owners)
    for name, group in banks.items():
        for a, b in combinations(sorted(group), 2):
            emit("review", "motion-bank", [a, b], name, "shared logical LMT resource")

    # Active intervals use half-open [start,end), including offsets *inside* a patch.
    active = []
    for start, end, k, h in sorted(hooks, key=lambda item: item[:3]):
        active = [q for q in active if q[1] > start]
        for pos, stop, j, g in active:
            if k == j:
                continue
            ids = [k, j]
            target = f"+0x{start:x}"
            phases = {g.phase, h.phase}
            types = {g.kind, h.kind}
            if "exclusive" in phases or g.phase == h.phase == "replace":
                if "vtable" in types:
                    rule = "vtable"
                elif "patch" in types:
                    rule = "patch"
                else:
                    rule = "exclusive"
                target += f"..+0x{min(stop, end) - 1:x}"
                emit("block", rule, ids, target, "overlapping reserved bytes or exclusive handlers")
            elif disjoint(g, h):
                emit("info", "scoped", ids, target, "separate declared scopes, test both orders")
            else:
                common = (set(g.writes.split("|")) & set(h.writes.split("|"))) - {""}
                if common:
                    emit(
                        "block",
                        "write",
                        ids,
                        target + ":" + ",".join(sorted(common)),
                        "shared write targets, check actual order and final values",
                    )
                else:
                    detail = ", ".join(
                        sorted(
                            [
                                f"{j} {g.kind}/{g.phase} p{g.priority}",
                                f"{k} {h.kind}/{h.phase} p{h.priority}",
                            ]
                        )
                    )
                    emit("review", "hook", ids, target, detail)
        active.append((start, end, k, h))
    return sorted(
        found.values(), key=lambda v: ({"block": 0, "review": 1, "info": 2}[v["level"]], v["key"])
    )


def assess(findings, known, *, full=True):
    """Acknowledgement changes CI triage only. Never remove a finding from player reports."""
    table = {}
    for row in known:
        ensure(
            set(row) == {"key", "evidence", "action"}
            and all(isinstance(x, str) and x.strip() for x in row.values()),
            "each known conflict needs evidence and a mitigation",
        )
        ensure(row["key"] not in table, "duplicate known conflict")
        table[row["key"]] = row
    pending = []
    matches = set()
    for issue in findings:
        if issue["level"] != "block":
            continue
        key = issue["key"]
        if key in table:
            matches.add(key)
            issue.update(table[key])
        else:
            pending.append(issue)
    if full:
        ensure(not table.keys() - matches, f"stale exception(s): {sorted(table.keys() - matches)}")
    return pending
