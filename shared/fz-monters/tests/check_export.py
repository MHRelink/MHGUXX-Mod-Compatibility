#!/usr/bin/env python3
"""Read-only, independent checks for the January DAT/PAC export. Python 3.10+."""
import argparse
from collections import Counter
import csv
from hashlib import sha256
import json
from pathlib import Path
import sqlite3
from struct import unpack_from
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
DAT_SHA = 'cdbb4e3d7028ee658060c1e2ac7d7a554e225d015e02a1e7822a163aa41e5597'
PAC_SHA = '43ea4aba4c8e2f5955118fad1d6ec000e54f630b26755e4b647eb3e76f0a5cc8'


def check(condition, reason):
    if not condition:
        raise ValueError(reason)


def integer(buf, off, width=4):
    check(0 <= off <= len(buf)-width, 'word out of range')
    return int.from_bytes(buf[off:off+width], 'little')


def cstring(buf, address):
    check(0 < address < len(buf), 'bad text pointer')
    return buf[address:buf.index(b'\0', address)].decode('cp932')


def sha(path):
    return sha256(path.read_bytes()).hexdigest()


def resources(root):
    d = root/'decoded'
    manifest = json.loads((root/'MANIFEST.json').read_bytes())
    files = manifest['files'] + manifest['decoded_files']
    check(sha(ROOT/manifest['plugin']) == manifest['plugin_sha256'], 'different export plugin')
    inventory = {str(p.relative_to(root)) for part in ['original', 'plain', 'decoded']
                 for p in (root/part).iterdir() if p.is_file()}
    check(len(inventory) == len(files) and inventory == {r['path'] for r in files}, 'inventory mismatch')
    sums = []
    for entry in files:
        p = root/entry['path']
        check(p.stat().st_size == entry['bytes'] and sha(p) == entry['sha256'], entry['path'])
        sums.append(entry['sha256']+'  '+entry['path'])
    check(sums == (root/'SHA256SUMS').read_text('utf8').splitlines(), 'checksum list mismatch')
    meta = json.loads((d/'summary.json').read_bytes())
    check(meta == manifest['decoded_summary'], 'summary mismatch')
    with TemporaryDirectory() as tmp:
        fresh = Path(tmp)/'fresh'
        subprocess.run([sys.executable, '-B', ROOT/'tools/item_export/decode_dat.py',
                        '--out', d, '--rebuild', fresh], check=True, stdout=subprocess.DEVNULL)
        for key, digest, count, sections in [
                ('dat', DAT_SHA, 140886, 726), ('pac', PAC_SHA, 29054, 1089)]:
            name = 'mhf'+key+'.bin'
            check(sha(fresh/name) == digest and (fresh/name).read_bytes() == (root/'plain'/name).read_bytes(),
                  'roundtrip mismatch in '+key)
            check((meta[key]['count'], meta[key]['sections']) == (count, sections), 'layout mismatch')
    print(f'PASS: {len(files)} file hashes, DAT and PAC rebuilt byte-for-byte from JSON')
    return manifest


def item_table(dat, d, db):
    count = integer(dat, integer(dat, 16)+8, 2)
    entries = json.loads((d/'物品名称表.json').read_bytes())
    lines = (d/'物品名称表.txt').read_text('utf8').splitlines()
    with (d/'物品名称表.csv').open(encoding='utf-8-sig', newline='') as f:
        table = list(csv.DictReader(f))
    check(count == len(entries) == len(table) == len(lines) == 16701, 'item count')
    for i, row in enumerate(db.execute('SELECT * FROM mhfdat_items ORDER BY id')):
        check(i == row['id'], f'item order {i}')
        for header, key, delta in [(0x100, 'name', 0), (0x12c, 'description', 24), (0xa40, 'acquisition', 0)]:
            ptr = integer(dat, integer(dat, header) + (i+delta)*4)
            check(row[key+'_offset'] == ptr and cstring(dat, ptr) == row[key], f'item {i} {key}')
        name = row['name']
        check(entries[str(i)] == name and lines[i] == f'{i}\t{name}' and
              table[i] == dict(id=str(i), name=name), f'export mismatch at {i}')
        pos = integer(dat, 0xfc) + i*36
        check(row['record_offset'] == pos and row['record_hex'] == dat[pos:pos+36].hex(), f'item data {i}')
        check((row['rarity_index'], row['max_carry'], row['icon_index'], row['color_index'],
               row['sell_price'], row['buy_price']) == unpack_from('<2Bx2B5xII', dat, pos+2), f'item stats {i}')
    sample = db.execute('SELECT name,gu_id,sell_price,max_carry,record_offset FROM items WHERE fz_id=12826')
    check(tuple(sample.fetchone()) == ('凍王龍的冰鱗', 23260, 1140, 99, 12702024), 'reference ice scale')
    check(db.execute('SELECT count(*) FROM items WHERE gu_id IS NOT NULL').fetchone()[0] == 101, 'GU IDs')
    check(db.execute("SELECT count(*) FROM items WHERE monster != ''").fetchone()[0] == 96, 'hint count')
    print('PASS: 16701 item records, CP932 names/descriptions/hints, prices and GU crosswalk')
    return entries


def drops(dat, d, db, names):
    for bank, field, n, width in [('carve', 0x120, 1361, 4), ('bonus', 0x124, 1687, 6)]:
        data = json.loads((d/f'mhfdat_{bank}.json').read_bytes())
        check(len(data) == n, 'drop table count')
        for i, row in enumerate(data):
            p = integer(dat, integer(dat, field)+4*i)
            check(p == row['offset'] and i == row['index'], 'drop table position')
            total = 0
            for entry in row['entries']:
                rate, item = unpack_from('<2H', dat, p)
                qty = integer(dat, p+4, 2) if width == 6 else 1
                check(entry == dict(weight=rate, id=item, name=names[str(item)], quantity=qty),
                      f'{bank} {i} at {p}')
                total += rate
                p += width
            check(total == 100 and dat[p:p+2] == b'\xff\xff', f'{bank} {i} terminator')
    for r in db.execute('SELECT * FROM mhfdat_loot_slots'):
        p = r['record_offset'] + 2*r['slot'] + 2*(r['bank']=='bonus')
        a = integer(dat, 0x120 if r['bank']=='carve' else 0x124)
        check(integer(dat,p,2) == r['table_id'] and
              integer(dat,a+4*r['table_id']) == r['table_offset'], 'bad loot reference')
    body = db.execute("""SELECT fz_id,weight FROM drops WHERE species=150 AND variant='regular'
                         AND category='body' AND slot=7 AND table_id=1102""")
    check(dict(body.fetchall()) == {12833:42,12834:44,12835:6,12836:3,11315:5}, 'Toa G carve')
    check((d/'target_loot.json').read_bytes() == (ROOT/'assets/frontier/loot.json').read_bytes(),
          'mod and extracted tables differ')
    print('PASS: 1361 carve/pickup and 1687 bonus tables, all weights, amounts, slots and terminators')


def gu_drops(db):
    """Keep the Frontier slots and GU adaptation distinct, including shared items."""
    native = json.loads((ROOT/'assets/balance/gu.json').read_bytes())
    chosen = json.loads((ROOT/'assets/frontier/materials.json').read_bytes())['rows']
    expected = {x['source']['id']:(x['gu']['id'],x['gu']['name']['chS'],
                                    x['gu']['rarity']+1,x['source']['rarity_index']) for x in chosen}
    actual = {r[0]:tuple(r[1:]) for r in db.execute(
        'SELECT fz_id,gu_id,gu_name,gu_rare,rarity_index FROM items WHERE gu_id IS NOT NULL OR gu_rare IS NOT NULL')}
    check(actual == expected and len(actual)==101, 'GU item/rarity export')
    check(Counter(v[2] for v in actual.values()) == {4:14,5:1,6:22,7:9,8:34,9:21}, 'GU rarity totals')
    with (ROOT/'docs/素材获取.csv').open(encoding='utf-8-sig',newline='') as source:
        records = list(csv.DictReader(source))
    guide = {(int(r['任务号']),r['获取方式'],int(r['FZ_ID'])):r for r in records}
    check(len(records)==len(guide)==183, 'GU drop keys')
    pools = Counter()
    before = Counter()
    used = set()
    banks = Counter()
    changed = 0
    for r in db.execute('SELECT * FROM gu_drops'):
        q, route, fid = r['quest_id'], r['route'], r['fz_id']
        key = q,route,fid
        g = guide.pop(key)
        used.add(fid)
        banks[r['bank']] += 1
        check((r['gu_id'],r['name'],r['rarity'],int(g['原服稀有度索引']))==expected[fid], key)
        check((r['stars'],r['title'],r['monster'],r['bank'],r['table_id'])==
              (int(g['星级']),g['任务'],g['目标'],g['表类型'],int(g['表号'])), key)
        check((r['weight'],r['quantity'],r['prior'],r['prior_origin'])==
              (int(g['单次权重']),int(g['数量']),int(g['调整前权重']),g['调整前来源']), key)
        check(r['quantity']==1 and 1<=r['weight']<=100 and
              r['weight']-r['prior']==int(g['差值百分点']), key)
        check((r['ref_id'],r['ref_name'],r['benchmark'],r['ref_weight'])==
              (int(g['原版参照编号']),g['原版参照'],g['原版权重样本'],float(g['样本权重'])), key)
        check(native['items'][str(r['ref_id'])]==dict(name=r['ref_name'],rare=r['rarity']), key)
        sample = g['样本键']
        if sample=='source':
            check(key==(11914002,'破坏头部',16438) and r['table_id']==1672 and
                  r['weight']==r['prior']==100, 'only the single Zenith head reward is guaranteed')
            ref_rate = 100
        elif sample.startswith('median/'):
            ref_rate = native['sample'][sample.removeprefix('median/')]['median']
        else:
            ref_rate = native['rates'][sample]
        check(r['ref_weight']==ref_rate, (key, sample))
        if r['bank']=='REM':
            check(r['prior_origin']=='原整合包' and route=='基本报酬' and
                  r['table_id']==700000+q%100000, key)
        else:
            check(r['prior_origin']=='逍遥服' and r['bank'] in ('carve','bonus'), key)
            # Read raw source tables directly, avoiding fan-out from repeated part indices.
            source = db.execute(f'SELECT weight,quantity FROM mhfdat_{r["bank"]} '
                                'WHERE "index"=? AND id=?',(r['table_id'],fid)).fetchall()
            check([tuple(v) for v in source]==[(r['prior'],r['quantity'])], ('Frontier vs GU',key))
        pools[q,route] += r['weight']
        before[q,route] += r['prior']
        changed += r['weight']!=r['prior']
    check(not guide and used==expected.keys() and changed==168, 'GU drops coverage')
    check(len(pools)==31 and len({q for q,_ in pools})==6 and pools==before and
          set(pools.values())=={100}, 'GU drop roll totals')
    check(banks=={'carve':43,'bonus':41,'REM':99}, 'GU banks')
    gem = {r[0]:tuple(r[1:]) for r in db.execute(
        'SELECT route,rarity,prior,weight FROM gu_drops WHERE quest_id=11915001 AND fz_id=12836')}
    check(gem=={'本体':(9,3,2),'破坏角':(9,2,4),'基本报酬':(9,2,1)}, 'Toa gem rates')
    print('PASS: 101 GU rarities, 183 GU drop rows, 31 rolls at 100%, 84 Frontier weights and 99 earlier REM weights')


def equipment(dat, db, names):
    layouts = dict(zip(('头部','身体','腕部','腰部','腿部','近战','远程'), [
        (0x64,0x50,72), (0x68,0x54,72), (0x6c,0x58,72), (0x70,0x5c,72),
        (0x74,0x60,72), (0x88,0x7c,52), (0x84,0x80,60)], strict=True))
    for r in db.execute('SELECT * FROM mhfdat_equipment'):
        nk, rk, size = layouts[r['group']]
        p = integer(dat, rk) + r['id']*size
        ptr = integer(dat, integer(dat, nk) + 4*r['id'])
        check(ptr == r['name_offset'] and cstring(dat, ptr) == r['name'], 'equipment name')
        check(p == r['record_offset'] and bytes.fromhex(r['record_hex']) == dat[p:p+size],
              'equipment data')
        strings = [cstring(dat, x) for x in json.loads(r['description_offsets']) if x]
        check('\n'.join(s for s in strings if s) == r['description'], 'equipment description')
    for r in db.execute('SELECT * FROM mhfdat_ingredients'):
        production = r['category'] == '生产'
        b = integer(dat, int(r['header'], 16)) + r['index']*(56 if production else 36)
        pos = b + (4+8*r['slot'] if production else 4*r['slot'])
        item, qty = unpack_from('<HH', dat, pos)
        check(b == r['record_offset'] and (item, qty) == (r['item_id'], r['quantity'])
              and names[str(item)] == r['item_name'], 'recipe item')
    for r in db.execute('SELECT * FROM mhfdat_armor_links'):
        slot = integer(dat, r['record_offset']+40, 2)
        check(slot == r['level_table'] and integer(dat, integer(dat, 0x4c)+4*slot) == r['level_table_offset'],
              'armor table index')
    special = 0
    for r in db.execute('SELECT * FROM mhfdat_armor_levels'):
        p = integer(dat, integer(dat, 0x4c)+4*r['level_table']) + r['slot']*16
        w = integer(dat, p+2*r['level'], 2)
        check(p == r['record_offset'] and integer(dat, p, 2) == r['item_id']
              and w == r['raw_word'] == r['quantity_low'] + r['high_byte']*256, 'armor word')
        special += w > 255
    check(special == 32, 'high bytes lost')
    check(db.execute('''SELECT COUNT(*) FROM material_uses WHERE category='生产'
                     AND equipment_name LIKE '凍王龍%' AND item_id=12826 AND quantity_low=3''').fetchone()[0] >= 5,
          'missing Toa recipes')
    print('PASS: equipment records, 49277 direct material references, armor links, all level words')


def pac_tables(pac, db):
    for table in ('titles','actions','notices','requests','hairstyles','profile_labels','system','dialogue','ui'):
        for r in db.execute('SELECT * FROM mhfpac_'+table):
            for key in ('name','description','condition','label_a','label_b','text'):
                if key+'_offset' in r.keys():
                    p = r[key+'_offset']
                    check((cstring(pac,p) if p else '') == r[key], 'PAC string in '+table)
            if table == 'ui':
                check(integer(pac,r['word']) == r['text_offset'], 'UI pointer')
            if table == 'titles':
                p = integer(pac,0x48)+8*r['index']
                check(p == r['record_offset'] and unpack_from('<II',pac,p) ==
                      (r['name_offset'],r['description_offset']), 'title entry')
            if table == 'profile_labels':
                base = integer(pac,0x10c0)
                for k, field in [(4,'name_offset'), (8,'condition_offset')]:
                    check(integer(pac, integer(pac,base+k)+4*r['index']) == r[field], 'profile pair')
            if table in ('system', 'dialogue'):
                check(integer(pac, r['record_offset']+4) == r['text_offset'], 'PAC message')
    check(db.execute('SELECT name FROM mhfpac_titles WHERE "index"=300').fetchone()[0] == '嵐雪',
          'Toa title')
    check(db.execute('SELECT name FROM mhfpac_profile_labels WHERE "index"=109').fetchone()[0] == '凍王龍',
          'Toa profile')
    print('PASS: PAC titles, controls, requests, hairstyles, notices, profiles, system, dialogue and UI')


def game_inputs(root, db, client):
    target = ROOT/'assets/frontier'
    chosen = json.loads((target/'materials.json').read_bytes())
    check(chosen['sha256']==DAT_SHA and len(chosen['rows'])==101, 'selected DAT snapshot')
    original_ids = set()
    for item in chosen['rows']:
        source = item['source']
        fid = source['id']
        actual = db.execute('SELECT * FROM mhfdat_items WHERE id=?', (fid,)).fetchone()
        check(actual and dict(actual)==source, 'source material '+str(fid))
        check(item['gu']['name']['chT']==source['name'], 'traditional name '+str(fid))
        original_ids.add(fid)
    check(len(original_ids)==101, 'duplicate DAT selection')
    check((target/'loot.json').read_bytes()==(root/'decoded/target_loot.json').read_bytes(),
          'build and decoded loot differ')
    for name in ('mhfemd.bin','mhfsdt.bin'):
        check((ROOT/'assets/shiginryu'/name).read_bytes()==(root/'plain'/name).read_bytes(), name)
    print('PASS: 101 selected source records, drop tables and EMD/SDT match the build inputs')
    if client:
        event = json.loads((ROOT/'assets/toa/events.json').read_bytes())
        check(event['source']=='emmodel/em150.pac' and
              sha(client/'dat'/event['source'])==event['sha256'], 'Toa input')
        print('PASS: em150.pac in the selected client matches the monster source digest')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root', type=Path, default=ROOT/'local/逍遥服')
    ap.add_argument('--client', type=Path, help='also compare the local Monster Hunter Frontier client model')
    args = ap.parse_args()
    root = args.root.resolve()
    d = root/'decoded'
    manifest = resources(root)
    db = sqlite3.connect((d/'逍遥服物品与文本.sqlite3').as_uri()+'?mode=ro&immutable=1', uri=True)
    db.row_factory = sqlite3.Row
    try:
        check([row[0] for row in db.execute('PRAGMA integrity_check')] == ['ok'], 'database integrity')
        counts = {'items':16701, 'drops':18588, 'gu_drops':183, 'material_uses':672463, 'mhfdat_equipment':90521,
                  'selected_drops':512, 'selected_uses':11364, 'mhfdat_ingredients':49277,
                  'mhfdat_armor_levels':73446, 'mhfdat_armor_links':68725, 'mhfdat_loot_slots':4982,
                  'mhfpac_titles':423, 'mhfpac_ui':31643, 'mhfpac_dialogue':3536}
        for name, n in list(manifest['sql_csv_tables'].items()) + list(counts.items()):
            check(name.isidentifier(), 'unsafe table name')
            check(db.execute(f'SELECT count(*) FROM "{name}"').fetchone()[0] == n, name+' size')
        dat = (root/'plain/mhfdat.bin').read_bytes()
        pac = (root/'plain/mhfpac.bin').read_bytes()
        for key, buf in [('mhfdat',dat),('mhfpac',pac)]:
            for row in db.execute('SELECT * FROM '+key+'_strings'):
                check(cstring(buf,row['offset']) == row['text'], 'string pool')
        names = item_table(dat, d, db)
        drops(dat, d, db, names)
        gu_drops(db)
        equipment(dat, db, names)
        pac_tables(pac, db)
        mapped = Counter(r[0] for r in db.execute('SELECT species FROM gu_mapping'))
        check(mapped == {330:16,586:16,150:16,174:30,430:12,686:11}, 'GU item totals')
        ids = set(r[0] for r in db.execute('SELECT fz_id FROM gu_mapping'))
        used = set(r[0] for r in db.execute('SELECT DISTINCT item_id FROM selected_uses'))
        check(used <= ids and ids-used == {11348,9615,12380,11263,6635}, 'target uses')
        print('PASS: SQLite integrity, table counts, 18588 drop rows, 672463 material references')
        game_inputs(root,db,args.client)
    finally:
        db.close()


if __name__ == '__main__':
    main()
