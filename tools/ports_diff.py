"""Compare Monster-Ports declarations using only the compatibility checkout's code."""
import argparse
from pathlib import Path

from checks import scan
from ports import attach, declarations, release_snapshot
from registry import ROOT, check_claim, ensure, load, registry, resource
from reservations import check_plans, read_plans


def retired_conflicts(table):
    """Catch formal releases that bypass development plans and reuse a retired ID."""
    def blocked(ownership):
        mods = registry()
        attach(mods, table, ownership=ownership)
        return {i["key"] for i in scan(mods)
                if i["level"] == "block" and i["rule"] in {"id", "file", "arc-entry"}}
    return blocked(True) - blocked(False)


def findings(table):
    result = {}
    for ownership in (True, False):
        mods = registry()
        attach(mods, table, ownership=ownership)
        for issue in scan(mods):
            # Historical reservations keep their IDs and files, not live hooks.
            if ownership and issue["rule"] not in {"id", "file", "arc", "arc-entry"}:
                continue
            result[issue["key"]] = issue
    for issue in check_plans(read_plans(), ports=table):
        result["plan:" + issue["key"]] = issue
    return result


def compare(before, after):
    missing = before.keys() - after.keys()
    ensure(not missing, f"keep reservations, retire instead of deleting: {sorted(missing)}")
    for key, old in before.items():
        new = after[key]
        if old.get("state") in {"active", "retired"}:
            ensure(old["runtime"] == new["runtime"], f"{key}: runtime owner changed")
        if old.get("state") == "retired" or new.get("state") == "retired":
            # Grouping consecutive item numbers can change when a range grows.
            ranges = [check_claim(c) for c in new["claims"]]
            for kind, lo, hi in map(check_claim, old["claims"]):
                ensure(any(k == kind and a <= lo and hi <= b for k, a, b in ranges),
                       f"{key}: lost retired {kind} {lo}..{hi}")
            ensure(set(map(resource, old["files"])) <= set(map(resource, new["files"])),
                   f"{key}: lost retired paths")
    # A release may already point at a port first introduced by this candidate.
    # Its older base has no port-owned claims. Keep the release's own declarations
    # for the comparison and require the real registration on the candidate side.
    baseline = dict(before)
    linked = {key for key, mod in registry().items() if mod.get("port") == key}
    for key in linked.intersection(after.keys() - before.keys()):
        baseline[key] = {"runtime": key, "state": "reserved", "claims": [], "files": [],
                         "hooks": [], "quest_maps": {}, "map_file_count": 0}
    prior = findings(baseline)
    current = findings(after)
    return [row for key, row in sorted(current.items())
            if key not in prior or row["level"] != prior[key]["level"]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    parser.add_argument("--base", type=Path, help="PR base checkout (default: reviewed snapshot)")
    args = parser.parse_args()
    previous = declarations(args.base) if args.base else None
    base = release_snapshot(previous) if previous is not None else load(ROOT / "catalog/monster-ports.json")
    candidate = release_snapshot(declarations(args.checkout), base=previous, announce=True)
    changes = compare(base, candidate)
    for key, row in candidate.items():
        if row != base.get(key):
            print(f"PORT {key} -> {row['runtime']} ({row['state']}) maps={row['quest_maps']}")
    for row in changes:
        print(row["level"].upper(), row["key"], row["reason"])
    blocks = sum(row["level"] == "block" for row in changes)
    print(f"{len(candidate)} reservations, {len(changes)} changed findings, {blocks} new blockers")
    return int(bool(blocks))


if __name__ == "__main__":
    raise SystemExit(main())
