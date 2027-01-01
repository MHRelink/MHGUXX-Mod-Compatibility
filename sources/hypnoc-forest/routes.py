"""Great Forest large-monster routing for Relink's nine-area stage.

The stage uses map 78 externally. Its internal GU table index is 2, with
13 addressable rows. Only 4, 5, 7 have exits to both other hunting areas.
The stock carrier patrol coordinates belong to an unrelated map.
"""
from functools import cache
from hashlib import sha256
from math import atan2, degrees
from struct import pack, pack_into, unpack_from

from birds import INPUT

CARRIER = 2
NEXT = {7:4, 4:5, 5:7}
MASK = sum(1 << area for area in NEXT)
# Center then two approach points. XZ are in each area's own coordinate
# system. The Y components are sampled from that area's walkable SBC.
LAND = {4:((600,0), (1650,300), (1200,900)),
        5:((600,600), (0,-300), (-300,600)),
        7:((600,900), (450,300), (1500,600))}
APPROACH = {4:{5:1,7:2}, 5:{4:1,7:2}, 7:{4:1,5:2}}
LINK, MTD, SELECT, PATROL = 0x4bf84f6f,0x197e4d7a,0x15e98d21,0x0947f3c8
POINTS = 0x450a16e3
HASHES = {LINK:'4794e075f6c47b6a2bbd78b84e9e58a09fa4f33f39bb93e9ef6adbffa5358232',
          SELECT:'6cbe49f7b5e449d53ad2fbec8a00c433dfe40b1f2a03232ad561452b846bfe73',
          PATROL:'546f3e4f4cd84d75205908d709d8faff4df267ca0f5365771b303851b05bd14a'}

def headings():
    result=[0]*9
    for area,dest in NEXT.items():
        x,z=LAND[area][0]
        u,v=LAND[area][APPROACH[area][dest]]
        result[area]=round(degrees(atan2(u-x,v-z)))
    return result


def triangles(data):
    assert data[:4]==b'SBC\xff'
    version,top,acc,objects,_,pairs,faces,verts=unpack_from('<IIIHHIII',data,4)
    assert (version,top,acc)==(2015021600,0,2)
    bvh=84+80*objects+28*pairs
    assert data[bvh:bvh+4]==b'BVHC'
    begin=bvh+64+112*unpack_from('<I',data,bvh+48)[0]
    points=[unpack_from('<3f',data,begin+32*faces+16*i) for i in range(verts)]
    for i in range(faces):
        nx,ny,nz,a,b,c=unpack_from('<3f3H',data,begin+32*i)
        yield (nx,ny,nz),(points[a],points[b],points[c])


def ground(tris,x,z):
    heights=[]
    for (_,ny,_),((a,h,b),(c,j,d),(e,k,f)) in tris:
        det=(a-e)*(d-f)-(b-f)*(c-e)
        if ny<.97 or abs(det)<.0001: continue
        left=((x-e)*(d-f)-(z-f)*(c-e))/det
        right=((z-f)*(a-e)-(x-e)*(b-f))/det
        last=1-left-right
        if min(left,right,last)>=-1e-7:
            heights.append(left*h+right*j+last*k)
    assert heights and max(heights)-min(heights)<.1
    y=max(heights)
    assert abs(y)<30
    return x,y,z


def xfs(schema, heads):
    """Write XFS object IDs and byte lengths including nested array objects."""
    start=24+unpack_from('<I',schema,20)[0]
    result=bytearray(schema[:start])
    serial=0
    def obj(kind):
        nonlocal serial
        pos=len(result)
        result.extend(pack('<HHI',kind,serial,0))
        serial+=1
        return pos
    def finish(pos):
        pack_into('<I',result,pos+4,len(result)-pos-4)
    def scalar(fmt,*v):
        result.extend(pack('<I'+fmt,1,*v))
    def array(auto,n):
        scalar('')  # one array object
        mark=obj(3)
        scalar('BI',auto,n)
        return mark
    root=obj(1)
    scalar('I',2)
    directory=array(1,len(heads))
    for keys,rows in heads:
        head=obj(5)
        for value in keys:scalar('B',value)
        children=array(0,len(rows))
        for values in rows:
            node=obj(7)
            for fmt,*args in values:scalar(fmt,*args)
            finish(node)
        finish(children)
        finish(head)
    finish(directory)
    finish(root)
    pack_into('<I',result,8,serial)
    return bytes(result)


def links(schema):
    # Index 0 of the in-memory array is the camp. The serialized A01..A12
    # columns correspond to destinations 1..12, with 0=self and -1=no path.
    rows=[[('B',0 if src==dst else 1 if src in NEXT and dst in NEXT else 255)
           for dst in range(1,13)] for src in range(13)]
    return xfs(schema,[((CARRIER,mode),rows) for mode in (1,2,4)])


def selections(schema):
    def choices(dest):
        for route in (0,1):
            yield [('H',0),*(('B',i) for i in (route,0,255,dest,100,255,255,255,255,255,255))]
    return xfs(schema,[((CARRIER,area),list(choices(NEXT[area]))) for area in sorted(NEXT)])


def patrol(schema,positions):
    heads=[]
    for area,pts in sorted(positions.items()):
        for index in (0,1,30,51):
            path=pts[:1] if index==51 else pts if index!=1 else pts[::-1]
            move=127 if index==51 else 1
            rows=[[('4f',*p,0.),('f',600. if index==30 else 100.),('B',move),
                   ('B',127 if index==51 else 0),('H',16 if index==30 else 0)] for p in path]
            heads.append(((CARRIER,area,index),rows))
    return xfs(schema,heads)


def map_info(raw):
    assert raw.startswith(b'MTD\0') and len(raw)==12+28*86 and not any(raw[12:])
    out=bytearray(raw)
    start=12+CARRIER*86
    pack_into('<4H',out,start,MASK,1<<7,0,1<<7)
    for area in NEXT:
        pack_into('<3H',out,start+8+area*6,120,90,150)
    return bytes(out)


def points(raw,area,positions):
    assert raw==b'RPP\0ow3\x01'+bytes(4)
    rows=[]
    def add(p,kind,phase,angle,target):
        rows.append(pack('<3fIIfhH4s',*p,kind,phase,500. if target else 300.,angle,target,b'\xff'*4))
    center=positions[0]
    for other,index in APPROACH[area].items():
        edge=positions[index]
        yaw=round(degrees(atan2(edge[0]-center[0],edge[2]-center[2])))
        back=yaw+180 if yaw<0 else yaw-180
        # GU type 1 is inbound from the neighbour. Type 2 is outbound.
        add(edge,1,0,back,other)
        add(center,1,0x20000,back,other)
        add(center,2,0,yaw,other)
        add(edge,2,0x20000,yaw,other)
    for flag in (0x34,0x40,0x1000):
        add(center,flag,0,0,0)
    return raw[:8]+pack('<I',len(rows))+b''.join(rows)


@cache
def schemas():
    result = {}
    for kind,digest in HASHES.items():
        raw = (INPUT/f'schema/{kind:08x}.xfs').read_bytes()
        assert sha256(raw).hexdigest() == digest
        result[kind] = raw
    return result


def stage_changes(raw):
    from assets import q
    positions={}
    entries={(n,k):fn for n,k,_,__,fn in q.members(raw)}
    for area,xz in LAND.items():
        prefix=rf'stage\m78d\m78a{area:02}d'
        data=entries[prefix+rf'\collision\m78a{area:02}d-a-g00',0x51fc779f]()
        terrain=list(triangles(data))
        positions[area]=[ground(terrain,x,z) for x,z in xz]
        sis=entries[prefix+rf'\m78a{area:02}d-info',0x065375d5]()
        start=28+28*unpack_from('<I',sis,24)[0]
        gates={sis[start+4+28*i+17] for i in range(unpack_from('<I',sis,start)[0])}
        assert set(APPROACH[area])==NEXT.keys()-{area} and set(APPROACH[area])<=gates
    patch={}
    for (name,kind),fn in entries.items():
        if kind==POINTS and int(name[-2:]) in positions:
            a=int(name[-2:])
            patch[name,kind]=points(fn(),a,positions[a])
        if kind==PATROL:
            assert sha256(fn()).hexdigest()==HASHES[kind]
            patch[name,kind]=patrol(schemas()[PATROL],positions)
    assert len(patch)==4
    return patch


def actor_tables(forest):
    from assets import q
    patrols,=(fn() for _,kind,_,__,fn in q.members(forest) if kind==PATROL)
    template=schemas()
    return {LINK:links(template[LINK]),SELECT:selections(template[SELECT]),PATROL:patrols}
