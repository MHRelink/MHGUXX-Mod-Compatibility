"""Project only public registry fields from an authorized Monster-Ports checkout."""

from pathlib import Path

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
        "runtime": p.get("runtime_module", p["module"]),
        "claims": claims,
        "files": files,
        "hooks": hooks,
    }


def snapshot(checkout):
    table = {}
    for folder, file in [("ports", "port.json"), ("weapons", "weapon.json")]:
        for path in sorted((checkout / folder).glob("*/" + file)):
            entry = load(path)
            key = entry["module"]
            ensure(
                path.parent.name == key and key not in table and ID.fullmatch(key),
                f"ambiguous port {key}",
            )
            table[key] = project(entry)
    ensure(table, "no Monster-Ports registrations in this checkout")
    return table


def attach(mods, table):
    """Link by module ID. Other reservations only participate in cross-repo checks."""
    for ident, m in mods.items():
        if "port" in m:
            ensure(ident in table, f"{ident}: missing linked port")
        elif ident in table:
            raise ValueError(f"{ident}: link the existing port before registering the same ID")
    for key, entry in table.items():
        ensure(
            ID.fullmatch(key) and set(entry) == {"runtime", "claims", "files", "hooks"},
            f"invalid port {key}",
        )
        for c in entry["claims"]:
            check_claim(c)
        for name in entry["files"]:
            resource(name)
        key = entry["runtime"]
        ensure(key in table and table[key]["runtime"] == key, f"unresolved runtime owner {key}")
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
        target["claims"].extend(entry["claims"])
        seen = {resource(name) for name in target["files"]}
        for name in entry["files"]:
            if resource(name) not in seen:
                target["files"].append(name)
                seen.add(resource(name))
        target["hooks"].extend(parse_hook(h) for h in entry["hooks"])


if __name__ == "__main__":
    import argparse

    from registry import registry

    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("checkout", type=Path)
    p.add_argument("--update", action="store_true", help="rewrite the metadata-only snapshot")
    args = p.parse_args()
    actual = snapshot(args.checkout)
    attach(registry(), actual)
    out = ROOT / "catalog" / "monster-ports.json"
    if args.update:
        save(out, actual)
    elif load(out) != actual:
        p.error("registry drift, review and run again with --update")
    print(f"Monster-Ports: {len(actual)} reservations")
