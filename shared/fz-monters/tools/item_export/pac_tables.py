"""Read the PC 0x0A PAC's counted tables, indexed speech and UI text lists.

All offsets point into the supplied PAC, not into a running process. Numeric
control words and unassigned sections are intentionally left uninterpreted.
"""
from collections import Counter
import re
from struct import unpack_from


def fields():
    return {0x38:'workshop_requests',0x3c:'delivery_requests',0x40:'system_messages',
            0x44:'request_dialog',0x48:'titles',0x50:'action_help_1',0x54:'action_help_2',
            0x88:'notice_messages',0x94:'hairstyle_options',0xd8:'speech_directory',
            **{k:'dialog_list' for k in range(0x14c,0x210,4)}}


def export_pac_tables(pac,dest,table,dump):
    data=pac.data
    read=pac.u
    starts={pac.head+m.start() for m in re.finditer(rb'[^\0]+\0',data[pac.head:pac.pool_end])}
    empty=0x17f1
    allowed=starts|{empty}
    nullable=allowed|{0}

    def need(ok,msg):
        if not ok:raise ValueError('PAC layout mismatch: '+msg)
    need(data[empty]==0,'empty-string marker')
    def text(p):
        need(p in allowed,f'text pointer {p:#x}')
        return pac.string(p)

    def count(i):
        return unpack_from('<H',data,read(16)+2*i)[0]

    def records(k,stride,n):
        start=read(k)
        end=pac.section_end[start]
        need(start+n*stride<=end and not any(data[start+n*stride:end]),f'{k:#x} count or padding')
        for index in range(n):
            yield index,start+index*stride

    def pairs(k,n):
        result=[]
        for i,p in records(k,8,n):
            a,b=unpack_from('<II',data,p)
            result.append(dict(index=i,record_offset=p,name=text(a),description=text(b),
                               name_offset=a,description_offset=b))
        return result

    titles=pairs(0x48,423)
    for i,name,token in [(148,'眠鳥獵人','20頭眠鳥種'),(273,'流麗','20頭司銀龍'),
                         (300,'嵐雪','20頭凍王龍'),(301,'凍風刹那','50頭凍王龍'),
                         (421,'緋銀之頭','★4司銀龍')]:
        need(titles[i]['name']==name and token in titles[i]['description'],f'title {i}')
    table(dest/'mhfpac_titles.csv',titles)
    dump(dest/'mhfpac_titles.json',titles)
    controls=[dict(header=hex(k),**x) for k in (0x50,0x54) for x in pairs(k,50)]
    table(dest/'mhfpac_actions.csv',controls)
    system=[]
    for i,p in records(0x40,8,count(2)):
        code,ptr=unpack_from('<II',data,p)
        system.append(dict(index=i,record_offset=p,code=code,text_offset=ptr,text=text(ptr)))
    table(dest/'mhfpac_system.csv',system)
    notices=[]
    for i,p in records(0x88,16,count(27)):
        a,b,flags,np,dp=unpack_from('<HHIII',data,p)
        notices.append(dict(index=i,record_offset=p,code_a=a,code_b=b,flags=flags,
                            name=text(np),description=text(dp),name_offset=np,description_offset=dp))
    table(dest/'mhfpac_notices.csv',notices)
    hairstyles=[]
    for i,p in records(0x94,16,count(14)):
        code,value,a,b,flags=unpack_from('<hHIII',data,p)
        hairstyles.append(dict(index=i,record_offset=p,code=code,value=value,flags=flags,
                          label_a=text(a),label_b=text(b),label_a_offset=a,label_b_offset=b))
    table(dest/'mhfpac_hairstyles.csv',hairstyles)
    requests=[]
    for k,size,num,entries in [(0x38,36,0,1),(0x3c,116,1,3)]:
        for i,p in records(k,size,count(num)):
            pos=p+size-8*entries
            for j in range(entries):
                np=read(pos+4*j)
                dp=read(pos+4*(j+entries))
                requests.append(dict(header=hex(k),index=i,slot=j,record_offset=p,
                      name=text(np),description=text(dp),name_offset=np,description_offset=dp,
                      parameters_hex=data[p:pos].hex()))
    table(dest/'mhfpac_requests.csv',requests)

    dialogue=[]
    def line(k,group,index,p):
        code,ptr=unpack_from('<II',data,p)
        dialogue.append(dict(header=hex(k),group=group,index=index,record_offset=p,
                             control=hex(code),text_offset=ptr,text=text(ptr)))
    for i,p in records(0x44,8,count(3)):
        line(0x44,0,i,p)
    for k in range(0x14c,0x210,4):
        base=read(k)
        end=pac.section_end[base]
        for i,p in enumerate(range(base,end,8)):
            if read(p)==255:
                need(read(p+4) in (0,0x19c4) and not any(data[p+8:end]),f'dialogue sentinel {k:#x}')
                break
            line(k,0,i,p)
        else:raise ValueError(f'No dialogue sentinel {k:#x}')
    # The 0xd8 directory has independent 8-byte terminated lists. Many
    # unoccupied slots point to distinct zero pairs far outside the section.
    base=read(0xd8)
    n=count(48)
    groups=[read(base+i*4) for i in range(n)]
    need(n==2914 and len(set(groups))==n and min(groups)>=base+4*n,'speech directory')
    limits=dict(zip(sorted(groups),sorted(groups)[1:]+[len(data)]))
    directory=[]
    for i,p in enumerate(groups):
        need(p%4==0 and pac.pool_end<=p<len(data),'speech list address')
        pos=p
        while pos+8<=limits[p]:
            if data[pos:pos+8]==bytes(8):break
            need(read(pos) in (0x5a00,0x5a01,0x5a02,0x1e01),'speech code')
            line(0xd8,i,(pos-p)//8,pos)
            pos+=8
        else:raise ValueError(f'No speech terminator {i}')
        directory.append(dict(group=i,pointer_offset=base+4*i,table_offset=p,count=(pos-p)//8))
    table(dest/'mhfpac_speech_directory.csv',directory)
    table(dest/'mhfpac_dialogue.csv',dialogue)

    # Contiguous UI table directory between the two zero header entries.
    # Six targets have mixed records or other data in the same region.
    # Only take the unambiguous initial pointer list in those regions.
    ui=[]
    tables=[]
    def add_table(k,group,start,end,whole):
        words=[read(pos) for pos in range(start,end,4)]
        if whole:
            while words and not words[-1]:words.pop()
        else:
            words=words[:words.index(0)] if 0 in words else words
        for i,ptr in enumerate(words):
            need(ptr==0 or ptr in starts or (pac.head<=ptr<pac.pool_end and data[ptr]==0),
                 f'UI table {k:#x} group {group} row {i}: {ptr:#x}')
            ui.append(dict(header=hex(k),group=group,index=i,word=start+4*i,
                           text_offset=ptr,kind='null' if not ptr else 'empty' if not data[ptr] else 'text',
                           text=pac.string(ptr) if ptr else ''))
        tables.append(dict(header=hex(k),group=group,table=start,slots=len(words),
                           nonempty=sum(p in starts for p in words),scope='table' if whole else 'prefix'))

    for k in [*range(0x14,0x38,4),0xf0,*range(0x214,0x1040,4)]:
        a=read(k)
        end=pac.section_end[a]
        if k in (0x5ec,0x93c,0xaa4,0xab8,0xcec,0xdd0):
            # Explicit lengths stop before non-pointer appendices.
            size={0x5ec:20,0x93c:5,0xaa4:17,0xab8:33,0xcec:14,0xdd0:4}[k]
            add_table(k,0,a,a+size*4,False)
        else:
            add_table(k,0,a,end,True)

    # Nested UI arrays with an aligned, zero-terminated subdirectory.
    for k in range(0x1044,0x1120,4):
        a=read(k)
        end=pac.section_end[a]
        ptrs=[]
        for pos in range(a,end,4):
            p=read(pos)
            if not p:break
            if p%4 or not (pac.pool_end<=p<len(data)):
                ptrs=[]
                break
            ptrs.append(p)
        if not ptrs or min(ptrs)<a+len(ptrs)*4:continue
        if any(not a<=p<end and read(p)!=0 for p in ptrs):continue
        if any(read(pos) not in nullable for pos in range(a+4*len(ptrs),end,4)):continue
        boundaries=sorted(set(ptrs)|{end})
        for j,p in enumerate(ptrs):
            stop=boundaries[boundaries.index(p)+1] if p<end else p
            add_table(k,j,p,stop,True)

    table(dest/'mhfpac_ui_index.csv',tables)
    table(dest/'mhfpac_ui.csv',ui)
    stats=dict(titles=len(titles),actions=len(controls),system=len(system),notices=len(notices),
               hairstyles=len(hairstyles),request_slots=len(requests),
               speech_slots=len(groups),speech_used=sum(x['count']>0 for x in directory),
               dialogue=len(dialogue),ui_tables=len(tables),ui_slots=len(ui),
               ui_kinds=dict(Counter(x['kind'] for x in ui)))
    need(sum(x['count'] for x in directory)==2834 and len(system)==607 and len(notices)==181,
         'verified counts')
    return stats
