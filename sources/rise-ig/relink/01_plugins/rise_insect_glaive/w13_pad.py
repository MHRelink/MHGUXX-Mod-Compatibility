"""Emit only enabled W13 vibration actions from the user's Switch data."""
import csv
import json
import sys
from pathlib import Path
from ig_source import checked, HERE,ROOT,parse_rsz

patterns={7:'d02_thump2',10:'p10_simpledamped4',18:'b03_bu3'}
def insect_track(run):
    # These two fields are RSZ object references, not indices into
    # vibrationlistdata. The unused Wire Escape entry is null.
    raw=(run/'playeruserdataig_insect.user.2').read_bytes()
    objects,_=parse_rsz(raw,raw.index(b'RSZ\0'))
    data=objects[-1]['fields']
    ref=data['_InsectThrowVibrationData']
    if data['_WireEscapeVibrationData'] or not 0<ref<len(objects):
        raise ValueError('Review kinsect vibration references')
    row=objects[ref]
    if row['type']!='snow.player.VibrationSetting' or row['fields']!={'_CameraType':-1,'_PadType':18}:
        raise ValueError(('Review kinsect hit vibration',row))
    graph=json.loads((run/'insect_fsm.json').read_text(encoding='utf8'))
    if graph[14][0]!='root.InsectThrowAttack' or dict(graph[14][1])['IG_InsectInsectThrowUpdateHitID']['_workId']!=1:
        raise ValueError('Review kinsect throw hit work')
    return row['fields']['_PadType']
def tracks(run):
    fsm=json.loads((run/'fsm.json').read_text(encoding='utf8'))
    import re
    selected={int(a) for a in re.findall(r'\[(\d+)\]=\d+', (run/'routes.h').read_text().split('move_index[4363]=',1)[1].split('};',1)[0])}
    with (run/'attack_windows.csv').open(encoding='utf-8-sig') as f:windows=list(csv.DictReader(f))
    rows=[]
    for n in sorted(selected):
        for key,v in fsm[n][1]:
            if key=='VibrationPad':
                frame=v['_Frame']
                if int(frame)!=frame:raise ValueError((n,frame))
                rows.append((n,255,int(frame),v['_PadType']))
            if key=='PlayerHitAction2' and v.get('_PadType',255)!=255:
                req=v['_hitIndex']
                live=[r for r in windows if int(r['node'])==n and int(r['request'])==req]
                if not live or any(int(r['work'])!=v['_workId'] for r in live):
                    raise ValueError(('haptic order',n,req,live))
                rows.append((n,req,0,v['_PadType']))
    want=[(4066,57,0,7),(4105,255,20,10),(4134,255,0,10),(4137,19,0,7),
          (4152,14,0,7),(4154,35,0,7),(4221,255,0,10),(4222,255,0,10)]
    if rows!=want:raise ValueError(('review W13 enabled pad tracks',rows))
    return rows

def emit(run):
    rows=tracks(run)
    insect=insect_track(run)
    sys.path[:0]=[str(HERE.parent/'rise_charge_blade'),str(ROOT/'06_tools')]
    from build_rumble import write_rumble_data
    wave=run/'ig_pad.h'
    table=run/'ig_pad.csv'
    if wave.exists() or table.exists():raise FileExistsError(wave)
    write_rumble_data(wave,{i:('ig_'+str(i),p)for i,p in patterns.items()})
    with wave.open('a',encoding='ascii')as out:
        print('static const Word *const ig_waves[]={',file=out)
        for i in patterns:print(f'    [{i}]=rumble_ig_{i},',file=out)
        print('};\nstatic const struct IgPadCue ig_pad_keys[]={',file=out)
        for row in rows:print('    {'+','.join(map(str,row))+'},',file=out)
        print('};',file=out)
        print(f'enum {{ IG_PAD_INSECT_THROW={insect} }};',file=out)
    with table.open('x',encoding='utf-8-sig',newline='')as f:
        csv.writer(f).writerows([('node','request','frame','type','pattern'),
                          *((n,req if req!=255 else '',f,t,patterns[t])for n,req,f,t in rows),
                          ('ig_insect.14','50-81','first contact',insect,patterns[insect])])
    print('W13 haptics',len(rows),'enabled actions, one kinsect setting,',len(patterns),'waveforms')
if __name__=='__main__':emit(checked(sys.argv[1]))
