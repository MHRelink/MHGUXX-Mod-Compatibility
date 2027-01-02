"""Version-scoped checks for integrated assets and local compatibility overlays."""
import json

from hammer import build as hammer
from registry import ensure, read_manifest, resource
import relocate_gu_levels as jewels

HAMMER_PAIR = {"frontier-five": hammer.CURRENT_FRONTIER, "rise-hammer": "0.8.9"}
LEGACY_FRONTIER = "1.2.0"


def selected(ids):
    """Preserve the requested module selection for the standalone 0.9.28 path."""
    return list(ids)


def check_jewels(module, folder):
    """Verify the shared catalog as shipped, without rewriting either monster's claims."""
    ensure(module["version"] == "0.9.28", "unsupported gu-levels version")
    if folder is None:
        return
    root = folder / "gu-levels"
    manifest = read_manifest(root / "mod.ini")
    ensure(manifest["mod"].get("wasm") == "points.wasm", "expected gu-levels points.wasm")
    paths = [*jewels.RUNTIME_FILES, *(jewels.PREFIX + name for name in module["files"])]
    files = {}
    for path in paths:
        local = root / path.removeprefix(jewels.PREFIX)
        ensure(local.is_file() and not local.is_symlink() and local.resolve().is_relative_to(root.resolve()),
               f"missing or invalid gu-levels file: {path}")
        files[path] = local.read_bytes()
    ensure(jewels.runtime_digest(files) in jewels.RUNTIME_DIGESTS.values(),
           "gu-levels files do not match a standalone 0.9.28 build")


def check_hammer(folder):
    src = folder / "frontier-five"
    wasm = (src / "mod.wasm").read_bytes()
    a, b = hammer.data_section(wasm)
    start = wasm.index(b'{"icons":', a, b)
    styles = json.loads(wasm[start:wasm.index(b"\0", start, b)])["styles"]
    style = next((s for s in styles if s["id"] == 51002), None)
    ensure(style and style.get("motion_banks") == [hammer.PRIVATE] and
           len(style["moves"]) == 25 and all(8000 <= m["motion"] < 8128 for m in style["moves"]),
           "missing Frontier 51002 private motion route")
    shared = hammer.Archive(src / hammer.ARC, patched=True)
    other = hammer.Archive(folder.parent / "mods/RiseHammer" / hammer.ARC)
    for name in (hammer.W02, hammer.HIT):
        ensure(shared.entries[shared.by_name[name]] == other.entries[other.by_name[name]],
               f"unmatched Rise Hammer resource {name}")


def integrated_hammer(frontier, folder):
    path = hammer.ARC.as_posix()
    entries = set(map(resource, frontier["archives"][path]))
    require_bank = resource(hammer.INTEGRATED)
    ensure(require_bank in entries and
           require_bank in set(map(resource, frontier["motion_banks"])) and
           not entries.intersection(map(resource, (hammer.W02, hammer.HIT))),
           "Integrated Frontier must leave the shared W02 motion and hit shapes untouched")
    if folder:
        hammer.verify_integrated(folder / "frontier-five", frontier["version"])


def apply(mods, folder=None, *, allow_empty=False):
    """Check integrated builds without changing their claims. Project only the legacy hammer."""
    applied = []
    if "gu-levels" in mods:
        check_jewels(mods["gu-levels"], folder)
        applied.append("gu-levels-shared")
    if HAMMER_PAIR.keys() <= mods.keys():
        frontier = mods["frontier-five"]
        ensure(mods["rise-hammer"]["version"] == HAMMER_PAIR["rise-hammer"],
               "unsupported Rise Hammer version")
        if frontier["version"] in hammer.INTEGRATED_RELEASES:
            integrated_hammer(frontier, folder)
            applied.append("hammer-private")
        else:
            ensure(frontier["version"] == LEGACY_FRONTIER, "unsupported Frontier version")
            if folder:
                check_hammer(folder)
            path = hammer.ARC.as_posix()
            entry = resource(hammer.W02)
            for key in HAMMER_PAIR:
                ensure(entry in mods[key]["archives"][path], "unexpected W02 declaration")
            # Only this exact Rise member is identical in the two deltas.
            frontier["motion_banks"].append(hammer.PRIVATE)
            frontier["archives"][path].append(resource(hammer.PRIVATE))
            frontier["_identical"] = {(resource(path), entry, "rise-hammer")}
            applied.append("hammer")
    ensure(applied or allow_empty, "no supported overlay pair selected")
    return applied
