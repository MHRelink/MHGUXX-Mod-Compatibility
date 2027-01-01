#!/usr/bin/env python3
"""Select the six hunts' items and drop tables. Only this import needs OpenCC and the full export."""
from pathlib import Path
import argparse
import json
import re
import sys
from opencc import OpenCC
from decode_dat import DEF_DATA, dump, table

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'src/shared'))
from gu_balance import COUNTERPART, NATIVE, RARE

SHA = "cdbb4e3d7028ee658060c1e2ac7d7a554e225d015e02a1e7822a163aa41e5597"
# Entries sharing a pack can use each other's FZ IDs, but register each once.
GROUPS = {
    174: ("hypnoc-forest", "眠鸟", "Hypnocatrice", 23200),
    430: ("mhfz-em078", "苍眠鸟", "Breeding Hypnocatrice", 23230),
    686: ("mhfz-em082", "苍白眠鸟", "Silver Hypnocatrice", 23250),
    330: ("mhfz-em140", "司银龙", "Harudomerugu", 23146),
    586: ("mhfz-em140-zenith", "辿异种司银龙", "Zenith Harudomerugu", 23157),
    150: ("mhfz-em150", "凍王龍", "Toa Tesukatora", 23260),
}
LEGACY = {11337:(23140,"司银龙的流壳"),11336:(23141,"司银龙的流鳞"),11340:(23142,"司银龙的坚角"),
          11345:(23143,"司银龙的锐爪"),11341:(23144,"司银龙的流玉"),16438:(23145,"司银龙的辿异角")}
EXTRA = {174:{6655:23227,6723:23228,6635:23229},686:{243:23249},150:{11315:23275}}
# Names for non-Chinese GU clients. These are mod translations.
ENGLISH = {
    174:"Sleep Sac|Monster Bone+|Hypnoc Pelt|Hypnoc Claw|Rainbow Plume|Hypnoc Beak|Hypnoc Stone|Hypnoc Pelt+|Hypnoc Fangbeak|Rare Hypnoc Stone|Bird Wyvern Claw|Sharp Bird Claw|Hard Bird Claw|Bird Wyvern Beak|Vicious Bird Beak|Bird Wyvern Fur|Fine Bird Fur|Coma Sac|Hypnoc Gold Pelt|Hypnoc Red Pelt|Prized Hypnoc Stone|Deep Sleep Sac|Hypnoc Ruby Pelt|Fine Hypnoc Pelt|Fine Hypnoc Claw|Great Hypnoc Beak|Heavy Hypnoc Stone",
    430:"Azure Hypnoc Pelt|Azure Hypnoc Pelt+|Sharp Bird Beak|Bird Wyvern Fur+|Pure Azure Pelt|Bright Azure Pelt|Radiant Hypnoc Stone|Fine Azure Pelt|Fine Azure Claw|Great Azure Beak|Gleaming Stone|Vivid Azure Pelt",
    686:"Hypnoc Talon|White Hypnoc Pelt+|Silver Plume|White Fangbeak|Fine Silver Pelt|Fine Silver Claw|Great Silver Beak|Clear Hypnoc Stone|Platinum Pelt|Bright White Pelt",
    330:"Harudo Scale|Harudo Shell|Harudo Claw|Harudo Wing|Harudo Horn|Harudo Flowgem|Harudo Tail|Harudo Scale+|Harudo Carapace|Harudo Talon|Harudo Bladewing|Harudo Bladehorn|Harudo Surgegem|Harudo Bladetail|Harudo Core|Harudo Proof",
    586:"White Ridge Scale|Heavy Ridge Hide|Fine Ridge Bone|Crimson Flux|Harudo Marrow|Grand Harudo Core|Zenith Tail|Tail Core|Zenith Wing|Wing Core|Zenith Claw|Foreleg Core|Zenith Crown I|Zenith Crown II|Zenith Crown III|Zenith Crown IV",
    150:"Toa Ice Scale|Toa Shell|Toa Fur|Toa Speckled Gem|Toa Horn|Toa Wing|Toa Tail|Toa Origin Scale|Toa Origin Shell|Toa Frost Fur|Toa Rare Gem|Toa Azure Horn|Toa Fellwing|Toa Lashtail|Toa Proof",
}
ADDITIONAL = {6655:"Fine Jewel",6723:"Prime Jewel",6635:"Iridescent Tear",243:"Large Sleepyfish",11315:"Origin Dawn Gem"}
# In this client IDs 16423..16438 have Chinese names and Japanese descriptions.
ZEN_TEXT = """司银龙白光闪耀的坚硬鳞片。即使受到刮擦，也不会留下伤痕或失去光泽。
司银龙身上最柔软的部分，四周的金属为它提供了保护。
司银龙的骨头乍看一折就断，硬度却远超想象，绝不能小看。
流遍司银龙全身的血液。仔细观察，能发现与体表金属相同的微粒。
极少能从司银龙身上剥取的髓。金属微粒从这里运往全身。
操纵金属的力量之源，似乎随头部发育而增大，至今仍有许多未解之谜。
如剑般锋利的司银龙尾巴。攻击前金属会向尾端聚集，务必留意。
司银龙尾部操纵金属的核心。触摸时能感到宛如活物的搏动。
形状特殊的司银龙翅膀。除了飞行，还能像利刃一样挥舞。
司银龙翼部操纵金属的核心。即使脱离身体，仍能吸引金属靠近。
硬度极高的司银龙爪。聚集的金属让爪尖更加锋利，威力倍增。
司银龙前肢操纵金属的核心。流淌其中的古龙之力经久不衰。
异常发达的司银龙头部。随着头部生长，操纵金属的力量也变得难以估量。
异常发达的司银龙头部。金属逐渐成为这头古龙身体的一部分。
异常发达的司银龙头部。它操纵金属就像活动自己的肢体一样自如。
异常发达的司银龙头部。这里蕴藏着超出人类认知的未知力量。""".splitlines()
SIMPLE = OpenCC("t2s").convert
TRAD = OpenCC("s2t").convert


def cn(s):
    return SIMPLE(s).translate(str.maketrans("鋭髄絶靭内", "锐髓绝韧内"))


def desc(s):
    s = re.sub(r"~C[0-9a-fA-F]{2}", "", s).replace("\r","").replace("\n","").strip()
    return "\r\n".join(s[i:i+15] for i in range(0,len(s),15))


def icon(row):
    # GU table/itemData.itm uses a different atlas from the Frontier client.
    name = cn(row["name"])
    for key,code in [("壳",50),("角",10),("尾羽",5),("毛",11),("头",13),
                     ("鳞",12),("血",22),("髓",22),("翼",13),("尾",13),
                     ("嘴",14),("胃石",9),("核",28),("泪",13),("玉",28)]:
        if key in name:
            return code
    return {1:28,5:2,9:11,10:14,14:11,23:12,27:9,31:10,35:29,37:36}[row["icon_index"]]


def convert(r,gu,eng,monster):
    i = r["id"]
    zen = 16423<=i<=16438
    zh = ZEN_TEXT[i-16423] if zen else cn(r["description"])
    tw = TRAD(zh) if zen else r["description"]
    english = f"A Frontier material from\n{monster}."
    if i in ADDITIONAL:
        english = "A shared Frontier material\nfound on this hunt."
    descriptions = dict(chS=desc(zh),chT=desc(tw),eng=english)
    if zen:
        descriptions["jpn"] = desc(r["description"])
    assert all(descriptions.values()) and 0<r["max_carry"]<=99
    return dict(id=gu,name=dict(chS=cn(r["name"]),chT=r["name"],eng=eng),
                description=descriptions,rarity=RARE[i]-1,max_carry=r["max_carry"],
                icon_type=icon(r),icon_color=r["color_index"],sell_price=r["sell_price"],buy_price=r["buy_price"])


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--input",type=Path,default=DEF_DATA/"decoded")
    ap.add_argument("--output",type=Path,default=ROOT/"assets/frontier")
    args = ap.parse_args()
    load = lambda name: json.loads((args.input/(name+".json")).read_bytes())
    doc,loot = load("mhfdat_items"),load("target_loot")
    assert doc["sha256"]==loot["source_sha256"]==SHA
    src = doc["items"]
    materials,review = [],[]
    for sid,(module,label,en,base) in GROUPS.items():
        ids = [r["id"] for r in src if r["monster"]==label]
        english = dict(zip(ids,ENGLISH[sid].split("|"),strict=True))
        english.update({i:ADDITIONAL[i] for i in EXTRA.get(sid,{})})
        for i,name in english.items():
            if i in LEGACY:
                gu,previous = LEGACY[i]
            elif i in ADDITIONAL:
                gu,previous = EXTRA[sid][i],""
            else:
                gu,previous = base,""
                base += 1
            original = src[i]
            item = convert(original,gu,name,en)
            materials.append(dict(port=module,species=sid,source=original,gu=item))
            review.append(dict(GU_ID=gu,FZ_ID=i,来源=label,原名=original["name"],简中=item["name"]["chS"],
                               原服稀有度索引=original["rarity_index"],GU稀有度=RARE[i],
                               原版参照编号=COUNTERPART[i],原版参照=NATIVE[COUNTERPART[i]]["name"],
                               旧版名称=previous,模块=module,说明语言="日译中" if sid==586 else "客户端中文",
                               卖价=item["sell_price"],买价=item["buy_price"],携带=item["max_carry"]))
    assert len({r["gu"]["id"] for r in materials})==len({r["source"]["id"] for r in materials})==len(materials)==101
    args.output.mkdir(parents=True,exist_ok=True)
    dump(args.output/"materials.json",dict(sha256=SHA,rows=sorted(materials,key=lambda r:r["gu"]["id"])))
    dump(args.output/"loot.json",loot)
    table(args.output/"素材编号对照.csv",sorted(review,key=lambda r:r["GU_ID"]))
    print(len(materials),"Frontier materials")


if __name__=="__main__":
    main()
