"""Frontier DAT 0x59 equipment production and material references, without GU synthesis."""
from collections import defaultdict
from struct import unpack_from

TYPE = {0:"腿部",2:"头部",3:"身体",4:"腕部",5:"腰部",6:"近战",7:"远程"}
FIELDS = {0x34:"armor_production",0x38:"weapon_production",0x3c:"melee_upgrade",
          0x40:"ranged_upgrade",0x4c:"armor_level_tables"}


def export_crafting(dat,dest,items,equipment,table):
    data=dat.data
    read=dat.u
    def word(p):return unpack_from('<H',data,p)[0]
    def need(ok,msg):
        if not ok:raise ValueError('Crafting data mismatch: '+msg)
    names=defaultdict(list)
    for row in equipment:
        group=row['group']
        need(row['id']==len(names[group]),'equipment index')
        names[group].append(row['name'])
    targets={r['id'] for r in items if r['monster']}|{243,6635,6655,6723,11315}
    production=[]
    reference=[]
    direct=[]
    upgrades=[]
    armor=[]
    links=[]
    groups=defaultdict(list)
    def describe(item,n):
        need(0<item<len(items) and n>0,'ingredient')
        return f"{item} {items[item]['name']} ×{n}"
    def add_rows(k,i,group,id_,name,offset,kind,slots):
        fields=[]
        for j,(item,n) in enumerate(slots):
            if item==0 and n==0:continue
            fields.append(describe(item,n))
            record=dict(header=hex(k),index=i,record_offset=offset,category=kind,
                        group=group,equipment_id=id_,equipment_name=name,slot=j,
                        item_id=item,item_name=items[item]['name'],quantity=n)
            direct.append(record)
            if item in targets:
                reference.append(record)
        return ' / '.join(fields)

    for k,num in [(0x34,0),(0x38,1)]:
        base=read(k)
        n=word(read(16)+2*num)-1
        end=dat.section_end[base]
        tail=base+n*56
        need(tail+56<=end and data[tail]==255 and not any(data[tail+1:end]),'production sentinel')
        for i in range(n):
            offset=base+56*i
            code,flag,id_=unpack_from('<BBH',data,offset)
            group=TYPE[code]
            need((code<=5)==(k==0x34),'equipment type')
            if 30001<=id_<=30010 and code in (6,7):
                name=''  # Special weapon IDs have no corresponding ordinary name slot.
            else:
                name=names[group][id_]
                if code<=5:groups[(group,id_)].append(i)
            slots=[unpack_from('<HH',data,offset+j) for j in (4,12,20,28)]
            for j in (8,16,24,32):need(read(offset+j)==0,'production padding')
            text=add_rows(k,i,group,id_,name,offset,'生产',slots)
            production.append(dict(header=hex(k),index=i,record_offset=offset,code=code,flag=flag,
                                   group=group,equipment_id=id_,equipment_name=name,materials=text,
                                   parameters_hex=data[offset+36:offset+56].hex()))
    # Separate record 0 of the ranged table contains metadata, not a weapon recipe.
    for k,group in [(0x3c,'近战'),(0x40,'远程')]:
        start=read(k)
        n=len(names[group])
        end=dat.section_end[start]
        need(start+36*n<=end and not any(data[start+36*n:end]),'weapon table bounds')
        for i,name in enumerate(names[group]):
            if not i:continue
            offset=start+36*i
            slots=[unpack_from('<HH',data,offset+4*j) for j in range(6)]
            materials=add_rows(k,i,group,i,name,offset,'武器强化',slots)
            branches=unpack_from('<6H',data,offset+24)
            need(all(b<n for b in branches),'weapon link')
            upgrades.append(dict(group=group,equipment_id=i,equipment_name=name,
                                 record_offset=offset,materials=materials,**{f'branch_{j}':b
                                 for j,b in enumerate(branches)}))

    # Armor rows carry a shared material-list index at +40. Each material
    # has seven little-endian words. The high byte is retained separately.
    base=read(0x4c)
    end=dat.section_end[base]
    ptrs=[]
    for p in range(base,end,4):
        v=read(p)
        if not v:break
        need(base<v<end and v%32==0,'armor list pointer')
        ptrs.append(v)
    ordered=sorted(ptrs)
    need(len(ptrs)==4855 and ordered[0]>=base+4*len(ptrs)+4,'armor directory')
    need(all(b-a>=288 for a,b in zip(ordered,ordered[1:]+[end])),'armor list overlap')
    uses=defaultdict(list)
    for row in equipment:
        group=row['group']
        if group in ('近战','远程') or row['id']==0:continue
        pos=row['record_offset']
        index=word(pos+40)
        need(index<len(ptrs),'armor list index')
        branches=unpack_from('<4H',data,pos+32)
        need(all(v<len(names[group]) for v in branches),'armor link')
        item=dict(group=group,equipment_id=row['id'],equipment_name=row['name'],record_offset=pos,
                  level_table=index,level_table_offset=ptrs[index],
                  production=' '.join(map(str,groups[group,row['id']])),
                  **{f'branch_{j}':b for j,b in enumerate(branches)})
        links.append(item)
        uses[index].append(item)
    high=0
    for i,p in enumerate(ptrs):
        for slot in range(18):
            offset=p+16*slot
            item,*counts=unpack_from('<8H',data,offset)
            need(item<len(items) and (item or not any(counts)),'armor ingredient')
            if not any(counts):continue
            for lv,n in enumerate(counts,1):
                if not n:continue
                high+=int(n>255)
                need(n&255,'zero quantity')
                armor.append(dict(level_table=i,record_offset=offset,slot=slot,level=lv,
                                item_id=item,item_name=items[item]['name'],quantity_low=n&255,
                                high_byte=n>>8,raw_word=n))
                if item in targets:
                    for row in uses[i]:
                        reference.append(dict(header='0x4c',index=i,record_offset=offset,
                            category=f'防具强化列 {lv}',group=row['group'],equipment_id=row['equipment_id'],
                            equipment_name=row['equipment_name'],slot=slot,item_id=item,
                            item_name=items[item]['name'],quantity=(n if n<256 else f'0x{n:04x}')))
    need(len(production)==6034 and len(upgrades)==21789 and len(armor)==73446,'row counts')
    for group,idx in [('头部',10341),('身体',9543),('腕部',9534),('腰部',9688),('腿部',9552)]:
        need(names[group][idx].startswith('凍王龍') and
             any(r['group']==group and r['equipment_id']==idx and r['item_id']==12826
                 and r['quantity']==3 and r['category']=='生产' for r in reference),'Toa armor')
    need(any(row['equipment_id']==14347 and row['group']=='近战' and row['item_id']==12856
             and row['quantity']==5 for row in reference),'Toa sword')
    table(dest/'mhfdat_production.csv',production)
    table(dest/'mhfdat_weapon_upgrades.csv',upgrades)
    table(dest/'mhfdat_ingredients.csv',direct)
    table(dest/'mhfdat_armor_links.csv',links)
    table(dest/'mhfdat_armor_levels.csv',armor)
    table(dest/'六种怪物素材用途.csv',sorted(reference,key=lambda r:(r['item_id'],r['group'],
            r['equipment_id'],r['index'],r['category'],r['slot'])))
    return dict(production=len(production),special_weapon_ids=sum(not x['equipment_name'] for x in production),
                weapon_rows=len(upgrades),ingredient_rows=len(direct),armor_links=len(links),
                armor_tables=len(ptrs),armor_level_rows=len(armor),armor_high_bytes=high,
                selected_uses=len(reference),selected_items=len({r['item_id'] for r in reference}))
