#!/usr/bin/env python3
"""Read two specific plaintext PC Frontier resources. Python 3.10+, stdlib only."""
import argparse
from loot import export_loot
from equipment import equipment, fields as equipment_fields
from crafting import FIELDS as CRAFTING_FIELDS
from text_tables import index_text_tables
from pac_tables import export_pac_tables, fields as pac_fields
import csv
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
from struct import unpack_from

MAGIC = {'mhfdat': (b'mhf\x1a', 89, 0xbc8), 'mhfpac': (b'pac\x1a', 10, 0x1124)}
FIELDS = {'mhfdat': {**equipment_fields(), **CRAFTING_FIELDS, 16:'counts', 0xfc:'items', 0x100:'item_names',
                     0x12c:'item_messages', 0x120:'carve_lists', 0x124:'bonus_lists',
                     0x128:'regular_bonus_directory', 0x138:'regular_carve_directory',
                     0xac8:'zenith_carve_directory', 0xacc:'zenith_bonus_directory', 0xa40:'acquisition', 0x51c:'quest_icon_indices'},
          'mhfpac': {**pac_fields(), 16:'counts', 0x10c0:'profile_text_tables'}}
MONSTERS = {'眠鳥':'眠鸟','蒼眠鳥':'苍眠鸟','白眠鳥':'苍白眠鸟',
            '司銀龍':'司银龙','凍王龍':'凍王龍'}
SOURCE = re.compile(r'《(?:★[1-4] )?(' + '|'.join(MONSTERS) + ')》')
CONTROL = re.compile(r'~C[0-9A-Fa-f]{2}')
DEF_DATA = Path(__file__).resolve().parents[2]/'local/逍遥服'


def check(ok, reason):
    if not ok:
        raise ValueError(reason)


def dump(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n', encoding='utf8')


def table(path, rows, fields=None):
    with path.open('w', newline='', encoding='utf-8-sig') as f:
        writer = csv.DictWriter(f, fieldnames=fields or list(rows[0]), extrasaction='ignore')
        writer.writeheader()
        writer.writerows(rows)


def one_line(s):
    return s.replace('\\','\\\\').replace('\r',r'\r').replace('\n',r'\n').replace('\t',r'\t')


def readable(s):
    return CONTROL.sub('', s).replace('\r','').replace('\n','')


class Resource:
    def __init__(self, path, stem):
        self.stem = stem
        self.data = path.read_bytes()
        self.sha = sha256(self.data).hexdigest()
        check(len(self.data) >= 16, f'{stem} truncated')
        kind, version, head = MAGIC[stem]
        check((self.data[:4], self.u(4), self.u(12)) == (kind, version, head),
              f'{stem} expects plaintext {kind!r}, version {version:#x}, header {head:#x}')
        self.version = version
        self.head = head
        check(head < len(self.data), 'truncated header')
        self.fields = {o:self.u(o) for o in range(16, head, 4)}
        starts = sorted({v for v in self.fields.values() if v >= head})
        check(starts and starts[-1] < len(self.data), 'invalid section offsets')
        self.section_end = dict(zip(starts, starts[1:] + [len(self.data)]))
        self.pool_end = starts[0]

    def u(self, off):
        check(0 <= off <= len(self.data)-4, f'{self.stem} bad word at {off:#x}')
        return unpack_from('<I', self.data, off)[0]

    def string(self, off):
        # The client interns suffixes too. Some valid pointers are inside a larger string.
        check(self.head <= off < self.pool_end, f'pointer outside string pool: {off:#x}')
        return self.data[off:self.data.index(b'\0', off, self.pool_end)].decode('cp932')

    def pointer(self, table, index):
        off = self.u(table + index*4)
        return off, self.string(off)

    def export(self, dest):
        # Preserve unknown fields verbatim and label only verified header entries.
        rows = []
        for addr, val in self.fields.items():
            rows.append(dict(header_offset=f'{addr:#06x}', value=f'{val:#010x}',
                             meaning=FIELDS[self.stem].get(addr,''),
                             bytes_to_next_target=self.section_end[val]-val if val in self.section_end else ''))
        table(dest/f'{self.stem}_header.csv',rows)
        strings = []
        for m in re.finditer(rb'[^\0]+\0', self.data[self.head:self.pool_end]):
            text = m[0][:-1].decode('cp932')
            strings.append(dict(offset=self.head+m.start(), text=text))
        meta = dict(source=self.stem+'.bin', version=self.version, encoding='cp932',
                    sha256=self.sha, bytes=len(self.data), pool_start=self.head,
                    pool_end=self.pool_end, count=len(strings), sections=len(self.section_end))
        dump(dest/f'{self.stem}_strings.json', dict(**meta, strings=strings))
        table(dest/f'{self.stem}_strings.csv', strings)
        with (dest/f'{self.stem}_strings.txt').open('w',encoding='utf8') as f:
            for row in strings:
                f.write(f"{row['offset']:08x}\t{one_line(row['text'])}\n")
        # Lossless representation. Keep the header, numerical sections and gaps.
        # Offsets are byte offsets, with zero fill between nonempty pool strings.
        layout = dict(header=self.data[:self.head].hex(), sections=[])
        for addr,end in self.section_end.items():
            raw = self.data[addr:end]
            layout['sections'].append(dict(offset=addr, length=len(raw),
                fields=[hex(k) for k,v in self.fields.items() if v==addr],
                lines=[raw[i:i+64].hex(' ',4) for i in range(0,len(raw),64)]))
        dump(dest/f'{self.stem}_sections.json',layout)
        check(rebuild(dest,self.stem)==self.data, f'{self.stem} round trip mismatch')
        if self.stem=='mhfpac':
            dump(dest/'mhfpac_target_strings.json',[r for r in strings if any(s in r['text'] for s in MONSTERS)])
        return meta


def rebuild(dest, stem):
    # Reconstruct from UTF-8 + numeric sections alone and check the entire binary.
    block = json.loads((dest/f'{stem}_sections.json').read_bytes())
    pool = json.loads((dest/f'{stem}_strings.json').read_bytes())
    data = bytearray.fromhex(block['header'])
    for row in pool['strings']:
        data.extend(bytes(row['offset']-len(data)))
        data.extend(row['text'].encode('cp932')+b'\0')
    data.extend(bytes(pool['pool_end']-len(data)))
    for section in block['sections']:
        raw = bytes.fromhex(''.join(section['lines']))
        check(section['offset']==len(data) and len(raw)==section['length'], 'section size mismatch')
        data.extend(raw)
    check(sha256(data).hexdigest()==pool['sha256'], 'reconstructed SHA-256 mismatch')
    return data


def target(acquisition):
    match = SOURCE.search(acquisition)
    if not match:
        return ''
    label = MONSTERS[match[1]]
    if '辿異' in acquisition:
        return '辿异种司银龙' if label=='司银龙' else ''
    return label


def export_items(dat, dest):
    count = unpack_from('<H',dat.data,dat.u(16)+8)[0]
    names, records, hints, messages = [dat.u(i) for i in (0x100,0xfc,0xa40,0x12c)]
    stride, prefix = 36, 24
    check(count > 0, 'empty item table')
    for start, n in [(hints,count*4),(names,count*4),(messages,(count+prefix)*4),(records,count*stride)]:
        end = dat.section_end[start]
        check(end == (start+n+31)&~31 and not any(dat.data[start+n:end]), 'item table bounds mismatch')
    dump(dest/'mhfdat_item_messages.json',[dict(index=i, text=dat.pointer(messages,i)[1]) for i in range(prefix)])
    rows = []
    for i in range(count):
        np, name = dat.pointer(names,i)
        hp, hint = dat.pointer(hints,i)
        dp, desc = dat.pointer(messages,i+prefix)
        off = records + i*stride
        raw = dat.data[off:off+stride]
        check(name and not re.search(r'[\t\r\n]',name), f'invalid name at {i}')
        rows.append(dict(id=i, name=name, monster=target(hint), acquisition=hint, description=desc,
                         rarity_index=raw[2], max_carry=raw[3], icon_index=raw[5], color_index=raw[6],
                         sell_price=dat.u(off+12), buy_price=dat.u(off+16),
                         name_offset=np, acquisition_offset=hp, description_offset=dp,
                         record_offset=off, record_hex=raw.hex()))
    for i,s,t in [(7,'回復藥','體力'),(1003,'七色尾羽毛','尾羽'),(11336,'司銀龍鱗','司銀龍'),
                  (12826,'凍王龍的冰鱗','凍王龍'),(16434,'司銀龍的肢操核','司銀龍')]:
        check(i<count and rows[i]['name']==s and t in rows[i]['description'], f'wrong item layout at {i}')
    meta = dict(source='mhfdat.bin', sha256=dat.sha, encoding='cp932', version=dat.version, count=count,
                record_stride=stride, tables=dict(names=names, records=records, messages=messages,
                acquisition=hints, description_prefix=prefix))
    dump(dest/'mhfdat_items.json',dict(**meta,items=rows))
    table(dest/'mhfdat_items.csv',rows)
    table(dest/'物品名称表.csv',rows,['id','name'])
    dump(dest/'物品名称表.json',{r['id']:r['name'] for r in rows})
    with (dest/'物品名称表.txt').open('w',encoding='utf8') as f, (dest/'mhfdat_items.txt').open('w',encoding='utf8') as full:
        for r in rows:
            f.write(f"{r['id']}\t{r['name']}\n")
            full.write(f"{r['id']:5d}  {r['name']}\n       {readable(r['description'])}\n       {readable(r['acquisition'])}\n\n")
    selected = [r for r in rows if r['monster']]
    dump(dest/'target_materials.json',selected)
    table(dest/'target_materials.csv',selected)
    counts = Counter(r['monster'] for r in selected)
    with (dest/'六种怪物素材.txt').open('w',encoding='utf8') as f:
        for label in [*MONSTERS.values(), '辿异种司银龙']:
            group = [r for r in selected if r['monster']==label]
            f.write(f'【{label}】  {len(group)} 项\n')
            for r in group:
                f.write(f"{r['id']:5d}  {r['name']}    {readable(r['acquisition'])}\n")
            f.write('\n')
    return dict(**meta, selected=len(selected), groups=counts, drops=export_loot(dat,dest,rows,table,dump))


def export_pac(pac, dest):
    index = pac.u(0x10c0)
    names, cond = pac.u(index+4), pac.u(index+8)
    rows = []
    for i in range((names-cond)//4):
        if not pac.u(names+i*4):
            check(not pac.u(cond+i*4),'unpaired condition')
            break
        np, name = pac.pointer(names,i)
        cp, condition = pac.pointer(cond,i)
        rows.append(dict(index=i, name=name, condition=condition, name_offset=np, condition_offset=cp))
    check(len(rows)==138 and rows[102]['name']=='司銀龍' and rows[109]['name']=='凍王龍',
          'PAC label table mismatch')
    table(dest/'mhfpac_profile_labels.csv',rows)
    dump(dest/'mhfpac_profile_labels.json',rows)
    return dict(labels=len(rows), label_table=names, condition_table=cond)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dat', type=Path, default=DEF_DATA/'plain/mhfdat.bin')
    ap.add_argument('--pac', type=Path, default=DEF_DATA/'plain/mhfpac.bin')
    ap.add_argument('--out', type=Path, default=DEF_DATA/'decoded')
    ap.add_argument('--rebuild',type=Path,help='write both binaries from JSON into a new directory')
    ap.add_argument('--verify-only',action='store_true',help='rebuild from JSON and verify without writing')
    args = ap.parse_args()
    if args.rebuild:
        if args.verify_only:
            ap.error('choose either --verify-only or --rebuild')
        recovered = {stem:rebuild(args.out,stem) for stem in MAGIC}
        args.rebuild.mkdir(parents=True,exist_ok=False)
        for stem,b in recovered.items():
            path = args.rebuild/(stem+'.bin')
            path.write_bytes(b)
            print(path, sha256(b).hexdigest())
        return
    if args.verify_only:
        for stem in MAGIC:
            raw = rebuild(args.out,stem)
            check(raw == getattr(args,stem[3:]).read_bytes(), stem+' differs from source')
            print(stem, sha256(raw).hexdigest(), 'OK')
        return
    dat, pac = Resource(args.dat,'mhfdat'), Resource(args.pac,'mhfpac')
    args.out.mkdir(parents=True,exist_ok=True)
    stats = dict(items=export_items(dat,args.out), profile=export_pac(pac,args.out),
                 pac_tables=export_pac_tables(pac,args.out,table,dump),
                 equipment=equipment(dat,args.out,table,dump),
                 pac_index=index_text_tables(pac,args.out,table,dump),
                 dat=dat.export(args.out), pac=pac.export(args.out), roundtrip_verified=True)
    dump(args.out/'summary.json',stats)
    print(json.dumps(stats,ensure_ascii=False,indent=2))


if __name__=='__main__':
    main()
