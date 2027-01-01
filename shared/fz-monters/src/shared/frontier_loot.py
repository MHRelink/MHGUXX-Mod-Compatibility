"""Translate the reviewed Frontier DAT extract to GU item, PSB, DTP and REM formats."""
from struct import pack, pack_into, unpack_from
import json

from build_support import ASSETS, int_keys
import frontier_quest as quest
import gu_balance as balance

ROOT = ASSETS/'frontier'
SOURCE = json.loads((ROOT/'materials.json').read_bytes())
LOOT = json.loads((ROOT/'loot.json').read_bytes(),object_hook=int_keys)
assert SOURCE["sha256"] == LOOT["source_sha256"] == 'cdbb4e3d7028ee658060c1e2ac7d7a554e225d015e02a1e7822a163aa41e5597'
PACKS = ((174,430,686),(330,586),(150,))
FORMS = {174:(74,False),430:(78,False),686:(82,False),330:(140,False),586:(140,True),150:(150,False)}
GROUPS = {sid:next(row for row in LOOT["monsters"] if (row["species"],row["zenith"])==form)
          for sid,form in FORMS.items()}
# Native Sleep Herb and Sleepyfish already exist under these GU IDs.
GU = {187:276,236:364,**{r["source"]["id"]:r["gu"]["id"] for r in SOURCE["rows"]}}
assert len(GU)==len(set(GU.values()))==103

# Each tuple is GU stagger part, threshold, Frontier reward slot. Keep the
# second bird stage for its original visual change, without a second item roll.
BREAKS = {
    **{sid:((6,2,1),(7,1,0)) for sid in PACKS[0]},
    330:((0,3,1),(4,2,2),(3,2,3),(5,2,4),(2,2,5)),
    586:((0,2,1),(4,2,2),(3,2,3),(5,2,4)),
    150:((0,2,1),(2,2,2)),
}
# Slot zero and three are fallback banks for regular GU quests. The six
# supplied G hunts explicitly request bank four (EXT byte 48).
SLOTS = {174:(7,0,1,7,7),430:(7,0,1,7,7),686:(7,0,1,7,7),
         330:(7,3,3,7,7),586:(0,0,1,2,3),150:(7,3,3,7,7)}

# Custom GU quest rewards in addition to the authentic carve and break rolls.
# Include the earlier tiers and HC materials on these single, fixed-rank hunts.
# Explicit weights stay independent of sort order or future registry additions.
PREVIOUS_PAYOUTS = {
    174:{306:5,953:4,1001:6,1002:5,1003:5,1004:4,1005:4,1006:5,1007:4,1009:2,
         1379:2,1380:2,1381:2,1388:2,1390:2,1391:2,1393:2,1440:3,3528:1,3529:1,
         3530:1,6755:5,9611:1,9612:13,9613:12,9614:4,9615:1},
    430:{1010:12,1011:12,1389:6,1392:6,4331:2,4332:2,5737:2,11260:22,11261:20,
         11262:5,11263:2,11264:2,1008:4,1003:3},
    686:{1008:9,1071:15,1072:10,1073:10,12377:21,12378:18,12379:6,12380:2,
         12381:2,12382:2,243:5},
    330:{11336:7,11337:7,11338:5,11339:5,11340:5,11341:2,11342:5,11343:16,11344:16,
         11345:6,11346:5,11347:5,11348:1,11349:5,11350:2,11379:8},
    586:{16423:9,16424:10,16425:15,16426:21,16427:6,16428:2,16429:5,16430:2,
         16431:6,16432:2,16433:6,16434:2,16435:5,16436:4,16437:3,16438:2},
    150:{12826:7,12827:7,12828:6,12829:2,12830:5,12831:5,12832:5,12833:15,
         12834:15,12835:7,12836:2,12837:5,12838:5,12839:5,12856:9},
}


PAYOUTS = {sid:balance.payout(sid,prior) for sid,prior in PREVIOUS_PAYOUTS.items()}


def items(sid):
    pack_ids = next(p for p in PACKS if sid in p)
    return [r["gu"] for r in SOURCE["rows"] if r["species"] in pack_ids]


def lookup(sid,index,kind="carve"):
    valid = {r["id"] for r in items(sid)} | {276,364}
    entries = LOOT[kind][index]["entries"]
    weights=balance.rebalance(kind,index,entries)
    result = [[weights[row["id"]],row["quantity"],GU[row["id"]]] for row in entries]
    assert all(w>0 and 1<=n<=99 and i in valid for w,n,i in result)
    assert sum(w for w,n,i in result)==100
    return result


def rewards(sid):
    parts = GROUPS[sid]["parts"]
    return [dict(slot=s,parts=1<<p,items=lookup(sid,parts[s]["indices"][SLOTS[sid][4]],"bonus"))
            for p,_,s in BREAKS[sid] if s]


def rem(sid):
    return quest.reward_table([dict(item=GU[i],weight=w,quantity=1) for i,w in PAYOUTS[sid].items()],
                              {row["id"] for row in items(sid)})


def harvest(sid,bank):
    rows = {p["kind"]:p for p in GROUPS[sid]["points"]}
    if GROUPS[sid]["ground"]:
        # GU has one ordinary shiny table. The source's second em074 table
        # is a separate special action, kept in the extract for reference.
        rows["shiny"] = GROUPS[sid]["ground"][0]
    return {key:row["indices"][SLOTS[sid][bank]] for key,row in rows.items()}


def psb(sid,bank):
    rows = harvest(sid,bank)
    data = bytearray(pack("<I",0x14120103)+b"\xff"*22)
    end = b"\xff\xff\0\0"
    count = 0
    for offset,key in ((8,"tail"),(5,"body"),(14,"shiny")):
        if key not in rows:
            continue
        drops = lookup(sid,rows[key])
        data[offset] = count
        for weight,qty,item in drops:
            data += pack("<BBH",weight,qty,item)
        data += end
        count += len(drops)+1
    assert 0<count<=80
    data[4] = count
    data += end*(80-count)
    assert len(data)==346
    return data


def dtp(sid):
    points = {p["kind"]:p for p in GROUPS[sid]["points"]}
    has_tail = "tail" in points
    data = bytearray(77)
    pack_into("<4sI3B",data,0,b"DTP\0",20160203,len(BREAKS[sid]),0,len(points))
    data[13] = int(has_tail)
    for part,count,slot in BREAKS[sid]:
        data.extend([part,count,count,slot])
    for flag,key in [(1,"tail"),(0,"body")]:
        if key not in points:
            continue
        p = points[key]
        data += pack("<BB2xfBB2x",flag,p["count"],float(p["radius"]),0,p["joint"] or 255)
    if has_tail:
        data += pack("<16xff",1.,0.)
    return data


def bird_base(data):
    # GU DTB 0x15022601 reads its 13th presence flag at file offset 20.
    # Its optional one-byte shiny quota precedes the variable records at 54.
    # Insert the count, preserving the entire record stream that follows.
    if len(data)!=246 or data[:8]!=pack("<4sI",b"DTB\0",0x15022601) or data[20]:
        raise ValueError("Unexpected Hypnocatrice DTB layout or duplicate drop quota")
    return data[:20]+b"\1"+data[21:54]+b"\1"+data[54:]


def replace_table(sid,name,kind):
    if kind==0x1bbc291e:
        return name,dtp(sid)
    if kind==0x33a84e14:
        return name,psb(sid,int(name.split("hagi_s")[1][0]))


def extra_tables(sid,tag):
    return [(rf"enemy\dt_base\{tag}_dtbparts",0x1bbc291e,dtp(sid))]+[
        (rf"enemy\hagi\hagi_s{bank}_{tag}",0x33a84e14,psb(sid,bank)) for bank in range(5)]


def dragon_body(body,sid):
    # As on the birds, stop pushing the hunter away from the native carve
    # point after death. Preserve the two original horn and tail masks.
    assert sid in (330,586,150)
    data = bytearray(body)
    assert len(data)==16+44*(1+unpack_from("<I",data,8)[0])
    found = set()
    for pos in range(16,len(data)-44,44):
        joint,_,_,_,part = unpack_from("<5H",data,pos)
        gate = unpack_from("<H",data,pos+12)[0]
        assert not gate & ~3
        if sid==586 and joint in (21,22) and part==2:
            found.add(joint)
            gate |= 1
        pack_into("<H",data,pos+12,gate | (1<<14))
    if sid==586:assert found=={21,22}
    return data
