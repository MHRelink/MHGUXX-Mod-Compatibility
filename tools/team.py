"""Team source catalog and pre-development reservations. No game or build is launched."""

from __future__ import annotations

import argparse
import csv
import json
import re
import subprocess
import sys
from pathlib import Path

from ports import attach
from registry import FIELDS, ROOT, ensure, load, registry
from reservations import check_plans, read_plans, save_plan
from sources import location, projects, register_source


def plan_for(args):
    plan = dict(schema=1, id=args.id, owner=args.owner, purpose=args.purpose)
    for spec in args.claim:
        kind, sep, bounds = spec.rpartition(":")
        ensure(sep and re.fullmatch(r"\d+(-\d+)?", bounds), "expected TYPE:FIRST[-LAST]")
        lo, _, hi = bounds.partition("-")
        claim = {"type": kind, "first": int(lo)}
        if hi:
            claim["last"] = int(hi)
        plan.setdefault("claims", []).append(claim)
    for spec in args.hook:
        fields = spec.split(",")
        ensure(3 <= len(fields) <= len(FIELDS), "expected OFFSET,KIND,PHASE[,PRIORITY,SIZE,WRITES,SCOPE,DISABLED_BY]")
        row = {k: v for k, v in zip(FIELDS, fields) if v}
        for key in ("priority", "size"):
            if key in row:
                row[key] = int(row[key])
        plan.setdefault("hooks", []).append(row)
    if args.file:
        plan["files"] = list(args.file)
    for spec in args.arc:
        path, sep, entry = spec.partition("#")
        ensure(sep and entry, "expected ARCHIVE#MEMBER")
        if path not in plan.setdefault("files", []):
            plan["files"].append(path)
        plan.setdefault("archives", {}).setdefault(path, []).append(entry)
    if args.bank:
        plan["motion_banks"] = args.bank
    return plan


def source_for(args):
    record = dict(schema=1, id=args.id, entry=args.entry, build=args.build)
    if args.uses:
        record["uses"] = args.uses
    if args.repo:
        ensure(not (args.author or args.permission), "credit and licensing stay in the linked project")
        record.update(repo=args.repo, ref=args.ref or "main", visibility=args.visibility)
    else:
        ensure(not (args.ref or args.visibility), "only linked projects use --ref and --visibility")
        record.update(authors=args.author, permission=args.permission)
    return record


def inventory(mods, plans, catalog, selected=None):
    """Keep release, linked port, proposed increment and source location distinguishable."""
    rows = []
    for ident in sorted(mods.keys() | plans.keys()):
        if selected and selected != ident:
            continue
        mod, plan = mods.get(ident), plans.get(ident)
        row = {"id": ident}
        if mod:
            row.update(version=mod["version"], owner=mod.get("owner", "Monster-Ports"))
            if selected:
                for key in ("claims", "files", "archives", "motion_banks", "requires", "conflicts",
                            "port_members", "unified_wasm"):
                    if key in mod:
                        row[key] = mod[key]
                row["hooks"] = [dict(zip(FIELDS, h.record())) for h in mod["hooks"]]
        if plan:
            row["plan"] = plan
        source = catalog["sources"].get(ident)
        if source:
            row.update(source=location(source), build=location(source, "build"),
                       visibility=source.get("visibility", "in-tree"), uses=source.get("uses", []))
            if "authors" in source:
                row.update(authors=source["authors"], permission=source["permission"])
        rows.append(row)
    ensure(rows, f"unknown module: {selected}")
    return rows


def impact(paths, catalog):
    """Show all direct consumers when a shared library changes, even without a metadata edit."""
    direct, shared, declarations = set(), set(), set()
    for path in paths:
        parts = path.split("/")
        if len(parts) >= 3:
            if parts[0] == "sources":
                direct.add(parts[1])
            elif parts[0] == "shared":
                shared.add(parts[1])
            elif parts[0] == "mods":
                declarations.add(parts[1])
        if len(parts) == 2 and parts[0] == "reservations" and path.endswith(".json"):
            declarations.add(parts[1][:-5])
    affected = direct | {k for k, s in catalog["sources"].items() if shared.intersection(s.get("uses", []))}
    return dict(shared=sorted(shared), affected=sorted(affected), declarations=sorted(declarations),
                unchanged_declarations=sorted(affected - declarations))


def changed_paths(base, root):
    ensure(re.fullmatch("[0-9a-f]{40}", base), "expected a full PR base revision")
    return subprocess.check_output(
        ["git", "diff", "--no-renames", "--name-only", "-z", base, "--",
         "sources", "shared", "mods", "reservations"], cwd=root, encoding="utf8"
    ).split("\0")


def parse(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    check = commands.add_parser("check", help="validate sources and scan all proposals")
    check.add_argument("--base", help="also list source changes and affected modules since a PR base")
    listing = commands.add_parser("list", help="find sources, build instructions and planned work")
    listing.add_argument("id", nargs="?", help="show ownership and hook details for one runtime ID")
    plan = commands.add_parser("plan", help="show registration, source and review steps without writing")
    plan.add_argument("id", help="runtime ID (new or existing)")
    reserve = commands.add_parser("reserve", help="preview or create a reservation")
    reserve.add_argument("id")
    reserve.add_argument("--owner", required=True)
    reserve.add_argument("--purpose", required=True)
    for flag, fmt in (("claim", "TYPE:FIRST[-LAST]"), ("file", "PATH"), ("arc", "PATH#MEMBER"),
                      ("bank", "LMT"), ("hook", "OFFSET,KIND,PHASE[,PRIORITY,SIZE,WRITES,SCOPE,DISABLED_BY]")):
        reserve.add_argument("--" + flag, action="append", default=[], metavar=fmt, help="repeatable")
    reserve.add_argument("--dry-run", action="store_true", help="do not create a file")
    source = commands.add_parser("source", help="add an authorized tree or a GitHub pointer")
    source.add_argument("id")
    mode = source.add_mutually_exclusive_group(required=True)
    mode.add_argument("--from", dest="folder", type=Path, help="curated UTF-8 source directory")
    mode.add_argument("--repo", help="GitHub OWNER/REPOSITORY")
    source.add_argument("--ref", help="external branch, tag or commit (default main)")
    source.add_argument("--visibility", choices=("public", "private"), help="required for --repo")
    source.add_argument("--entry", required=True, help="relative path to the entry point")
    source.add_argument("--build", required=True, help="relative build guide or script path")
    source.add_argument("--author", action="append", help="original author, repeatable for --from")
    source.add_argument("--permission", help="basis for publication and team editing, required for --from")
    source.add_argument("--uses", action="append", help="shared library ID, repeatable")
    source.add_argument("--shared", action="store_true", help="register a reusable library")
    source.add_argument("--dry-run", action="store_true", help="validate and preview all destination files without writing")
    for sub in (listing, plan, check, reserve, source):
        sub.add_argument("--json", action="store_true")
    return parser.parse_args(argv)


def run(argv=None, root=ROOT):
    args = parse(argv)
    mods, plans = registry(root), read_plans(root)
    releases = len(mods)
    ports = load(root / "catalog/monster-ports.json")
    attach(mods, ports, ownership=True)
    owners = mods.keys() | plans.keys()
    if args.command == "source":
        preview_or_path = register_source(source_for(args), owners, folder=args.folder, shared=args.shared,
                                          root=root, dry_run=args.dry_run)
        result = preview_or_path if args.dry_run else {"created": preview_or_path.relative_to(root).as_posix()}
    elif args.command == "plan":
        from onboarding import plan_registration, show_plan

        result = plan_registration(args.id, mods, plans, ports, projects(owners, root), root)
        if not args.json:
            show_plan(result)
            return 0
    elif args.command == "list":
        catalog = projects(owners, root)
        rows = inventory(mods, plans, catalog, args.id)
        result = {"modules": rows, "shared": catalog["shared"]}
        if not args.json and not args.id:
            for row in rows:
                plan = row.get("plan", {})
                print(row["id"], row.get("version", "-"), row.get("owner", "-"),
                      row.get("source", "-"), f"+ {plan['owner']} / {plan['purpose']}" if plan else "")
            for key, record in catalog["shared"].items():
                print("shared", key, location(record, group="shared"))
            return 0
    else:
        if args.command == "reserve":
            plan = plan_for(args)
            ensure(args.id not in plans, f"{args.id}: edit the existing reservation instead")
            plans[args.id] = plan
            result = {"proposal": plan}
        else:
            catalog = projects(owners, root)
            result = {"releases": releases, "ports_only": len(mods) - releases, "plans": len(plans),
                      **{k: len(v) for k, v in catalog.items()}}
            if args.base:
                result["impact"] = impact(changed_paths(args.base, root), catalog)
        result["findings"] = check_plans(plans, root)
        blocked = any(issue["level"] == "block" for issue in result["findings"])
        if args.command == "reserve" and not args.dry_run and not blocked:
            result["created"] = save_plan(plan, root).relative_to(root).as_posix()
        if not args.json:
            for item in result.pop("findings"):
                print(item["level"].upper(), item["key"], item["reason"])
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return int(blocked)
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


def main(argv=None, root=ROOT):
    try:
        return run(argv, root)
    except (ValueError, OSError, KeyError, TypeError, AttributeError, csv.Error, subprocess.CalledProcessError) as e:
        print(f"invalid team project: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
