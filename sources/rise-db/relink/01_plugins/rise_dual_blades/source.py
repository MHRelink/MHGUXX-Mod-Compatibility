"""Read the user's local Sunbreak Switch overlays. Only derived route tables are kept."""
from pathlib import Path
import csv, json, struct, sys
from collections import Counter

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE.parent/'rise_switch_axe'), str(ROOT/'06_tools')]
import source_sa as s
sys.path.insert(0, str(HERE.parent/'hbg_mobile_repair/rise_audio_source_20261115'))
from inspect_rise_fsm import parse_rsz

FSM = 'dualblades.motfsm2.43'
BODY = 'plw_dualblades_100.motlist.528'
DAMAGE = 'plc_damage_001.motlist.528'
COL = 'dualblades.rcol.20'
USER = 'playeruserdatadualblades.user.2'
FILES = ['player/fsm/dualblades/'+FSM, 'player/fsm/dualblades/dualbladeslower.motfsm2.43',
    'player/hit/'+COL, 'player/userdata/'+USER,'player/mot/plw_dualblades_bank.motbank.3','player/mot/'+BODY,
    'player/prefab/playerdualblades.pfb.17', 'player/userdata/playeruserdatawireskillsubtractgage.user.2']
SHELL='dualblades_shell_collider.rcol.20'
FILES+=['player/mot/'+DAMAGE,'player/mot/plc_common_tree_50.motlist.528']
FILES+=['player/shell/dualblades/shell/collision/'+SHELL,'player/userdata/playeruserdataquestcommon.user.2']
FILES+=[f'player/shell/dualblades/shell/dualbladesshell00{i}/user_data/{kind}/dualbladesshell00{i}_{kind}.user.2'
        for i in range(3) for kind in ('hit','move')]

def checked(run):
    run = Path(run).resolve()
    if run.parent != ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():
        raise ValueError('Use an isolated 00_env/work.ps1 run')
    return run

def unpack(run):
    paths = s.extract(run,FILES)
    if not any(x.endswith('/'+FSM) and pak.endswith('patch_015.pak') and i==237 and n==2327800 for x,pak,i,n in paths):
        raise ValueError('Review the Sunbreak overlay before mapping nodes')
    (run/'sources.json').write_text(json.dumps(paths))
    return paths

def actions(run):
    raw=(run/FSM).read_bytes()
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
    assert len(data)==4602 and data[4190][0]=='root.atk_kijin.AtkXA.main',data[4190][0]
    return data

def hitdata(run):
    raw=(run/COL).read_bytes()
    groups,_,req=struct.unpack_from('<3Q',raw,48)
    count=struct.unpack_from('<I',raw,16)[0]
    hits=s.collisions(run,COL)
    assert count==len(hits)==161
    def text(o):return raw[o:o+128].decode('utf-16le',errors='ignore').split(chr(0))[0]
    shapes={}
    for j,h in enumerate(hits):
        hid,g,pos,_,p=struct.unpack_from('<4IQ',raw,req+j*48)
        h.update(id=hid,group=g,position=pos,name=text(p))
        if g in shapes:continue
        c,_,offset=struct.unpack_from('<IIQ',raw,groups+g*80+32)
        shapes[g]=[]
        for off in range(offset,offset+c*160,160):
            bone,other=struct.unpack_from('<QQ',raw,off+48)
            kind=struct.unpack_from('<I',raw,off+72)[0]
            x,y,z,_,u,v,w,_,radius=struct.unpack_from('<9f',raw,off+80)
            assert kind in (3,4) and text(bone)==text(other),(g,text(bone),text(other),kind)
            shapes[g].append([text(bone),kind,*[round(v*100,4) for v in (x,y,z,u,v,w,radius)]])
    assert len({h['id'] for h in hits})==count
    return hits,shapes

def emit(run):
    data=actions(run)
    hits,shapes=hitdata(run)
    raw=(run/USER).read_bytes()
    parsed,_=parse_rsz(raw,raw.index(b'RSZ\0'))
    params=[row['fields'] for row in parsed if row.get('fields')]
    assert abs(params[-1]['_RasenzanSuccessPhysicalMeatAdjustRate']-.45)<.001
    for name,value in [('fsm',data),('hits',hits),('shapes',shapes),('params',params)]:
        (run/(name+'.json')).write_text(json.dumps(value,default=str,separators=(',',':')))
    print('FSM',len(data),'hits',len(hits),'geometry',len(shapes))

if __name__=='__main__':
    d=checked(sys.argv[1])
    if '--cached' not in sys.argv:print(unpack(d))
    emit(d)
