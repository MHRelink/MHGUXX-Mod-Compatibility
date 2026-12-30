"""Create a metadata draft for a new module from an unpacked Relink directory."""

import argparse
import json
from pathlib import Path

from registry import MODULE_ID, ROOT, ensure, import_trace, read_manifest, save, validate_data, write_hooks


def draft(folder, group, owner, trace=None, extra=None):
    cfg = read_manifest(folder / "mod.ini")
    section = cfg["mod"]
    ident = section["id"]
    ensure(MODULE_ID.fullmatch(ident) and ident == folder.name, "folder must match mod.ini ID")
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
    for section_name, field in (("dependencies", "requires"), ("requires", "requires"),
                                ("conflicts", "conflicts")):
        if section_name in cfg:
            meta.setdefault(field, []).extend(cfg[section_name])
    validate_data(meta)
    return meta, hooks


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("folder", nargs="?", type=Path)
    p.add_argument("--owner")
    p.add_argument("--group", choices=["team", "rm-api"])
    p.add_argument("--snapshot", type=Path, help="build an isolated draft from a Relink v1 capture")
    p.add_argument("--id", help="loaded module to draft")
    p.add_argument("--out", type=Path, help="new directory for draft metadata and review.json")
    p.add_argument("--installed", type=Path, help="optional matching runtime_mods root")
    p.add_argument("--json", action="store_true", help="also print the draft review as JSON")
    p.add_argument("--trace", type=Path)
    p.add_argument("--companion", type=Path, action="append")
    a = p.parse_args(argv)
    try:
        if a.snapshot:
            from capture_draft import write_candidate

            ensure(a.id and a.out and not (a.folder or a.trace or a.companion),
                   "--snapshot requires --id and --out, without folder, trace or companion")
            report = write_candidate(a.snapshot, a.id, a.out, owner=a.owner, group=a.group, folder=a.installed)
            if a.json:
                print(json.dumps(report, ensure_ascii=False, indent=2))
            else:
                print(f"{a.id} · 草稿 {a.out} · 新增 {len(report['appended_hooks'])} 条入口或补丁")
                print(*report["warnings"], "请核对 review.json，正式登记未修改。", sep="\n")
            return
        ensure(a.folder and a.owner and a.group and not (a.id or a.out or a.installed or a.json),
               "manifest registration requires folder, --owner and --group")
        m, h = draft(a.folder, a.group, a.owner, a.trace, a.companion)
        path = ROOT / "mods" / m["id"]
        path.mkdir(exist_ok=False)
        save(path / "mod.json", m)
        write_hooks(path / "hooks.csv", h)
        print(
            f"{m['id']}: {len(h)} trace entries. Review scopes, claims, archive members and evidence before committing."
        )
    except (OSError, ValueError, KeyError, AttributeError, TypeError, IndexError) as e:
        p.error(str(e))


if __name__ == "__main__":
    main()
