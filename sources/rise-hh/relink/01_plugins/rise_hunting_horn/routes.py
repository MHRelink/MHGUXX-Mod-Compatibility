"""Compile Horn motion and command data from the Switch overlay, not from GU action names."""
import csv, struct
from source import read,write,task,sys
import stairs,wall_source as walls,slope_source as slopes

GROUND=[231,232,233,234,235,238,247,279,280]
SWAP=[2926,2928,2929,2930,2931,2932,2933,2934,2937,2938]
FIELD=[443,486,488,501,505,653,654,655,656,657,658,662,811,812,1033,1049,1050,1054,1057,1058,
       1071,1084,1100,1101,1111,1113,1147,1149,1151,1152]
SIDE={3997:146,4251:147,4252:148}
GAIT_EXTRA=(6,7,140,141,16)
ARMED_DROP=(512,511,537,539,514,520,523,525,543,545,548,550,521,522,546,547)
FIELD_JUMP=(451,452,453,455,456,457)
DIVE=(2401,2407,2408,2409,2402)
# Bank 0, selected by W12's CommonTree50 and its own field graph.
# The first four loops use permanent IDs. Transitions are addressed
# via the three unused low-byte W12 cells next to the native sentinel.
TRAVEL_LOOPS=(2011,2038,2122,2029)
TRAVEL_MORE=(2005,2006,2007,2008,2009,2010,2023,2024,2025,2026,2027,2028,
             2014,2016,2030,2031,2039,2040,2041,2082,2083,2117,2012,2013,2022,2020)
EXTRA_FIELD=[5,33,34,160,161,1052,1063,1064,1065,1103,1105,1106,1108,1114,1150,1154,
             1883,1885,1887,1888,1891,1905,1906,1910,1911,1912,1914]
def select(g):
    out=GROUND+SWAP+FIELD
    for i in range(3973,4118):
        if i in (3992,4004,4025) or 4039<=i<=4051:continue
        if any(k=='PlayerPlayMotion2' for k,v in g[i][1]):out.append(i)
    return out+[4251,4252]+EXTRA_FIELD+list(ARMED_DROP)+list(FIELD_JUMP+DIVE)+[449]+list(stairs.NODES+walls.KICK+slopes.NODES)

def get_rows(d):
    g={int(k):v for k,v in read(d,'fsm').items()}
    # The Bank 51 blend tree uses three alternatives of equal length.
    tree=(d/'plw_horn_tree_51.motlist.528').read_bytes()
    assert [struct.unpack_from('<I',tree,q)[0] for q in (672,720,768)]==[146,147,148]
    assert g[3997][1][1][1]['v3_BankID']==51
    for i in (4251,4252):g[i]=g[3997]
    walls.inherit(g)
    return g

def mot(g,i):
    if i in SIDE:return SIDE[i]
    if i in (231,232,247):return {231:1,232:4,247:5}[i]
    motion,=[v for k,v in g[i][1] if k=='PlayerPlayMotion2']
    bank=motion['v3_BankID']
    assert bank in (0,4,100)
    return motion['v4_MotionID']+{100:0,4:1000,0:2000}[bank]

def clip_set(d):
    g=get_rows(d)
    fixed=[1,2,3,9,4,5,8,137,138,139,71,72,73,74,75,76,77,78,79]
    assert tuple(mot(g,j) for j in (1873,1872,1877,1879,1874))==GAIT_EXTRA
    return list(dict.fromkeys(fixed+[mot(g,i) for i in select(g) if i not in FIELD_JUMP+DIVE+(449,)+stairs.NODES+walls.KICK+slopes.NODES]+
                              list(GAIT_EXTRA)+[mot(g,i) for i in FIELD_JUMP+DIVE]))+list(TRAVEL_LOOPS+TRAVEL_MORE)+[
                              mot(g,449),*stairs.EXTRA,*walls.MIDS,*slopes.MIDS]

def motion_cut(t,last=None):
    # MotionFsm2TransitionData.EndType is the low nibble. A stale
    # exitFrame can remain in an EndOfMotion record (1888, 1910).
    mode=t[3]&15
    if mode==1:return 0
    if mode==2:return int(t[0])
    if mode==3 and last is not None and last>t[0]:return int(last-t[0])
    raise ValueError(('unsupported W12 motion exit',t,last))

def field_limits(g,ends):
    motion={1821:(50,3),1822:(50,4),1825:(50,1),1826:(50,2),1840:(0,29),1841:(50,6),
            2405:(50,7),2406:(0,122),1847:(0,117),2590:(0,14),1856:(0,39),1857:(0,40),
            1853:(0,31),1854:(0,30),1829:(0,41),1837:(0,16),1842:(0,82),1843:(0,83),
            1827:(0,22),1828:(0,20)}
    assert [(j,k) for j,typ,k,*_ in g[1855][2] if typ=='start']==[
        (2591,'QuestBaseIsBubbleDaruma'),(2590,'')]
    for i,bm in motion.items():
        assert bm in [(v['v3_BankID'],v['v4_MotionID']) for k,v in g[i][1]
                      if k in ('PlayerPlayMotion2','PlayerPlayMotion2OverrideTransition')]
    for i,action in ((1844,'ChangeDashSpeed'),(1847,'SubStaminaDash'),
                     (2405,'SubStaminaDashByEnemy'),(2406,'SubStaminaDashEscape')):
        assert action in [k for k,_ in g[i][1]]
    gates=[]
    for i,to in ((1825,1841),(1826,1841),(1821,1840),(1822,1840),(1837,1841),
                 (1827,1841),(1828,1844)):
        times,=[t for j,kind,k,v,t,*_ in g[i][2] if j==to and k=='Fsm2ConditionMotionEnd']
        gates.append('{%d,%d,%d}'%tuple(times[:3]))
    def step(src,dst):
        (meta,time),=[(v,t) for j,typ,k,v,t,*_ in g[src][2]
                      if typ=='state' and j==dst and k=='PlayerFsm2Command']
        assert not meta['EndFrame'] and not time[0] and not time[1]
        assert meta['CmdType']==(24 if dst==5 else 2)
        return tuple(int(x) for x in (meta['StartFrame'],meta['PreFrame'],time[2]))
    assert step(1825,1830)==step(1826,1830)==step(1835,1830)
    assert step(1837,1830)==step(1829,1830)
    for cmd in (1830,5):assert step(1827,cmd)==step(1828,cmd)==step(1829,cmd)
    commands=[step(i,j)for i,j in ((1825,1830),(1837,1830),(1837,5),(1829,5))]
    table='static const struct { unsigned end,entry,blend; } field_starts[]={' + ','.join(gates)+'};'
    routes=[]
    for i in (5,33,34,1883,1885,1887,1888,1891,1905,1906,1910,1911,1912,1914,2402,2926,2934)+stairs.SHEATHED:
        for j,kind,k,v,t,*_ in g[i][2]:
            if j not in (67,68,1827,1828,1841,1844):continue
            assert kind=='state' and k in ('Stick','Fsm2ConditionMotionEnd')
            assert k!='Stick' or v['_CkEndFrame']==999.
            cut=motion_cut(t,ends.get(mot(g,i))) if k=='Fsm2ConditionMotionEnd' else 0
            routes.append((i,j,v.get('CmdType',0),int(v.get('CkFrame',0)),cut,*map(int,t[1:3])))
    assert len(routes)==32
    return '\n'.join([table,
        'static const struct {unsigned begin,pre,mix;} pace_edges[]={' + ','.join(map(ints,commands))+'};',
        'static const struct PaceRoute {unsigned short from,to;unsigned char key,begin,cut,entry,mix;} pace_routes[]={'+
        ','.join(map(ints,routes))+'};'])

def dive_limits(g):
    assert [mot(g,i) for i in DIVE]==[2123,2124,2125,2124,2126]
    assert [(j,k) for j,kind,k,*_ in g[2403][2] if kind=='start']==[
        (2409,'BaseIsPlEquipSkill096'),(2407,'')]
    assert [(i,j) for i in (2405,2406) for j,_,k,v,*_ in g[i][2]
            if k=='PlayerFsm2Command' and v['CmdType']==24]==[(2405,5),(2406,94)]
    assert g[94][2][-1][:2]==[2401,'start'] and g[2401][2][0][0]==2403
    assert all(g[k][2][0][0]==2408 for k in (2407,2409))
    run,roll,end=g[2402][2]
    assert run[0]==1844 and run[2]=='Stick' and run[3]['CmdType']==1
    assert roll[0]==5 and roll[3]['CmdType']==24 and end[0]==1841
    return 'enum { DIVE_DASH=%d, DIVE_ROLL=%d, DIVE_PRE=%d };'%(
        run[3]['CkFrame'],roll[3]['StartFrame'],roll[3]['PreFrame'])

def jump_limits(g):
    def gate(i):
        clock,=[v for k,v in g[i][1] if k=='CountJumpTimer']
        return clock['_MiddleStartTime'],clock['_LargeStartTime']
    assert gate(512)==gate(537)==(60,60)
    assert gate(451)==gate(452)==gate(455)==(62,100)
    assert gate(161)==(60,120)
    for src,stop,run in ((515,514,520),(524,523,525),(544,545,543),(549,550,548)):
        assert [(j,v.get('CmdType')) for j,k,c,v,t,_ in g[src][2] if k=='state']==[(run,2),(stop,None)]
    for start in (511,512,537,539):
        options={v['CmdType']:j for j,kind,k,v,*_ in g[start][2]
                 if kind=='state' and v.get('CmdType') in (1,2,4)}
        assert options==({4:517,2:518,1:519} if start<537 else {4:540,1:541,2:542})
        for key,dst in options.items():
            assert [j for j,kind,*_ in g[dst][2] if kind=='state']==[{1:4097,2:4070,4:4098}[key]]
    return 'enum { ARMED_HEAVY=%d, FIELD_JUMP_MEDIUM=%d, FIELD_JUMP_HEAVY=%d };'%(gate(512)[1],*gate(451))

def ints(vals):
    return '{'+','.join(str(int(x)) for x in vals)+'}'

def numbers(vals):
    return '{'+','.join('%.6ff'%v for v in vals)+'}'

def launch_values(i,accel):
    assert accel['_ApplyFrame']==0 and accel['_CoordType']==(2 if i==537 else 0)
    if i in (663,4031,4034,4070):
        assert accel['_type']==(2 if i==663 else 1)
        assert accel['Accel'][0]==accel['AccelResist'][0]==accel['AccelResist'][2]==0
    return numbers(x*100 for x in (accel['Accel'][1],accel['Accel'][2],accel['AccelResist'][1]))

def run_transitions(g,ids):
    # Only drawn Horn actions. The sheathed wire/field graphs have their
    # own button checks and landing choices.
    gates=[]
    for i in ids:
        if mot(g,i)>=1000 or i==231:continue
        for j,kind,typ,val,t,ev in g[i][2]:
            if kind!='state' or typ!='Stick' or val.get('CmdType')!=3:continue
            assert j in (247,279,782,1870,1882),(i,j)
            gates.append((i,j,val['CkFrame'],val['_CkEndFrame'],*t[1:3]))
    assert [x for x in gates if x[0]==235]==[(235,279,40,46,0,0),(235,247,60,999,0,0)]
    assert {row[0] for row in gates}=={233,234,235,238,449,2928,2929,2930,2931,2937,2938,3982,4005,4030}
    assert [row for row in gates if row[0]==449]==[(449,247,90,999,0,4)]
    starts=[]
    for i in (1869,1875):
        stage,=[e[4][:3] for e in g[i][2] if e[:3]==[782,'state','Fsm2ConditionMotionEnd']]
        starts.append((mot(g,i),*stage))
    assert starts==[(5,36,12,20),(139,36,18,20)]
    for i in (1873,1872,1877,1879):
        stage,=[(v['CkFrame'],t[1],t[2]) for j,k,cond,v,t,*_ in g[i][2]
                if j==782 and k=='state' and cond=='Stick' and v.get('CmdType')==3]
        starts.append((mot(g,i),*stage))
    assert starts[2:]==[(6,49,0,0),(7,49,25,0),(140,42,0,0),(141,42,24,0)]
    return ['static const struct RunGate run_gates[]={'+','.join(map(ints,gates))+'};',
            'static const struct RunStart run_start[]={'+','.join(map(ints,starts))+'};']

def sight(d,filename):
    raw=(d/filename).read_bytes()
    groups,_,requests=struct.unpack_from('<3Q',raw,48)
    size,=struct.unpack_from('<I',raw,16)
    answers=[]
    for i in range(size):
        ident,group,slot,_=struct.unpack_from('<4I',raw,requests+i*48)
        count,_,ptr=struct.unpack_from('<IIQ',raw,groups+group*80+32)
        assert count==1 and ident==i
        kind=struct.unpack_from('<I',raw,ptr+72)[0]
        assert kind in (1,4)
        data=struct.unpack_from('<9f' if kind==4 else '<4f',raw,ptr+80)
        answers.append((group,slot,kind,[round(x*100,4) for x in data]))
    return answers

def attack(d,rows,waves=False):
    locations=sight(d,'horn_shell_collider.rcol.20' if waves else 'horn.rcol.20')
    assert len(locations)==len(rows)==(17 if waves else 40)
    output=[]
    for i,v in enumerate(rows):
        group,slot,kind,xyz=locations[i]
        vals=[v[k] for k in ('_HitStartDelay','_HitEndDelay','_BaseDamage','_BasePiyoValue','_BaseStaminaDamage',
                              '_SpecialPoint','_HitStopTime')]
        vals.extend(round(100*v[k]) for k in ('_SubRate','_DebuffRate','_PartsBreakRate'))
        vals.extend([group,xyz[-1],v['_PlayerAttackAttr']])
        assert v['_ReduceSharpnessRate'] in (0,1)
        vals.extend([v['_ReduceSharpnessRate'],v['_SharpnessType']])
        output.append(ints(vals))
    return '{'+',\n'.join(output)+'}'

SHELL_NAMES=['musics','musics_side','musicb','musicb2','musicb3','musicb4','strikemusic','beatmusic','revolt',
             'atkstrike','quakestrike','speaker','speakerattack','hornimpactpulls','blast_speaker_explode','soundbomb']
def build(d):
    g=get_rows(d)
    user=read(d,'user')
    hit=read(d,'hits')
    waves=read(d,'waves')
    assert user['soundbomb_hit'][0][1]['_hitDataIDList']==[7,11]
    assert waves[7]['_BaseDamage']==0 and waves[11]['_BaseDamage']==5
    assert [x[1]['_SubtractGauge'] for x in user['playeruserdatawireskillsubtractgage'][10:12]]==[2,1]
    ids=select(g)
    mids=clip_set(d)
    starts=[(j,k,v.get('_Type')) for j,typ,k,v,*_ in g[267][2] if typ=='start']
    assert starts==[(3978,'HornActionType',15),(3977,'',None)]
    assert [j for j,x in g.items() for k,v in x[1] if k=='HornSetActionType' and v['_SetType']==15]==[237]
    assert not any(j==237 and typ in ('state','start') for x in g.values() for j,typ,*_ in x[2])
    from horn_situations import collect
    tags,recoil=collect(d,g)
    assert mot(g,449)==404 and g[449][3]==237
    lines=['#pragma once','static const struct Strike weapon_hits[]='+attack(d,hit)+';',
           'static const struct Strike wave_hits[]='+attack(d,waves,True)+';']
    lines.extend(run_transitions(g,ids))
    lines.append('static const unsigned char can_recoil[]='+ints([0]+[int(i in recoil) for i in ids])+';')
    lines.append('static const unsigned char super_armor[]='+ints([0]+[int('SuperArmor' in tags[i]) for i in ids])+';')
    lines.append('static const unsigned char no_stamina_gain[]='+ints([0]+[int('NorecoverStamina' in tags[i]) for i in ids])+';')
    lines.append(jump_limits(g))
    lines.append(dive_limits(g))
    ends=stairs.endpoints(d)
    lines.append(field_limits(g,ends))
    stairs.write_gates(d,g,lines)
    slopes.write_gates(d,g,lines,mot)
    shells=[]
    for name in SHELL_NAMES:
        h=user[name+'_hit'][0][1]['_hitDataIDList'][0]
        param=user[name+'_move'][0][1]
        offset=numbers(x*100 for x in param['_posOfs'][:3])
        # 000/002 count animation ticks (2774104). 001/003/006/010/020/021
        # count DeltaTime / BaseFps (5d760a4..5d760b4). Convert once here.
        seconds=name in ('quakestrike','speaker','speakerattack','hornimpactpulls','blast_speaker_explode','soundbomb')
        shells.append('{%d,%.3ff,%s}'%(h,param['_lifeTime']*(60 if seconds else 1),offset))
    lines.append('static const struct Emitter emitters[]={'+',\n'.join(shells)+'};')
    params=user['playeruserdatahorn'][0][1]
    # Switch 16.0.1 Horn.setMusicPowupDataRevolt calls
    # PlayerQuestBase.setMusicPowupData with w2 = 0x19 at 0x595aa70.
    songs=user['melody_seconds']
    if len(songs)!=28 or songs[25]!=20:raise ValueError('Revolt timer changed')
    lines.append('enum { INFERNAL_DURATION=%d };'%(60*songs[25]))
    # Horn 0x5954054 / 0x5956d88 / 0x5957e00 read +0x14 (ordinary).
    # 0x5958f44 / 0x595ab14 read +0x10 (big and Infernal). Each checks
    # horizontal distance and the same strict 25-unit vertical gap.
    reach=user['performance_range']
    assert (reach['_Performance'],reach['_BigPerformance'])==(20,50)
    lines.append('enum { BEAD_RANGE=%d, BEAD_BIG_RANGE=%d, BEAD_HEIGHT=2500 };'%(
        reach['_Performance']*100,reach['_BigPerformance']*100))
    lines.append('enum { SHOCKWAVE_DURATION=%d, EGG_SMALL=%d, EGG_BIG=%d, EGG_INFERNAL=%d, EGG_ECHO=%d };'%(
        params['_ImpactPullsDuration']*60,params['_BlastSpeakerAdd_Small'],params['_BlastSpeakerAdd_Big'],
        params['_BlastSpeakerAdd_Revolt'],params['_BlastSpeakerAdd_SmallMusic']))
    assert [waves[i]['_HitIDUpdateDelaies'] for i in (8,10)]==[[20,20],[10,10]]
    pulls=user['hornimpactpulls_move'][0][1]
    assert (pulls['_WaitTime'],pulls['_lifeTime'])==(1,2)
    lines.append('enum { PULLS_WAIT=%d, PULLS_ACTIVE=%d };'%(
        pulls['_WaitTime']*60,(pulls['_lifeTime']-pulls['_WaitTime'])*60))
    blast=user['blast_speaker_move'][0][1]
    explosion=user['blast_speaker_explode_move'][0][1]
    lines.append('enum { BLOOM_START=%d, BLOOM_TIME=%d, BLOOM_LIMIT=%d, BLOOM_WARNING=%d, '
                 'BLOOM_MEDIUM=%d, BLOOM_BIG=%d, BEAD_TIME=%d };'%(
        blast['_InitWaitTime']*60,blast['_EnableTime']*60,blast['_WireCutDistance']*100,
        blast['_WireWarningDistance']*100,blast['_Expansion_ToMedium'],blast['_Expansion_ToBig'],
        user['speaker_move'][0][1]['_lifeTime']*60))
    rings=[sight(d,'horn_shell_collider.rcol.20')[13][-1][-1]]
    rings.extend(explosion['_HitRadius_'+key]*100 for key in ('Medium','Big','Maximum'))
    assert rings==[500,600,650,750]
    lines.append('static const unsigned bloom_radius[]='+ints(rings)+';')
    timers=user['escape_timers']
    assert [round(timers[t],1) for t in (0,1,9)]==[7.9,24,28]
    # Both sheathed, both drawn and both running swap variants have the
    # same reflex. Its window and refund use the shared GU Redirection Lv2.
    assert [i for i in ids if any(k=='DamageReflex_EquipSkill210' and v['_Type']==10 for k,v in g[i][1])]==[
        2926,2932,2933,2934,2937,2938]
    # 663 is a velocity setter with no motion of its own. It runs
    # before the additive airborne draw, not through release 656.
    for state in (653,654):
        assert [v['CmdType'] for dest,_,k,v,*_ in g[state][2] if dest==663 and k=='PlayerFsm2Command']==[21]
    assert [g[i][2][0][0] for i in (663,660,283)]==[660,283,281]
    launch,=[v for k,v in g[663][1] if k=='PlayerFsm2AccelSet']
    lines.append('struct MotionImpulse {float up,forward,gravity;};')
    lines.append('static const struct MotionImpulse hang_draw='+launch_values(663,launch)+';')
    entries=[];links=[];csvrows=[]; moves=[];impulses=[];fall_guards=[]
    for rowid,i in enumerate(ids,1):
        name,a,e,parent=g[i]; mid=mot(g,i)
        for state in (i,parent):
            if not any(k=='FallOverLoopCheck' for k,v in g[state][1]):continue
            exits=[j for j,kind,k,*_ in g[state][2] if kind=='state' and k=='FallOverLoopCheck']
            # Wall jumps have a counter on their final air loop but
            # no EmergencyEscape edge. Keep the ordinary flight cap.
            if state in (2272,2755,2756,2758,2760,2815) and not exits:continue
            escape,=exits
            assert any(k=='EmergencyEscape' for k,v in g[escape][1])
            fall_guards.append(f'[{rowid}]={state}')
            break
        entry=next((v for k,v in a if k=='PlayerPlayMotion2'),{})
        rate=entry.get('v5_Speed',1)
        if mid>=1000 or i in (512,537,4031,4034,4070):
            accel=next((v for k,v in a if k=='PlayerFsm2AccelSet'),None)
            if i in (2271,2814):
                accel=dict(g[parent][1])['PlayerFsm2AccelSet']
                assert accel['_type']==(1 if i==2271 else 2)
            if i in (4031,4034,4070):assert accel
            if accel:
                impulses.append(f'[{rowid}]='+launch_values(i,accel))
        note=next((v['_SetType']+1 for k,v in g[parent][1] if k=='HornAddMusicType'),0)
        hits=[v['_hitIndex']+1 for k,v in a if k=='PlayerHitAction2']
        assert len(hits)<=4 and all(v<=len(hit) for v in hits)
        # Time within the parent skill, including child events with their own wait node.
        events=[(int(v['_Frame']),v['_SetType']) for k,v in a if k=='HornSetShell002']
        if i in (3981,3982,4059):
            wait={3981:4060,3982:4065,4059:4062}[i]
            to,kind,_,_,times,_=g[wait][2][0]
            assert kind=='state' and to in (4061,4064,4063)
            events.append((int(times[0]),{4061:9,4064:6,4063:10}[to]))
        if i in (4027,4113):
            child=4077 if i==4027 else 4114
            event=g[child][2][0]
            assert event[4][:2]==[18,19]
            events.append((18,11 if i==4027 else 14))
        assert len(events)<=4
        buff=next((v['_Frame'] for k,v in a if k in ('HornSetMusicPowup','HornSetMusicPowupRevolt')),0)
        inv=next((v['_AddTime'] for k,v in a if k=='PlayerFsm2MutekiTimer'),0)
        inv=next((timers[v['Type']] for k,v in a if k=='PlayerFsm2EscapeMutekiTimer'),inv)
        escape=next((v for k,v in a if k=='Escape'),None)
        wash=escape['_ElementDebuffReduceFrame'] if escape else 0
        mode=escape['_EscapeType']+1 if escape else 0
        costs=[v for k,v in a if k in ('SubStamina','SubStaminaForUtsusemi')]
        assert len(costs)<=1 and all(c['_frame']==0 for c in costs)
        cost=costs[0]['_staminaValue'] if costs else 0
        armor=next((v['_AddTime'] for k,v in a if k=='HyperArmorSetTimer'),0)
        protection=next((v for k,v in a+g[parent][1] if k=='DamageReduce'),None)
        if protection:assert protection['_ReduceRate']==50 and protection['_AddFrame']==0
        half=protection['_AddTime'] if protection else 0
        bugs=cool=0
        for k,v in a:
            if k=='HunterWire':
                bugs=v['_useNum'] or user['playeruserdatawireskillsubtractgage'][v['_WireSkill']][1]['_SubtractGauge']
                cool=v['_recastTime']
        cmd0=len(links)
        end=target=start=blend=0
        for order,(j,kind,k,v,t,ev) in enumerate(e):
            if kind!='state':continue
            if k=='Fsm2ConditionMotionEnd' and not target:
                end,start,blend=motion_cut(t,ends.get(mid)),t[1],t[2];target=j
                continue
            if 'StartFrame' not in v or 'CmdType' not in v:continue
            key=v['CmdType']
            begin,stop,pre=[v[f] for f in ('StartFrame','EndFrame','PreFrame')]
            chord=v.get('_commandWpEnum',0)
            if key==0 and chord!=1:continue
            option=next((val for what,val in ev if what=='PlayerFsm2EventStateInitOption'),{})
            turn=option.get('_AngleSetType',0);limit=option.get('_LimitAngle',0)
            cmd=[j,key,begin,stop,pre,*t[1:3],v.get('atkType',0),v.get('replaceType',0),turn,limit,
                 v.get('_ConditionWpEnum',0),v.get('_ConditionCommonEnum',0)]
            links.append(ints(cmd))
            csvrows.append([i,name,mid,order,*cmd,g[j][0]])
        if i in ARMED_DROP and target and target not in ARMED_DROP:
            # Resolve the motionless override between a landing and
            # either stop, the return gait (MOT4/138 F26), or idle.
            dest,=[j for j,kind,k,*_ in g[target][2]
                   if kind=='state' and k==('Fsm2ConditionMotionEnd' if target==555 else '')]
            assert dest in (231,521,522,546,547,782)
            target=dest
        if i in SIDE:target=231
        if i==4110:target=4116
        if i==4116:target=4117
        if i in (2937,2938):assert mid==619
        if i==3973:assert mid==102 and hits==[2] and note==1
        if i==4030:assert len(events)==len(hits)==4 and buff==166
        if i==4028:assert inv==20 and buff==110
        event_list='{'+','.join(ints((t,h+1)) for t,h in sorted(events))+'}'
        fields=[i,mids.index(mid),note,cmd0,len(links)-cmd0,target,end,start,blend,buff,armor,bugs,cool,
                mode,wash,cost,half]
        moves.append('{'+','.join(str(int(x)) for x in fields)+',%.6ff,%.6ff,'%(inv,rate)+ints(hits)+','+event_list+'}')
        entries.append('[%d]=%d'%(i,rowid))
    lines.append('static const struct MotionImpulse impulses[%d]={'%(len(ids)+1)+','.join(impulses)+'};')
    lines.append('static const unsigned short fall_guards[%d]={'%(len(ids)+1)+','.join(fall_guards)+'};')
    lines.extend(['static const struct Command commands[]={'+',\n'.join(links)+'};',
                  'static const struct Move moves[]={{0},\n'+',\n'.join(moves)+'};',
                  'static const unsigned short lookup[4300]={'+','.join(entries)+'};'])
    (d/'moves.h').write_text('\n'.join(lines)+'\n',encoding='utf8')
    with (d/'command.csv').open('w',newline='',encoding='utf-8-sig') as f:
        w=csv.writer(f)
        w.writerow('node path mot priority target cmd start end pre entry blend skill select turn limit horn common dest'.split())
        w.writerows(csvrows)
    print('Horn',len(mids),'clips,',len(ids),'playable nodes,',len(links),'source commands')
    return g,ids,mids

if __name__=='__main__':build(task(sys.argv[1]))
