"""Check every exported pose channel and the three assembled falls in each ARC."""
from pathlib import Path
from struct import unpack_from
from math import isfinite
import json, sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from birds import BIRDS, NX, MOD
from assets import q, u32

def read_rotation(word):
    parts=[]
    for shift in (42,28,14,0):
        v=(word>>shift)&0x3fff
        parts.append((v if v<8192 else v-16383)/4095.75)
    return tuple(parts)

def channels(raw,ofs,frames):
    table,num=unpack_from('<II',raw,ofs)
    values={}
    for entry in range(table,table+36*num,36):
        kind,usage,_,joint=unpack_from('<4B',raw,entry)
        size,data=unpack_from('<II',raw,entry+8)
        rest=unpack_from('<4f',raw,entry+16)
        if kind<3:
            pts=[rest]
        else:
            assert size==frames*8
            if kind==4:
                info=unpack_from('<8f',raw,u32(raw,entry+32))
                pts=[]
                for pos in range(data,data+size,8):
                    point=unpack_from('<3H',raw,pos)
                    pts.append(tuple(info[i+4]+info[i]*point[i]/65535 for i in range(3))+(0.,))
            else:
                assert kind==6 and usage==0
                pts=[read_rotation(unpack_from('<Q',raw,pos)[0]) for pos in range(data,data+size,8)]
        assert (joint,usage) not in values
        values[joint,usage]=pts
    return values

def check_falls(raw):
    def read(i):
        p=u32(raw,8+4*i)
        n=u32(raw,p+8)
        return n,channels(raw,p,n)
    count=0
    for slot,sources in [(160,[69,70,71]),(161,[74,75,72]),(162,[78,70,71])]:
        frames,joined=read(slot)
        offset=0
        root=(0.,)*4
        for clip in sources:
            n,part=read(clip)
            assert part.keys()==joined.keys()
            for key,source in part.items():
                dst=joined[key]
                for i in range(n):
                    a,b=source[i%len(source)],dst[(i+offset)%len(dst)]
                    if key==(255,4):
                        a=tuple(x+y for x,y in zip(a,root))
                    if key[1]==0:
                        if sum(x*y for x,y in zip(a,b))<0: b=tuple(-x for x in b)
                        assert abs(sum(x*x for x in b)-1)<.001
                    assert max(abs(x-y) for x,y in zip(a,b))<(.0004 if key[1]==0 else .04)
                    count+=1
                if offset:
                    # The six in-between samples stay on the same quaternion
                    # hemisphere. No unbounded displacement at either seam.
                    for j in range(offset-6,offset+1):
                        a,b=dst[(j-1)%len(dst)],dst[j%len(dst)]
                        if key[1]==0:
                            assert sum(x*y for x,y in zip(a,b))>.95
                            assert abs(sum(x*x for x in b)-1)<.001
                        if key==(255,4): assert max(abs(x-y) for x,y in zip(a,b))<.02
            root=tuple(x+y for x,y in zip(root,part[255,4][-1]))
            offset+=n+6
        assert offset-6==frames
    return count

def run():
    controller=json.loads((MOD/'content.json').read_bytes())['monsters']
    for b in BIRDS:
        arc=(NX/f'arc/enemy/{b.tag}.arc').read_bytes()
        raw,=(fn() for name,kind,_,__,fn in q.members(arc) if kind==0x76820d81)
        slots={s for s in range(200) if u32(raw,8+4*s)}
        moves=controller[b.variant]['controller']['moves']
        assert {m['clip'] for m in moves} <= slots
        assert not slots.intersection([179,180,181]) or b.source!=74
        checked=check_falls(raw)
        samples=tracks=total=0
        for slot in sorted(slots):
            ofs=u32(raw,8+slot*4)
            frames=u32(raw,ofs+8)
            decoded=channels(raw,ofs,frames)
            total+=frames
            for (bone,usage),keys in decoded.items():
                assert len(keys) in (1,frames)
                assert (bone==255 and usage==4) or (bone<45 and usage in (0,1,2))
                assert all(isfinite(v) for row in keys for v in row)
                if usage==0:
                    assert all(abs(sum(x*x for x in row)-1)<.001 for row in keys)
                if usage==4:
                    last=unpack_from('<3f',raw,ofs+16)
                    assert max(abs(a-b) for a,b in zip(last,keys[-1]))<.04
                samples+=len(keys)
                tracks+=1
        assert (len(slots),total)==[(113,22525),(98,18928),(107,19796)][b.variant]
        print('PASS:',b.tag,len(slots),'clips,',tracks,'tracks,',samples,'samples,',checked,'fall samples',flush=True)

if __name__=='__main__':run()
