"""Read declarative ownership data. No game process, package or executable is loaded."""

from __future__ import annotations

import configparser
import csv
import json
import re
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ID = re.compile(r"[a-zA-Z0-9][a-zA-Z0-9_.-]{0,47}")
# Relink's name_ok also permits leading punctuation. Never accept path components.
MODULE_ID = re.compile(r"(?!\.{1,2}\Z)[a-zA-Z0-9_.-]{1,48}")
VERSION = re.compile(r"[0-9]+(?:\.[0-9]+)*(?:[-+][a-zA-Z0-9.+_-]+)?")
KINDS = {
    "item",
    "quest",
    "species",
    "reward",
    "map",
    "style",
    "art",
    "equipment",
    "weapon_type",
    "weapon_icon",
    "monster_icon",
    "effect",
    "sound",
    "model",
    "trait",
    "forge_recipe",
    "shop_recipe",
}
FIELDS = ["offset", "kind", "phase", "priority", "size", "writes", "scope", "disabled_by"]
PHASE = {"1": "before", "2": "around", "3": "after", "4": "replace"}
GROUPS = {"team", "rm-api", "engine"}
EXTRA = {"notes", "abi", "exports", "requires", "conflicts", "port", "original_tables", "motion_banks",
         "windows_native", "unified_wasm"}
NEEDED = {
    "schema",
    "id",
    "name",
    "version",
    "owner",
    "group",
    "kind",
    "game",
    "api",
    "evidence",
    "claims",
    "files",
    "archives",
}


def ensure(test, why):
    if not test:
        raise ValueError(why)


def module_version(value):
    """Relink accepts a single v/V prefix. Keep all digits and suffixes significant."""
    if isinstance(value, str) and value.startswith(("v", "V")) and VERSION.fullmatch(value[1:]):
        return value[1:]
    return value


def same_field(key, a, b):
    return module_version(a) == module_version(b) if key == "version" else a == b


def windows_entry(section):
    """Only accept the single Windows entry and fixed ABI used by the alternate build."""
    entry = section.get("native_windows_x86_64")
    abi = section.get("native_abi_min")
    if (section.get("kind") == "native" and "wasm" not in section and entry
            and re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*\.dll", entry)
            and section.get("native") == entry and abi and abi.isdecimal()
            and section.get("native_abi_max") == abi):
        return entry, abi
    return None


def is_windows_build(meta, entry):
    alt = meta.get("windows_native")
    return bool(alt and entry == (alt["entry"], str(alt["abi"])))


def manifest_build(cfg):
    """Keep entry points local. A capture alone only reports the kind and version."""
    m = cfg["mod"]
    if m["kind"] == "wasm":
        return {"_wasm_entry": (m.get("wasm"), any(k.startswith("native") for k in m),
                                dict(cfg["conflicts"]) if "conflicts" in cfg else {})}
    return {"_windows_entry": entry} if (entry := windows_entry(m)) else {}


def installed_build(meta, row):
    """Resolve a versioned installation without reassigning the individual ports."""
    # Existing rebuild tools pass windows_entry() directly (a tuple or None).
    # A legacy entry never supplies evidence for the unified WASM variant.
    if row is None or isinstance(row, tuple):
        row = {"_windows_entry": row}
    unified = meta.get("_unified_wasm")
    alt = meta.get("unified_wasm")
    if alt and "_wasm_entry" in row and row["_wasm_entry"][0] == alt["entry"]:
        ensure(same_field("version", row.get("version"), alt["version"]),
               f"{meta['id']}: version differs from unified WASM entry")
    if (unified and row.get("kind") == "wasm"
            and same_field("version", row.get("version"), unified["version"])):
        if "_wasm_entry" in row:
            ensure(row["_wasm_entry"] == (alt["entry"], False, dict.fromkeys(alt["conflicts"], "*")),
                   f"{meta['id']}: unified WASM entry or conflicts differ from catalog")
        return unified
    if not is_windows_build(meta, row.get("_windows_entry")):
        return meta
    alt = meta["windows_native"]
    result = dict(meta, kind="native", abi=[alt["abi"], alt["abi"]], exports=alt["exports"])
    del result["windows_native"]
    return result


def read_manifest(path):
    """Read the same case-sensitive Relink metadata for draft, check and preview."""
    cfg = configparser.ConfigParser(
        interpolation=None, delimiters=("=",), inline_comment_prefixes=("#", ";")
    )
    cfg.optionxform = str
    # The loader starts in [mod] and treats leading whitespace as indentation only.
    lines = [s.strip() for s in path.read_text("utf-8-sig").splitlines()]
    first = next((s for s in lines if s and not s.startswith(("#", ";"))), "")
    if not first.startswith("["):
        lines.insert(0, "[mod]")
    try:
        cfg.read_string("\n".join(lines), source=str(path))
    except configparser.Error as exc:
        raise ValueError(f"{path}: {exc}") from exc
    ensure("mod" in cfg and not cfg.defaults(), f"{path}: invalid [mod] section")
    cfg["mod"].setdefault("kind", "lua")
    cfg["mod"].setdefault("api", "1")
    return cfg


def unique(pairs):
    out = {}
    for key, value in pairs:
        ensure(key not in out, f"duplicate JSON key {key}")
        out[key] = value
    return out


def load(path):
    ensure(not path.is_symlink(), f"no links: {path}")
    try:
        return json.loads(path.read_text("utf-8-sig"), object_pairs_hook=unique)
    except ValueError as e:
        raise ValueError(f"{path}: {e}") from e


def save(path, obj):
    path.write_text(json.dumps(obj, indent=2, ensure_ascii=False) + "\n", encoding="utf8")


def clean(value):
    return isinstance(value, str) and value.strip() and not any(ord(c) < 32 for c in value)


def public_text(value):
    """Catch common local paths and key material in team submissions, including free text."""
    ensure("\0" not in value and "PRIVATE KEY-----" not in value and not re.search(
        r"(?i)(?<![a-z0-9_])[a-z]:[\\/]|\bfile://|(?<!\w)/(?:home|Users|root)/", value
    ), "remove binary data, keys or local paths before sharing")


def resource(name):
    ensure(clean(name), "empty resource")
    path = name.strip().replace("\\", "/").casefold()
    ensure(
        ":" not in path and all(x not in {"", ".", ".."} for x in path.split("/")),
        f"invalid resource path: {name}",
    )
    path = path.removeprefix("romfs/").removeprefix("nativenx/")
    ensure(path, "empty resource")
    return path


@dataclass(frozen=True)
class Hook:
    start: int
    kind: str
    phase: str
    priority: int
    size: int
    writes: str = ""
    scope: str = ""
    disabled_by: str = ""

    def record(self):
        return [
            hex(self.start),
            self.kind,
            self.phase,
            self.priority,
            self.size,
            self.writes,
            self.scope,
            self.disabled_by,
        ]

    @property
    def end(self):
        return self.start + self.size


def parse_hook(row):
    start, kind, phase, priority, size, writes, scope, condition = row
    ensure(re.fullmatch(r"0x[0-9a-fA-F]{1,8}", start), "offset must be main-relative 0x hex")
    start, priority, size = int(start, 16), int(priority), int(size)
    ensure(kind in {"hook", "insn", "patch", "vtable"}, f"bad kind {kind}")
    ensure(
        0 <= start and 0 < size and start + size <= 2**32 and -(2**31) <= priority < 2**31,
        "invalid range",
    )
    if kind in {"patch", "vtable"}:
        ensure(phase == "exclusive" and not writes, "patches/vtables need exclusive")
    else:
        ensure(phase in {"before", "after", "around", "replace", "exclusive"}, "unknown phase")
        ensure(size == 4 and start % 4 == 0, "function/instruction should be one aligned ARM word")
        ensure(kind != "insn" or phase in {"before", "after"}, "invalid instruction phase")
    if writes:
        ensure(
            all(re.fullmatch(r"r[0-3]|result|sp\+\d+|s\d+", x) for x in writes.split("|")),
            "bad write targets",
        )
    if scope:
        ensure(
            re.fullmatch(r"(?:species:[1-9][0-9]*|style:[1-9][0-9]*:r[0-3])", scope), "bad hook scope"
        )
        marker, number, *_ = scope.split(":")
        if marker == "style":
            ensure(
                kind == "hook"
                and phase in {"before", "around", "after"}
                and 10 <= int(number) <= 65535,
                "style filtering needs a function hook and custom style ID",
            )
        else:
            ensure(1 <= int(number) <= 4095, "invalid species scope")
    if condition:
        ensure(re.fullmatch(r"[a-zA-Z0-9_.-]+=[a-zA-Z0-9_.-]+", condition), "bad condition")
    return Hook(start, kind, phase, priority, size, writes, scope, condition)


def read_hooks(path):
    ensure(not path.is_symlink(), f"no links: {path}")
    with path.open(encoding="utf-8-sig", newline="") as f:
        rows = csv.reader(f, strict=True)
        ensure(next(rows, None) == FIELDS, f"{path}: bad hook header")
        result = []
        for row in rows:
            try:
                result.append(parse_hook(row))
            except ValueError as e:
                raise ValueError(f"{path}:{rows.line_num}: {e}") from e
        return result


def write_hooks(path, hooks):
    with path.open("w", encoding="utf8", newline="") as f:
        w = csv.writer(f, lineterminator="\n")
        w.writerow(FIELDS)
        for h in sorted(hooks, key=lambda row: (row.start, row.kind, row.phase, row.priority)):
            w.writerow(h.record())


def import_trace(path, owner):
    """The GU hook_audit export stores patch length in its priority column."""
    result = []
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = csv.DictReader(stream, strict=True)
        ensure(
            rows.fieldnames == ["type", "address", "offset", "phase", "priority", "seq", "owner"],
            "unexpected hook_audit CSV",
        )
        for r in rows:
            if r["owner"] != owner:
                continue
            off, prio = int(r["offset"], 16), int(r["priority"])
            ensure(int(r["address"], 16) == 0x200000 + off, "wrong GU main base")
            kind = r["type"]
            patch = kind == "patch"
            phase = "exclusive" if patch else PHASE.get(r["phase"])
            result.append(
                parse_hook(
                    [hex(off), kind, phase, 0 if patch else prio, prio if patch else 4, "", "", ""]
                )
            )
    return result


def check_claim(c):
    ensure(
        isinstance(c, dict) and set(c) in ({"type", "first"}, {"type", "first", "last"}),
        f"bad claim: {c}",
    )
    k, lo, hi = c["type"], c["first"], c.get("last", c["first"])
    ensure(k in KINDS or re.fullmatch(r"(equipment|model):\d+", k), f"unknown ID space {k}")
    ensure(type(lo) is int and type(hi) is int and 0 <= lo <= hi < 2**32, f"bad ID range: {c}")
    if k == "style":
        ensure(10 <= lo and hi <= 65535, "invalid custom style ID")
    if k == "equipment" or k.startswith("equipment:"):
        ensure(
            256 <= lo <= hi <= 65535 if k == "equipment" else hi < 256,
            "equipment below 256 must be class scoped, 256+ global",
        )
    return k, lo, hi


def validate_data(meta):
    ensure(
        isinstance(meta, dict) and NEEDED <= meta.keys() <= NEEDED | EXTRA,
        f"missing/extra fields: {(NEEDED - meta.keys()) | (meta.keys() - NEEDED - EXTRA)}",
    )
    ensure(type(meta["schema"]) is int and meta["schema"] == 1, "unknown schema")
    ensure(all(clean(meta[k]) for k in ("id", "name", "owner", "version", "game")), "empty field")
    ensure(MODULE_ID.fullmatch(meta["id"]) and VERSION.fullmatch(module_version(meta["version"])),
           "invalid ID/version")
    is_engine = meta["kind"] == "engine-module"
    ensure(meta["kind"] in {"native", "wasm", "lua", "engine-module"} and meta["group"] in GROUPS, "kind/group")
    ensure(is_engine == (meta["group"] == "engine"), "engine group/kind mismatch")
    ensure(
        type(meta["api"]) is int
        and (meta["api"] == 0 if is_engine else meta["api"] > 0)
        and VERSION.fullmatch(meta["game"]),
        "game/API",
    )
    ensure(not (is_engine and meta.get("exports")), "engine-module cannot declare RM host exports")
    ev = meta["evidence"]
    ensure(
        set(ev) == {"hooks", "resources", "content"} and all(clean(s) for s in ev.values()),
        "declare evidence and any unknowns",
    )
    if "abi" in meta:
        lo, hi = meta["abi"]
        ensure(
            meta["kind"] == "native"
            and type(lo) is int
            and lo > 0
            and (hi is None or type(hi) is int and lo <= hi),
            "invalid ABI limits",
        )
    if "port" in meta:
        ensure(meta["port"] == meta["id"], "foreign port ID")
    if "unified_wasm" in meta:
        alt = meta["unified_wasm"]
        ensure(meta["kind"] == "wasm" and "port" in meta and isinstance(alt, dict)
               and set(alt) == {"name", "version", "entry", "components", "conflicts"}
               and clean(alt["name"]) and clean(alt["version"]) and VERSION.fullmatch(alt["version"])
               and not same_field("version", alt["version"], meta["version"])
               and clean(alt["entry"]) and re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*\.wasm", alt["entry"]),
               "invalid unified WASM build")
        parts, conflicts = alt["components"], alt["conflicts"]
        ensure(isinstance(parts, dict) and len(parts) > 1 and parts.get(meta["id"]) == meta["version"]
               and all(isinstance(k, str) and MODULE_ID.fullmatch(k) and clean(v)
                       and VERSION.fullmatch(module_version(v)) for k, v in parts.items()),
               "invalid unified WASM components")
        ensure(isinstance(conflicts, list) and all(clean(k) and MODULE_ID.fullmatch(k) for k in conflicts)
               and len(set(conflicts)) == len(conflicts) and meta["id"] not in conflicts
               and parts.keys() - {meta["id"]} <= set(conflicts), "invalid unified WASM conflicts")
    if "windows_native" in meta:
        alt = meta["windows_native"]
        ensure(meta["kind"] == "wasm" and "port" in meta and "exports" not in meta
               and isinstance(alt, dict) and set(alt) == {"entry", "abi", "exports"}
               and isinstance(alt["entry"], str)
               and re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*\.dll", alt["entry"])
               and type(alt["abi"]) is int and alt["abi"] > 0,
               "invalid Windows native alternative")
        symbols = alt["exports"]
        ensure(isinstance(symbols, list) and all(isinstance(v, str) and ID.fullmatch(v)
               and v != meta["id"] for v in symbols) and len(set(symbols)) == len(symbols),
               "invalid Windows native exports")
    for field in [
        "requires",
        "conflicts",
        "exports",
        "notes",
        "files",
        "original_tables",
        "motion_banks",
    ]:
        values = meta.get(field, [])
        ensure(
            isinstance(values, list)
            and all(clean(x) for x in values)
            and len(values) == len(set(values)),
            f"invalid {field}",
        )
        if field in {"requires", "conflicts", "exports"}:
            pattern = ID if field == "exports" else MODULE_ID
            ensure(all(pattern.fullmatch(s) and s != meta["id"] for s in values), f"invalid {field}")
    ensure(not set(meta.get("requires", [])) & set(meta.get("conflicts", [])),
           "same module required and excluded")
    ensure(set(meta.get("original_tables", [])) <= KINDS, "bad table")
    ensure(
        isinstance(meta["archives"], dict) and isinstance(meta["claims"], list), "bad claims/archives"
    )
    for c in meta["claims"]:
        check_claim(c)
    for path in meta.get("motion_banks", []):
        ensure(resource(path).startswith("player/mot/"), "expected a player motion bank")
    paths = [resource(x) for x in meta["files"]]
    ensure(len(set(paths)) == len(paths), "duplicate normalized path")
    seen = set()
    for arc, entries in meta["archives"].items():
        key = resource(arc)
        ensure(
            key in paths and key.endswith(".arc") and key not in seen, "ARC must appear in files once"
        )
        seen.add(key)
        ensure(
            isinstance(entries, list) and entries and len(set(map(resource, entries))) == len(entries),
            "empty or duplicate ARC entries",
        )


def registry(root=ROOT):
    result = {}
    ids = set()
    base = root / "mods"
    ensure(base.is_dir() and not base.is_symlink(), "missing mods directory")
    for d in sorted(base.iterdir()):
        ensure(d.is_dir() and not d.is_symlink() and MODULE_ID.fullmatch(d.name), f"bad folder {d}")
        ensure(d.name.casefold() not in ids, f"ambiguous module ID {d.name}")
        ids.add(d.name.casefold())
        ensure({p.name for p in d.iterdir()} == {"mod.json", "hooks.csv"}, f"{d.name}: metadata only")
        m = load(d / "mod.json")
        try:
            validate_data(m)
            ensure(d.name == m["id"], "module ID / directory mismatch")
            m["hooks"] = read_hooks(d / "hooks.csv")
        except (TypeError, KeyError, AttributeError, ValueError) as e:
            raise ValueError(f"{d.name}: {e}") from e
        result[d.name] = m
    ensure(result, "empty registry")
    for meta in result.values():
        for key, version in meta.get("unified_wasm", {}).get("components", {}).items():
            part = result.get(key, {})
            ensure(part.get("port") == key and part["version"] == version
                   and all(part[k] == meta[k] for k in ("kind", "owner", "game", "api", "group")),
                   f"{meta['id']}: missing or incompatible unified WASM component {key}@{version}")
    return result
