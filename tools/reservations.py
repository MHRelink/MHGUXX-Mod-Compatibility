"""Check proposed ownership separately from released modules and player reports."""

import json
import ntpath
import stat
from pathlib import Path, PureWindowsPath

from checks import scan
from observed import regular
from ports import attach
from registry import FIELDS, ROOT, ensure, load, parse_hook, public_text, registry, resource, validate_data

REQUIRED = {"schema", "id", "owner", "purpose"}
OPTIONAL = {"claims", "files", "archives", "motion_banks", "hooks"}
_reserved = getattr(ntpath, "isreserved", lambda name: PureWindowsPath(name).is_reserved())


def _hook(row):
    ensure(isinstance(row, dict) and set(FIELDS[:3]) <= row.keys() <= set(FIELDS),
           "expected offset, kind, phase and optional hook fields")
    values = {"priority": 0, "size": 4, "writes": "", "scope": "", "disabled_by": "", **row}
    for key, value in values.items():
        expected = int if key in ("priority", "size") else str
        ensure(type(value) is expected, f"invalid hook {key}")
    return parse_hook([values[key] for key in FIELDS])


def _project(plan):
    """Reuse registry constraints without creating or changing any release."""
    ensure(isinstance(plan, dict) and REQUIRED <= plan.keys() <= REQUIRED | OPTIONAL,
           "missing or extra reservation fields")
    ident = plan["id"]
    mod = dict(schema=plan["schema"], id=ident, owner=plan["owner"], name=plan["purpose"],
               game="1.4.0", api=1, kind="native", group="team", version="0",
               evidence=dict.fromkeys(("hooks", "resources", "content"), "planned"),
               claims=plan.get("claims", []), files=plan.get("files", []),
               archives=plan.get("archives", {}), motion_banks=plan.get("motion_banks", []))
    try:
        validate_data(mod)
        public_text(plan["owner"])
        public_text(plan["purpose"])
        ensure(not ident.endswith(".") and not _reserved(ident),
               "invalid cross-platform reservation ID")
        for claim in mod["claims"]:
            _, sep, number = claim["type"].partition(":")
            ensure(not sep or str(int(number)) == number, "ambiguous class ID")
        banks = [resource(p).removesuffix(".lmt") for p in mod["motion_banks"]]
        ensure(len(banks) == len(set(banks)), "duplicate motion bank")
        hooks = plan.get("hooks", [])
        ensure(isinstance(hooks, list), "expected hooks array")
        mod["hooks"] = [_hook(row) for row in hooks]
        ensure(len(mod["hooks"]) == len(set(mod["hooks"])), "duplicate hook")
        ensure(any(mod[field] for field in OPTIONAL), "empty reservation")
        mod["version"] = "planned"
        scan({ident: mod})  # Includes duplicate and overlapping ranges within this plan.
    except (TypeError, ValueError, AttributeError) as error:
        raise ValueError(f"{ident}: {error}") from error
    return mod


def read_plans(root=ROOT):
    """Read raw plans, including only explicitly supplied fields."""
    folder = Path(root) / "reservations"
    try:
        info = regular(folder)
    except FileNotFoundError:
        return {}
    ensure(stat.S_ISDIR(info.st_mode), f"invalid reservation directory: {folder}")
    plans, seen = {}, set()
    for path in sorted(folder.iterdir()):
        info = regular(path)
        ensure(stat.S_ISREG(info.st_mode) and info.st_nlink == 1, f"expected regular file: {path}")
        if path.name == "README.md":
            continue
        ensure(path.suffix == ".json", f"unexpected reservation file: {path}")
        plan = load(path)
        ident = _project(plan)["id"]
        ensure(path.name == f"{ident}.json", f"reservation ID / filename mismatch: {path}")
        ensure(ident.casefold() not in seen, f"ambiguous reservation ID {ident}")
        seen.add(ident.casefold())
        plans[ident] = plan
    return plans


def check_plans(plans, root=ROOT, *, ports=None):
    """Check each increment against every other owner, retaining all released data."""
    ensure(isinstance(plans, dict), "expected reservations keyed by module ID")
    proposed = {}
    for key, plan in plans.items():
        mod = _project(plan)
        ensure(key == mod["id"], f"reservation key / ID mismatch: {key}")
        proposed[key] = mod
    if not proposed:
        return []

    catalog = registry(Path(root))
    if ports is None:
        ports = load(Path(root) / "catalog" / "monster-ports.json")
    attach(catalog, ports, ownership=True)
    names = {}
    for ident in [*catalog, *ports, *proposed]:
        ensure(names.setdefault(ident.casefold(), ident) == ident, f"ambiguous module ID {ident}")
    findings = scan(proposed)
    for ident, plan in proposed.items():
        if ident in ports:
            ensure(ports[ident]["runtime"] == ident, f"{ident}: use the Monster-Ports runtime ID")
        # Never replace an existing module with its increment. Other plans
        # must be checked against both its release and its proposed additions.
        for other, release in catalog.items():
            if ident == other:
                continue
            for issue in scan({ident: plan, other: release}):
                if len(issue["mods"]) != 2:
                    continue  # E.g. a dependency absent from this isolated pair.
                if issue["rule"] == "declared" and ident in catalog:
                    continue  # Already a release-to-release declaration.
                if issue["rule"] == "stock-table":
                    # An unextended-table requirement does not own every free ID.
                    issue["level"] = "review"
                    issue["reason"] += ". This still blocks release registration."
                findings.append(issue)
    return sorted((i for i in findings if i["level"] in {"block", "review"}),
                  key=lambda i: (i["level"], i["key"]))


def save_plan(plan, root=ROOT):
    """Only create a new, unblocked reservation. Never rewrite a plan or release."""
    ident = _project(plan)["id"]
    plans = read_plans(root)
    ensure(ident not in plans, f"reservation already exists: {ident}")
    plans[ident] = plan
    for issue in check_plans(plans, root):
        ensure(issue["level"] != "block", f"blocked reservation: {issue['key']}")
    data = (json.dumps(plan, ensure_ascii=False, indent=2) + "\n").encode("utf8")
    folder = Path(root) / "reservations"
    folder.mkdir(exist_ok=True)
    ensure(stat.S_ISDIR(regular(folder).st_mode), "invalid reservation directory")
    path = folder / f"{ident}.json"
    try:
        with path.open("xb") as stream:
            stream.write(data)
    except FileExistsError as error:
        raise ValueError(f"reservation already exists: {ident}") from error
    return path
