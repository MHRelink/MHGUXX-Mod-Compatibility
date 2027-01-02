"""Project public ownership and runtime dependencies from Monster-Ports."""

from pathlib import Path
import sys

from registry import ID, ROOT, check_claim, ensure, load, parse_hook, resource, save


def project(p):
    claims, files, hooks = [], list(p.get("paths", [])), []

    def claim(kind, i):
        claims.append({"type": kind, "first": i})

    if "species" in p:
        species = p["species"]
        claim("species", species)
        claim("monster_icon", p["icon"]["code"])
        files.extend(
            [f"arc/enemy/em{species % 256:03}_{species // 256:02}.arc", p["icon"]["path"] + ".tex"]
        )
        for world in p["maps"]:
            claim("map", world)
        for q in p["quests"]:
            quest = q["id"]
            claim("quest", quest)
            for slot in (7, 8, 9):
                claim("reward", slot * 100000 + q["rem"])
            files += [
                f"loc/arc/quest/q{quest}.arc",
                f"loc/quest/questdata/questdata_{quest}.ext",
                f"loc/quest/questlink/questlink_{quest}.qdl",
            ]
            files += [
                f"{lang}/quest/questdata/questdata_{quest}_{lang}.gmd"
                for lang in ("chs", "cht", "eng", "fre", "ger", "ita", "spa")
            ]
    for v in sorted(p.get("items", [])):
        if (
            claims
            and claims[-1]["type"] == "item"
            and claims[-1].get("last", claims[-1]["first"]) + 1 == v
        ):
            claims[-1]["last"] = v
        else:
            claim("item", v)
    for s in p.get("styles", []):
        claim("style", s["id"])
        if s["weapon"] >= 16:
            claim("weapon_type", s["weapon"])
    for entry in p.get("icons", []):
        claim("weapon_icon", entry["slot"])
        files.append(entry["path"] + ".tex")
    for w in p.get("weapons", []):
        for eid in w["equipments"]:
            claim("equipment" if eid >= 256 else f"equipment:{w['weapon']}", eid)
        for model in w.get("models", []):
            claim(f"model:{w['weapon']}", model)
    for h in p.get("hooks", []):
        size = h.get("size", 4)
        scope = f"species:{p['species']}" if h.get("scope") == "species" else ""
        exclusive = size != 4 or h["mode"] == "exclusive" or not scope
        kind = "patch" if size != 4 else "hook"
        hooks.append(
            [
                hex(int(h["offset"], 0)),
                kind,
                "exclusive" if exclusive else h["mode"],
                0,
                size,
                "",
                scope,
                "",
            ]
        )
    return {
        "state": p.get("state", "active"),
        "quest_maps": {str(q["id"]): q["map"] for q in p.get("quests", []) if "map" in q},
        # Provider paths precede generated species and quest files.
        "map_file_count": len(p.get("paths", [])) if p.get("maps") else 0,
        "runtime": p.get("runtime_module", p["module"]),
        "claims": claims,
        "files": files,
        "hooks": hooks,
    }


def declarations(checkout):
    table = {}
    for folder, file in [("ports", "port.json"), ("weapons", "weapon.json")]:
        for path in sorted((checkout / folder).glob("*/" + file)):
            ensure(not path.parent.is_symlink() and not path.parent.parent.is_symlink(), "linked port directory")
            entry = load(path)
            ensure(entry["state"] in {"active", "retired", "reserved"}, "invalid port state")
            for quest in entry.get("quests", []):
                ensure("map" in quest, "missing quest map")
            key = entry["module"]
            ensure(
                path.parent.name == key and key not in table and ID.fullmatch(key),
                f"ambiguous port {key}",
            )
            table[key] = entry
    ensure(table, "no Monster-Ports registrations in this checkout")
    return table


def release_snapshot(entries, *, base=None, announce=False):
    """Include reviewed releases that have not yet reached the port registry.

    Each supplement describes the exact prior items/ranks, or null for a new
    port. Everything else must match the in-tree release, including ownership.
    Never patch the checkout or hide a deletion in a Monster-Ports PR.
    """
    merged = dict(entries)
    reviewed = load(ROOT / "catalog/monster-ports.json")
    supplements = load(ROOT / "catalog/port-supplements.json")
    for runtime, members in supplements.items():
        ensure(ID.fullmatch(runtime), "invalid supplemental runtime")
        release = load(ROOT / "mods" / runtime / "mod.json")
        ensure(release["id"] == release.get("port") == runtime, f"{runtime}: expected a linked release")
        for member, prior in members.items():
            ensure(ID.fullmatch(member), "invalid supplemental port")
            source = load(ROOT / "sources" / runtime / "ports" / member / "port.json")
            ensure(source["module"] == member and source.get("runtime_module", member) == runtime
                   and source["maintainer"] == release["owner"] and source["state"] == "active"
                   and project(source) == reviewed.get(member),
                   f"{member}: review the release and catalog together")
            current = entries.get(member)
            if current == source or current == dict(source, state="retired"):
                continue
            if prior is not None:
                ensure(isinstance(prior, dict) and prior and prior.keys() <= {"items", "ranks"}
                       and all(isinstance(values, list) and set(values) <= set(source[k])
                               for k, values in prior.items()),
                       f"{member}: invalid prior claims")
                expected = dict(source, **prior)
            else:
                expected = None
            ensure(current == expected or (prior is None and current == dict(source, state="reserved")),
                   f"{member}: unrecognized upstream declaration, review the supplement")
            if base is not None:
                old = base.get(member)
                ensure(old == current or (old is None and prior is None),
                       f"{member}: cannot revert a registered port to its prior state")
            if announce:
                state = current["state"] if current is not None else "absent"
                print(f"SUPPLEMENT {member}: upstream {state}, release {runtime} {release['version']}",
                      file=sys.stderr)
            merged[member] = source
    return {key: project(merged[key]) for key in sorted(merged)}


def snapshot(checkout, *, include_releases=False):
    """Project the checkout verbatim unless explicitly checking the released packages."""
    entries = declarations(checkout)
    if include_releases:
        return release_snapshot(entries, announce=True)
    return {key: project(value) for key, value in entries.items()}


def routes(table):
    active = {p["runtime"] for p in table.values() if p.get("state", "active") == "active"}
    providers, deps = {}, {}
    for key, p in table.items():
        if "quest_maps" in p:
            quests = {str(c["first"]) for c in p["claims"] if c["type"] == "quest"}
            ensure(set(p["quest_maps"]) == quests, f"{key}: incomplete quest map bindings")
        for c in p["claims"]:
            if c["type"] == "map":
                n = c["first"]
                ensure(28 <= n <= 99 and n not in providers, f"{key}: invalid or duplicate map {n}")
                providers[n] = p["runtime"]
    for key, p in table.items():
        for quest, world in p.get("quest_maps", {}).items():
            ensure(type(world) is int and 1 <= world <= 199 and world != 100, f"{key}: bad map")
            base = world % 100
            if base >= 28:
                owner = providers.get(base)
                if p.get("state", "active") != "active":
                    ensure(owner, f"{key}: unknown map provider {base}")
                    continue
                ensure(owner in active, f"{key}: quest {quest} missing active map provider {base}")
                if owner != p["runtime"]:
                    deps.setdefault(p["runtime"], set()).add(owner)
    return active, deps


def _filter_retired_archives(m, table):
    # Archive annotations repeat their parent paths in mod.json.
    # Remove only paths exclusive to retired forms, keeping shared maps.
    live, retired = set(), set()
    for entry in table.values():
        if entry["runtime"] != m["id"]:
            continue
        paths = list(map(resource, entry["files"]))
        if entry.get("state") == "retired":
            split = entry.get("map_file_count", 0)
            live.update(paths[:split])
            retired.update(paths[split:])
        else:
            live.update(paths)
    drop = (retired - live) & set(map(resource, m["archives"]))
    m["files"] = [p for p in m["files"] if resource(p) not in drop]
    m["archives"] = {p: v for p, v in m["archives"].items() if resource(p) not in drop}


def unified_build(mods, meta):
    """Project one linked guest from the already expanded standalone releases."""
    alt = meta["unified_wasm"]
    parts = [mods[k] for k in alt["components"]]
    # This variant only combines hook-free controllers. Don't silently drop a
    # future dependency, write, compatibility restriction or overlapping path.
    for part in parts:
        ensure(not any(part.get(k) for k in ("hooks", "exports", "requires", "conflicts",
                                             "original_tables", "motion_banks")),
               f"{part['id']}: review unified WASM compatibility before changing controllers")
    build = {k: v for k, v in meta.items() if k not in {"windows_native", "unified_wasm"}}
    build.update(name=alt["name"], version=alt["version"], conflicts=alt["conflicts"])
    for k in ("claims", "files"):
        build[k] = [value for part in parts for value in part[k]]
    ensure(len(set(map(resource, build["files"]))) == len(build["files"]),
           f"{meta['id']}: duplicate unified WASM resource")
    for k in ("archives", "port_members"):
        build[k] = {name: value for part in parts for name, value in part[k].items()}
    return build


def attach(mods, table, *, ownership=False):
    """Keep retired ownership for planning, excluding inactive content from play."""
    active, deps = routes(table)
    names = {}
    for name in [*mods, *table]:
        ensure(names.setdefault(name.casefold(), name) == name, f"ambiguous port ID {name}")
    for ident, m in list(mods.items()):
        if "port" in m:
            ensure(ident in table and table[ident]["runtime"] == ident, f"{ident}: missing linked port")
            if not ownership and ident not in active:
                del mods[ident]
            elif not ownership and m["archives"]:
                _filter_retired_archives(m, table)
        elif ident in table:
            raise ValueError(f"{ident}: link the existing port before registering the same ID")
    for member, entry in table.items():
        ensure(
            ID.fullmatch(member) and set(entry) in ({"runtime", "claims", "files", "hooks"},
                {"runtime", "claims", "files", "hooks", "state", "quest_maps", "map_file_count"})
            and entry.get("state", "active") in {"active", "reserved", "retired"}
            and 0 <= entry.get("map_file_count", 0) <= len(entry["files"]),
            f"invalid port {member}",
        )
        for c in entry["claims"]:
            check_claim(c)
        for name in entry["files"]:
            resource(name)
        key = entry["runtime"]
        ensure(key in table and table[key]["runtime"] == key, f"unresolved runtime owner {key}")
        state = entry.get("state", "active")
        if not ownership and state == "reserved" and key in active:
            raise ValueError(f"{key}: mixed active and reserved members")
        if not ownership and state == "retired":
            # A retired owner may still supply the map of a surviving sibling.
            if key not in active or not any(c["type"] == "map" for c in entry["claims"]):
                continue
            entry = dict(entry, claims=[c for c in entry["claims"] if c["type"] == "map"],
                         files=entry["files"][:entry.get("map_file_count", 0)], hooks=[])
        target = mods.setdefault(
            key,
            {
                "id": key,
                "group": "ports",
                "version": "reserved",
                "name": key,
                "files": [],
                "hooks": [],
                "claims": [],
                "archives": {},
            },
        )
        target.setdefault("port_members", {})[member] = {
            "state": state, "quest_maps": entry.get("quest_maps", {})
        }
        if key in deps:
            target["requires"] = sorted(set(target.get("requires", [])) | deps[key])
        target["claims"].extend(entry["claims"])
        seen = {resource(name) for name in target["files"]}
        for name in entry["files"]:
            if resource(name) not in seen:
                target["files"].append(name)
                seen.add(resource(name))
        if state != "retired":
            target["hooks"].extend(parse_hook(h) for h in entry["hooks"])

    # Preserve each reservation once. A retired or pending component cannot
    # attest to the complete installed build.
    if not ownership:
        for m in mods.values():
            if alt := m.get("unified_wasm"):
                keys = alt["components"].keys()
                if keys <= active and all(p.get("state", "active") == "active"
                                          for p in table.values() if p["runtime"] in keys):
                    m["_unified_wasm"] = unified_build(mods, m)


if __name__ == "__main__":
    import argparse

    from registry import registry

    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout", type=Path)
    p.add_argument("--update", action="store_true", help="rewrite the metadata-only snapshot")
    args = p.parse_args()
    actual = snapshot(args.checkout, include_releases=True)
    attach(registry(), actual)
    out = ROOT / "catalog" / "monster-ports.json"
    if args.update:
        save(out, actual)
    elif load(out) != actual:
        p.error("registry drift, review and run again with --update")
    print(f"Monster-Ports: {len(actual)} reservations")
