"""Version-scoped projections for the two locally generated compatibility overlays."""
import json

from hammer import build as hammer
from items import build as items
from registry import ensure, resource

ITEM_PAIR = {"anjanath-lab": "1.1.0", "gu-levels": "0.9.21"}
HAMMER_PAIR = {"frontier-five": "1.2.0", "rise-hammer": "0.8.9"}
DIANSHU_PAIR = {"anjanath-lab": "1.1.0", "dianshu-rm": "3.2.0"}


def selected(ids):
    # Only fold the three companion registrations into their owner when complete.
    found = set(items.PROVIDERS).intersection(ids)
    if found:
        ensure(found == set(items.PROVIDERS) and ITEM_PAIR.keys() <= set(ids),
               "incomplete item overlay or unrelated catalog provider")
    return [k for k in ids if k not in items.PROVIDERS]


def check_items(folder, enabled):
    ensure(set(items.PROVIDERS) <= set(enabled), "enable all three catalog modules")
    gu = folder / "gu-levels"
    ini = items.module(gu, "gu-levels", "0.9.21", "wasm", "points.wasm")
    ensure((gu / "secret.json").read_bytes() == items.PROVIDER, "expected four-part catalog")
    items.discovery((gu / "points.wasm").read_bytes(), verify=True)
    for key, batch in items.catalogs(gu).items():
        ensure(ini["dependencies"][key] == items.RANGE, f"missing dependency {key}")
        provider = folder / key
        items.module(provider, key, "0.9.21", "wasm", "shared.wasm")
        ensure((provider / "shared.wasm").read_bytes() == items.registrar(batch),
               f"unexpected {key} item declarations")
    for name in ("content.json", "actions.json"):
        data = json.loads((folder / "anjanath-lab" / name).read_bytes())
        numbers = list(range(items.NEW, items.NEW+8))
        ensure([x["id"] for x in data["items"]] == numbers, f"wrong item IDs in {name}")
        lots = data["monsters"][0]["controller"]["rewards"]
        ensure([len(l["items"]) for l in lots] == [6, 3, 1] and
               all(t[2] in numbers for lot in lots for t in lot["items"]),
               f"wrong reward IDs in {name}")
    for name, carve in ((items.ENEMY, True), (items.QUEST, False)):
        items.archive((folder / "anjanath-lab" / name).read_bytes(), carve, verify=True)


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


def apply(mods, folder=None, enabled=(), *, allow_empty=False):
    """Change the active declarations before scanning. Never discard a finding."""
    applied = []
    for pair in (ITEM_PAIR, HAMMER_PAIR, DIANSHU_PAIR):
        if not pair.keys() <= mods.keys():
            continue
        ensure(all(mods[k]["version"] == v for k, v in pair.items()), f"unsupported overlay {pair}")
        if pair == DIANSHU_PAIR:
            # dianshu-rm yields the eight IDs owned by Anjanath; the runtime
            # filters its own batch and does not claim these rows.
            claims = mods["dianshu-rm"]["claims"]
            item_claim = {"type": "item", "first": 2991, "last": 3187}
            recipe_claim = {"type": "forge_recipe", "first": 3119, "last": 3187}
            ensure(claims.count(item_claim) == 1 and claims.count(recipe_claim) == 1,
                   "dianshu-rm item or recipe claims changed")
            claims[claims.index(item_claim)] = {"type": "item", "first": 2991, "last": 3179}
            claims[claims.index(recipe_claim)] = {"type": "forge_recipe", "first": 3119, "last": 3179}
            applied.append("dianshu-yield")
        elif pair == ITEM_PAIR:
            if folder:
                check_items(folder, enabled)
            claims = mods["anjanath-lab"]["claims"]
            original = {"type": "item", "first": items.OLD, "last": items.OLD+7}
            ensure(claims.count(original) == 1, "Monster-Ports material reservation changed")
            claims[claims.index(original)] = {"type": "item", "first": items.NEW, "last": items.NEW+7}
            mods["gu-levels"]["original_tables"].remove("item")
            applied.append("items")
        else:
            if folder:
                check_hammer(folder)
            frontier = mods["frontier-five"]
            path = hammer.ARC.as_posix()
            entry = resource(hammer.W02)
            for k in pair:
                ensure(entry in mods[k]["archives"][path], "unexpected W02 declaration")
            # Both deltas carry the same compressed Rise member. Frontier
            # plays its moves from a separately declared private bank.
            frontier["motion_banks"].append(hammer.PRIVATE)
            frontier["archives"][path].append(resource(hammer.PRIVATE))
            frontier["_identical"] = {(resource(path), entry, "rise-hammer")}
            applied.append("hammer")
    ensure(applied or allow_empty, "no supported overlay pair selected")
    return applied
