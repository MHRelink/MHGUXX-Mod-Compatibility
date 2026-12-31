"""Build a W12-only motion and collision overlay. Keep GU entries in their original slots."""
from source import sa,read,task,sys
from source import HERE
from routes import build,ints,numbers,sight,GAIT_EXTRA,TRAVEL_LOOPS,TRAVEL_MORE
import struct,csv,zlib,math
import arc_tool
import stairs,wall_source as walls,slope_source as slopes
from build_draw_mounts import MHR_MOTION_FORMAT_CODEC,weapon_hold_properties

bm=sa.bm
REL='nativeNX/arc/player/quest/w12.arc'
OUTPUT='data/mods/RiseHuntingHorn/romfs'
HANDS=('L_Weapon_00','R_Weapon_00')
def grips(d,body,mids,clips,lines):
    for key in HANDS:
        bone,=(b for b in body.bones if b['name']==key)
        if body.bones[bone['parent']]['name']!=key[0]+'_Arm_03':raise ValueError(key)
    path=d/'plw_horn_100.motlist.528'
    doc=MHR_MOTION_FORMAT_CODEC.parse(path.read_bytes(),label=path.name)
    props={s.motion_id:weapon_hold_properties(s.payload.value) for s in doc.slots if s.payload and s.motion_id in mids}
    offsets=[];indices=[];poses={};exits=[];changes=[]
    def sample(curves,joint,t):
        side=HANDS[joint==12]
        point=tuple(q*100 for q in curves[side,0].sample(t)[:3])
        rot=tuple(curves[side,1].sample(t))
        if abs(1-sum(q*q for q in rot))>.002 or not all(map(math.isfinite,point+rot)):raise ValueError((joint,t))
        return point+rot
    def store(joint,values):
        code=(joint,tuple(round(x,8) for x in values))
        return poses.setdefault(code,len(poses))
    for mid,c in zip(mids,clips,strict=True):
        offsets.append(len(indices))
        if mid>=1000:continue
        p=props[mid];curves=body.curves(mid,set(HANDS));prev=None
        for t in range(c['frames']):
            state=tuple(next(int(k.value) for k in reversed(p[hand].keys) if k.frame<=t) for hand in ('left','right'))
            if state not in ((1,1),(2,1),(1,2)):raise ValueError((mid,t,state))
            joint=2 if state==(1,1) else (8,12)[state.index(2)]
            xyzq=sample(curves,joint,t) if joint!=2 else (0,0,0,0,0,0,1)
            if joint!=prev:
                changes.append((mid,t,*state,joint))
                if prev in (8,12):exits.append((len(indices)-1,store(prev,sample(curves,prev,t))))
                prev=joint
            indices.append(store(joint,xyzq))
    assert len(poses)<65535
    assert [(m,t,j) for m,t,l,r,j in changes if m in (2,3,9,151,162) and (t or m>100)]==[
        (2,12,12),(2,70,8),(3,50,2),(9,38,2),(151,0,12),(162,0,12)]
    lines.append('static const unsigned gripBase[]='+ints(offsets)+';')
    lines.append('static const unsigned short grip_id[]='+ints(indices)+';')
    lines.append('static const struct {unsigned frame,pose;} grip_tail[]={'+','.join(map(ints,exits))+'};')
    lines.append('static const struct {unsigned joint;float v[7];} grip[]={\n'+',\n'.join(
        '{%d,%s}'%(j,numbers(p)) for j,p in poses)+'};')
    with (d/'holds.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f);w.writerow(('mot','frame','left','right','GU_joint'));w.writerows(changes)
    table=list(poses)
    return lambda clip,t:table[indices[offsets[clip]+t]]

def rotate(q,xyz):
    x,y,z=xyz
    a,b,c,w=q
    i,j,k=2*(b*z-c*y),2*(c*x-a*z),2*(a*y-b*x)
    return x+w*i+b*k-c*j,y+w*j+c*i-a*k,z+w*k+a*j-b*i

def shapes(d,old,mids,clips,pose,lines):
    if old[:4]!=b'HTS\0' or len(old)!=296 or struct.unpack_from('<I',old,8)[0]!=5:raise ValueError('W12 HTS')
    base=sight(d,'horn.rcol.20')
    assert base[5][3][-1]==200 and base[21][3][-1]==150
    assert all(k==1 for g,s,k,v in sight(d,'horn_shell_collider.rcol.20'))
    if struct.unpack_from('<4H10f',old,152)!=(255,0,0,0,0,200,0,0,200,0,0,0,0,0):raise ValueError('W12 wave sphere')
    records={};samples=[];begins=[]
    weak={25:1,7:3}
    for index,mid in enumerate(mids):
        begins.append(len(samples))
        if mid>=1000:continue
        for t in range(clips[index]['frames']):
            if mid in GAIT_EXTRA:
                samples.append(0)
                continue
            joint,v=pose(index,t)
            if joint==2:samples.append(0);continue
            pair=[]
            for slot in (0,7 if mid==144 else 25 if mid==162 else 0):
                group,_,kind,p=base[slot]
                assert group==weak.get(slot,0) and kind==4
                def point(x):return tuple(a+b for a,b in zip(v[:3],rotate(v[3:],x),strict=True))
                a=point(p[:3]);b=point(p[4:7])
                row=struct.pack('<4H10f',joint,0,1,0,0,p[8],*a,0,*b,0)
                pair.append(records.setdefault(row,5+len(records)))
            samples.append(pair[0]|(pair[1]<<16))
    if len(records)>65529:raise ValueError('W12 HTS capacity')
    delta=len(records)*8
    out=bytearray(old[:56]+bytes(delta)+old[56:])
    struct.pack_into('<I',out,8,5+len(records))
    for i in range(5):
        count,at=struct.unpack_from('<II',old,16+8*i)
        assert count==1 and at==56+48*i
        struct.pack_into('<I',out,20+8*i,at+delta)
    for row,no in records.items():
        struct.pack_into('<II',out,16+8*no,1,len(out));out.extend(row)
    lines.append('enum { HTS_LEN=%d, HTS_COUNT=%d, HTS_SHIFT=%d };'%(len(out),len(records)+5,delta))
    lines.append('static const unsigned shapeBase[]='+ints(begins)+';')
    lines.append('static const unsigned shapeIds[]='+ints(samples)+';')
    print('W12 HTS',len(records),'projected capsules, hand and butt end independent')
    return out

def create(d):
    g,ids,mids=build(d)
    raw,version,entries=arc_tool.read_entries(bm.GU_ROMFS/REL)
    if (version!=17 or entries[8]['name']!=r'player\mot\w12\w12' or
        entries[2]['name']!=r'player\hit\pl_we12_hitsize' or entries[123]['name']!=r'sound\call\pl\pl_wp12'):
        raise ValueError('W12 member layout')
    bank=arc_tool.unpack_one(raw,entries[8])[0]
    slots=bm.gu_lmt.anims(bank)
    free=[i for i in range(20,len(slots)) if not slots[i]]
    aliases=free[-3:]
    high=TRAVEL_MORE+walls.MIDS+slopes.MIDS
    if (len(slots)!=256 or aliases!=[252,253,254] or not slots[-1] or
            slots[19] or mids[-9-len(walls.MIDS)-len(slopes.MIDS):]!=[404,*stairs.EXTRA,*walls.MIDS,*slopes.MIDS] or any(slots[j] for j in stairs.CELLS) or
            len(free)-2+len(high)+len(stairs.CELLS)!=len(mids) or len(mids)>255 or
            len(set(mids))!=len(mids)):raise ValueError('W12 private gait cells')
    capacity=256+len(high)
    if capacity!=slopes.BANK_SIZE:raise ValueError('W12 high slots')
    bank=bm.expand_motion_table(bank,capacity)
    # Empty W12 cell 19 and no native MSS requests at 5019. Do not
    # renumber published motions or alias a currently blending stride.
    split=256+len(TRAVEL_MORE)
    free=free[:-3]+list(range(256,split))+[19,*stairs.CELLS]+list(range(split,capacity))
    body=bm.MotionList((d/'plw_horn_100.motlist.528').read_bytes())
    wire=bm.MotionList((d/'plc_wire_004.motlist.528').read_bytes())
    field=bm.MotionList((d/'plc_field_000.motlist.528').read_bytes())
    common='plc_common_tree_50.motlist.528'
    tree=MHR_MOTION_FORMAT_CODEC.parse((d/common).read_bytes(),label=common)
    leaves={t.motion_id:[(r.bank_id,r.motion_id) for r in t.payload.value.motion_references]
            for t in tree.slots if t.payload}
    for no,refs in {1:[5,6,7],2:[8,9,10],3:[23,24,25],4:[26,27,28],6:[11,13,12],7:[12,13,38]}.items():
        assert leaves[no]==[(0,i) for i in refs]
    # Common reticle rays and camera math only. Flight and release are
    # selected below by the Horn graph, including its own command windows.
    sys.path.append(str(HERE.parent/'rise_hammer'))
    from silk_data import field_helpers
    field_helpers(d,HERE.parent/'rise_charge_blade',bm.wire_wait_lines(wire))
    clips=[];angles=[];starts=[];rows=[];rises={};wall_tracks={}
    for mid,slot in zip(mids,free,strict=True):
        source=(body,wire,field)[mid//1000]
        key=mid%1000
        if source.motions[key]['fps']!=60:raise ValueError(('fps',mid))
        c=bm.convert(source,key,fps=60)
        if mid in TRAVEL_MORE and (5<=key<=10 or 23<=key<=28):
            # These starts use an explicit motion-end route before
            # the remaining authored loop in their source clips.
            c['frames']=31 if key<=10 else 41
            for t in c['tracks']:t['values']=t['values'][:c['frames']]
        starts.append(0)
        if mid in (15,616,617,356,360,160,161,147,148,462)+slopes.TURN:
            yaw=bm.root_turn_angles(source,key,None)
            # GU removes usage 3 when rotating the root delta. Without
            # this track it rotates a world-space sidestep a second
            # time. The two reversed clips have a fixed heading.
            bm.split_root_rotation(c,yaw,keep_root_track=mid not in (356,360))
            starts[-1]=len(angles)+1
            angles.extend(round(x*65536/math.tau) for x in yaw)
        root=next(t for t in c['tracks'] if t['usage']==4)
        if mid in walls.MIDS:wall_tracks[mid]=root['values'][:c['frames']]
        if mid in (71,72,73,459,460,461,2061,2062,2063):
            rises[mid]=[v[1] for v in root['values']]
        # The contact tangent and height are integrated in wall.inc.
        # Do not also advance the actor along GU's horizontal root.
        root['values']=([(0.,0.,0.,1.)]*len(root['values']) if mid in walls.MIDS
                        else bm.relative_root(root['values'],keep_y=False))
        if mid in TRAVEL_MORE and key in (6,7,9,10,16,24,25,27,28,41):
            # GU's steering owns the destination heading. Apply the
            # authored turn in the pelvis and keep the root in that
            # same destination frame as for the drawn gait.
            yaw=bm.root_turn_angles(source,key)[:c['frames']]
            end=yaw[-1]
            assert abs(abs(math.degrees(end))-(90 if key in (6,9,24,27) else 180))<.05
            bm.split_root_rotation(c,[end]*len(yaw),keep_root_track=False)
            q=(0.,-math.sin(end*.5),0.,math.cos(end*.5))
            root['values']=[(*rotate(q,p[:3]),1.) for p in root['values']]
            assert root['values'][-1][2]>40
        if mid in GAIT_EXTRA:
            # GU keeps steering the actual actor while walking. Express
            # the authored root and pelvis in the outgoing heading, so
            # the turn is visible once without steering a second time.
            yaw=bm.root_turn_angles(source,key,None)
            end=yaw[-1]
            degrees={6:90,7:-90,140:90,141:-90,16:180}[mid]
            assert abs(math.degrees(end)-degrees)<.05 and abs(yaw[0])<.001
            bm.split_root_rotation(c,[end]*len(yaw),keep_root_track=False)
            q=(0.,-math.sin(end*.5),0.,math.cos(end*.5))
            root['values']=[(*rotate(q,p[:3]),1.) for p in root['values']]
            assert root['values'][-1][2]>110 and abs(root['values'][-1][0])<5
        c.update(native_index=2,loop_in_engine=mid in (1,4,76,110,137,138,165,172,1003,1007,1055,1063,1078,1081,1084,1109,2078,2080,2125,2117,2012,2013,2096)+TRAVEL_LOOPS+walls.LOOP_MIDS)
        clips.append(c)
        rows.append((mid,slot,c['frames'],*map(lambda x:round(x,3),root['values'][-1][:3])))
    lines=['#pragma once','enum { BANK_COUNT=%d };'%capacity,
           'static const unsigned char field_aliases[]='+ints(aliases)+';',
           'static const unsigned short lengths[]='+ints(c['frames'] for c in clips)+';',
           'static const unsigned short slots[]='+ints(free)+';',
           'static const unsigned short motid[]='+ints(mids)+';',
           'static const unsigned char gait_extra[]='+ints(mids.index(m) for m in GAIT_EXTRA)+';',
           'static const unsigned char clip_for[%d]={'%(max(mids)+1)+','.join('[%d]=%d'%(m,i) for i,m in enumerate(mids))+'};',
           'static const unsigned turn_map[]='+ints(starts)+';',
           'static const int turns[]='+ints(angles)+';']
    # Use the post-turn local axes actually encoded into W12. Both
    # diagonal steps have asymmetric translations after root splitting.
    axes=[]
    for mid in (616,617):
        x,_,z=rows[mids.index(mid)][3:]
        norm=math.hypot(x,z)
        if norm<100 or z<=0 or x*(mid-616.5)<=0:raise ValueError(('step vector',mid,x,z))
        axes.append('{%.9ff,%.9ff}'%(x/norm,z/norm))
    lines.append('static const float evade_diagonal[2][2]={'+','.join(axes)+'};')
    with (d/'clips.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f);w.writerow(['mot','slot','frames','end_x','end_y','end_z']);w.writerows(rows)
    stairs.poses(rises,lines)
    walls.emit(d,g,wall_tracks,lines)
    pose=grips(d,body,mids,clips,lines)
    hts=shapes(d,arc_tool.unpack_one(raw,entries[2])[0],mids,clips,pose,lines)
    from timeline import scan
    from native_sounds import bind
    calls=bind(d,arc_tool.unpack_one(raw,entries[123])[0],
               [(mid,slot,size-1) for mid,slot,size,*_ in rows if mid not in high+TRAVEL_LOOPS],scan(d))
    result=bm.gu_lmt.splice(bank,bm.encode_motion_batch(bank,clips),list(enumerate(free)))
    output=bytearray(raw)
    for ix,data in ((8,result),(2,hts),(123,calls)):
        blob=zlib.compress(data,7);output.extend(bytes(-len(output)%16))
        struct.pack_into('<III',output,12+ix*80+68,len(blob),entries[ix]['flags']|len(data),len(output))
        output.extend(blob)
    path=d/OUTPUT/REL;path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(output)
    (d/'motion.h').write_text('\n'.join(lines)+'\n',encoding='utf8')
    print('W12 motion bank',len(mids),'slots,',sum(c['frames'] for c in clips),'samples',path)

if __name__=='__main__':create(task(sys.argv[1]))
