"""Review complete development writes, including contested targets outside the reservations."""

import argparse
from collections import Counter
import json
import sys
import zlib

from assemble import IDS, ROOT
import menu_evidence
import ownership
from registry import FIELDS, ensure, load, read_hooks, read_manifest, validate_data
from reservations import check_plans, read_plans


def candidate(key):
    folder = ROOT / "sources" / key / "relink"
    meta = load(folder / "footprint.json")
    validate_data(meta)
    manifests = list((folder / "01_plugins").glob("**/mod.ini"))
    ensure(len(manifests) == 1, f"{key}: expected one runtime manifest")
    ini = read_manifest(manifests[0])["mod"]
    ensure(meta["id"] == key, f"{key}: wrong footprint")
    for field in ("id", "version", "game", "api", "kind"):
        ensure(str(meta[field]) == ini[field], f"{key}: {field} differs from mod.ini")
    ensure(meta.get("abi") == [ini.getint(f"native_abi_{n}") for n in ("min", "max")],
           f"{key}: ABI differs from mod.ini")
    plan = {k: meta[k] for k in ("schema", "id", "owner", "claims", "files", "archives", "motion_banks")
            if k in meta}
    plan["purpose"] = f"{meta['name']} {meta['version']} full development footprint"
    plan["hooks"] = [dict(zip(FIELDS, h.record())) for h in read_hooks(folder / "hooks.csv")]
    return meta["version"], plan


def review(stage=None):
    # Only replace the three in-memory increments. The standard checker retains
    # other plans, release ownership and the Monster-Ports snapshot.
    plans = read_plans(ROOT)
    versions = {}
    for key in IDS:
        versions[key], plans[key] = candidate(key)
    findings = [f for f in check_plans(plans, ROOT) if set(IDS).intersection(f["mods"])]
    if stage is not None:
        menu_evidence.compare(findings, menu_evidence.inspect(stage, versions))
        ownership.classify(findings, stage)
    return versions, findings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true", help="show all review and blocking findings")
    parser.add_argument("--stage", help="check menu deltas and validated native ownership in an isolated Relink data root")
    args = parser.parse_args()
    try:
        versions, findings = review(args.stage)
    except (ValueError, OSError, KeyError, TypeError, zlib.error) as exc:
        print(f"Invalid source registration: {exc}", file=sys.stderr)
        return 2
    blocked = [f for f in findings if f["level"] == "block"]
    if args.json:
        print(json.dumps(dict(versions=versions, findings=findings), ensure_ascii=False, indent=2))
    else:
        print(" | ".join(f"{key} {v}" for key, v in versions.items()))
        for finding in blocked:
            print("BLOCK", finding["key"], finding["reason"])
        totals = Counter((f["level"], f["rule"]) for f in findings)
        for (level, rule), count in sorted(totals.items()):
            print("TOTAL", level.upper(), rule, count)
    return int(bool(blocked))


if __name__ == "__main__":
    sys.exit(main())
