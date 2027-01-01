"""Read local plaintext Frontier tables. No game process, package or GU writes."""
from __future__ import annotations

import hashlib
import re
import struct
from collections import Counter, defaultdict
from pathlib import Path

# These names are future destinations. A source index never assigns a GU slot.
TARGETS = {
    "hunter": ("猎人装饰珠", "hunter", "hunter_decoration"),
    "cuff": ("猎人纽扣扩展槽", "hunter", "hunter_cuff"),
    "palico": ("随从猫扩展槽", "palico", "palico_extension"),
}
CUFFS = {1: "S 纽扣", 2: "P 纽扣", 8: "SZ 纽扣", 9: "PZ 纽扣", 11: "秘传纽扣"}
CATS = {3: "猫珠", 4: "特殊猫珠 P"}
TOWER = {5: "天廊秘石", 6: "天廊武器印", 7: "天廊防具印", 10: "天廊辿异印"}
# Key, header pointer, number of non-padding pointers (including ID zero).
PAC_TABLES = (
    ("hunter", 0xA20, 225), ("palico", 0xD3C, 56),
    ("zenith", 0xFB4, 53), ("activation", 0xA1C, 535),
)
# Reference material only. The three GU destinations have no recipe defaults.
RECIPES = ((0x44, 3, "hunter"), (0x2C0, 87, "cuff"),
           (0x750, 337, "cuff"), (0xB48, 518, "hunter"))
ARMOR = (("头", 14594), ("身", 13462), ("腕", 13452), ("腰", 13708), ("腿", 13514))


def require(ok, message):
    if not ok:
        raise ValueError(message)


class Resource:
    def __init__(self, path: Path, magic: bytes, version: int, header: int):
        self.raw = path.read_bytes()
        self.sha256 = hashlib.sha256(self.raw).hexdigest()
        self.header = header
        require(len(self.raw) >= header and self.raw[:4] == magic
                and self.u32(4) == version and self.u32(12) == header,
                f"{path.name} 格式或版本不匹配，需要已展开的本地表")
        starts = sorted({self.u32(i) for i in range(16, header, 4) if self.u32(i) >= header})
        require(starts and starts[-1] < len(self.raw), "分区越界")
        self.pool_end = starts[0]
        self.ends = dict(zip(starts, starts[1:] + [len(self.raw)]))

    def u16(self, p):
        return struct.unpack_from("<H", self.raw, p)[0]

    def u32(self, p):
        return struct.unpack_from("<I", self.raw, p)[0]

    def count(self, i):
        return self.u16(self.u32(0x10) + 2 * i)

    def table(self, key, size):
        p = self.u32(key)
        end = self.ends.get(p, -1)
        require(0 <= end - p - size < 32 and not any(self.raw[p + size:end]),
                f"表 {key:#x} 长度或末尾补齐字节不匹配")
        return p

    def string(self, addr):
        require(self.header <= addr < self.pool_end, f"文本指针越界 {addr:#x}")
        return self.raw[addr:self.raw.index(0, addr, self.pool_end)].decode("cp932")


def read_items(dat):
    n = dat.count(4)
    names = dat.table(0x100, n * 4)
    hints = dat.table(0xA40, n * 4)
    descriptions = dat.table(0x12C, (n + 24) * 4) + 24 * 4
    base = dat.table(0xFC, n * 36)
    result = []
    for i in range(n):
        p = base + 36 * i
        b = dat.raw[p:p + 36]
        name, hint, desc = [dat.u32(start + 4 * i) for start in (names, hints, descriptions)]
        result.append(dict(
            item_id=i, name=dat.string(name), description=dat.string(desc), acquisition=dat.string(hint),
            rarity_index=b[2], max_carry=b[3], icon_index=b[5], color_index=b[6],
            sell_price=dat.u32(p + 12), buy_price=dat.u32(p + 16),
            type_word=dat.u16(p + 20), param_id=dat.u16(p + 22), subtype=dat.u16(p + 28),
            flag_30=dat.u16(p + 30), name_offset=name, description_offset=desc, acquisition_offset=hint,
            record_offset=p, record_hex=b.hex()))
    return result


def read_params(dat, items):
    n = dat.count(5)
    base = dat.table(0xF8, n * 20)
    links = defaultdict(list)
    for item in items:
        idx = item["param_id"]
        require(idx < n and (idx or not item["subtype"]), f"装饰索引异常 #{item['item_id']}")
        if idx:
            links[idx].append(item["item_id"])
    params = []
    for i in range(n):
        p = base + 20 * i
        b = dat.raw[p:p + 20]
        require(b[0] <= 3 and b[16] <= 1 and b[17] <= 3, f"参数字段异常 {i}")
        require(all(items[j]["flag_30"] == b[16] for j in links[i]), f"参数标志不一致 {i}")
        params.append(dict(param_id=i, item_ids=links[i], slots=b[0], flags=b[1],
                           value_04=dat.u32(p + 4), pairs=list(struct.iter_unpack("<Bb", b[8:16])),
                           flag_16=b[16], family_17=b[17], zenith_id=dat.u16(p + 18),
                           offset=p, raw_hex=b.hex()))
    return params


def read_skills(pac, dat):
    tables = {}
    for label, key, n in PAC_TABLES:
        p = pac.table(key, n * 4)
        entries = []
        for i in range(n):
            addr = pac.u32(p + 4 * i)
            entries.append(dict(id=i, name=pac.string(addr), text_offset=addr))
        tables[label] = entries
    # A row contains eight signed thresholds. Keep repeats and source order.
    start = dat.u32(0xEC)
    seen = set()
    for pos in range(start, dat.ends[start] - 33, 34):
        tree, *values = struct.unpack_from("<17h", dat.raw, pos)
        if tree == -1:
            require(not any(dat.raw[pos + 34:dat.ends[start]]), "技能终止行后数据异常")
            break
        require(0 < tree < len(tables["hunter"]) and tree not in seen, "猎人技能树编号错误")
        seen.add(tree)
        steps = []
        for points, effect in zip(values[::2], values[1::2]):
            require(0 <= effect < len(tables["activation"]), "发动技能编号越界")
            steps.append(dict(points=points, effect_id=effect))
        tables["hunter"][tree].update(thresholds=steps, threshold_offset=pos)
    else:
        raise ValueError("缺少猎人技能终止行")
    return tables


def classify(item, param):
    """Classify by item subtype first. Shared indices never imply a shared owner."""
    k = item["subtype"]
    name = item["name"]
    if not item["param_id"]:
        if item["icon_index"] == 0 and "珠" in name:
            return "unbound", "有珠名无参数"
        return "related", "无装饰参数"
    if k in CUFFS:
        return "cuff", CUFFS[k]
    if k in CATS:
        return "palico", CATS[k]
    if k in TOWER:
        return "tower", TOWER[k]
    require(k == 0, f"未知装饰子类 {k}")
    if item["item_id"] == 0 or name.upper() == f"{item['item_id']:X}":
        return "excluded", "占位编号"
    if "硬幣" in name or "硬币" in name:
        return "excluded", "硬币引用装饰参数"
    require(item["icon_index"] == 43, f"未识别猎人装饰物 #{item['item_id']}")
    family = {1: "G 珠", 2: "SP 珠", 3: "G 级珠"}.get(param["family_17"])
    if not family:
        family = "防具精炼珠" if "精煉" in item["description"] else "其他猎人珠"
    return "hunter", family


def decode_effects(param, kind, skills):
    # Tower seals use effect codes here, not hunter or Palico skill point pairs.
    tree = "palico" if kind == "palico" else "hunter"
    result = []
    if kind in TARGETS or kind == "stone":
        for index, (skill_id, points) in enumerate(param["pairs"]):
            if not skill_id and not points:
                continue
            require(0 < skill_id < len(skills[tree]) and points, f"技能越界 {param['param_id']}")
            skill = skills[tree][skill_id]
            require(tree != "hunter" or "thresholds" in skill, f"猎人技能缺少阈值 {skill_id}")
            result.append(dict(position=index + 1, domain=tree, id=skill_id,
                               name=skill["name"], points=points))
    z = param["zenith_id"]
    require(z < len(skills["zenith"]), f"辿异效果编号越界 {z}")
    return result, skills["zenith"][z] if z else None


def read_reference(dat, items, kinds):
    """Original source evidence kept outside the GU project plan."""
    recipes = []
    ingredients = set()
    for key, count_index, target in RECIPES:
        n = dat.count(count_index)
        start = dat.table(key, n * 20)
        require(n > 1 and not any(dat.raw[start + 20 * (n - 1):start + 20 * n]), "缺少配方终止行")
        for i in range(n - 1):
            p = start + i * 20
            item_id = dat.u16(p)
            require(kinds.get(item_id) == target, f"配方目标错误 {key:#x}/{i}")
            parts, unused = [], []
            for j in range(4):
                mid, qty, flag = struct.unpack_from("<HBB", dat.raw, p + 4 + j * 4)
                if mid:
                    require(mid < len(items) and qty, f"素材编号或数量异常 {key:#x}/{i}")
                    parts.append(dict(position=j + 1, item_id=mid, quantity_byte=qty, flag=flag))
                    ingredients.add(mid)
                elif qty or flag:
                    unused.append(dict(position=j + 1, quantity_byte=qty, flag=flag))
            require(parts, "空配方")
            recipes.append(dict(item_id=item_id, table=hex(key), index=i, flags=list(dat.raw[p+2:p+4]),
                                ingredients=parts, unused=unused, offset=p, raw_hex=dat.raw[p:p+20].hex()))
    armor = []
    for g, (group, n) in enumerate(ARMOR):
        names = dat.table(0x64 + 4 * g, 4 * n)
        start = dat.u32(0x50 + 4 * g)
        require(dat.u16(start + 72 * n) == 0xFFFF, f"{group}部防具边界错误")
        for i in range(n):
            p = start + 72 * i
            item_id = dat.u16(p + 58)
            if not item_id or kinds.get(item_id) != "hunter" or "精煉" not in items[item_id]["description"]:
                continue
            name_addr = dat.u32(names + 4 * i)
            armor.append(dict(item_id=item_id, group=group, armor_id=i, name=dat.string(name_addr),
                              name_offset=name_addr, record_offset=p, value_60=dat.u16(p + 60),
                              value_64=dat.u32(p + 64)))
    require({r["item_id"] for r in armor} == {i for i, k in kinds.items()
            if k == "hunter" and "精煉" in items[i]["description"]}, "精炼防具关联不完整")
    return recipes, [items[i] for i in sorted(ingredients)], armor


def candidate(item):
    """Keep name-only tickets and raw materials available for auditing."""
    return (item["param_id"] or item["icon_index"] in (43, 85)
            or re.search(r"珠|[鈕紐钮纽][扣釦]|カフ", item["name"]))


def collect(plain: Path, simplify=lambda text: text):
    dat = Resource(plain / "mhfdat.bin", b"mhf\x1a", 0x59, 0xBC8)
    pac = Resource(plain / "mhfpac.bin", b"pac\x1a", 0x0A, 0x1124)
    items = read_items(dat)
    params = read_params(dat, items)
    skills = read_skills(pac, dat)
    for entries in skills.values():
        for skill in entries:
            skill["name_cn"] = simplify(skill["name"])
    named = [r for r in items if candidate(r)]
    groups = {k: [] for k in (*TARGETS, "tower", "unbound", "excluded", "related")}
    kinds = {}
    for r in named:
        p = params[r["param_id"]]
        kind, family = classify(r, p)
        kinds[r["item_id"]] = kind
        peers = [i for i in p["item_ids"] if i != r["item_id"]]
        effects, zenith = decode_effects(p, "stone" if r["subtype"] == 5 else kind, skills)
        for effect in effects:
            effect["name_cn"] = simplify(effect["name"])
        notes = []
        if peers:
            notes.append("共用参数，复核技能")
        if kind in TARGETS and not effects and not zenith:
            notes.append("无技能参数")
        if kind == "cuff" and "回收" in r["name"]:
            notes.append("回收品")
        if kind == "cuff" and "必要素材" in r["description"]:
            notes.append("说明标为素材")
        if kind in TARGETS and "使用予定枠" in r["description"]:
            notes.append("说明标为预留")
        if kind in TARGETS and "專屬素材" in r["description"]:
            notes.append("说明标为专属素材")
        if kind in TARGETS and not r["type_word"]:
            notes.append("物品类型字为 0")
        if kind in TARGETS and not r["acquisition"]:
            notes.append("获取提示为空")
        if kind == "hunter" and ("無法入手" in r["acquisition"] or "無法生産" in r["description"]):
            notes.append("原服提示限制取得或生产")
        if kind in TARGETS and not p["slots"]:
            notes.append("原孔数为 0")
        groups[kind].append(dict(
            **r, name_cn=simplify(r["name"]), kind=kind, family=family,
            destination=TARGETS[kind][2] if kind in TARGETS else None,
            source_slots=p["slots"] if r["param_id"] else None,
            param_offset=p["offset"] if r["param_id"] else None,
            skills=effects, zenith=zenith, shared_with=peers, notes=notes))
    primary = [r for key in TARGETS for r in groups[key]]
    counts = Counter(r["name"] for r in primary)
    for r in primary:
        if counts[r["name"]] > 1:
            r["notes"].append("同名不同编号")
    recipes, materials, armor = read_reference(dat, items, kinds)
    for r in materials + armor:
        r["name_cn"] = simplify(r["name"])
    info = dict(
        schema=1, source={
            "mhfdat.bin": dict(version=0x59, bytes=len(dat.raw), sha256=dat.sha256),
            "mhfpac.bin": dict(version=0x0A, bytes=len(pac.raw), sha256=pac.sha256)},
        item_count=len(items), param_count=len(params),
        nonzero_links=sum(len(p["item_ids"]) for p in params),
        orphan_params=[p["param_id"] for p in params if p["param_id"] and not p["item_ids"]],
        shared_params=sum(len(p["item_ids"]) > 1 for p in params),
        categories={k: len(v) for k, v in groups.items()}, primary=len(primary),
        destinations={k: dict(label=v[0], owner=v[1], slot=v[2]) for k, v in TARGETS.items()},
        primary_stats={k: dict(
            source_slots=dict(sorted(Counter(r["source_slots"] for r in groups[k]).items())),
            families=dict(Counter(r["family"] for r in groups[k])),
            shared=sum(bool(r["shared_with"]) for r in groups[k]),
            notes=dict(Counter(s for r in groups[k] for s in r["notes"])),
            skills=sum(len(r["skills"]) for r in groups[k]),
            zenith=sum(bool(r["zenith"]) for r in groups[k])) for k in TARGETS},
        skill_ids={k: len({s["id"] for r in primary for s in r["skills"] if s["domain"] == k})
                   for k in ("hunter", "palico")},
        hunter_threshold_rows=sum("thresholds" in r for r in skills["hunter"]),
        recipe_rows=len(recipes), recipe_items=len({r["item_id"] for r in recipes}),
        materials=len(materials), armor_rows=len(armor), armor_items=len({r["item_id"] for r in armor}))
    return dict(info=info, groups=groups, skills=skills, params=params,
                recipes=recipes, materials=materials, armor=armor)
