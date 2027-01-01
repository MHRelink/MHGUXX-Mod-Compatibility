"""Equipment records from the supplied DAT 0x59, in the client's original order."""
from struct import unpack_from
from crafting import export_crafting
import json

# group, count, names, records, stride, four-line description table
GROUPS = [
    ("头部",14594,0x64,0x50,72,0x78), ("身体",13462,0x68,0x54,72,0x78),
    ("腕部",13452,0x6c,0x58,72,0x78), ("腰部",13708,0x70,0x5c,72,0x78),
    ("腿部",13514,0x74,0x60,72,0x78), ("近战",17568,0x88,0x7c,52,0x8c),
    ("远程",4223,0x84,0x80,60,0x90)
]


def fields():
    keys = {0x78:"armor_messages",0x8c:"melee_messages",0x90:"ranged_messages",
            0x134:"monster_descriptions"}
    for (_,_,names,records,_,_),tag in zip(GROUPS,("head","chest","arms","waist","legs","melee","ranged"),strict=True):
        keys[names] = tag+"_names"
        keys[records] = tag+"_records"
    return keys


def equipment(dat, dest, table, dump):
    buf = dat.data
    outside = {}

    def text(p):
        if not p:
            return ""
        if dat.head <= p < dat.pool_end:
            return dat.string(p)
        # Several server-specific entries are in a separate tail section.
        # Preserve explicit pointers to empty strings as well.
        if p < dat.pool_end or p >= len(buf):
            raise ValueError(f"bad equipment text pointer {p:#x}")
        if p not in outside:
            outside[p] = buf[p:buf.index(b"\0",p,min(p+4096,len(buf)))].decode("cp932")
        return outside[p]

    bases = {}
    counts = {}
    rows = []
    with (dest/"装备名称表.txt").open("w",encoding="utf8") as names:
        for group,n,names_key,record_key,stride,msg_key in GROUPS:
            start,rec,msg = map(dat.u,(names_key,record_key,msg_key))
            base = bases.get(msg,0)
            if not (start+n*4 <= dat.section_end[start] and
                    rec+(n+1)*stride <= dat.section_end[rec] and
                    buf[rec+n*stride:rec+n*stride+2] == b"\xff\xff" and
                    msg+16*(base+n) <= dat.section_end[msg]):
                raise ValueError(f"equipment record boundary mismatch {group}")
            for i in range(n):
                p = dat.u(start+4*i)
                name = text(p)
                if not name or (i==0 and name!="無裝備"):
                    raise ValueError(f"invalid equipment name {group}/{i}")
                line_ptrs = unpack_from("<4I",buf,msg+16*(base+i))
                lines = [text(addr) for addr in line_ptrs]
                pos = rec+stride*i
                rows.append(dict(group=group,id=i,name=name,description="\n".join(s for s in lines if s),
                            name_offset=p,description_offsets=list(line_ptrs),record_offset=pos,
                            record_hex=buf[pos:pos+stride].hex()))
                names.write(f"{group}\t{i}\t{name}\n")
            bases[msg] = base+n
            counts[group] = n
    table(dest/"mhfdat_equipment.csv",rows)
    dump(dest/"mhfdat_equipment.json",rows)
    dump(dest/"mhfdat_equipment_extra_strings.json",[
        dict(offset=p,text=t) for p,t in sorted(outside.items())])
    info = [dict(index=i,offset=p,text=dat.string(p)) for i in range(142)
            for p in [dat.u(dat.u(0x134)+i*4)]]
    table(dest/"mhfdat_monster_descriptions.csv",info)
    items=json.loads((dest/'mhfdat_items.json').read_bytes())['items']
    crafting=export_crafting(dat,dest,items,rows,table)
    return dict(count=len(rows),groups=counts,extra_text_addresses=len(outside),crafting=crafting,
                monster_descriptions=len(info))
