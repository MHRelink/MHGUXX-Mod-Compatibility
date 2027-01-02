"""Register a reviewed source tree or a GitHub pointer. Never execute project code."""

from __future__ import annotations

import re
import stat
import tempfile
from pathlib import Path
from urllib.parse import quote

from observed import regular
from registry import MODULE_ID, ROOT, clean, ensure, load, public_text, save


CODE = {".rs", ".c", ".h", ".cpp", ".hpp", ".cc", ".cxx", ".hxx", ".inc", ".s", ".asm",
        ".lua", ".py", ".cs", ".zig", ".wat", ".go", ".ts", ".js"}
TEXT = CODE | {".md", ".toml", ".json", ".csv", ".tsv", ".cmake", ".sh", ".ps1",
               ".yml", ".yaml", ".def", ".ld", ".in", ".xml", ".csproj", ".props", ".targets"}
NAMES = {"Cargo.lock", "CMakeLists.txt", "Makefile", "LICENSE", "NOTICE", "mod.ini",
         "requirements.txt", "go.mod", "go.sum", "exported.txt", "exports.map", "THIRD_PARTY_NOTICES.txt",
         "说明.txt", "曙光双刀-使用说明.txt", "通用包说明.txt", "combat.ini", "monster_hide.ini",
         "monster_teleport.ini", "three_palicos.ini", "bow_spread.ini", "quest_slowmo.ini"}
SKIP_DIRS = {"node_modules", "target", "__pycache__", "runtime_mods", "romfs", "nativenx"}
BASE = {"schema", "id", "entry", "build"}
LINK = {"repo", "ref", "visibility"}
LOCAL = {"authors", "permission"}


def plain(path):
    info = regular(path)
    ensure(stat.S_ISDIR(info.st_mode) or (stat.S_ISREG(info.st_mode) and info.st_nlink == 1),
           f"expected an unlinked file or directory: {path}")


def relative(name):
    ensure(clean(name) and not re.search(r'[\\:*?"<>|]', name), f"invalid path: {name}")
    for part in name.split("/"):
        ensure(part and (not part.startswith(".") or part == ".cargo") and part == part.rstrip(" .")
               and not re.fullmatch(r"(?i:con|prn|aux|nul|com[1-9]|lpt[1-9])(?:\..*)?", part),
               f"invalid path component: {part!r}")
    return name


def tree(folder, *, registered):
    """Inventory only the explicitly selected project. Keep the exact UTF-8 bytes."""
    plain(folder)
    ensure(folder.is_dir(), f"expected a source directory: {folder}")
    files = {}

    def visit(parent):
        seen = set()
        for path in sorted(parent.iterdir()):
            plain(path)
            if registered and path == folder / "source.json":
                continue
            name = relative(path.relative_to(folder).as_posix())
            if parent.name == ".cargo":
                ensure(path.name == "config.toml" and path.is_file(), "only .cargo/config.toml is supported")
            key = path.name.casefold()
            ensure(key not in seen and key != "source.json", f"reserved or ambiguous file: {name}")
            seen.add(key)
            if path.is_dir():
                ensure(key not in SKIP_DIRS, f"exclude generated or game directory: {name}")
                visit(path)
                continue
            ensure(path.name != ".cargo", "expected .cargo directory")
            ensure(path.is_file() and (path.suffix.lower() in TEXT or path.name in NAMES),
                   f"unsupported source file: {name}")
            data = path.read_bytes()
            text = data.decode("utf-8-sig")
            try:
                public_text(text)
            except ValueError as e:
                raise ValueError(f"{name}: {e}") from e
            ensure(key not in {"compatibility.json", "review.json"}, f"remove local capture or draft: {name}")
            files[name] = data

    visit(folder)
    return files


def validate(record, files, *, shared=False):
    ensure(isinstance(record, dict) and BASE <= record.keys(), "missing source fields")
    ensure(type(record["schema"]) is int and record["schema"] == 1, "unknown source schema")
    ident = record["id"]
    ensure(isinstance(ident, str) and MODULE_ID.fullmatch(ident), "invalid source ID")
    relative(ident.lstrip("."))
    ensure(ident.casefold() not in {".git", "readme.md"}, "reserved project name")
    linked = "repo" in record
    fields = BASE | (LINK if linked else LOCAL)
    ensure(fields <= record.keys() <= fields | (set() if shared else {"uses"}),
           f"{ident}: supply one source location and all its required fields")
    entry, build = relative(record["entry"]), relative(record["build"])
    uses = record.get("uses", [])
    ensure(isinstance(uses, list) and all(isinstance(v, str) and MODULE_ID.fullmatch(v) for v in uses)
           and len(uses) == len(set(uses)), f"{ident}: invalid shared dependencies")
    if linked:
        ensure(not files, f"{ident}: linked projects must not carry a second source copy")
        ensure(clean(record["repo"]) and re.fullmatch(r"[A-Za-z0-9-]+/[A-Za-z0-9_.-]+", record["repo"])
               and record["repo"].split("/")[1] not in {".", ".."}, "expected GitHub owner/repository")
        ensure(clean(record["ref"]) and re.fullmatch(r"[A-Za-z0-9_-][A-Za-z0-9_./-]*", record["ref"])
               and ".." not in record["ref"] and "//" not in record["ref"]
               and not record["ref"].endswith("/"), "invalid Git ref")
        ensure(record["visibility"] in ("public", "private"), "declare public or private visibility")
    else:
        authors = record["authors"]
        ensure(isinstance(authors, list) and authors and all(clean(a) for a in authors)
               and len(authors) == len(set(authors)) and clean(record["permission"]),
               f"{ident}: record authors and permission to publish and modify")
        for field in [*authors, record["permission"]]:
            public_text(field)
        ensure(entry in files and Path(entry).suffix.lower() in CODE and files[entry].strip(),
               f"{ident}: missing source entry {entry}")
        ensure(build != entry and build in files and files[build].strip(),
               f"{ident}: missing build instructions or script {build}")


def projects(owners, root=ROOT):
    """Load both catalogs. Legacy metadata-only modules remain valid."""
    result = {}
    for group in ("shared", "sources"):
        base = root / group
        rows = result[group] = {}
        seen = set()
        if not base.exists() and not base.is_symlink():
            continue
        plain(base)
        for folder in sorted(base.iterdir()):
            plain(folder)
            if folder.name == "README.md" and folder.is_file():
                continue
            ident = folder.name
            ensure(folder.is_dir() and ident.casefold() not in seen, f"invalid project: {folder}")
            seen.add(ident.casefold())
            plain(folder / "source.json")
            record = load(folder / "source.json")
            validate(record, tree(folder, registered=True), shared=group == "shared")
            ensure(record["id"] == ident, f"{ident}: source folder ID mismatch")
            if group == "sources":
                linked_to_owner(record, owners, result["shared"])
            rows[ident] = record
    return result


def linked_to_owner(record, owners, shared):
    ident = record["id"]
    ensure(ident in owners, f"{ident}: register the module or reserve it first")
    missing = set(record.get("uses", [])) - shared.keys()
    ensure(not missing, f"{ident}: unknown shared project(s): {sorted(missing)}")


def register_source(record, owners, *, folder=None, shared=False, root=ROOT, dry_run=False):
    """Preview the validated public record and file list, or create the project."""
    catalog = projects(owners, root)
    group = "shared" if shared else "sources"
    ensure(("repo" in record) == (folder is None), "choose local code or an external repository")
    files = tree(folder, registered=False) if folder is not None else {}
    validate(record, files, shared=shared)
    if not shared:
        linked_to_owner(record, owners, catalog["shared"])
    ident = record["id"]
    ensure(ident.casefold() not in {k.casefold() for k in catalog[group]}, f"{ident}: already registered")
    target = root / group / ident
    if dry_run:
        prefix = target.relative_to(root).as_posix()
        return {"target": prefix, "record": record,
                "files": [f"{prefix}/{name}" for name in sorted([*files, "source.json"])]}
    # Publish only a complete project. A failed write must not break subsequent catalog reads.
    with tempfile.TemporaryDirectory(dir=root, prefix=".source-") as tmp:
        stage = Path(tmp) / ident
        stage.mkdir()
        for name, data in files.items():
            path = stage / name
            path.parent.mkdir(parents=True, exist_ok=True)
            with path.open("xb") as out:
                out.write(data)
        save(stage / "source.json", record)
        target.parent.mkdir(exist_ok=True)
        plain(target.parent)
        ensure(not target.exists() and not target.is_symlink(), f"{ident}: already registered")
        stage.rename(target)
    return target


def location(record, field="entry", group="sources"):
    if "repo" in record:
        return f"https://github.com/{record['repo']}/blob/{record['ref']}/{quote(record[field])}"
    return f"{group}/{record['id']}/{record[field]}"
