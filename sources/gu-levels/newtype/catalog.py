"""Compile only graded jewels. Fold retired GU ingredients into their raw materials."""
import csv
import json
import os
import re
import struct
from collections import Counter
from pathlib import Path
from .gu_catalog import gu_products

ROOT = Path(__file__).resolve().parents[2]
BASELINE = "levels-free"
BASE = 242
LIMIT = 349
MAX_MATERIALS = 9


def asset_dir(assets=None):
    root = assets or os.getenv("GRADED_ASSETS") or ROOT / "assets"
    return Path(root).expanduser().resolve() / BASELINE


def q(s):
    return json.dumps(re.sub(r"<[^>]+>", "", s).strip(), ensure_ascii=False)


def retired_ids(source):
    with (source / "对照清单/工房与珠子.csv").open(encoding="utf-8-sig", newline="") as f:
        return {int(v[1]) for v in list(csv.reader(f))[1:1+BASE]}


def ingredients(r):
    return [tuple(map(int, s.split("×"))) for s in r[7].split("、") if s]


# Use the original 8 regular proof and 16 EX proof recipes.
# Retired prototype serials are migrated by item identity, never duplicated.
SECRET = {2: (2, 1), 9: (3, 2)}
MIGRATE = (2, 2, 2, 2, 2, 9, 9, 9, 9, 9)


def secret_title(old, grade, level):
    root = old.split("【")[0]
    return f"{root}【{grade}】"


def compile_catalog(out, assets=None):
    directory = asset_dir(assets)

    def rows(file):
        with (directory / "对照清单" / (file + ".csv")).open(encoding="utf-8-sig", newline="") as f:
            return list(csv.reader(f))[1:]

    mod = directory / "runtime_mods" / "gu-levels"
    table = mod / "romfs" / "nativeNX" / "table"
    all_rows = rows("工房与珠子")
    original = all_rows[BASE:]
    inactive = {3331 + 10*w + k - 1 for w in range(17) for k in range(1,11) if k not in SECRET}
    source_order = {int(r[1]):i for i,r in enumerate(original)}
    craft = [r for r in original if int(r[1]) not in inactive]
    skills = rows("技能对照")
    pool = {int(r[1]): i for i, r in enumerate(craft)}
    previous = (mod / "secret.json").read_bytes()
    localized = json.loads(previous)
    labels = {r["id"]: r for r in localized["items"]}
    native = (table / "itemData.itm").read_bytes()[8:]
    deco = (table / "decoData.deco").read_bytes()[8:]
    unlocks = list(struct.iter_unpack("<HHI8H", (mod / "recipes.bin").read_bytes()))
    registry = json.loads((mod / "gu_levels_rm.json").read_text(encoding="utf-8"))
    items = {r["item_id"]: r["name"] for r in registry["items"]}
    entries = {r["item_id"]: r for r in registry["items"]}
    prices = {r["content_id"]: r for r in registry["recipes"] if r.get("recipe_kind") == "forge"}
    if len(pool) != len(craft) or len(original) != len(unlocks) or len(craft)!=225 or min(pool) < 2991:
        raise ValueError("craft rows and recipe data disagree")
    retired = {}
    for r in all_rows[:BASE]:
        item = int(r[1])
        if r[5] != "GU原条件" or struct.unpack_from("<H", native, item*44)[0] != item:
            raise ValueError(f"not a GU recipe {item}")
        fee = struct.unpack_from("<I", native, item*44+23)[0]
        mats = ingredients(r)
        if not mats or any(k >= 2638 for k, n in mats) or not fee:
            raise ValueError(f"bad subrecipe for {item}")
        retired[item] = (fee, mats)
    trees = [[] for _ in range(LIMIT)]
    for skill in skills:
        tid = int(skill[0])
        if tid == 204:
            skill[3:5] = ["技能等级提升", "已有的装备技能提升 2 级，最多达到各自的等级上限。"]
        elif tid == 205:
            skill[3:5] = ["护石强化", "护石的固有技能和孔内装饰品提供的等级翻倍。"]
        trees[tid].append(skill)
    # skillTypeData serializes level 5..7 before level 1..4.
    native_skills = (table / "skillTypeData.skt").read_bytes()
    for tid, branches in enumerate(trees):
        ids = struct.unpack_from('<7H', native_skills, 8+tid*19+5)
        if list(ids[3:]+ids[:3]) != [int(s[5]) for s in branches]+[0]*(7-len(branches)):
            raise ValueError(f"inconsistent effect levels in tree {tid}")
    gu = list(gu_products(trees, retired))
    registry["recipes"] = [r for r in registry["recipes"] if r["content_id"] not in inactive]
    resolved = set()
    mapping = []
    alternate = []
    primary = len(craft)+len(gu)
    lines = ["// Generated from the current game tables.",
             f"pub const COUNT:usize={primary};",
             f"pub const RECIPES:usize={primary+33};",
             f"pub const EXTENDED:usize={len(craft)};",
             f"pub const MATERIALS:usize={MAX_MATERIALS};",
             "pub static CATALOG:[Jewel;COUNT]=["]
    for i, r in enumerate(craft):
        item = int(r[1])
        socket, lo, source_value, hi, second = struct.unpack_from("<BBBBB", deco, 5*(item-2638))
        tree = lo + hi*256
        if not trees[tree] or socket != int(r[3]) or not 1 <= socket <= 3 or second or not 1 <= source_value <= 10:
            raise ValueError(f"unrecognized jewel row for {item}")
        mix = ingredients(r)
        source = source_order[item]
        mapping.append(source)
        key, order, fee, *parts = unlocks[source]
        api = prices[item]
        if ((key, order, fee) != (item, source+BASE, api["price"])
                or mix != [(v["item"], v["qty"]) for v in api["materials"]]
                or mix != [(a, b) for a, b in zip(parts[::2], parts[1::2]) if a]):
            raise ValueError(f"recipe sources disagree for {item}")
        # Only ordinary materials and new bank IDs are permitted at runtime.
        # Shared raw materials across subrecipes must be debited exactly once.
        merged = Counter()
        for key, qty in mix:
            if key in retired:
                unit, raw = retired[key]
                fee += unit * qty
                for k, n in raw:
                    merged[k] += n * qty
            else:
                merged[key] += qty
        if not 0 < fee <= 65535 or not 0 < len(merged) <= MAX_MATERIALS:
            raise ValueError(f"bad requirements for {item}")
        category = 2 if tree >= 332 else 1 if tree >= 224 else 0
        grade, level = SECRET[source_value] if category == 2 else (socket, source_value)
        if not 1 <= grade <= 4 or not 1 <= level <= len(trees[tree]) <= 7:
            raise ValueError(f"unsupported grade or level for {item}")
        key = (tree, grade, level)
        if key in resolved:
            raise ValueError(f"duplicate combination for {item}")
        resolved.add(key)
        label = labels[item]
        if category == 2:
            for lang in ("chS", "chT"):
                label["name"][lang] = secret_title(label["name"][lang], grade, level)
                intro = label["description"][lang].split("。")[0]
                label["description"][lang] = f"{intro}。Lv.{level}【{grade}】"
        if tree == 204:
            label["description"].update(chS="技能等级提升", chT="技能等級提升")
        if tree == 205:
            label["description"].update(chS="护石强化", chT="護石強化")
        name = label["name"]["chS"] if category == 2 else r[2]
        detail = f"{trees[tree][0][1]} Lv.{level} / {len(trees[tree])}  ·  Lv.{grade} 孔"
        entries[item].update(name=name, description=detail, slots=grade, level=level, tree_id=tree)
        # Catalog clients see the same prices, materials and grade as the
        # local bench. GU's original smith must never issue these items.
        api.update(materials=[dict(item=k,qty=n) for k,n in merged.items()],
                   price=fee,category="分级装饰品",name=name,grade=grade,level=level,tree_id=tree)
        mats = []
        for key, qty in merged.items():
            if key >= 2638 and key not in pool and not 3255 <= key <= 3288:
                raise ValueError(f"unresolvable dependency {item} -> {key}")
            if key in pool and pool[key] >= i:
                raise ValueError(f"cyclic/forward recipe dependency {item} -> {key}")
            mats.append(f"Material{{item:{key},qty:{qty},graded:{pool.get(key,-1)+1}}}")
        mats.extend(["Material::EMPTY"]*(MAX_MATERIALS-len(mats)))
        lines.append("Jewel{" + f"id:{item},name:{q(name)},group:{category},grade:{grade},tree:{tree},level:{level},fee:{fee},unlock:{q(r[5])},materials:[{','.join(mats)}]" + "},")
    def materials(mix):
        values = [f"Material{{item:{k},qty:{n},graded:0}}" for k,n in mix]
        return ",".join(values+["Material::EMPTY"]*(MAX_MATERIALS-len(values)))
    for n, v in enumerate(gu, len(craft)+1):
        label = q(v['name'])
        data = materials(v["choices"][0][1])
        lines.append("Jewel{" + "id:{id},name:".format(**v) + label
                  + ",group:3,grade:{grade},tree:{tree},level:{level},fee:{fee},".format(**v)
                  + 'unlock:"获得过配方所需的全部素材",materials:['+data+']},')
        for index, pair in enumerate(v["choices"]):
            if index:
                alternate.append("("+str(n)+",["+materials(pair[1])+"])")
    lines += ["];",f"pub static ORIGINAL_INDEX:[u16;EXTENDED]={mapping};",
              "pub static ALTERNATE:[(u16,[Material;MATERIALS]);RECIPES-COUNT]=[",
              *[a+',' for a in alternate], "];",
              "pub const SECRET_MIGRATION:[u16;10]="+str(list(MIGRATE))+";",
              "pub static TREES:[Tree;349]=["]
    for tid, branches in enumerate(trees):
        name = branches[0][1] if branches else '胴系统倍加' if tid == 203 else ''
        branches = ','.join(f'Effect{{id:{s[5]},name:{q(s[3])},description:{q(s[4])}}}' for s in branches)
        lines.append(f"Tree{{name:{q(name)},effects:&[{branches}]}},")
    # The Iceborne extensions yield to a native equivalent. Use the same
    # catalog relationships in the fitting screen as in the GU resolver.
    native_ids = {branches[0][1]: i for i, branches in enumerate(trees[:224]) if branches}
    lines += ["];", "pub fn equivalent(t:u16,ranged:bool)->u16 {match t{"]
    for tid in range(224,329):
        key = trees[tid][0][6]
        if key == "剑术／射法":
            lines.append(f"{tid}=>if ranged {{66}} else {{37}},")
        elif key:
            lines.append(f"{tid}=>{native_ids[key]},")
    lines += ["_=>0}}", "pub fn proof(item:u16)->&'static str {match item{"]

    for i in range(3255, 3289):
        lines.append(f"{i}=>{q(items[i])},")
    lines.append('_=>""}}')
    (out/"catalog.rs").write_text("\n".join(lines)+"\n", encoding="utf-8")
    for item in registry['items']:
        if item.get('category') in ('复合珠','冰原珠','秘传珠'):
            item['smithy'] = False
            if item["item_id"] not in pool:
                # Compatibility identities only. They remain readable in an old
                # character's save, without offering a second set of recipes.
                item["description"] = "存档保留"
                labels[item["item_id"]]["description"].update(chS="保留", chT="保留")
    raw = json.dumps(localized, ensure_ascii=False, separators=(',', ':')).encode()
    if len(raw) > 262144:
        raise ValueError(f"localized definitions exceed RM buffer {len(raw)}")
    (out / "secret.json").write_bytes(raw)
    return registry, (mod / "gu_levels_rm.json").read_bytes(), previous
