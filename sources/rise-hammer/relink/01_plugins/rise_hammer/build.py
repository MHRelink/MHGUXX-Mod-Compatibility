"""Local Switch source -> isolated RiseHammer directory."""
from pathlib import Path
import sys,struct,zlib,subprocess
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path[:0]=[str(HERE.parent/'rise_charge_blade'),str(ROOT/'06_tools')]
import build_motions as bm
import arc_tool,ground,geometry,pace_source
def facing_steps(values):
    """The actor steers live. Keep the pelvis pose and stride lengths, but
    don't feed a second, independently sampled turn to GU's root solver."""
    from math import hypot
    out=[values[0]]
    for p,q in zip(values[:-1],values[1:],strict=True):
        span=hypot(q[0]-p[0],q[2]-p[2])
        out.append((out[-1][0],q[1],out[-1][2]+span,q[3]))
    return out

def assets(run,target):
    rel=Path('nativeNX/arc/player/quest/w02.arc')
    raw,version,entries=arc_tool.read_entries(bm.GU_ROMFS/rel)
    ent,=[x for x in entries if x['name'].replace(chr(92),'/')=='player/mot/w02/w02']
    bank=arc_tool.unpack_one(raw,ent)[0]
    slots=bm.gu_lmt.anims(bank)
    if version!=17 or len(slots)!=256:raise ValueError('unsupported w02')
    source=bm.MotionList((run/'plw_hammer_100.motlist.528').read_bytes())
    pack=bm.Pak(bm.RISE_PAK)
    try:
        wire_raw=pack.data(9001)
        wire=bm.MotionList(wire_raw)
        # The sound schedule needs the same Bank 4 event tracks as
        # the animator. A clean build has no prior audio probe cache.
        (run/'assets').mkdir(exist_ok=True)
        (run/'assets/plc_wire_004.motlist.528').write_bytes(wire_raw)
        common=bm.MotionList(pack.data(33641))
    finally:pack.f.close()
    clips=[]
    turns={}
    from math import tau,sin,cos
    data=ground.read(run)
    pairs=ground.variants(data)
    for mid,variant in pairs:
        clip=bm.convert(common if mid>=2000 else wire if mid>=1000 else source,mid%1000,fps=60)
        pace_source.limit_start(clip,mid)
        if mid in (6,7,15,16,300,303):
            angles=bm.root_turn_angles(source,mid,None)
            assert abs(angles[0])<.001 and abs(angles[-1]-tau*{6:.25,7:-.25}.get(mid,.5))<.001
            bm.split_root_rotation(clip,angles,keep_root_track=False)
            turns[mid]=[round(a*65536./tau) for a in angles]
        root=next(t for t in clip['tracks'] if t['usage']==4)
        print(mid,clip['name'],clip['frames'],root['values'][-1][:3])
        if mid<615 and 'hammer' not in clip['name'].lower():raise ValueError(clip['name'])
        if mid in (71,72,73,121,122):
            clip['step_height']=[v[1]-root['values'][0][1] for v in root['values']]
        root['values']=bm.relative_root(root['values'],keep_y=False)
        if mid in (1066,1067,2019,2021) or mid in pace_source.TURN:
            # Angle(type 2) sets the final heading once. Express both the
            # body turn and displacement in that heading. Leaving the track
            # in its old coordinates rotates a forward turn backwards.
            yaw=bm.root_turn_angles(common if mid>=2000 else wire,mid%1000,None)[:clip['frames']]
            end=yaw[-1]
            if mid in pace_source.TURN:
                assert abs(abs(end)-tau*(.25 if mid in (2006,2009,2024,2027) else .5))<.001
            else:
                assert abs(yaw[0])<.001 and abs(end-tau*{1066:.25,1067:-.25}.get(mid,-.5))<.001
            bm.split_root_rotation(clip,[end]*len(yaw),keep_root_track=False)
            c,s=cos(end),sin(end)
            root['values']=[(x*c-z*s,y,x*s+z*c,q) for x,y,z,q in root['values']]
            assert root['values'][-1][2]>(40 if mid in pace_source.TURN else 90)
        if mid in turns:
            root['values']=facing_steps(root['values'])
        if variant:root['values']=ground.root_delta(root['values'],data[variant][1])
        clip.update(native_index=2,loop_in_engine=mid in (1,4,76,117,119,186,2078,2080,125,130,162,171,179,1003,1007,1055,1063,1078,1081,1084,1109,2011,2038,2122,2125)+pace_source.LOOPS)
        clips.append(clip)
    free=[i for i in range(30,len(slots)) if not slots[i]][:len(clips)]
    if len(free)<len(clips):
        if any(slots[i] for i in (5,8,10)):raise ValueError('alias conflict')
        free+=list(range(256,256+len(clips)-len(free)))
        bank=bm.expand_motion_table(bank,max(free)+1)
    if len(free)!=len(clips):raise ValueError('slot conflict')
    ground.generate(run,clips,free)
    import silk_data
    silk_data.field_helpers(run,HERE.parent/'rise_charge_blade',bm.wire_wait_lines(wire))
    ground.grips(run,source,[m for m,i in pairs])
    with (run/'clips.h').open('a') as header:
        # MotionEnd switches to the next start sample before GU solves
        # the outgoing last stride. Express it in the outgoing local basis.
        print('static const float tail_stride[][2]={',file=header)
        for (mid,_),clip in zip(pairs,clips,strict=True):
            track=next(t for t in clip['tracks'] if t['usage']==4)['values']
            p,q=track[-2:]
            x,z=q[0]-p[0],q[2]-p[2]
            yaw=turns[mid][-2]*tau/65536. if mid in turns else 0.
            print('{%.8ff,%.8ff},'%(x*cos(yaw)-z*sin(yaw),x*sin(yaw)+z*cos(yaw)),file=header)
        print('};',file=header)
        for mid,angles in turns.items():
            print('static const int turn%d[]=%s;'%(mid,ground.vals(angles)),file=header)
    new=bm.gu_lmt.splice(bank,bm.encode_motion_batch(bank,clips),list(enumerate(free)))
    out=bytearray(raw)
    blob=zlib.compress(new,9)
    struct.pack_into('<III',out,12+80*ent['index']+68,len(blob),ent['flags']|len(new),len(out))
    out.extend(blob)
    geometry.append(run,out,arc_tool,raw,entries,source)
    path=target/rel
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(out)
def runtime(run,trace=False,*,fixture=None):
    args=[sys.executable,'-B','-X','utf8',HERE/'runtime/build.py',run]
    if trace:args.append('--trace-clocks')
    if fixture is not None:
        if not trace or not fixture.isalnum():raise ValueError(fixture)
        args.append('--fixture='+fixture)
    subprocess.run(args,check=True)

if __name__=='__main__':
    run=Path(sys.argv[1]).resolve()
    if run.parent!=ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').exists():raise ValueError(run)
    target=run/'RiseHammer/romfs'
    if '--plugin' not in sys.argv:
        assets(run,target)
        from build_book_menu import build as menu_layout
        menu_layout(target/'nativeNX')
        import hammer_hud
        hammer_hud.generate(run, hammer=True)
        if '--motion-only' not in sys.argv:subprocess.run([sys.executable,'-B',HERE/'hammer_fx.py',run],check=True)
        if '--motion-only' not in sys.argv:subprocess.run([sys.executable,'-B',HERE/'sound.py',run],check=True)
    if '--assets' not in sys.argv and '--motion-only' not in sys.argv:runtime(run,'--trace-clocks' in sys.argv)
