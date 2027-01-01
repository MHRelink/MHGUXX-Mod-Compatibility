"""Take a reproducible snapshot of the local Switch Horn mechanics. No sound banks."""
from pathlib import Path
import json, struct, sys

# Load the native extension before REasy prepends its bundled Windows modules.
if sys.platform.startswith('linux'):
    import mmh3

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(HERE.parent/'rise_switch_axe'),str(HERE.parent/'hbg_mobile_repair/rise_audio_source_20261115')]
import source_sa as sa
from inspect_rise_fsm import parse_rsz, META

def task(arg):
    d=Path(arg).resolve()
    if d.parent!=ROOT/'02_build/latest/runs' or not (d/'.mhgu-task').is_file(): raise ValueError(d)
    return d

def write(d,name,x):
    (d/name).write_text(json.dumps(x,default=str,ensure_ascii=False,separators=(',',':')),encoding='utf-8')

def capture(d):
    files=['player/fsm/horn/horn.motfsm2.43','player/hit/horn.rcol.20','player/mot/plw_horn_100.motlist.528',
           'player/mot/plw_horn_bank.motbank.3','player/mot/wpg_horn_main_00_bank.motbank.3',
           'player/mot/plw_horn_tree_51.motlist.528','player/mot/plc_wire_004.motlist.528',
           'player/mot/plc_field_000.motlist.528','player/mot/plc_damage_001.motlist.528',
           'player/mot/plc_common_tree_50.motlist.528',
           'player/mot/wpg_horn_main_00_unique_001.motlist.528',
           'player/userdata/playeruserdatahorn.user.2','player/userdata/playeruserdataquestcommon.user.2',
           'player/userdata/playeruserdataskillparameter.user.2',
           'player/userdata/playeruserdatawireskillsubtractgage.user.2',
           'player/shell/horn/shell/collision/horn_shell_collider.rcol.20','data/define/player/weapon/horn/hornbasedata.user.2']
    names=ROOT/'.tools/re-engine/REE.PAK.Tool/Projects/MHR_NSW_Release.list'
    for p in names.read_text(encoding='utf-8-sig').splitlines():
        if p.startswith('natives/nsw/player/shell/horn/shell/hornshell') and ('/move/' in p or '/hit/' in p):
            files.append(p[len('natives/nsw/'):])
    rows=sa.extract(d,files)
    write(d,'assets.json',rows)
    print('Switch sources',len(rows),rows[:4],flush=True)

def obj(a):
    if not a:return ['',{}]
    key=a.class_name.split('.')[-1].replace('PlayerFsm2Action','').replace('PlayerFsm2Condition','')
    fields={f.name:f.value for f in a.fields if f.name not in ('v0_ID','v1_ID','v0_Enabled','v1_GUID')}
    if any(f.name=='v0_Enabled' and not f.value for f in a.fields):key='off.'+key
    return [key,fields]

def snapshot(d):
    doc=sa.MotfsmFile()
    doc.set_rsz_type_info_path(sa.REASY/'source/resources/data/dumps/rszmhrise.json')
    doc.read((d/'horn.motfsm2.43').read_bytes())
    doc.type_registry.get_type_info(0x320b4a45)['crc']='15902356'
    g=sa.MotfsmGraph(doc)
    raw=doc.source
    start,at=struct.unpack_from('<QQ',raw,24)
    count,size=struct.unpack_from('<II',raw,48)
    if at+36*size!=len(raw):raise ValueError('transition layout')
    maps=dict(struct.iter_unpack('<Ii',raw[start:start+8*count]))
    rows={}
    for i,n in enumerate(g.nodes):
        actions=[obj(doc.references.action(r.id_hash,r.ex_id)) for r in n.actions]
        edges=[]
        for e in g.outgoing[i]:
            if e.error:raise ValueError(e)
            times=[]
            if e.kind=='state':
                key=n.states[e.position].TransitionMaps
                if key in maps:
                    _,flags,end,entry,blend=struct.unpack_from('<IIfff',raw,at+36*maps[key])
                    times=[end,entry,blend,flags]
                ev=n.states[e.position].mStates.values
            elif e.kind=='start':ev=n.transitions[e.position].mStartTransitionEvent.values
            else:ev=[]
            edges.append([e.target,e.kind,*obj(doc.references.object_instance('conditions',e.condition)),times,
                         [obj(doc.references.object_instance('transition_events',j)) for j in ev]])
        rows[i]=[g.path(i),actions,edges,g.parents[i]]
    write(d,'fsm.json',rows)
    print('FSM',len(rows),len(g.edges))
    for name,file in [('hits','horn.rcol.20'),('waves','horn_shell_collider.rcol.20')]:
        write(d,name+'.json',sa.collisions(d,file))
    users(d)

def users(d):
    # A Float4 is packed like Vec4 but retains the schema's own alignment.
    schemas={k:dict(v,fields=[dict(f,type='Vec4') if f['type']=='Float4' else f
                               for f in v['fields']]) for k,v in META.items()}
    user={}
    for path,*_ in read(d,'assets'):
        p=d/Path(path).name
        if not p.name.endswith('.user.2'):continue
        blob=p.read_bytes()
        rows=parse_rsz(blob,blob.index(b'RSZ\0'),schemas=schemas)[0]
        if p.name=='playeruserdataquestcommon.user.2':
            slots=rows[-1]['fields']['_EscapeMutekiTimer']
            assert all(rows[j]['type'].endswith('.EscapeMutekiTimerData') for j in slots)
            user['escape_timers']=[rows[j]['fields']['_MutekiTimer'] for j in slots]
            user['melody_seconds']=rows[-1]['fields']['_HornMusicTimeTbl']
        elif p.name=='playeruserdataskillparameter.user.2':
            settings,=[r['fields']for r in rows if r.get('type')=='snow.player.HyakuryuSkillParameter']
            normal=rows[settings['_HyakuryuSkill_237_NoSkill']]
            assert normal['type']=='snow.player.HyakuryuSkill_237'
            user['performance_range']=normal['fields']
        else:user[p.name.split('.')[0]]=[(x.get('type'),x.get('fields')) for x in rows if x.get('fields')]
    write(d,'user.json',user)

def read(d,key):
    return json.loads((d/(key+'.json')).read_text(encoding='utf8'))

if __name__=='__main__':
    run=task(sys.argv[1])
    if '--parse' not in sys.argv:capture(run)
    snapshot(run)
