"""Read only action tracks and event identifiers for the selected Horn clips.
Do not load music, performance media or instrument banks here."""
import collections,csv,struct,sys
from pathlib import Path
from source import task,sa
import feedback_source as fs

REFERENCES={
    'horn':'sound/asset/pl/pl_wp/hrn/eventlist/pl_wp_hrn_com.wel.11',
    'extra':'sound/asset/pl/pl_wp/hrn/eventlist/pl_wp_hrn_epvsp.wel.11',
    'wire':'sound/asset/pl/pl_com/eventlist/pl_wire_action.wel.11',
}
SOURCES=('plw_horn_100','plc_wire_004','plc_field_000')
def refs(d):
    need=[p for p in REFERENCES.values() if not (d/Path(p).name).exists()]
    if need:print('event references',sa.extract(d,need))
    by={}
    for name,p in REFERENCES.items():
        data=(d/Path(p).name).read_bytes()
        if (len(data)-516)%62:raise ValueError(name)
        for j in range(516,len(data),62):
            key,event=struct.unpack_from('<II',data,j)
            by.setdefault(key,[]).append((name,(j-516)//62,event))
    return by

def events(d,by,used,view):
    for ix,stem in enumerate(SOURCES):
        p=d/(stem+'.motlist.528')
        doc=fs.codec.parse(p.read_bytes(),label=p.name)
        for slot in doc.slots:
            mid=slot.motion_id+1000*ix
            if mid not in used or not slot.payload:continue
            for seq in slot.payload.value.sequences:
                for tr in fs.nodes(seq.clip.root):
                    track=tr.name.split('.')[-1]
                    if track.startswith('PlayerMotionCameraTrack_'):view.add(mid,tr)
                    for prop in tr.properties:
                        if prop.name not in ('EffectId','_TriggerId','_StopTriggerId','_ActionType'):continue
                        for key in prop.keys:
                            if prop.name=='EffectId':
                                name,idx,event='effect',str(key.value),0
                            elif prop.name=='_ActionType':
                                name,idx,event='situation',key.value,0
                            else:
                                for name,idx,event in by.get(key.value,[('unmatched',-1,0)]):
                                    yield mid,key.frame,track,prop.name,name,idx,event,key.value
                                continue
                            yield mid,key.frame,track,prop.name,name,idx,event,key.value

def scan(d):
    with (d/'clips.csv').open(encoding='utf-8-sig') as f:
        used={int(c['mot']) for c in csv.DictReader(f)}
    from camera import Camera
    view=Camera()
    rows=sorted(events(d,refs(d),used,view),key=lambda v:v[:2])
    view.save(d)
    with (d/'events.csv').open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.writer(f);w.writerow('mot frame track field scope request event trigger'.split());w.writerows(rows)
    for scope,count in collections.Counter(r[4] for r in rows).items():
        print(scope,count,'keys',sorted({r[5] for r in rows if r[4]==scope},key=str)[:60])
    return rows

if __name__=='__main__':scan(task(sys.argv[1]))
