"""Read the wall-contact action markers and their material switch.
Only the non-musical Wall Step event is selected. GU plays the ledge
sound itself. Terrain footsteps have separate triggers and are excluded.
"""
from pathlib import Path
import csv,struct
from source import sa
from timeline import fs
from stage_cb_ground_audio import (DUMP,SHARED_MATERIALS,SWITCH_TABLE,material_switches,
                                   terrain_branches,wwise_name_hash,playable_nodes,read_dump)
WALL_SWITCH = "attribute_type_pl_wall"  # Shared stage_cb_wall_audio selector
from feedback_sounds import SLIDE_MATERIAL_WEL,WALL_STEP_EVENT
from wall_source import PHASE

def keys(d):
    p=d/Path(SLIDE_MATERIAL_WEL).name
    if not p.exists():sa.extract(d,[SLIDE_MATERIAL_WEL])
    blob=p.read_bytes()
    if (len(blob)-516)%62:raise ValueError('WEL version')
    triggers={struct.unpack_from('<I',blob,i)[0] for i in range(516,len(blob),62)
              if struct.unpack_from('<I',blob,i+4)[0]==WALL_STEP_EVENT}
    with (d/'wall.csv').open(encoding='utf-8-sig') as f:
        phases={int(r['node']):int(r['mot']) for r in csv.DictReader(f)}
    if set(phases)!=set(PHASE):raise ValueError('wall phases')
    selected=[]
    with (d/'events.csv').open(encoding='utf-8-sig') as f:
        for r in csv.DictReader(f):
            mid,frame=int(r['mot']),float(r['frame'])
            if mid not in phases.values() or r['field']!='_TriggerId' or int(r['trigger']) not in triggers:continue
            if int(frame)!=frame or r['track'] not in ('SoundTriggerTracks','SoundCullingTriggerTracks'):
                raise ValueError(r)
            selected.append((mid,int(frame)))
    selected.sort()
    if len(selected)!=14 or len(set(selected))!=14 or selected[:3]!=[(1029,3),(1030,3),(1039,14)]:
        raise ValueError(('wall markers',selected))
    with (d/'clips.csv').open(encoding='utf-8-sig')as f:
        length={int(r['mot']):int(r['frames'])for r in csv.DictReader(f)}
    # plc_Wire_004_121 ends at F66. Its second WEL key is outside
    # that animation and does not follow the F113 entry into MOT76.
    late=[pair for pair in selected if pair[1]>=length[pair[0]]]
    if late!=[(1121,79)] or length[1121]!=67:raise ValueError(('wall tail',late))
    return [pair for pair in selected if pair not in late]

def branches(work):
    switch=work/Path(SWITCH_TABLE).name
    if not switch.exists():switch.write_bytes(read_dump(DUMP,(SWITCH_TABLE,))[SWITCH_TABLE])
    names=material_switches(switch.read_bytes(),WALL_SWITCH)
    mapping={code:names[enum] for code,(_,enum) in SHARED_MATERIALS.items()}
    if set(mapping.values())!={'rock','ivy','rope','water'} or max(mapping)>=50:raise ValueError(mapping)
    files=['sound/wwise/pl_attribute.bnk.2.nsw','sound/wwise/init.bnk.2.nsw']+[
        f'sound/wwise/pl_attribute_{n}_media.bnk.2.nsw'for n in sorted(set(mapping.values()))]
    need=[f for f in files if not (work/Path(f).name).is_file()]
    if need:
        for name,blob in read_dump(DUMP,need).items():(work/Path(name).name).write_bytes(blob)
    graph=fs.graph(work,work,'pl_attribute')
    init=fs.graph(work,work,'init')
    choices=terrain_branches(graph,WALL_STEP_EVENT,wwise_name_hash(WALL_SWITCH))
    rows=[]
    for name in sorted(set(mapping.values())):
        branch,=choices[wwise_name_hash(name)]
        media=fs.bank_media((work/f'pl_attribute_{name}_media.bnk.2.nsw').read_bytes())
        for obj in playable_nodes(graph,branch):
            wem,=fs.fields(graph[obj],'sourceID')
            mix=fs.hierarchy(graph,init,obj)
            rows.append((name,wem,mix['pitch_cents'],mix['actor_db']+mix['bus_db']+mix['random_db_max'],media[wem]))
    if len(rows)!=19 or len({r[1] for r in rows})!=len(rows):raise ValueError('wall source change')
    return mapping,rows
