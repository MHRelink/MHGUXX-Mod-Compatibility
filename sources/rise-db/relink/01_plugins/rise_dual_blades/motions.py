"""Body, paired equipment, contacts and native GU LMT/HTS. No changes to existing slots."""
from pathlib import Path
from math import isfinite, tau
import csv,json,struct,zlib
from source import s,HERE,BODY,DAMAGE,checked
import arc_tool
bm=s.bm
REL=Path('nativeNX/arc/player/quest/w11.arc')
# IDs >=1000 are local identifiers for banks 4, 0 and 1.
WIRE=[250,251,1,2,3,4,5,6,7,8,9,10,12,13,14,15,16,55,62,63,66,67,77,78,80,81,83,84,98,99,107,108,109,110,111,112,113,114,115,116,117,118,122,130,131]
COMMON=[5,8,11,38,12,13,29,14,39,40,30,31,23,26,82,83,18,19,20,22,70,71,72,73,74,78,80,117,122,123,124,125,126]
WIRE.append(20)
COMMON.extend([77,79,81])
COMMON.extend([1,16,41])
REACTIONS=[1,2,3,4,5,6,15,16,21,22,30,33,450,451,452,453]
# Local bank 2200..2215 holds four turns for each sheathed start tree.
# Bind by angle. The field leaves are shared with other weapons.
STARTS={2200+i-376:blend for i,blend in bm.FIELD_DIRECTIONAL_STARTS.items()}
LOOPS={1,4,76,117,118,149,156,170,200,218,1003,1007,1055,1063,1078,1081,1084,1109,2078,2080,2011,2029,2038,2117,2122}
# Logical 918..921 are the four normal-Demon variants of MOT 118..121.
# DualBladesSpeedUp scales translation, leaving motion frames and grips intact.
FASTER={m+800:m for m in range(118,122)}
LOOPS.update((2001,3030,3033,3046))
def values(xs):return '{'+','.join(map(str,xs))+'}'
def cfloat(v):return '%.7ff'%v

def ear_hold(start,wait):
    # GU 64/12..15 counts motion ends, with the first at F91 and
    # subsequent passes at F48..91. Keep the incoming pose at native
    # Rise speed, then wrap the breathing motion continuously across F48.
    assert (start['frames'],wait['frames'])==(27,38)
    for a,b in zip(start['tracks'],wait['tracks'],strict=True):
        assert (a['usage'],a['bone'])==(b['usage'],b['bone'])
        assert len(a['values'])==27 and len(b['values'])==38
        # A looping LMT wraps at frames - 1. Include the wrap key so
        # the last sampled frame is 91 and every pass is 44 frames.
        for f in range(27,93):
            p=((f-26)%44)*37/44
            i=int(p);r=p-i
            v,w=b['values'][i:i+2]
            a['values'].append(bm.qslerp(v,w,r) if a['usage']==0 else
                               tuple(x+(y-x)*r for x,y in zip(v,w)))
    start.update(frames=93,loop_start=48)

# Fixed wrist sockets measured on both GU blade models in drawn idle. Compose
# after the animated Sunbreak grip, in weapon space, so spins/reverse grips
# rotate the socket offset too. The two games use opposite right-blade axes.
def recovery_time(mid,f):
    # Retain the 70-frame command clock. Both body and grips use this map.
    split,end=(37,50) if mid%1000==452 else (27,56)
    return split,end*(f-split)/(70-split)

def knockdown(clip,mid,damage,body):
    # These six local slots are only selected by reaction.inc. Preserve GU's
    # motion-end tests, root travel and wirefall gates, including the extra
    # wait at the last key. Never replay the second roll at double speed.
    front=mid in (3016,3452,452)
    land=mid in (3016,3022)
    if land:
        assert clip['frames']==61
        other=bm.convert(damage,20 if front else 26,fps=60)
        assert other['frames']==(123 if front else 129)
    else:
        assert clip['frames']==71
        other=bm.convert(damage,11 if front else 7,fps=60)
        assert other['frames']==(59 if front else 36)
        tail=bm.convert(body if mid<1000 else damage,451 if front else 450,fps=60)
    for k,(a,b) in enumerate(zip(clip['tracks'],other['tracks'],strict=True)):
        assert (a['bone'],a['usage'])==(b['bone'],b['usage'])
        if a['usage']==4:continue
        def mix(x,y,t):
            return bm.qslerp(x,y,t) if a['usage']==0 else tuple(v+(w-v)*t for v,w in zip(x,y))
        def sample(track,t):
            i=int(t);v=track['values']
            return v[i] if t==i else mix(v[i],v[i+1],t-i)
        if land:
            for f in range(26,61):
                t=min(1.,(f-25)/25)
                # Enter the final 18 frames slowly, past the violent arm
                # reversal of the second roll. Reach the exact rest key.
                pose=sample(b,other['frames']-1-(60-f)*.5)
                a['values'][f]=mix(a['values'][f],pose,t*t*(3-2*t))
        else:
            c=tail['tracks'][k]
            assert (a['bone'],a['usage'])==(c['bone'],c['usage'])
            for f in range(71):
                split,t=recovery_time(mid,f)
                a['values'][f]=sample(b,f*(other['frames']-1)/split) if f<split else sample(c,t)

def gu_grip(hand,xyz,q):
    q=bm.qnorm(q)
    offset=((.9,2.3,0.),(0.,2.6,-.5))[hand]
    delta=bm.qrotate(q,offset)
    xyz=tuple(x+d for x,d in zip(xyz,delta))
    if hand:q=bm.qmul(q,(0.,0.,-1.,0.))
    return xyz,q

def equipment(run,body,ids):
    from build_draw_mounts import MHR_MOTION_FORMAT_CODEC,weapon_hold_properties
    doc=MHR_MOTION_FORMAT_CODEC.parse((run/BODY).read_bytes(),label=BODY)
    holds={item.motion_id:weapon_hold_properties(item.payload.value) for item in doc.slots if item.payload and item.motion_id in ids}
    hands=['L_Weapon_00','R_Weapon_00']
    for name in hands:
        bone,=[b for b in body.bones if b['name']==name]
        assert body.bones[bone['parent']]['name']==name[0]+'_Arm_03'
    poses={}
    stream=[]
    start=[]
    rows=[]
    for logical in ids:
        start.append(len(stream))
        mid=FASTER.get(logical,logical)
        if mid>=1000:continue
        recovery=mid in (452,453)
        source={452:451,453:450}.get(mid,mid)
        curves=body.curves(source,set(hands))
        prev=None
        for t in range(71 if recovery else int(body.motions[mid]['frames'])+1):
            frame=max(0.,recovery_time(mid,t)[1]) if recovery else t
            sample=[]
            for k,side in enumerate(['left','right']):
                keys=holds[source][side].keys
                attr=next((int(key.value) for key in reversed(keys) if key.frame<=frame),1)
                assert attr in (0,1,2,3),(mid,t,side,attr)
                # MOT 9's right hold briefly re-selects the wrist at F42.
                # Once stowed on GU's back socket, keep it there for the
                # remainder of this sheathe. A new clip starts fresh.
                if mid==9 and prev and prev[k]==1:attr=1
                if attr<2:
                    xyz,q=(0.,0.,0.),(0.,0.,0.,1.)
                else:
                    track=hands[attr-2]
                    xyz=tuple(v*100 for v in curves[track,0].sample(frame)[:3])
                    q=tuple(curves[track,1].sample(frame))
                    assert all(map(isfinite,xyz+q)) and abs(sum(x*x for x in q)-1)<.003
                    assert attr==k+2,(mid,t,k,attr)
                    xyz,q=gu_grip(k,xyz,q)
                key=((0,1,8,12)[attr],','.join(cfloat(v) for v in xyz+q))
                stream.append(poses.setdefault(key,len(poses)))
                sample.append(attr)
            if prev!=sample:rows.append([logical,t,*sample])
            prev=sample
    assert len(poses)<65536
    with (run/'grips.h').open('w') as out:
        print('static const struct Grip {unsigned joint;float v[7];} poses[]={',file=out)
        for j,v in poses:print('{%d,{%s}},'%(j,v),file=out)
        print('};\nstatic const unsigned short gripId[]='+values(stream)+';',file=out)
        print('static const unsigned gripBase[]='+values(start)+';',file=out)
    s.table(run/'mounts.csv','MOT frame left right',rows)

def geometry(run,b):
    if b[:4]!=b'HTS\0' or len(b)!=1216 or struct.unpack_from('<I',b,8)[0]!=12:raise ValueError('w11 HTS')
    shapes=json.loads((run/'shapes.json').read_text())
    shift=8*(len(shapes)+1)
    new=bytearray(b[:112]+bytes(shift)+b[112:])
    struct.pack_into('<I',new,8,13+len(shapes))
    for i in range(12):
        off=20+8*i
        struct.pack_into('<I',new,off,shift+struct.unpack_from('<I',b,off)[0])
    for g in range(len(shapes)):
        group=shapes[str(g)]
        struct.pack_into('<II',new,16+8*(g+12),len(group),len(new))
        for bone,kind,x,y,z,u,v,w,radius in group:
            joint={'L_Arm_03':8,'R_Arm_03':12,'Spine_00':2}[bone]
            new.extend(struct.pack('<4H10f',joint,joint,1,0,0,radius,x,y,z,0,u,v,w,0))
    struct.pack_into('<II',new,16+8*(12+len(shapes)),1,len(new))
    new.extend(struct.pack('<4H10f',255,0,0,0,0,100,0,0,0,0,0,0,0,0))
    return new

def append(out,ent,data):
    blob=zlib.compress(data,6)
    out.extend(bytes(-len(out)%16))
    struct.pack_into('<III',out,12+80*ent['index']+68,len(blob),ent['flags']|len(data),len(out))
    out.extend(blob)

def assets(run):
    raw,ver,en=arc_tool.read_entries(bm.GU_ROMFS/REL)
    def entry(name):
        x,=[e for e in en if e['name'].replace(chr(92),'/')==name]
        return x,arc_tool.unpack_one(raw,x)[0]
    ent,bank=entry('player/mot/w11/w11')
    sizes,hts=entry('player/hit/pl_we11_hitsize')
    slots=bm.gu_lmt.anims(bank)
    assert ver==17 and len(slots)==256 and sum(map(bool,slots))==81 and not any(slots[i] for i in (6,7,8))
    body=bm.MotionList((run/BODY).read_bytes())
    pack=bm.Pak(bm.RISE_PAK)
    try:
        for k,num in (('wire',9001),('field',33641)):
            (run/(k+'.motlist.528')).write_bytes(pack.data(num))
    finally:pack.f.close()
    wire,common=(bm.MotionList((run/(k+'.motlist.528')).read_bytes()) for k in ('wire','field'))
    damage=bm.MotionList((run/DAMAGE).read_bytes())
    from reactions import source_rows
    cuts={row[4]:row[5] for row in source_rows(json.loads((run/'fsm.json').read_text())) if row[5]}
    trees=(run/'plc_common_tree_50.motlist.528').read_bytes()
    for x,y,z,_ in bm.FIELD_START_FAMILIES:
        assert ('plc_Field_000_%03d_%03d_%03d'%(x,y,z)).encode('utf-16le') in trees
    ids=[1,2,3,9]+[i for i in sorted(body.motions) if (i<=317 or 615<=i<=629) and i not in (1,2,3,9)]+list(FASTER)+[1000+i for i in WIRE]+[2000+i for i in COMMON]
    # Keep all previous slots stable, including the three alias slots.
    ids.extend([3000+i for i in REACTIONS]+[450,451,452,453])
    ids.extend([2021,*STARTS])
    ids.extend([400,401,402,403,3455,455,3045,3046])
    ids.extend([3454,454])
    assert len(set(ids))==len(ids)
    free=[i for i in range(29,len(slots)) if not slots[i]][:len(ids)]
    free.extend(range(256,256+len(ids)-len(free)))
    if free[-1]>=256:bank=bm.expand_motion_table(bank,free[-1]+1)
    clips=[];stats=[];root_y=[];headings=[];offset=[]
    for j,logical in enumerate(ids):
        mid=FASTER.get(logical,logical)
        src=[body,wire,common,damage][mid//1000]
        key=mid%1000
        clip=bm.field_start_clip(common,STARTS[mid]) if mid in STARTS else bm.convert(src,key,fps=60)
        if mid==3045:ear_hold(clip,bm.convert(damage,46,fps=60))
        if mid in cuts:
            # GU tests motion completion. End at the source transition
            # instead of stretching the get-up pose or speeding up its feet.
            assert clip['frames']>cuts[mid]
            clip['frames']=cuts[mid]+1
            for track in clip['tracks']:track['values']=track['values'][:clip['frames']]
        if mid in (3016,3022,3452,3453,452,453):knockdown(clip,mid,damage,body)
        if mid<1000 and 'dualblades' not in clip['name'].lower():raise ValueError((mid,clip['name']))
        rot=[0.]*clip['frames']
        if mid in STARTS:
            rot=bm.field_start_angles(common,STARTS[mid])
        if mid in (6,7,15,16,107,120,121,127,196,197,208,209,307,308,310,312,313,314,2016,2019,2021,2041):
            rot=bm.root_turn_angles(src,key,None)
            # GU cancels the encoded turn before rotating root translation.
            # Lateral slashes need it so the facing can rotate without
            # bending the actual slide into a second arc.
            bm.split_root_rotation(clip,rot,keep_root_track=mid in (107,208,209,313,314))
        t=next(t for t in clip['tracks'] if t['usage']==4)
        y0=t['values'][0][1]
        offset.append(len(root_y))
        root_y.extend(round((v[1]-y0)*10) for v in t['values'])
        headings.extend(round(angle*65536/tau) for angle in rot)
        assert len(headings)==len(root_y),(mid,len(rot),len(t['values']))
        t['values']=bm.relative_root(t['values'],keep_y=False)
        if mid in (6,7,15,16,120,121,127,196,197,307,308,310,312,2016,2019,2021,2041):
            from math import hypot
            a=t['values'];p=[a[0]]
            for left,right in zip(a,a[1:]):
                p.append((0,0,p[-1][2]+hypot(right[0]-left[0],right[2]-left[2]),right[3]))
            t['values']=p
        if logical in FASTER:
            assert free[j]<256
            t['values']=[(1.5*x,y,1.5*z,w) for x,y,z,w in t['values']]
        clip.update(native_index=2,loop_in_engine=mid in LOOPS)
        clips.append(clip)
        stats.append([logical,free[j],clip['frames'],*(round(x,2) for x in t['values'][-1][:3]),round(max(root_y[offset[-1]:])/10,1)])
    s.table(run/'slots.csv','motion slot frames x y z maxY',stats)
    print('clips',len(ids),'last',free[-1],flush=True)
    equipment(run,body,ids)
    new=bank
    for start in range(0,len(clips),256):
        part=clips[start:start+256]
        batch=bytearray(bm.encode_motion_batch(bank,part))
        for header,clip in zip(bm.gu_lmt.anims(batch),part,strict=True):
            if 'loop_start' in clip:
                struct.pack_into('<I',batch,header+12,clip['loop_start'])
        new=bm.gu_lmt.splice(new,batch,list(enumerate(free[start:start+256])))
    out=bytearray(raw)
    append(out,ent,new)
    expanded=geometry(run,hts)
    append(out,sizes,expanded)
    target=run/'RiseDualBlades/romfs'/REL
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_bytes(out)
    with (run/'motion.h').open('w') as f:
        print('enum {BANK_COUNT=%d, HTS_LEN=%d, CLIP_COUNT=%d};'%(max(free[-1]+1,256),len(expanded),len(ids)),file=f)
        for n,arr in [('slot',free),('length',[c['frames'] for c in clips]),('motion',ids),('rootBase',offset)]:
            print('static const unsigned '+n+'[]='+values(arr)+';',file=f)
        print('static const unsigned short clip_for[3500]={'+','.join('[%d]=%d'%(m,i+1) for i,m in enumerate(ids))+'};',file=f)
        print('static const int rootYaw[]='+values(headings)+';',file=f)
        print('static const short rootY[]='+values(root_y)+';',file=f)
    print(target)

def generate(run,rebuild):
    if rebuild:assets(run)
    import routes
    routes.emit(run)

if __name__=='__main__':
    import sys
    assets(checked(sys.argv[1]))
