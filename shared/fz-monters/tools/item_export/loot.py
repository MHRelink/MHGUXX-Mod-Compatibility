"""Frontier DAT 0x59. Keep table numbers and slots separate from GU IDs."""
from struct import unpack_from
from loot_directory import export_directory

TARGETS = {74:'眠鸟',78:'苍眠鸟',82:'苍白眠鸟',140:'司银龙',150:'凍王龍'}
ZEN = '辿异种司银龙'


def export_loot(dat, dest, items, write_table, dump):
    def h(o):
        return unpack_from('<H',dat.data,o)[0]

    def need(ok, what):
        if not ok:
            raise ValueError('invalid DAT '+what)

    def bank(field, count_field, width):
        base = dat.u(field)
        end = dat.section_end[base]
        count = h(dat.u(16)+count_field)
        out = []
        for i in range(count):
            address = dat.u(base+4*i)
            need(base+4*count<=address<end,'drop list pointer')
            drops = []
            for p in range(address,end-1,width):
                if h(p)==65535:
                    break
                need(p+width<=end and len(drops)<100,'unterminated list')
                rate, item = h(p), h(p+2)
                quantity = h(p+4) if width==6 else 1
                need(item<len(items),'drop item')
                drops.append(dict(id=item, name=items[item]['name'], weight=rate, quantity=quantity))
            else:
                raise ValueError('unterminated drop list')
            need(sum(x['weight'] for x in drops)==100,'drop weight total')
            out.append(dict(index=i, offset=address, entries=drops))
        return out

    carve = bank(0x120,0x1c,4)
    bonus = bank(0x124,0x1e,6)
    dump(dest/'mhfdat_carve.json',carve)
    dump(dest/'mhfdat_bonus.json',bonus)
    for name,rows in [('carve',carve),('bonus',bonus)]:
        write_table(dest/f'mhfdat_{name}.csv',
                    [dict(index=r['index'],offset=r['offset'],**e) for r in rows for e in r['entries']])

    def points(p):
        result = []
        for i in range(32):
            row = p+40*i
            flags = h(row+30)
            if flags & 0x8000:
                return result
            need(flags in (1,3), 'body/tail flag')
            result.append(dict(offset=row, kind='tail' if flags==3 else 'body',
                               count=h(row+24), radius=h(row+26), joint=dat.data[row+32],
                               xyz=list(unpack_from('<3h',dat.data,row+34)),
                               indices=list(unpack_from('<12H',dat.data,row))))
        raise ValueError('unterminated carve points')

    def parts(field, species):
        out = {}
        for address in range(dat.u(field),dat.section_end[dat.u(field)]-25,26):
            sp,part,*indices=unpack_from('<BB12H',dat.data,address)
            if sp==part==255:
                return out
            if sp==species:
                need(part not in out,'duplicate part')
                out[part]=dict(offset=address,indices=indices)
        raise ValueError('unterminated part list')

    def select(sp, label, ptr, extra, n, zen=False):
        shiny = [dict(offset=extra+26*i,indices=list(unpack_from('<12H',dat.data,extra+26*i)),
                      flags=h(extra+26*i+24)) for i in range(n)]
        return dict(name=label, species=sp, zenith=zen, points=points(ptr), ground=shiny,
                    parts=parts(0xacc if zen else 0x128,sp))

    groups = [select(i,label,*unpack_from('<3I',dat.data,dat.u(0x138)+12*i))
              for i,label in TARGETS.items()]
    zen_dir = dat.u(0xac8)
    for p in range(zen_dir,dat.section_end[zen_dir],16):
        if dat.u(p)==140:
            groups.append(select(140,ZEN,*unpack_from('<3I',dat.data,p+4),zen=True))
    need(len(groups)==6,'target count')
    used = dict(carve=set(),bonus=set())
    compact = []
    for g in groups:
        for kind, lists, bankname, rowbank in [
            ('剥取', [(pt['kind'],pt) for pt in g['points']], 'carve',carve),
            ('落物', list(enumerate(g['ground'])), 'carve',carve),
            ('部位或捕获', list(g['parts'].items()), 'bonus',bonus)]:
            for key,record in lists:
                for slot,index in enumerate(record['indices']):
                    if not index:
                        continue
                    used[bankname].add(index)
                    for entry in rowbank[index]['entries']:
                        compact.append(dict(monster=g['name'],category=kind,point=key,
                                      slot=slot,bank=bankname,index=index,**entry))
    write_table(dest/'六种怪物掉落表.csv',compact)
    dump(dest/'target_loot.json',dict(source_sha256=dat.sha,monsters=groups,
        carve={i:carve[i] for i in sorted(used['carve'])}, bonus={i:bonus[i] for i in sorted(used['bonus'])}))
    # Include the shared G-rank stones referenced by the actual carve and break rows.
    extra_ids = {6655,6723,11315}
    supported = {r['id'] for r in compact}
    need(extra_ids<=supported, 'shared G-rank drops')
    dump(dest/'shared_gems.json',[items[i] for i in sorted(extra_ids)])
    directory=export_directory(dat,dest,carve,bonus,write_table,dump)
    return dict(carve_tables=len(carve), bonus_tables=len(bonus), directory=directory, target_carve=len(used['carve']),
                target_bonus=len(used['bonus']),shared_gems=sorted(extra_ids))
