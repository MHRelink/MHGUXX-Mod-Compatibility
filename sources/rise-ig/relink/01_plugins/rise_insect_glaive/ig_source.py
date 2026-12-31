"""Sunbreak IG. Read the local Switch overlays in patch order, never the trial save.
The MOTFSM2 object decoder follows the local dual blades converter, including Switch CRC.
"""
from pathlib import Path
import csv, json, struct, sys
from collections import Counter

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE.parent/'rise_switch_axe'), str(ROOT/'06_tools')]
import source_sa as s
sys.path.insert(0, str(HERE.parent/'hbg_mobile_repair/rise_audio_source_20261115'))
from inspect_rise_fsm import parse_rsz

FSM = 'insectglaive.motfsm2.43'
BODY = 'plw_insectglaive_100.motlist.528'
COL = 'insectglaive.rcol.20'
USER = 'playeruserdatainsectglaive.user.2'
BANK = 'plw_insectglaive_bank.motbank.3'
FILES = ['player/fsm/insectglaive/'+FSM,'player/fsm/insectglaive/insectglaivelower.motfsm2.43',
         'player/hit/'+COL,'player/userdata/'+USER,'player/mot/'+BODY,'player/mot/'+BANK,
         'player/prefab/playerinsectglaive.pfb.17',
         'player/userdata/playeruserdatawireskillsubtractgage.user.2',
         'player/userdata/playeruserdataquestcommon.user.2']
def checked(run):
    run = Path(run).resolve()
    if run.parent != ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():
        raise ValueError('Use an isolated 00_env/work.ps1 run')
    return run

def unpack(run):
    paths = s.extract(run,FILES)
    if not any(x.endswith('/'+FSM) and pak.endswith('patch_015.pak') and i==196 for x,pak,i,n in paths):
        raise ValueError('Review the Sunbreak overlay before mapping nodes')
    (run/'sources.json').write_text(json.dumps(paths))
    return paths

def actions(run,filename=FSM):
    raw=(run/filename).read_bytes()
    doc=s.MotfsmFile()
    doc.set_rsz_type_info_path(s.REASY/'source/resources/data/dumps/rszmhrise.json')
    doc.read(raw)
    doc.type_registry.get_type_info(0x320b4a45)['crc']='15902356'
    g=s.MotfsmGraph(doc)
    start,at=struct.unpack_from('<QQ',raw,24)
    count,size=struct.unpack_from('<II',raw,48)
    if at+36*size!=len(raw):raise ValueError('transition table')
    maps=dict(struct.iter_unpack('<Ii',raw[start:start+8*count]))
    def obj(a):
        if not a:return ['',{}]
        kind=a.class_name.split('.')[-1].replace('PlayerFsm2Action','').replace('PlayerFsm2Condition','')
        if not kind:kind='Setup'
        return [kind,{f.name:([getattr(x,'value',x) for x in f.data.values] if f.is_array else f.value)
                      for f in a.fields if f.name not in ('v1_GUID','v0_ID','v1_ID','v0_Enabled')}]
    data=[]
    for i,n in enumerate(g.nodes):
        acts=[]
        for ref in n.actions:
            a=doc.references.action(ref.id_hash,ref.ex_id)
            if a and not any(f.name=='v0_Enabled' and not f.value for f in a.fields):
                acts.append(obj(a))
        edges=[]
        for e in g.outgoing[i]:
            if e.error:raise ValueError((i,e))
            if e.kind=='child':continue
            t=None
            if e.kind=='state':
                st=n.states[e.position]
                refs=st.mStates.values
                if st.TransitionMaps in maps:
                    _,flags,end,entry,blend=struct.unpack_from('<IIfff',raw,at+36*maps[st.TransitionMaps])
                    t=[end,entry,blend,flags]
            elif e.kind=='start':
                refs=n.transitions[e.position].mStartTransitionEvent.values
            else:refs=[]
            events=[obj(doc.references.object_instance('transition_events',x)) for x in refs]
            edges.append([e.target,e.kind,*obj(doc.references.object_instance('conditions',e.condition)),t,events])
        data.append([g.path(i),acts,edges])
    return data

def collisions(run,filename=COL):
    b=(run/filename).read_bytes()
    groups,_,req=struct.unpack_from('<3Q',b,48)
    count=struct.unpack_from('<I',b,16)[0]
    hits=s.collisions(run,filename)
    assert count==len(hits),(count,len(hits))
    def text(o):return b[o:o+256].decode('utf-16le',errors='ignore').split(chr(0))[0]
    shapes={}
    for j,h in enumerate(hits):
        hid,g,pos,_,p=struct.unpack_from('<4IQ',b,req+j*48)
        h.update(id=hid,group=g,position=pos,name=text(p))
        if g in shapes:continue
        c,_,offset=struct.unpack_from('<IIQ',b,groups+g*80+32)
        shapes[g]=[]
        for off in range(offset,offset+c*160,160):
            bone,other=struct.unpack_from('<QQ',b,off+48)
            kind=struct.unpack_from('<I',b,off+72)[0]
            x,y,z,r,u,v,w,_,radius=struct.unpack_from('<9f',b,off+80)
            if kind==1:
                # Sphere radius occupies center.w. There is no second endpoint.
                radius=r
                u,v,w=x,y,z
            if kind not in (1,4) or radius<=0:raise ValueError((g,kind,radius))
            shapes[g].append([text(bone),text(other),kind,*[round(v*100,4) for v in (x,y,z,u,v,w,radius)]])
    assert len({h['id'] for h in hits})==count
    return hits,shapes

def emit(run):
    data=actions(run)
    hits,shapes=collisions(run)
    b=(run/USER).read_bytes()
    parsed,_=parse_rsz(b,b.index(b'RSZ\0'))
    params=[row['fields'] for row in parsed if row.get('fields')]
    for name,value in [('fsm',data),('hits',hits),('shapes',shapes),('params',params)]:
        (run/(name+'.json')).write_text(json.dumps(value,default=str,separators=(',',':')),encoding='utf-8')
    print('FSM',len(data),'hits',len(hits),'geometry',len(shapes))
if __name__=='__main__':
    d=checked(sys.argv[1])
    if '--cached' not in sys.argv:print(unpack(d))
    emit(d)
