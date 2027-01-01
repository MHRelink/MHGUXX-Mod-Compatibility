"""All populated serial, carve, pickup and reward slots in PC Frontier DAT 0x59."""
from struct import unpack_from


def export_directory(dat,dest,carve,bonus,table,dump):
    data=dat.data
    read=dat.u
    def word(p):return unpack_from('<H',data,p)[0]
    def need(ok,detail):
        if not ok:raise ValueError('Drop directory mismatch: '+str(detail))
    region=read(0x138)
    end=dat.section_end[region]
    zen=read(0xac8)
    zen_end=dat.section_end[zen]
    first=region+177*12
    need(zen_end-zen==28*16 and min(read(zen+j*16+8) or end for j in range(28))==first,'directory size')
    groups=[]
    slots=[]
    points=[]
    def reference(species,variant,category,point,addr,flags,bank,base,extra=None):
        idx=unpack_from('<12H',data,base)
        prefix=dict(species=species,variant=variant,category=category,point=point,
                    record_offset=addr,flags=flags,bank=bank)
        meta=dict(count='',radius='',joint='',x='',y='',z='')
        if extra:meta.update(extra)
        points.append(dict(**prefix,**meta,**{f'slot_{j}':v for j,v in enumerate(idx)}))
        source=carve if bank=='carve' else bonus
        for i,x in enumerate(idx):
            if x==0:continue
            need(x<len(source),(species,category,point,i,x))
            slots.append(dict(**prefix,slot=i,table_id=x,table_offset=source[x]['offset']))
    for variant,n in [('regular',177),('zenith',28)]:
        for i in range(n):
            a=region+i*12 if variant=='regular' else zen+i*16
            species=i if variant=='regular' else read(a)
            b,g,gn=unpack_from('<3I',data,a+(4 if variant=='zenith' else 0))
            need(bool(g)==bool(gn) and gn<=32,'ground pointer')
            count=0
            if b:
                need(first<=b<end,'body pointer')
                for j in range(32):
                    p=b+40*j
                    need(p+40<=end,'carve point')
                    flags=word(p+30)
                    if flags==32768:break
                    kind={0:'other_carve',1:'body',3:'tail'}.get(flags,'special_carve')
                    x,y,z=unpack_from('<3h',data,p+34)
                    reference(species,variant,kind,j,p,flags,'carve',p,
                              dict(count=word(p+24),radius=word(p+26),joint=data[p+32],x=x,y=y,z=z))
                    count+=1
                else:raise ValueError('No carve list terminator')
            for j in range(gn):
                p=g+j*26
                need(first<=p and p+26<=end,'ground address')
                reference(species,variant,'ground',j,p,word(p+24),'carve',p)
            groups.append(dict(variant=variant,directory_slot=i,species=species,record_offset=a,
                         carve_address=b,carve_records=count,ground_address=g,ground_records=gn))
        field=0x128 if variant=='regular' else 0xacc
        k=read(field)
        n=word(read(16)+(0x20 if variant=='regular' else 0x3ee))-1
        need(k+26*(n+1)<=dat.section_end[k] and word(k+26*n)==65535,'bonus sentinel')
        for i in range(n):
            p=k+i*26
            species,point=data[p:p+2]
            need(species!=255 and point!=255,'bonus key')
            reference(species,variant,'capture' if point==128 else 'part',point,p,'','bonus',p+2)
    table(dest/'mhfdat_loot_directory.csv',groups)
    table(dest/'mhfdat_loot_points.csv',points)
    table(dest/'mhfdat_loot_slots.csv',slots)
    return dict(regular_slots=177,zenith_slots=28,carve_points=sum(r['carve_records'] for r in groups),
                ground_points=sum(r['ground_records'] for r in groups),
                bonus_points=sum(p['bank']=='bonus' for p in points),nonzero_indices=len(slots))
