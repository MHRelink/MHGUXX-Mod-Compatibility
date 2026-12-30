"""Create a metadata draft for a new module from an unpacked Relink directory."""

import argparse
from configparser import ConfigParser
from pathlib import Path

from registry import ID, ROOT, ensure, import_trace, save, validate_data, write_hooks


def draft(folder, group, owner, trace=None, extra=None):
    cfg = ConfigParser(interpolation=None, inline_comment_prefixes=("#", ";"))
    cfg.optionxform = str
    cfg.read_string((folder / "mod.ini").read_text("utf-8-sig"))
    section = cfg["mod"]
    ident = section["id"]
    ensure(ID.fullmatch(ident) and ident == folder.name, "folder must match mod.ini ID")
    hooks = import_trace(trace, ident) if trace else []
    paths = set()
    for d in [folder] + list(extra or []):
        if d != folder:
            ensure((d / "romfs").is_dir(), "companion needs a romfs folder")
        for path in (d / "romfs").rglob("*"):
            ensure(not path.is_symlink(), "skip linked resource trees")
            if path.is_file():
                paths.add(path.relative_to(d).as_posix())
    meta = {
        "schema": 1,
        "id": ident,
        "name": section.get("name", ident),
        "owner": owner,
        "group": group,
        "kind": section["kind"],
        "version": section["version"],
        "api": section.getint("api"),
        "game": section["game"],
        "claims": [],
        "files": sorted(paths),
        "archives": {},
        "evidence": {
            "hooks": "CSV import, verify build and coverage." if trace else "No trace provided.",
            "resources": "Loose path inventory only.",
            "content": "No ID claims reviewed.",
        },
    }
    if "native_abi_min" in section:
        meta["abi"] = [
            section.getint("native_abi_min"),
            section.getint("native_abi_max", fallback=None),
        ]
    for field in ("requires", "conflicts"):
        if field in cfg:
            meta[field] = list(cfg[field])
    validate_data(meta)
    return meta, hooks


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("folder", type=Path)
    p.add_argument("--owner", required=True)
    p.add_argument("--group", choices=["team", "rm-api"], required=True)
    p.add_argument("--trace", type=Path)
    p.add_argument("--companion", type=Path, action="append")
    a = p.parse_args()
    try:
        m, h = draft(a.folder, a.group, a.owner, a.trace, a.companion)
        path = ROOT / "mods" / m["id"]
        path.mkdir(exist_ok=False)
        save(path / "mod.json", m)
        write_hooks(path / "hooks.csv", h)
        print(
            f"{m['id']}: {len(h)} trace entries. Review scopes, claims, archive members and evidence before committing."
        )
    except (OSError, ValueError, KeyError) as e:
        p.error(str(e))


if __name__ == "__main__":
    main()
