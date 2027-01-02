"""Validate the RM interface and the complete, closed set of runtime files."""

from pathlib import Path
import json
from .controllers import ROOT, STYLES, require
from .inputs import NX, digest, manifest
from .retained import ARC, BANKS, PRIVATE, HORN, ICONS, private_horn
from .banks import PEL, SBKR, SRQR, records
from . import asset_refs

EQUIPMENT = {16: [4097, 4098], 17: [4353, 4354]}
LMT = 0x76820D81


def interface(wasm):
    require(wasm[:8] == b"\0asm\1\0\0\0", "WASM version")
    n = 8

    def count():
        nonlocal n
        x = 0
        for shift in range(0, 35, 7):
            b = wasm[n]
            n += 1
            x |= (b & 127) << shift
            if not b & 128:
                return x
        raise ValueError("Invalid WASM varuint32")

    def name():
        nonlocal n
        size = count()
        n += size
        return wasm[n - size : n].decode()

    imports = []
    exports = []
    while n < len(wasm):
        section = count()
        size = count()
        limit = n + size
        require(limit <= len(wasm), "WASM section out of bounds")
        if section in (2, 7):
            for _ in range(count()):
                if section == 2:
                    module, field = name(), name()
                    require(module == "rm" and field.startswith("rm_") and count() == 0, field)
                    imports.append(field)
                else:
                    field = name()
                    kind = count()
                    require(kind == 0 or (kind == 2 and field == "memory"), field)
                    exports.append(field)
                count()
            require(n == limit, "Invalid WASM import/export section")
        n = limit
    require(
        len(set(imports)) == len(imports)
        and {
            "rm_register_content",
            "rm_hook_add_addr",
            "rm_patch_add",
            "rm_guest_exec",
            "rm_guest_write_bytes",
            "rm_guest_read_bytes",
            "rm_guest_alloc",
        }
        <= set(imports),
        imports,
    )
    require(
        len(set(exports)) == len(exports) and {"rmod_init", "frontier_start", "memory"} <= set(exports), exports
    )
    require(
        all(
            t not in wasm
            for t in (
                b"NRO0",
                b"MOD0",
                b"forge_hook_create",
                b"forge_onInit",
                b"forge_onLoad",
                b"twinsmod_ms",
                b"twinsmod_tf",
                b"fz_twins",
                b"hagyoku",
                b"accel_axe",
                b"xr_ax",
                b"frontier_axe",
                b"frontier_hbg",
                b"frontier_hud",
                b"8-er-weapons",
                b"tarnished",
                "褪色者".encode("utf-8"),
            )
        ),
        "Legacy input leaked into mod",
    )
    return sorted(imports), sorted(exports)


def inventory(mod, asset_dir=ROOT / "assets"):
    expected = {"mod.ini": digest(ROOT / "mod.ini"), "mod.wasm": None}
    for group in manifest().values():
        for rel, size, h in group.values():
            if rel.startswith("plugins/"):
                continue
            expected[(NX / rel).as_posix()] = h
    for w in BANKS:
        p = asset_dir / ("w02-private.arc" if w == 2 else f"w{w:02}.arc")
        path = ARC / f"w{w:02}.arc"
        if w == 12:
            # Compare the decoded entries, independent of zlib version.
            entries, _ = private_horn(p.read_bytes())
            actual_horn = {(n, k): b for n, k, b, _ in records((mod / path).read_bytes())}
            require(actual_horn == entries, "W12 private bank or companion delta mismatch")
            expected[path.as_posix()] = None
        else:
            expected[path.as_posix()] = digest(p)
    hzx = NX / "arc/player/com/hzx"
    for gender in ("f","m"):
        for model in ("2247","2248"):
            for part in ("helm","body","arm","wst","leg"):
                expected[(hzx / gender / model / (part+".arc")).as_posix()] = None
    actual = {p.relative_to(mod).as_posix(): digest(p) for p in mod.rglob("*") if p.is_file()}
    require(set(actual) == set(expected), set(actual) ^ set(expected))
    for path, h in expected.items():
        require(h is None or actual[path] == h, path)
    wasm = (mod / "mod.wasm").read_bytes()
    imports, exports = interface(wasm)
    marker = b'{"icons":'
    require(wasm.count(marker) == 1, "Missing or duplicate stock declarations")
    begin = wasm.index(marker)
    batch = json.loads(wasm[begin : wasm.index(0, begin)])
    require(set(batch) == {"icons", "styles"} and batch["icons"] == ICONS, "Unexpected content catalog")
    trio = batch["styles"]
    counts = [(s["id"], s["weapon"], len(s["moves"])) for s in trio]
    require(counts == [(51002, 2, 30), (51003, 3, 28), (51212, 12, 41)], "Unexpected stock style IDs")
    require(sum(len(m.get("hits", [])) for s in trio for m in s["moves"]) == 81, "Unexpected hit windows")
    require(
        trio[0]["motion_banks"] == [PRIVATE] and all(8000 <= m["motion"] < 8128 for m in trio[0]["moves"]),
        "Hammer bank ownership",
    )
    require(
        trio[2]["motion_banks"] == [HORN] and all(8000 <= m["motion"] < 8128 for m in trio[2]["moves"]),
        "Horn bank ownership",
    )
    armor_imports={"rm_mod_loaded","rm_catalog_v1","rm_style_query_v1","rm_hit_context",
                   "rm_call_set_result","rm_hook_add","rm_event_add"}
    armor_exports={"zx_defense","zx_skills","zx_message","zx_page","zx_active","zx_view","zx_piece",
                   "zx_tick","zx_critical","zx_damage","zx_edge","zx_polish"}
    require(len(imports) == 21+len(armor_imports) and armor_imports <= set(imports), imports)
    require(len(exports) == 10+len(armor_exports) and armor_exports <= set(exports), exports)
    require(wasm.count(b',"armor":[')==2,"Missing full or recipe-free ZX catalog")
    require(wasm.count(b'"forge_recipe":')==5 and wasm.count(b'"upgrade_recipe":')==25,
            "unexpected number of armor recipes")
    gear = {}
    tables = []
    for p in sorted((mod / NX / "table").rglob("*.json")):
        raw = json.loads(p.read_bytes())
        tables.append(raw)
        gear[raw["weapon"]] = [e["id"] for e in raw["equipments"]]
    require(len(tables) == 2 and gear == EQUIPMENT, gear)
    require(sum(len(e["levels"]) for tab in tables for e in tab["equipments"]) > 0, "Missing equipment levels")
    names = []
    total = 0
    pel = 0
    assets = {}
    for p in sorted((mod / NX / "arc").rglob("*.arc")):
        if p.parent == (mod / ARC) or p.is_relative_to(mod / hzx):
            continue
        for name, kind, raw, off in records(p.read_bytes()):
            require("tarnished" not in name.casefold(), ("Excluded asset", name))
            require((name, kind) not in assets, ("Duplicate source asset", name, kind))
            assets[name, kind] = raw if kind in (PEL, SRQR, SBKR) else None
            total += 1
            if kind == LMT:
                require(raw.startswith(b"LMT\0"), name)
                names.append(name)
            if kind == PEL:
                pel += 1
    require(total > 0 and pel > 0, (total, pel))
    require(len(names) == len(set(names)) and names, len(names))
    player = sorted(x for x in names if x.startswith("player\\mot\\"))
    require(player, "Missing player motion banks")
    return dict(
        imports=imports,
        exports=exports,
        files=dict(sorted(actual.items())),
        controllers={n: v[0] for n, v in sorted(STYLES.items())},
        equipment=gear,
        retained=counts,
        icons=batch["icons"],
        references=asset_refs.check(assets, tables),
        source_arc_entries=total,
        source_pel=pel,
        source_lmt=len(names),
        motion_banks=sorted(player + [PRIVATE, HORN]),
    )


if __name__ == "__main__":
    import sys

    print(json.dumps(inventory(Path(sys.argv[1])), ensure_ascii=False, indent=2))
