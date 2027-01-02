"""Read the local Frontier data exported by FZ Monters. No client files are bundled."""
import csv
import hashlib
from pathlib import Path
from struct import unpack_from as unpack

# GU kind or frontier-five style -> (Frontier row, timeout in seconds, label).
# Insect Glaive and Charge Blade have no Frontier rows. Use the multi-hit aerial
# weapon and transforming axe respectively. Other kinds have one-to-one rows.
WEAPONS = {
    0: (0, 15, '大剑'), 1: (4, 10, '片手剑'), 2: (2, 15, '大锤'),
    3: (3, 12, '长枪'), 4: (1, 13, '重弩'), 6: (5, 11, '轻弩'),
    7: (7, 12, '太刀'), 8: (12, 12, '斩斧'), 9: (9, 12, '铳枪'),
    10: (10, 12, '弓'), 11: (6, 11, '双剑'), 12: (8, 14, '狩猎笛'),
    13: (11, 11, '操虫棍（穿龙棍）'), 14: (12, 12, '盾斧（斩斧）'),
    16: (13, 12, '磁斩锤'), 17: (11, 11, '穿龙棍'),
}

def load(fz):
    src = Path(fz) / 'local/逍遥服'
    dat = (src / 'plain/mhfdat.bin').read_bytes()
    pac = (src / 'plain/mhfpac.bin').read_bytes()
    def u32(p):
        return unpack('<I', dat, p)[0]
    def label(p):
        return pac[p:pac.index(0, p)].decode('cp932')
    def thresholds(p, tree):
        assert unpack('<H', dat, p)[0] == tree
        return [unpack('<hH', dat, p+2+i*4) for i in range(8)]
    def points(rows, effect):
        return min(n for n, e in rows if n > 0 and e == effect)

    def name(base, key):
        return label(unpack('<I', pac, base + key * 4)[0])
    names = [name(0x168e80, 200), name(0x169220, 525),
             name(0x168e80, 218), name(0x13aa40, 51)]
    assert names[2] == name(0x169220, 520)
    assert names == ['剣神','剣神+3','幕無','幕無強化'], '不匹配的逍遥服技能文本'
    sword = thresholds(0xc7d90e, 200)
    rush = thresholds(0xc7e38c, 218)
    gate = [points(sword, 525), points(rush, 520)]
    assert gate == [25, 10]
    # Zenith descriptor 0xb94 -> 3rd subtable, number of stages, thresholds,
    # affinity override (third stage) and single precision crit increments.
    stage = u32(u32(0xb94)+8)
    assert u32(stage) == 3
    table, affinities, multipliers = unpack('<III', dat, stage+4)
    crit = [round(v, 6) for v in unpack('<3f', dat, multipliers)]
    assert crit == [0.10, 0.15, 0.20]
    # Stage 1/2 inherit the base skill, stage 3's new value is in the Zenith table.
    affinity = [35, 50, unpack('<h', dat, affinities+4)[0]]
    assert affinity[-1] == 60
    rows = [unpack('<3h', dat, table+6*i) for i in range(14)]
    assert all(0 < x < y < z < 200 for x, y, z in rows)
    assert rows[7] == (11,29,47) and rows[0] == (5,16,26)
    assert rows[11] == (11,27,43) and rows[13] == (8,23,38)
    models = {}
    with (src/'decoded/mhfdat_equipment.csv').open(encoding='utf-8-sig',newline='') as f:
        for r in csv.DictReader(f):
            if r['name'].startswith('司銀龍ZX') and r['group'] in ('头部','身体','腕部','腰部','腿部'):
                ids = unpack('<HH', bytes.fromhex(r['record_hex']))
                if ids[0] not in (2247,2248): continue
                assert ids[0] == ids[1]
                assert unpack('<HH',dat,int(r['record_offset'])) == ids
                models[(r['group'],ids[0])] = (int(r['id']),r['name'])
    assert len(models) == 10
    return dict(skills=names, thresholds=gate, activation=[525,520], zenith=51,
                hash_dat=hashlib.sha256(dat).hexdigest(),hash_pac=hashlib.sha256(pac).hexdigest(),
                hits=rows, affinity=affinity, crit=crit,
                weapons=[dict(kind=k, source_row=i, timeout=sec, name=n, hits=rows[i])
                         for k,(i,sec,n) in WEAPONS.items()],
                models=[dict(part=p,model=m,row=v[0],name=v[1]) for (p,m),v in sorted(models.items())])


# Two slots in each GU recipe are reserved for stock materials. The other
# two take actual ZX drops. Use the final FZ payment for the final GU level.
# (source level, ingredient slot in table 4786, GU quantity)
ZX_COSTS = {
    2: ((2, 0, 2), (2, 1, 2)),
    3: ((3, 3, 1), (3, 12, 1)),
    4: ((4, 1, 2), (4, 2, 1)),
    5: ((5, 4, 1), (5, 14, 1)),
    6: ((7, 9, 1), (7, 5, 1)),
}


def zx_costs(fz, models, ids, names, loot):
    src = Path(fz) / 'local/逍遥服'
    def rows(name):
        with (src/'decoded'/('mhfdat_armor_'+name+'.csv')).open(encoding='utf-8-sig',newline='') as f:
            yield from csv.DictReader(f)
    keys = {(r['part'],r['row'],r['name']) for r in models}
    links = [r for r in rows('links') if (r['group'],int(r['equipment_id']),r['equipment_name']) in keys]
    origins = {(int(r['level_table']), int(r['level_table_offset'])) for r in links}
    assert len(links) == 10 and len(origins) == 1
    table, offset = origins.pop()
    assert table == 4786
    with (src/'plain/mhfdat.bin').open('rb') as f:
        f.seek(offset)
        raw = f.read(16*16)
    records = {}
    for r in rows('levels'):
        if int(r['level_table']) != table:
            continue
        level, slot, item, count = (int(r[k]) for k in ('level','slot','item_id','quantity_low'))
        assert int(r['record_offset']) == offset+slot*16
        saved = unpack('<8H',raw,slot*16)
        assert saved[0] == item and saved[level] == count and count > 0
        assert ids[item] in loot and (level,slot) not in records
        records[level,slot] = (item,count)
    costs, migrated = {}, []
    for target, lines in ZX_COSTS.items():
        costs[target] = []
        for level, slot, n in lines:
            item, stock_n = records[level,slot]
            assert 1 <= n <= stock_n
            costs[target].append([ids[item],n])
            migrated.append(dict(source_level=level,slot=slot,item_fz=item,count_fz=stock_n,
                                  level=target,item=ids[item],name=names[ids[item]],count=n))
    return costs, dict(table=table,offset=offset,links=len(links),selection=migrated)
