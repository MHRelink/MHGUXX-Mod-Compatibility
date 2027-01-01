"""Read the built route tables, then check each corridor against the forest SBCs."""
from itertools import combinations
from math import cos, hypot, radians, sin
from struct import unpack_from, calcsize
import json
from verify import BIRDS, OUT, members, one, u32
import routes

CYCLE = {7:4,4:5,5:7}
ATTRS = {routes.LINK:(2,['B']*12), routes.SELECT:(2,['H']+['B']*11),
         routes.PATROL:(3,['4f','f','B','B','H'])}

def read_xfs(data,kind):
    """Decode object boundaries and field counts independently of the writer."""
    nkeys,formats=ATTRS[kind]
    assert data[:6]==b'XFS\0\x10\0' and u32(data,16)==4
    pos=24+u32(data,20)
    index=0
    def take(fmt):
        nonlocal pos
        result=unpack_from('<'+fmt,data,pos)
        pos+=calcsize('<'+fmt)
        return result
    def obj(code):
        nonlocal index
        tag,serial,n=take('HHI')
        assert (tag,serial)==(code,index) and n>=4
        index+=1
        return pos+n-4
    def field(fmt):
        assert take('I')==(1,)
        return take(fmt)
    def arr(mark):
        field('')
        end=obj(3)
        assert field('B')==(mark,)
        return end,take('I')[0]
    root_end=obj(1)
    assert root_end==len(data) and field('I')==(2,)
    end,num=arr(1)
    assert end==root_end
    heads=[]
    for _ in range(num):
        head_end=obj(5)
        key=tuple(field('B')[0] for i in range(nkeys))
        child_end,count=arr(0)
        assert child_end==head_end<=root_end
        rows=[]
        for j in range(count):
            row_end=obj(7)
            row=[(fmt,*field(fmt)) for fmt in formats]
            rows.append(row)
            assert pos==row_end<=child_end
        assert pos==head_end
        heads.append((key,rows))
    assert index==u32(data,8) and pos==root_end
    return heads

def table(data,kind):
    heads=read_xfs(data,kind)
    assert len(dict(heads))==len(heads)
    return {k:[tuple(x[1:] if len(x)>2 else x[1] for x in row) for row in rows] for k,rows in heads}

def norm(dx,dz):
    mag=hypot(dx,dz)
    return (dx/mag,dz/mag)

def check_point(grounds,walls,p):
    x,y,z=p
    # Vertical ray, using xz edge cross products instead of the generator's formula.
    heights=[]
    for (nx,ny,nz),verts in grounds:
        if ny<.97:continue
        signs=[(x-a)*(f-b)-(z-b)*(e-a) for (a,_,b),(e,_,f) in zip(verts,verts[1:]+verts[:1])]
        if max(signs)>1e-3 and min(signs)<-1e-3:continue
        a,h,b=verts[0]
        heights.append(h-(nx*(x-a)+nz*(z-b))/ny)
    assert heights and max(heights)-min(heights)<.1,(p,heights)
    assert abs(heights[0]-y)<3,(p,heights)
    gap=1.e6
    for a,b in walls:
        ux,uz=b[0]-a[0],b[2]-a[2]
        t=min(1,max(0,((x-a[0])*ux+(z-a[2])*uz)/max(.0001,ux*ux+uz*uz)))
        gap=min(gap,hypot(a[0]+ux*t-x,a[2]+uz*t-z))
    assert gap>1000,(p,gap)
    return min(heights),gap

def check_stage(stage):
    patrol=table(one(stage,routes.PATROL),routes.PATROL)
    assert set(patrol)=={(2,a,i) for a in CYCLE for i in (0,1,30,51)}
    results={}
    for a in range(9):
        raw=stage[rf'stage\_point_pos\map78\m78a{a:02}',routes.POINTS]
        assert raw[:8]==b'RPP\0ow3\x01' and len(raw)==12+u32(raw,8)*32
        if a not in CYCLE:
            assert len(raw)==12
            continue
        prefix=rf'stage\m78d\m78a{a:02}d'
        ground,solid=[list(routes.triangles(stage[prefix+rf'\collision\m78a{a:02}d-a-{k}00',0x51fc779f]))
                      for k in ('g','w')]
        walls=[(p,q) for _,tri in solid if min(v[1] for v in tri)<=430 and max(v[1] for v in tri)>=-60
               for p,q in zip(tri,tri[1:]+tri[:1])]
        assert walls and ground
        sis=stage[prefix+rf'\m78a{a:02}d-info',0x065375d5]
        start=28+28*u32(sis,24)
        gates={sis[o+17]:unpack_from('<3f',sis,o+4) for o in range(start+4,start+4+28*u32(sis,start),28)}
        others=CYCLE.keys()-{a}
        assert others<=gates.keys()
        by_kind={}
        for j in range(12,len(raw),32):
            x,y,z,k,phase,rad,yaw,dest,mask=unpack_from('<3fIIfhHI',raw,j)
            assert mask==0xffffffff and -180<=yaw<=180
            assert (k,phase,dest) not in by_kind
            assert rad==(500 if dest else 300)
            by_kind[k,phase,dest]=((x,y,z),yaw)
        assert set(by_kind)==({(k,ph,d) for k in (1,2) for ph in (0,0x20000) for d in others}|
                              {(k,0,0) for k in (0x34,0x40,0x1000)})
        center=by_kind[0x34,0,0][0]
        assert by_kind[0x40,0,0][0]==by_kind[0x1000,0,0][0]==center
        positions=[center]
        for d in sorted(others):
            start,yaw=by_kind[2,0,d]
            stop,yaw2=by_kind[2,0x20000,d]
            rev,back=by_kind[1,0,d]
            assert start==center and stop==rev and yaw==yaw2 and by_kind[1,0x20000,d]==(center,back)
            assert abs(yaw-back)==180
            hx,hz=norm(stop[0]-start[0],stop[2]-start[2])
            dx,dz=norm(gates[d][0]-start[0],gates[d][2]-start[2])
            assert hx*dx+hz*dz>.97 and hx*sin(radians(yaw))+hz*cos(radians(yaw))>.999
            positions.append(stop)
        assert len(set(positions))==3
        for mode in (0,1,30,51):
            rows=patrol[2,a,mode]
            path=[point[:3] for point,*_ in rows]
            assert path==(positions[:1] if mode==51 else positions[::-1] if mode==1 else positions)
            for pos,radius,movement,wait,option in rows:
                assert pos[3]==0 and radius==(600 if mode==30 else 100)
                assert (movement,wait,option)==((127,127,0) if mode==51 else (1,0,16 if mode==30 else 0))
        gaps=[]
        for lhs,rhs in combinations(positions,2):
            for i in range(33):
                pt=tuple(x+(y-x)*i/32 for x,y in zip(lhs,rhs))
                height,gap=check_point(ground,walls,pt)
                if i in (0,32):assert abs(height-pt[1])<.02
                gaps.append(gap)
        results[a]=dict(to=CYCLE[a],points=positions,samples=len(gaps),minimum_wall_gap=round(min(gaps),2))
    return results

def run():
    # A real GU file must survive decode and re-encode exactly, including
    # nested object IDs, sizes, scalar layout and floating point channels.
    for kind,data in routes.schemas().items():
        assert routes.xfs(data,read_xfs(data,kind))==data
    stage=members('loc/arc/stage/map_com/m78.arc')
    results=check_stage(stage)
    common={}
    for bird in BIRDS:
        actor=members(f'arc/enemy/{bird.tag}.arc')
        for kind in (*ATTRS,routes.MTD):
            data=one(actor,kind)
            assert common.setdefault(kind,data)==data
        assert one(actor,routes.PATROL)==one(stage,routes.PATROL)
        links=table(one(actor,routes.LINK),routes.LINK)
        choices=table(one(actor,routes.SELECT),routes.SELECT)
        assert set(links)=={(2,1),(2,2),(2,4)}
        for rows in links.values():
            assert len(rows)==13
            for src,row in enumerate(rows):
                assert len(row)==12
                for dst,n in enumerate(row,1):
                    assert n==(0 if src==dst else 1 if src in CYCLE and dst in CYCLE else 255)
        assert set(choices)=={(2,a) for a in CYCLE}
        for (_,src),rows in choices.items():
            assert len(rows)==2
            for mode,vals in enumerate(rows):
                assert vals[:4]==(0,mode,0,255)
                assert [(a,p) for a,p in zip(vals[4::2],vals[5::2]) if a!=255]==[(CYCLE[src],100)]
                assert vals[6:]==(255,)*6
        mtd=one(actor,routes.MTD)
        assert mtd[:4]==b'MTD\0' and len(mtd)==12+86*28
        for i in range(28):
            base=12+i*86
            if i!=2:
                assert not any(mtd[base:base+86])
                continue
            assert unpack_from('<4H',mtd,base)==(0xb0,0x80,0,0x80)
            for area in range(13):
                expected=(120,90,150) if area in CYCLE else (0,0,0)
                assert unpack_from('<3H',mtd,base+8+6*area)==expected
    (OUT/'area-routes.json').write_bytes(json.dumps(results,indent=2).encode())
    print('PASS: native XFS round trips, three actors, 7 -> 4 -> 5 -> 7, six reciprocal gates,',
          sum(r['samples'] for r in results.values()),'terrain samples, minimum clearance',min(r['minimum_wall_gap'] for r in results.values()))

if __name__=='__main__':run()
