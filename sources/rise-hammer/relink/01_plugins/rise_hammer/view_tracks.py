"""Read Hammer and wire camera tracks from local Switch motion lists."""
import csv
from pathlib import Path
import sys

here=Path(__file__).resolve().parent
root=here.parents[1]
lanes=('CameraOffset_Trigger','TargetOffset_Trigger','FOV_Trigger')
curves=('Linear','InOutSine','InQuart')

def timeline(track):
    records={}
    def visit(p,path=''):
        field=(path+p.name).replace('_','')
        for k in p.keys:
            t=int(k.frame)
            row=records.setdefault(t,{})
            if k.frame!=t or field in row:raise ValueError((field,t))
            row[field]=k.value
        for child in p.children:visit(child,field+'.')
    for p in track.properties:visit(p)
    return sorted(records.items())

def records(run):
    import sound as hm
    active={m for m,_ in hm.ground.variants(hm.ground.read(run))}
    pulses=[];keys=[]
    for bank,name in ((0,'plw_hammer_100.motlist.528'),(1000,'assets/plc_wire_004.motlist.528')):
        path=run/name
        doc=hm.fs.codec.parse(path.read_bytes(),label=path.name)
        for slot in doc.slots:
            if not slot.payload:continue
            mid=bank+slot.motion_id
            if mid not in active:continue
            tracks=(n for seq in slot.payload.value.sequences for n in hm.fs.nodes(seq.clip.root))
            for node in tracks:
                kind=node.name.split('PlayerMotionCameraTrack_')[-1]
                if kind not in (*lanes,'CameraVibration','CameraVibration_A'):continue
                for f,v in timeline(node):
                    if not v['Enable']:continue
                    if v.get('IsAimModeOnly') or v.get('IsNoAimModeOnly'):raise ValueError((mid,f))
                    near=100*v['CheckGroundCancelLength'] if v.get('IsNearGroundCancel') else 0.
                    if kind in lanes:
                        lane=lanes.index(kind)
                        if lane==2:offset=(v['FovAdd'],0.,0.)
                        else:
                            field=('CameraOfsAdd.','TargetOfsAdd.')[lane]
                            offset=tuple(100*v[field+k] for k in 'xyz')
                        keys.append((mid,f,lane,curves.index(v['CurveType']),v['Time'],near,*offset))
                        continue
                    p,r='ParamPosition.','ParamRoll.'
                    if (near or v['Priority']!='Normal' or v[p+'StartTime'] or v[r+'StartTime'] or
                        not v[p+'IsUse'] or v[p+'CurveType'] not in ('Linear','OutQuart') or
                        v[r+'CurveType']!='Linear'):raise ValueError((mid,f))
                    axes=tuple(v[p+'Amplitude.'+k] for k in 'xyz')
                    roll=tuple(v[r+k] for k in ('EndTime','Frequency','RollDegree')) if v[r+'IsUse'] else (0.,0.,0.)
                    pulses.append((mid,f,v[p+'EndTime'],v[p+'Frequency'],*axes,v[p+'CurveType'],*roll))
    if len(pulses)!=41 or [(m,t) for m,t,d,*etc in pulses if d<=0]!=[(145,114)]:
        raise ValueError('Unexpected Switch position clock')
    if sum(float(r[8])>0 for r in pulses)!=37 or [sum(r[2]==j for r in keys) for j in range(3)]!=[29,4,9]:
        raise ValueError('Unexpected Switch camera clock')
    return sorted(pulses),sorted(keys)

vibration='vibrationparamlist_player.user.2'

def contact_data(run):
    from collections import Counter
    from itertools import groupby
    import json
    import ground
    source=run/vibration
    if not source.is_file():
        sys.path.insert(0,str(here.parent/'rise_switch_axe'))
        import source_sa
        source_sa.extract(run,['camera/userdata/vibrationdata/'+vibration])
    sys.path.insert(0,str(here.parent/'hbg_mobile_repair/rise_audio_source_20261115'))
    from inspect_rise_fsm import parse_rsz
    raw=source.read_bytes()
    src,_=parse_rsz(raw,raw.index(b'RSZ\0'))
    presets=[]
    for idx in src[-1]['fields']['_ParamList'][:3]:
        pair=src[idx]['fields']
        pos=src[pair['_ParamPosition']]['fields']
        roll=src[pair['_ParamRoll']]['fields']
        x,y,z,_=pos['_Amplitude']
        # PlayerHitAction2._CameraType is VibrationDataIndex_Player.
        # 0..2 are VerticalLow/Middle/High. via.curve.EaseType 8/11.
        if (x or z or not pos['_IsUse'] or roll['_IsUse'] or pos['_StartTime'] or
            pos['_CurveType'] not in (8,11) or not 0<y<=.31):
            raise ValueError((pos,roll))
        presets.append((pos['_EndTime'],pos['_Frequency'],round(y,6),{8:3,11:4}[pos['_CurveType']]))
    fsm=json.loads((run/'fsm.json').read_text(encoding='utf8'))
    hits=json.loads((run/'hits.json').read_text(encoding='utf8'))
    windows={}
    with (run/'ground.csv').open(encoding='utf-8-sig') as f:
        for n,m,kind,*body in csv.reader(f):
            if kind=='hit':windows.setdefault(int(n),[]).append(int(body[0]))
    data=[]
    for n,ids in windows.items():
        actions=[v for k,v in fsm[str(n)][1] if k=='PlayerHitAction2']
        groups=[(key,len(list(g))) for key,g in groupby(ids)]
        start=1
        for row,(act,(rc,count)) in enumerate(zip(actions,groups,strict=True)):
            key=act['_CameraType']
            if not -1<=key<3 or count!=1+len(hits[rc]['_HitIDUpdateDelaies']):raise ValueError((n,row,act))
            data.append((n,start,start+count-1,act['_hitIndex'],rc,key))
            start+=count
        if start>7:raise ValueError((n,ids))
    if len(presets)!=3 or Counter(r[-1] for r in data)!={-1:24,0:41,1:16,2:20}:raise ValueError(data)
    return presets,data,ground.nodes

def contact_header(rows,order,out):
    table={n:[0]*6 for n,*_ in rows}
    for n,start,end,hit,rc,key in rows:
        if key<0:continue
        # Repeated IDs share the first cue of the original PlayerHitAction2.
        for j in range(start-1,end):
            table[n][j]=(start-1)*4+key+1
    print(f'static const unsigned char contact_keys[{len(order)+1}][6]={{',file=out)
    for n,items in table.items():
        if any(items):print(f'[{order.index(n)+1}]={{'+','.join(map(str,items))+'},',file=out)
    print('};',file=out)

def emit(run):
    if run.parent!=root/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():raise ValueError(run)
    out=run/'hm_lens.h'
    csvfiles=(run/'view_tracks.csv',run/'view_curves.csv',run/'view_contacts.csv')
    sources=[here/'view_tracks.py',run/'plw_hammer_100.motlist.528',run/'assets/plc_wire_004.motlist.528',run/'ground.csv']
    sources.extend([here/'ground.py',run/'fsm.json',run/'hits.json'])
    outputs=(out,run/'hm_contact_view.h',*csvfiles)
    if (run/vibration).is_file():sources.append(run/vibration)
    if (run/vibration).is_file() and all(p.is_file() for p in outputs) and min(p.stat().st_mtime_ns for p in outputs)>=max(p.stat().st_mtime_ns for p in sources):return
    rows,keys=records(run)
    presets,contact,order=contact_data(run)
    with csvfiles[2].open('w',newline='',encoding='utf-8-sig') as f:
        csv.writer(f).writerows(['node first last hit_id rcol camera duration hz amplitude exponent'.split(),
                                  *[(*r,*presets[r[-1]]) if r[-1]>=0 else (*r,'','','','') for r in contact]])
    cols=('mot frame duration frequency x y z curve roll_span roll_hz degrees','mot frame lane curve duration near x y z')
    for path,header,data in zip(csvfiles[:2],cols,(rows,keys),strict=True):
        with path.open('w',newline='',encoding='utf-8-sig') as f:
            csv.writer(f).writerows([header.split(),*data])
    with out.open('w',encoding='ascii') as f:
        print('static const struct HammerViewKey view_keys[]={',file=f)
        for mid,frame,d,hz,x,y,z,curve,l,r,tilt in rows:
            print(f'{{{mid},{frame},{d}f,{hz}f,{x}f,{y}f,{z}f,{int(curve=="OutQuart")},{l}f,{r}f,{tilt}f}},',file=f)
        print('};\nstatic const struct HammerLensKey lens_keys[]={',file=f)
        for mid,frame,lane,curve,span,near,x,y,z in keys:
            print(f'{{{mid},{frame},{lane},{curve},{span:.6f}f,{near:.6f}f,{x:.6f}f,{y:.6f}f,{z:.6f}f}},',file=f)
        print('};',file=f)
    with (run/'hm_contact_view.h').open('w',encoding='ascii') as f:
        print('static const struct HammerViewKey contact_pulses[]={',file=f)
        for key,(span,hz,amplitude,curve) in enumerate(presets):
            print(f'{{0,{key},{span:.6f}f,{hz:.6f}f,0.f,{amplitude:.6f}f,0.f,{1 if curve==4 else 2},0.f,0.f,0.f}},',file=f)
        print('};',file=f)
        contact_header(contact,order,f)

if __name__=='__main__':emit(Path(sys.argv[1]).resolve())
