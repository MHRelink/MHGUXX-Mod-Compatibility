"""Read the local Switch IG_Ins052 body and three alternate wing groups."""
import struct,sys
import numpy as np
from tempfile import TemporaryDirectory
from ig_source import checked,s,Path

def bake(run):
    name='ig_ins052'
    pf=f'player/prefab/weapon/ig_insect/{name}.pfb.17'
    model=f'weapon/ig_insect/{name}/{name}.mesh'
    mesh=model+'.2109148288'
    with TemporaryDirectory(dir=run) as tmp:
        d=Path(tmp)
        print(s.extract(d,[pf,mesh]))
        raw=(d/Path(pf).name).read_bytes()
        assert model in raw.decode('utf-16le','ignore').lower()
        m=(d/Path(mesh).name).read_bytes()
    def word(at):return struct.unpack_from('<I',m,at)[0]
    assert m[:4]==b'MESH' and m[128]==3
    table,start,index=struct.unpack_from('<3Q',m,word(80))
    assert struct.unpack_from('<HHI',m,table)==(0,12,0)
    lod=word(word(184)+16)
    assert m[lod]==6
    def group(i,key,count,faces):
        off=word(word(lod+8)+8*i)
        assert m[off:off+2]==bytes([key,1])
        n,total,_,num,at,first=struct.unpack_from('<6I',m,off+8)
        assert n==count and num==total==faces*3
        xyz=np.frombuffer(m,'<f4',n*3,start+first*12).reshape(-1,3)
        triangles=np.frombuffer(m,'<u2',num,index+2*at).reshape(-1,3)
        assert triangles.max()<n and np.isfinite(xyz).all() and abs(xyz).max()<1
        return xyz,triangles
    body,faces=group(0,0,138,90)
    high,wings=group(3,21,14,6)
    mid,flat=group(4,22,14,6)
    low,down=group(5,23,14,6)
    # The flat left wing stores the two outboard corners in another order.
    order=[0,1,2,6,4,3,5,*range(7,14)]
    # The flat quad uses the opposite diagonal. Compare boundary edges.
    def rim(tri):
        from collections import Counter
        e=Counter(tuple(sorted((f[i],f[(i+1)%3]))) for f in tri for i in range(3))
        return {k for k,n in e.items() if n==1}
    assert rim(np.array(order)[wings])==rim(flat) and np.array_equal(wings,down)
    with (run/'swarm_data.h').open('x') as h:
        for key,xyz in [('shell',body),('high',high),('mid',mid[order]),('low',low)]:
            print('static const ReVec kin_'+key+'[]={',file=h)
            for v in xyz:print('{'+','.join('%.7ef'%x for x in v)+'},',file=h)
            print('};',file=h)
        for key,tri in [('body',faces),('wing',wings)]:
            print('static const unsigned char kin_'+key+'[][3]={',file=h)
            for row in tri:print('{%d,%d,%d},'%tuple(row),file=h)
            print('};',file=h)
    print('IG_Ins052 LOD2 body 138/90, wing 14/6 x 3 poses')
if __name__=='__main__':bake(checked(Path(sys.argv[1])))
