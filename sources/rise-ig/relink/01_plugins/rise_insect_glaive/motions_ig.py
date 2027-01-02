"""Make W13 body, equipment and collision data from the local Switch inputs."""
from ig_source import ROOT, HERE, BODY, checked, s
from pathlib import Path
import csv, json, math, struct, sys, zlib
import arc_tool
from build_draw_mounts import MHR_MOTION_FORMAT_CODEC, weapon_hold_properties
import hit_poses_ig as hit_poses
bm = s.bm
REL = Path('nativeNX/arc/player/quest/w13.arc')
# Bank 4. The two scroll motions and the common wiredash / recovery family.
WIRE = [250,251,1,2,3,4,5,6,7,8,9,10,12,13,14,15,16,55,62,63,66,67,77,78,80,81,
        83,84,98,99,107,108,109,110,111,112,113,114,115,116,117,118,122,130,131,20]
LOOP = {1,4,76,114,125,143,150,157,175,188,192,194,196,202,1003,1007,1055,
        1063,1078,1081,1084,1109}
FIELD = [1,5,6,7,8,9,10,11,12,13,14,18,19,23,24,25,26,27,28,29,30,31,38,39,40,
         70,71,72,73,74,77,78,79,80,81,82,83,117,122,123,124,125,126]
LOOP.update(2000+i for i in (1,11,12,13,29,38,78,80,117,122,125))
# Bank 51 is a motion tree, with neutral, +60 and -60 degree branches.
# Bake a 20-degree grid for GU. Projectile aim is independent and continuous.
SHOT={900:(129,131,1/3),901:(129,131,2/3),902:(129,133,1/3),903:(129,133,2/3),
      904:(126,127,1/3),905:(126,127,2/3),906:(126,128,1/3),907:(126,128,2/3)}
def check_shot_tree(run):
    name='plw_insectglaive_tree_51.motlist.528'
    path=run/name
    if not path.exists():s.extract(run,['player/mot/'+name])
    raw=path.read_bytes()
    for i,ids in enumerate(((129,131,133),(128,126,127))):
        off,=struct.unpack_from('<Q',raw,112+8*i)
        if raw[off+4:off+8]!=b'mtre' or struct.unpack_from('<9H',raw,off+80)!=tuple(
             v for j,m in enumerate(ids) for v in (i+j,100,m)):
            raise ValueError('W13 mark shot branches changed')
def lerp(a,b,u):
    return tuple(x+(y-x)*u for x,y in zip(a,b))
def shot_clip(src,mid):
    neutral,limit,u=SHOT[mid]
    clip=bm.convert(src,neutral,fps=60)
    edge=bm.convert(src,limit,fps=60)
    assert clip['frames']==edge['frames'] and len(clip['tracks'])==len(edge['tracks'])
    for a,b in zip(clip['tracks'],edge['tracks']):
        assert (a['bone'],a['usage'])==(b['bone'],b['usage'])
        interp=bm.qslerp if a['usage']==0 else lerp
        a['values']=[interp(x,y,u) for x,y in zip(a['values'],b['values'])]
    clip['source_motion_id']=mid
    return clip
def vals(array):return '{'+','.join(str(i) for i in array)+'}'
def table(path,columns,rows):
    with path.open('w',newline='',encoding='utf-8-sig') as out:
        writer=csv.writer(out)
        writer.writerow(columns.split())
        writer.writerows(rows)

def motion(actions):
    for k,x in actions:
        if k=='PlayerPlayMotion2':
            if x['v3_BankID']==51:return (129,126)[x['v4_MotionID']]
            return {100:0,4:1000,0:2000}.get(x['v3_BankID'],3000)+x['v4_MotionID']
    return None
def native_inputs(run):
    raw,ver,entries=arc_tool.read_entries(bm.GU_ROMFS/REL)
    if ver!=17:raise ValueError((REL,ver))
    def entry(name):
        ent,=[e for e in entries if e['name'].replace(chr(92),'/')==name]
        return ent,arc_tool.unpack_one(raw,ent)[0]
    bank=entry('player/mot/w13/w13')
    hts=entry('player/hit/pl_we13_hitsize')
    hdp=entry('player/hit/pl_we13_hitdata')[1]
    if hdp[:4]!=b'HDP\0' or len(hdp)!=3264 or struct.unpack_from('<I',hdp,8)[0]!=58:
        raise ValueError('W13 hit data changed')
    if struct.unpack_from('<HHH',hdp,16+56*3)!=(0,10,23):raise ValueError('ground HDP row')
    if struct.unpack_from('<H',hdp,16+56*6+8)[0]!=35:raise ValueError('jump HDP row')
    pack=bm.Pak(bm.RISE_PAK)
    try:
        for name,index in (('wire',9001),('field',33641)):
            f=run/(name+'.motlist.528')
            if not f.exists():f.write_bytes(pack.data(index))
    finally:pack.f.close()
    return raw,bank,hts

def walk(node):
    yield node
    for child in node.children:yield from walk(child)
def hold_stream(run,body,ids,timing=None):
    doc=MHR_MOTION_FORMAT_CODEC.parse((run/BODY).read_bytes(),label=BODY)
    selected={s.motion_id:s.payload.value for s in doc.slots if s.payload and s.motion_id in ids}
    hands=('L_Weapon_00','R_Weapon_00')
    for hand in hands:
        bone,=[b for b in body.bones if b['name']==hand]
        assert body.bones[bone['parent']]['name']==hand[0]+'_Arm_03'
    by_mid={};events=[];keys=[];poses={};indices=[];offsets=[];tails=[]
    def sample(curves,side,t):
        name=hands[side]
        xyz=tuple(x*100 for x in curves[name,0].sample(t)[:3])
        rot=tuple(curves[name,1].sample(t))
        if not all(map(math.isfinite,xyz+rot)) or abs(sum(x*x for x in rot)-1)>.002:
            raise ValueError((name,t,xyz,rot))
        return ((8,12)[side],xyz+rot)
    def index(pair):
        joint,pose=pair
        key=(joint,tuple(round(x,7) for x in pose))
        return poses.setdefault(key,len(poses))
    for mid in ids:
        if mid>=1000:
            offsets.append(0)
            continue
        if mid in SHOT:
            neutral,limit,u=SHOT[mid]
            offsets.append(len(indices))
            by_mid[mid]=stream=[]
            for l,r in zip(by_mid[neutral],by_mid[limit]):
                assert l[0]==r[0]==8
                pair=(8,lerp(l[1][:3],r[1][:3],u)+tuple(bm.qslerp(l[1][3:],r[1][3:],u)))
                indices.append(index(pair));stream.append(pair)
            keys.append([mid,0,2,1,8])
            continue
        action=selected[mid]
        for seq in action.sequences:
            for track in walk(seq.clip.root):
                name=track.name.split('.')[-1]
                if not name.startswith(('Sound','VFX','WeaponGimmick','PlayerMotionCameraTrack_CameraVibration')):continue
                for prop in track.properties:
                    if '_TriggerId' not in prop.name and name.startswith('Sound'):continue
                    for k in prop.keys:events.append([mid,round(k.frame,3),name,prop.name,str(k.value)])
        standup=mid in (452,453)
        hand_mid=451 if mid==452 else 450 if mid==453 else mid
        holds=weapon_hold_properties(selected[hand_mid])
        if not holds and mid==159:
            # The only incoming edge is 4119/MOT 158. MOT 159 has no
            # switch track and retains the outgoing left-hand grip.
            ends=weapon_hold_properties(selected[158])
            assert [x.keys[-1].value for x in (ends['left'],ends['right'])]==[2,1]
        curves=body.curves(hand_mid,set(hands))
        offsets.append(len(indices))
        by_mid[mid]=stream=[]
        last=None
        end=hit_poses.CUTS.get(mid) or int(body.motions[mid]['frames'])
        for t in range(end+1):
            sample_time=max(0.,timing.recovery_time(mid,t)[1]) if standup else t
            state=(2,1) if mid==159 and not holds else tuple(
                next(int(k.value) for k in reversed(holds[side].keys) if k.frame<=sample_time)
                for side in ('left','right'))
            if state==(1,1):pair=(2,(0.,0.,0.,0.,0.,0.,1.))
            elif state in ((1,2),(2,1)):pair=sample(curves,state.index(2),sample_time)
            else:raise ValueError((mid,t,state))
            if last!=pair[0]:
                if last in (8,12):tails.append((len(indices)-1,index(sample(curves,(8,12).index(last),t))))
                keys.append([mid,t,*state,pair[0]])
            last=pair[0]
            stream.append(pair)
            indices.append(index(pair))
    if len(poses)>65534:raise ValueError('grip IDs')
    facts=[(m,t,j) for m,t,l,r,j in keys if m in (2,3,124,161)]
    assert facts==[(2,0,2),(2,4,12),(2,42,8),(3,0,8),(3,23,12),(3,56,2),
                   (124,0,12),(161,0,8),(161,40,12),(161,86,8)],facts
    table(run/'holds.csv','MOT frame left right GU_joint',keys)
    table(run/'source_events.csv','MOT frame kind property value',sorted(events))
    with (run/'grips.h').open('w') as f:
        print('static const unsigned gripBase[]='+vals(offsets)+';',file=f)
        print('static const unsigned short grip_id[]='+vals(indices)+';',file=f)
        print('static const struct {unsigned frame,pose;} grip_tail[]='+vals(vals(i) for i in tails)+';',file=f)
        print('static const struct {unsigned joint;float v[7];} grip[]={',file=f)
        for joint,pose in poses:print('{%u,%s},'%(joint,vals('%.7ff'%v for v in pose)),file=f)
        print('};',file=f)
    print('Mounts',len(poses),'changes',len(tails),'source events',len(events))
    return by_mid

def shapes(run,hts,fsm,hits,poses):
    # A GU HTS item can have multiple primitives. Keep both the rounded
    # tip and the full shaft in one group so a single strike has one ID.
    if len(hts)!=912 or hts[:4]!=b'HTS\0' or struct.unpack_from('<I',hts,8)[0]!=10:
        raise ValueError('W13 HTS layout changed')
    geometry=json.loads((run/'shapes.json').read_text())
    assert [(r[2],r[-1]) for r in geometry['2']]==[(4,70),(1,100)] and geometry['5'][0][-1]==65
    groups={};per_pair={};frames=[]
    def transform(hand,shape):
        joint,pose=hand
        if joint not in (8,12):raise ValueError(('sheathed attack',joint))
        x,y,z,a,b,c,w=pose
        def point(u,v,r):
            i,j,k=2*(b*r-c*v),2*(c*u-a*r),2*(a*v-b*u)
            return (x+u+w*i+b*k-c*j,y+v+w*j+c*i-a*k,z+r+w*k+a*j-b*i)
        lo=point(*shape[3:6])
        hi=point(*shape[6:9])
        return struct.pack('<4H10f',joint,joint,1,0,0,shape[9],*lo,0,*hi,0)
    def add_pair(mid,g):
        if (mid,g) not in per_pair:
            per_pair[mid,g]=len(frames)
            shapes=geometry[str(g)]
            if (mid,g)==(161,0):
                # Tetraseal's single marking sweep crosses the grip.
                # Use both shaft ends on the same joint, with one hit ID.
                tail,=shapes
                tip,=geometry['1']
                assert tail[:6]==tip[:6] and tail[8]==-130 and tip[8]==140
                shapes=[[*tail[:3],*tail[6:9],*tip[6:9],tail[9]]]
            for hand in poses[mid]:
                block=b''.join(transform(hand,item) for item in shapes)
                frames.append(groups.setdefault(block,10+len(groups)))
        return per_pair[mid,g]
    for n,(_,actions,_) in enumerate(fsm):
        mid=motion(actions)
        if n in (4170,4171):mid=108
        for kind,data in actions:
            if kind!='PlayerHitAction2':continue
            h=hits[data['_hitIndex']]
            add_pair(mid,h['group'])
    # A transferred attack retains its ID but changes local coordinate
    # systems. In particular, MOT124 and 125 use the opposite wrist from
    # the landing clip MOT117. Append to keep the initial offsets stable.
    transfers=[]
    for src,req,dest in ((4052,5,4053),(4052,5,4058),(4083,12,4084),
                         (4083,12,4085),(4094,43,4092),(4094,43,4085),
                         (4137,19,4138),(4065,55,4067)):
        work,=[v['_workId'] for k,v in fsm[src][1] if k=='PlayerHitAction2' and v['_hitIndex']==req]
        mid=motion(fsm[dest][1])
        off=add_pair(mid,hits[req]['group'])
        close=[v['_Frame'] for k,v in fsm[dest][1] if k=='PlayerHitDeleteAction2'and v['_WorkId']==work]
        if dest==4053:
            cut,=[v[4][0]for v in fsm[src][2] if v[0]==dest]
            close=[hits[req]['_HitStartDelay']+hits[req]['_HitEndDelay']-cut]
        limit=int(close[0])if close else 0
        if limit!={4053:2,4058:57,4085:82}.get(dest,0):raise ValueError((src,dest,limit))
        transfers.append([src,req,dest,mid,off,limit])
    table(run/'carry_windows.csv','source request target MOT shapeOffset close',transfers)
    shift=8*len(groups)
    new=bytearray(hts[:96]+bytes(shift)+hts[96:])
    struct.pack_into('<I',new,8,10+len(groups))
    for i in range(10):
        p=20+i*8
        struct.pack_into('<I',new,p,struct.unpack_from('<I',hts,p)[0]+shift)
    for block,slot in groups.items():
        struct.pack_into('<II',new,16+8*slot,len(block)//48,len(new))
        new.extend(block)
    if max(frames)>=65535:raise ValueError('HTS indices')
    with (run/'shapes.h').open('w') as f:
        print('enum { HTS_COUNT=%d, HTS_LEN=%d, HTS_LAST=%d };'%(10+len(groups),len(new),len(new)-len(block)),file=f)
        print('static const unsigned short shape_frame[]='+vals(frames)+';',file=f)
        print('static const struct CarryPose {unsigned short target,request,offset,close;} carry_pose[]={',file=f)
        for _,req,dest,_,off,limit in transfers:print(vals([dest,req,off,limit])+',',file=f)
        print('};',file=f)
    (run/'shape_map.json').write_text(json.dumps([[m,g,o] for (m,g),o in per_pair.items()]))
    print('HTS groups',len(groups),'sample indices',len(frames))
    return new

def append(out,ent,data):
    blob=zlib.compress(data,6)
    out.extend(bytes(-len(out)%16))
    struct.pack_into('<III',out,12+80*ent['index']+68,len(blob),ent['flags']|len(data),len(out))
    out.extend(blob)
def assets(run):
    from w13_bank_rules import field_clip, EXTRA, STARTS, verify_fsm
    raw,(ent,bank),(sizes,hts)=native_inputs(run)
    slots=bm.gu_lmt.anims(bank)
    if len(slots)!=256 or sum(map(bool,slots))!=103:raise ValueError('W13 slot layout changed')
    body=bm.MotionList((run/BODY).read_bytes())
    wire=bm.MotionList((run/'wire.motlist.528').read_bytes())
    field=bm.MotionList((run/'field.motlist.528').read_bytes())
    fsm=json.loads((run/'fsm.json').read_text())
    hits=json.loads((run/'hits.json').read_text())
    ids=[1,2,3,9]+[i for i in body.motions if (i in (4,5,6,7,8,10,11,12,13,14,15,16) or
           71<=i<=79 or 101<=i<=317 or 615<=i<=619) and i not in (126,127,128,129,130,131,132,133,134)]
    ids+=[1000+i for i in WIRE]
    ids+=[2000+i for i in FIELD]
    check_shot_tree(run)
    ids+=[126,127,128,129,131,133,*SHOT]
    verify_fsm(run)
    if len(ids)!=242 or set(ids).intersection((*EXTRA,404)):
        raise ValueError('review W13 slot order')
    # Append new clips after the previously shipped trace slots.
    ids.extend((*EXTRA,404,2021))
    import climb_ig as walls
    if set(ids).intersection(walls.WALL_MIDS):raise ValueError('W13 wall slot collision')
    ids.extend(walls.WALL_MIDS)
    # Lateral and backward roll over a ledge. These are independent
    # W13 clips, with the same authored left-hand mount as MOT11..13.
    ids.extend((459,460,461,462,463))
    damage=hit_poses.validate(run,fsm)
    timing=hit_poses.shared_timing()
    ids.extend(hit_poses.IDS)
    from slope_ig import SLOPE_CLIPS
    ids.extend(SLOPE_CLIPS)
    assert len(ids)==len(set(ids))
    wall_tracks={}
    loop_ids=LOOP.union({walls.CLIPS[i] for i in walls.LOOPS},{1056,3030,3033,2096})
    # Reserve three empty low slots for overflow aliases. GU's carrier
    # stores just eight bits even when the LMT is longer than 256.
    assert not any(slots[i] for i in (6,7,8))
    free=[i for i in range(14,256) if not slots[i]][:len(ids)]
    if len(ids)>len(free):
        free.extend(range(256,256+len(ids)-len(free)))
        bank=bm.expand_motion_table(bank,max(free)+1)
    poses=hold_stream(run,body,ids,timing)
    expanded=shapes(run,hts,fsm,hits,poses)
    clips=[];root_y=[];offset=[];stats=[];yaw=[]
    for j,mid in enumerate(ids):
        src=damage if mid>=3000 else field if mid>=2000 else wire if mid>=1000 else body
        if mid in STARTS or mid in EXTRA:
            clip,heights,end=field_clip(field,mid)
            clips.append(clip)
            offset.append(len(root_y))
            root_y.extend(heights)
            yaw.extend([0]*len(heights))
            stats.append([mid,free[j],clip['frames'],*(round(x,3) for x in end),
                          round(max(heights)/10,2),round(min(heights)/10,2)])
            continue
        clip=shot_clip(src,mid) if mid in SHOT else bm.convert(src,mid%1000,fps=60)
        if mid in hit_poses.CUTS:hit_poses.trim(clip,mid,damage,body,timing)
        if mid<1000 and ('insectglaive' not in clip['name'].lower() or clip['frames']!=len(poses[mid])):
            raise ValueError((mid,clip['name']))
        root=next(t for t in clip['tracks'] if t['usage']==4)
        original=root['values']
        offset.append(len(root_y))
        root_y.extend(round((v[1]-original[0][1])*10) for v in original)
        rot=[0.]*len(original)
        if mid in (6,7,15,16,462):
            rot=bm.root_turn_angles(src,mid,None)
            bm.split_root_rotation(clip,rot,keep_root_track=False)
        elif mid in (2019,2021,1066,1067,316,317,151,1012,1013,1014) or 1110<=mid<=1118 or 2098<=mid<=2101:
            # These clips retain the original translation and hip yaw.
            # Save the authored yaw so a neutral exit can inherit it.
            rot=bm.root_turn_angles(src,mid%1000,None)
            end={2019:-180,2021:-180,1066:90,1067:-90,316:-90,317:90,151:-180,
                 1012:-180,1013:90,1014:-90,1110:-180,1111:-90,1112:-270,
                 1113:90,1114:180,1115:0,1116:-90,1117:0,1118:-180,
                 2098:-90,2099:90,2100:-180,2101:180}[mid]
            if abs(math.degrees(rot[-1])-end)>.05:raise ValueError((mid,rot[-1]))
        yaw.extend(round(a*65536/math.tau) for a in rot)
        if mid in walls.WALL_MIDS:
            # Wall displacement is consumed in the contact basis. GU
            # handles the lip, while airborne exits use their own velocity.
            wall_tracks[mid]=original
            root['values']=[(0.,0.,0.,1.)]*len(original)
        elif mid==176:
            # MOT176 is the planted recovery. GU has already resolved contact.
            # Keep the skeleton and duration, remove authored XZ travel.
            assert free[j]==163 and len(original)==129
            root["values"]=[(0.,0.,0.,1.)]*len(original)
        else:root['values']=bm.relative_root(original,keep_y=False)
        clip.update(native_index=2,loop_in_engine=mid in loop_ids)
        clips.append(clip)
        stats.append([mid,free[j],clip['frames'],*(round(x,3) for x in root['values'][-1][:3]),
                      round(max(root_y[offset[-1]:])/10,2),round(min(root_y[offset[-1]:])/10,2)])
    assert len(yaw)==len(root_y) and len(clips)==253+len(walls.WALL_MIDS)+len(hit_poses.IDS)+len(SLOPE_CLIPS)
    assert free[-5-len(hit_poses.IDS)-len(SLOPE_CLIPS):]==list(range(384,389+len(hit_poses.IDS)+len(SLOPE_CLIPS)))
    assert free[-len(SLOPE_CLIPS):]==list(range(414,423))
    assert list(zip(ids[242:248],free[242:248]))==list(zip((*EXTRA,404,2021),range(351,357)))
    walls.emit(run,wall_tracks)
    assert len(poses[404])==91 and {j for j,p in poses[404]}=={8}
    table(run/'slots.csv','MOT slot frames x y z maxY minY',stats)
    # The encoder uses a one-byte batch index. Target LMT slots are
    # independent of this temporary index and supplied as full words.
    new=bank
    for start in range(0,len(clips),256):
        batch=bm.encode_motion_batch(bank,clips[start:start+256])
        new=bm.gu_lmt.splice(new,batch,list(enumerate(free[start:start+256])))
    out=bytearray(raw)
    append(out,ent,new)
    append(out,sizes,expanded)
    target=run/'RiseInsectGlaive/romfs'/REL
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_bytes(out)
    with (run/'motion.h').open('w') as f:
        print('enum { BANK_COUNT=%d, CLIP_COUNT=%d };'%(max(256,max(free)+1),len(ids)),file=f)
        # Grounded clips dominate the bank. A shared neutral track and
        # exact, equal non-flat tracks keep the same signed height samples.
        starts=[];lookup={};heights=[0]*max(c['frames'] for c in clips)
        for off,c in zip(offset,clips,strict=True):
            track=tuple(root_y[off:off+c['frames']])
            if not any(track):at=0
            elif track in lookup:at=lookup[track]
            else:
                at=lookup[track]=len(heights)
                heights.extend(track)
            assert tuple(heights[at:at+c['frames']])==track
            starts.append(at)
        for name,arr in [('slot',free),('length',[c['frames'] for c in clips]),('motion',ids),('rootBase',starts)]:
            print('static const unsigned '+name+'[]='+vals(arr)+';',file=f)
        print('static const unsigned short clip_for[3500]={'+','.join('[%d]=%d'%(m,i+1) for i,m in enumerate(ids))+'};',file=f)
        print('static const int rootY[]='+vals(heights)+';',file=f)
        # Preserve exact integer samples on turning clips and share
        # one neutral curve across motions without a root rotation.
        neutral=max(c['frames']for c in clips)
        data=[0]*neutral
        indices=[]
        for off,c in zip(offset,clips,strict=True):
            samples=yaw[off:off+c['frames']]
            if any(samples):
                indices.append(len(data));data.extend(samples)
            else:indices.append(0)
        assert len(data)<65536
        print('static const unsigned short yawBase[]='+vals(indices)+';',file=f)
        print('static const int rootYaw[]='+vals(data)+';',file=f)
    print('LMT',len(clips),'new slots; last',free[-1],target)
if __name__=='__main__':assets(checked(sys.argv[1]))
