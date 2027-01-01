"""Compile the em150 EMD selectors, sampled height curves and authored GU handoffs."""
from struct import unpack_from
from hashlib import sha256
from combat import array_c, u32

def weights(raw, index):
    at=u32(raw, u32(raw,36)+index*4)
    cursor=at
    def take():
        nonlocal cursor
        v=raw[cursor]
        cursor+=1
        return v
    def check(*values):
        assert all(take()==x for x in values),(index,cursor)
    results=[]
    for mode in (0,1):
        check(0x35,mode,0x83,0,4)
        table=[]
        for band in range(1,6):
            check(0x83,band,0x80,0)
            row=[]
            for choice in range(1,take()+1):
                check(0x80,choice)
                count=take()
                check(0x82,3)
                action=take()
                assert 1<=action<=22 and count<=32
                row.extend([action]*count)
            check(0x80,255)
            assert len(row)==32
            table.append(row)
        check(0x83,255)
        results.append(table)
    check(0x35,2,255,1)
    return dict(offset=at,size=cursor-at,choices=results,sha256=sha256(raw[at:cursor]).hexdigest())

def compile_ai(out,emd,data):
    cfg=data['controller']
    tables={i:weights(emd,i) for i in cfg['emd_tables']}
    # The high-rank variant check selects 205. Preserve the unselected table in the audit.
    assert cfg['selected']==205 and set(tables)=={204,205}
    rage=u32(emd,u32(emd,12)+192*150+72+4*7)
    threshold,ticks,speed,attack,*gain=unpack_from('<hhff4x11f',emd,rage)
    assert threshold==1500 and ticks==2700 and abs(speed-1.1)<1e-5 and abs(attack-1.3)<1e-5
    blind=[[i for i,w in cfg[name] for _ in range(w)] for name in ('blind','blind_enraged')]
    assert all(len(row)==32 for row in blind)
    header=f'#define RAGE_THRESHOLD {threshold}\n#define RAGE_TIME {ticks*2}\n#define RAGE_SPEED {speed:.3f}f\n'
    for typ,key,values in [
        ('unsigned char','choices[2][5][32]',tables[cfg['selected']]['choices']),
        ('unsigned char','blind[2][32]',blind),('float','limits[4]',cfg['limits']),
        ('float','gains[11]',gain)]:
        header+=f'static const {typ} {key}='+array_c(values)+';\n'
    heights=[]
    jumps=[]
    for move,curve in data['jumps'].items():
        assert len(curve)==data['clips'][move] and max(curve)>1000
        # 110 hands off to the landing clip with a small positive residual.
        # Fade that residual over the last samples so the terrain solver releases.
        fixed=[round(max(0,y-curve[-1]*max(0,1-(len(curve)-1-i)/8)),3) for i,y in enumerate(curve)]
        assert fixed[0]==fixed[-1]==0
        jumps.append([move,len(heights),len(fixed)])
        heights.extend(fixed)
    header+='static const unsigned jumps[][3]='+array_c(jumps)+';\n'
    header+='static const float heights[]='+array_c(heights)+';\n'
    (out/'ai.h').write_text(header)
    return dict(tables=tables,selected=cfg['selected'],threshold=threshold,ticks=ticks,
                speed=speed,multiplier=attack,gains=gain)

# Active sample ranges are half-open. In particular row 4 is a continuous
# contact through a 41 -> 33 landing. GU opens a fresh channel at the handoff.
CONTACT={21:[(16,1)],22:[(0,1)],23:[(0,1)],24:[(0,2)],
         41:[(18,4)],33:[(0,4,16)],46:[(60,10)],47:[(90,5)],
         55:[(48,6),(54,8)],56:[(48,7),(54,9)],
         140:[(72,37)],141:[(22,39),(146,40)],142:[(22,39),(146,40)],
         151:[(2,36)],155:[(90,45),(178,44),(206,46)],160:[(62,42,120)]}

def moves(data,rows):
    # 7 is the low combat idle. 32 transitions from the resting pose at spawn.
    chain={7:7,32:7,8:7,9:7,21:24,22:24,23:24,24:7,25:26,26:7,61:7,68:68}
    for index,seq in enumerate(data['controller']['chains']):
        if index==15: # 141/142 are alternatives, not consecutive motions.
            chain.update({141:7,142:7})
        else:
            chain.update(zip(seq,seq[1:]+[7]))
    chain[140]=141
    tracked={21,22,23,24,25,26,33,41,47,48}|{i for i in chain if i>=100}
    actions=[]
    for clip,nxt in sorted(chain.items()):
        end=data['clips'][clip]-1
        action=dict(id=clip,clip=clip,next=nxt)
        if clip==7:action['interrupt']=2
        if clip in tracked:action['track']=True
        windows=[]
        for entry in CONTACT.get(clip,()):
            start,shell=entry[:2]
            info=rows[shell]
            assert not info['delay']
            finish=min(end,entry[2] if len(entry)==3 else start+info['life'])
            channel=next(c for c in (0,1) if not any(r['channel']==c and r['stop']>start for r in windows))
            assert start<finish
            windows.append(dict(start=start,stop=finish,channel=channel,row=info['row']))
        if windows:action['hits']=windows
        assert nxt in chain
        actions.append(action)
    return actions
