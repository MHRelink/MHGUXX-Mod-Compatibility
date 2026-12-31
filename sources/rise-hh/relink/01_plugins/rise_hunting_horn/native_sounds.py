"""Bind GU's own weapon requests to private W12 slots.

Only command metadata is read here. The equipped horn determines the audio.
Original ordinals remain available to GU even if the appended keys are lower.
"""
from collections import defaultdict
import struct
from source import sa

# Source clip and GU motion clocks coincide including the terminal frame.
EXACT={2:2,3:3,4:4,101:101,102:102,103:103,105:106,106:107}
# Each tuple names an existing GU motion, its frame and a W12 request.
# 1/17 are separate attack tracks, 13 is the stow click. 16 is a paired
# loop in Rise, played once by the native instrument on the opening edge.
STOCK={1:(101,20,4),17:(102,34,4),13:(3,48,3),15:(102,2,5),
       19:(106,60,7),16:(108,12,18),4:(108,12,18)}
# +4D5E90 dispatches (previous, current]. A command-triggered transition
# binds these three starts at F1. F0 would also play on a late join into
# MOT160, so keep this action sound on the first advancing tick instead.
ENTRY_REQUESTS={(160,1,15):2,(346,1,15):2,(167,1,15):2}

def parse(blob):
    count,cap=struct.unpack_from('<HH',blob,8)
    pos=16+cap*2
    if blob[:4]!=b'MSS\x00' or count>cap or struct.unpack_from('<%dh'%count,blob,16)!=tuple(range(count)):
        raise ValueError('W12 MSS layout')
    entries=list(struct.iter_unpack('<II',blob[pos:pos+8*count]))
    ends=[p for _,p in entries[1:]]+[len(blob)]
    result={}
    for (key,p),end in zip(entries,ends,strict=True):
        if end-p<20 or key in result or struct.unpack_from('<I',blob,p)[0]!=key:
            raise ValueError(('W12 MSS entry',key))
        result[key]=blob[p:end]
    return result,cap,pos

def stock_command(records,mid,tick,number):
    row=records[5000+mid]
    total=struct.unpack_from('<H',row,4)[0]
    for frame,base in struct.iter_unpack('<II',row[16:16+total*8]):
        if frame!=tick:continue
        f,n=struct.unpack_from('<HH',row,base)
        if f!=frame:raise ValueError(mid)
        for j in range(n):
            p=base+struct.unpack_from('<I',row,base+4+4*j)[0]
            if row[p:p+4]==b'\x66\x01\x08\0' and struct.unpack_from('<2H',row,p+36)==(1,number):
                cmd=row[p:p+49]
                if len(cmd)!=49:raise ValueError(('MSS command length',mid,tick))
                return cmd
    raise ValueError(('Missing native request',mid,tick,number))

def custom(key,duration,events):
    at=16+8*len(events)
    row=bytearray(struct.pack('<IHHII',key,len(events),duration,0xffffffff,at))
    frames=bytearray(b'\xff\xff\0\0')
    for f,requests in sorted(events.items()):
        if not 0<=f<=duration:raise ValueError((key,f,duration))
        row+=struct.pack('<II',f,at+len(frames))
        total=len(requests)
        frames+=struct.pack('<HH',f,total)
        frames+=struct.pack('<%dI'%total,*(4+total*4+49*j for j in range(total)))
        frames+=b''.join(requests)
    return bytes(row+frames)

def bind(d,blob,clips,events):
    records,cap,index=parse(blob)
    if len(records)!=107 or cap!=512:raise ValueError('W12 native sound key count')
    stock={w:stock_command(records,*desc) for w,desc in STOCK.items()}
    by_mid=defaultdict(lambda:defaultdict(list))
    loops=defaultdict(list)
    changed=set()
    for mid,frame,track,prop,scope,wel,event,trigger in events:
        if scope!='horn' or prop!='_TriggerId' or wel not in stock or mid in EXACT:continue
        if int(frame)!=frame:raise ValueError((mid,frame))
        if wel==16:
            loops[mid].append(int(frame))
            if len(loops[mid])>1:continue
        if wel==4 and (mid,frame)!=(166,66):raise ValueError('unexpected horn cue')
        # Retain the attack-specific requests. Skip generic movement,
        # return accents and random handling layers.
        if wel==15 and mid<100 and mid!=9:continue
        tag=mid,int(frame),wel
        if tag in ENTRY_REQUESTS:
            changed.add(tag)
            frame=ENTRY_REQUESTS[tag]
        by_mid[mid][int(frame)].append(wel)
    if changed!=set(ENTRY_REQUESTS):raise ValueError(('missing entry events',changed))
    if dict(loops)!={150:[51,178],151:[50,174],152:[18,264]}:raise ValueError(loops)
    summary=[];used=set()
    for mid,slot,duration in clips:
        key=5000+slot
        if key in records and struct.unpack_from('<H',records[key],4)[0]:
            raise ValueError(('native sound collision',mid,key))
        if mid in EXACT:
            donor=5000+EXACT[mid]
            row=records[donor]
            if struct.unpack_from('<H',row,6)[0]!=duration:raise ValueError(('native clock',mid,duration))
            records[key]=struct.pack('<I',key)+row[4:]
            summary.append([mid,key,donor,'','',''])
        elif mid in by_mid:
            timeline={f:[stock[w] for w in seq] for f,seq in by_mid[mid].items()}
            records[key]=custom(key,duration,timeline)
            for f,seq in sorted(by_mid[mid].items()):
                for w in seq:summary.append([mid,key,5000+STOCK[w][0],f,w,STOCK[w][2]])
        else:continue
        used.add(mid)
    if set(by_mid)-used or set(EXACT)-used or len(records)>cap:raise ValueError('incomplete MSS map')
    count=len(records)
    header=bytearray(blob[:16])
    struct.pack_into('<H',header,8,count)
    header+=struct.pack('<%dH'%count,*range(count))+b'\xff\xff'*(cap-count)
    body=bytearray()
    for key,data in records.items():
        header+=struct.pack('<II',key,index+8*count+len(body))
        body+=data
    sa.table(d/'stock_requests.csv','mot key donor frame WEL request',summary)
    print('W12 MSS',len(used),'private slots,',len(summary),'bindings')
    return bytes(header+body)
