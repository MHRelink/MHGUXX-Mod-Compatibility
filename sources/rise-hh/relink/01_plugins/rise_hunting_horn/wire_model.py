"""Convert local Switch acc027 to an indexed scene mesh and 60 Hz pose table."""
import numpy as np
from source import sa
from source_fx import insect_source

def floats(values):
    return '{'+','.join('%.8ef'%x for x in values)+'}'

def bake(d):
    import lights  # Wire TEX reader setup on hosts without fastmesh
    xyz,uv,groups,emi,albedo,nrm=insect_source(d)
    name='acc027_00.motlist.528'
    print(sa.extract(d,['item/acc/acc027/mot/'+name]))
    mot=sa.bm.MotionList((d/name).read_bytes())
    mid,=(i for i,x in mot.motions.items() if x['name']=='acc027_00_002_Loop' and x['frames']==80 and x['fps']==60)
    bone,=(b['name'] for b in mot.skeleton(mid) if b['hash']==0xe8a42df9)
    track=mot.curves(mid,[bone])
    pos,rot=track[bone,0],track[bone,1]
    assert len(pos.times)==76 and list(rot.times)==list(range(81))
    samples=np.array([(*pos.sample(i),*rot.sample(i)) for i in range(81)])
    assert np.max(abs(samples[-1]-samples[0]))<.0002 and np.max(abs(samples[:,:3]))<.06
    assert np.isfinite(xyz).all() and np.isfinite(uv).all()
    print('Loop',mid,bone,samples.min(0),samples.max(0),'UV',uv.min(0),uv.max(0))
    # Prelight only the texture. Geometry, UV, and pose remain in model space.
    tex=np.empty((256,256,4),np.uint8)
    lit=albedo[:,:,:3]*(.64+.30*nrm[:,:,1:2])+emi[:,:,:3]*[1.25,1.7,1.9]+[.03,.12,.13]
    tex[:,:,:3]=np.rint(lit.clip(0,1)*255)
    tex[:,:,3]=255
    with (d/'bug_data.h').open('w') as f:
        print('static const unsigned char bug_tex[262144]=',file=f)
        for row in tex.reshape(-1,64):
            print('"'+''.join('\\x%02x'%x for x in row)+'"',file=f)
        print(';\nstatic const float bug_pos[890][5]={',file=f)
        for row in np.column_stack((xyz,uv.clip(0,1))): print(floats(row)+',',file=f)
        print('};\nstatic const unsigned short bug_tri[958][3]={',file=f)
        for face in np.vstack(groups): print('{%d,%d,%d},'%tuple(face),file=f)
        print('};\nstatic const float bug_q[81][4]={',file=f)
        for row in samples:print(floats(row[3:])+',',file=f)
        print('};',file=f)
    with (d/'bug_motion.h').open('w') as f:
        print('static const float bug_offset[81][3]={',file=f)
        for row in samples: print(floats(row[:3])+',',file=f)
        print('};',file=f)
if __name__=='__main__':
    from source import task,sys
    bake(task(sys.argv[1]))
