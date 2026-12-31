"""Extract command order, motion cuts, hit renewals and flight impulses.
The source reference table is written from the raw graph before GU filtering.
"""
import csv, json, sys, struct
from ig_source import checked,parse_rsz,HERE
from motions_ig import table, motion, vals,bm
import slope_ig
FIELD_NODES={5,161,162,165,466,474,475,476,478,479,480,509,511,524,528,677,678,679,680,681,682,
             686,833,1055,1071,1072,1074,1076,1079,1080,1085,1086,1087,1093,1106,1122,1123,1125,
             1127,1128,1130,1133,1135,1136,1169,1171,1172,1173,1174,1176,1899,1901,1903,1904,
             1907,1928,1930}
CLIFF_DRAWN={535,536,538,544,545,546,547,549,561,563,567,569,570,571,572,574}
CLIFF_SWAPS={538:(18,18),544:(30,20),545:(0,0),546:(0,0),547:(14,14),549:(8,8),
             567:(8,8),569:(14,14),570:(0,0),571:(0,0),572:(30,20),574:(18,20)}
FIELD_TURNS=(33,34,1921,1922,1926,1927)
FIELD_NODES.update(FIELD_TURNS)
SLIDE_TURNS=(1908,1909,1910,*range(1913,1919),1923,1924,1925)
FIELD_NODES.update(SLIDE_TURNS)
FIELD_NODES.update(slope_ig.SLOPE_NODES)
# Parents own the command table. Children choose a clip and a launch,
# followed by a fall that retains the velocity, timer and command table.
KICK_PARENTS={2287:409,2288:409,2769:415,2770:415,2771:415,2772:415,
              2773:413,2774:413,2775:413,2776:413,2831:462,2832:462}
KICK_NODES=(460,*KICK_PARENTS)
ROLL_EXITS=(302,303)
STAIRS=(532,533,779,780)
RIM_CLIMBS=((2800,2812,2824),(2804,2808,2820),(2797,2817,2828))
RIM_START={2803:2801,2807:2805,2811:2809,2815:2813,2823:2821,2827:2825}
RIM_BACK=(2798,2818,2829)
RIM_LAND=(*RIM_START.values(),*RIM_BACK)
RIM_NODES=tuple(sorted((*sum(RIM_CLIMBS,()),*RIM_START,*RIM_LAND)))

def rim_checks(fsm):
    times=[]
    for i,src in enumerate((233,234,238)):
        row=[(t,v['CmdType']) for t,k,c,v,b,d in fsm[src][2] if c=='Stick' and 253<=t<=261]
        assert [v for t,v in row]==[28,29,30]
        for j,(root,cmd) in enumerate(row):
            idle,=[t for t,k,*_ in fsm[root][2] if k=='start']
            main,=[t for t,k,*_ in fsm[idle][2] if k=='state']
            data=dict(fsm[idle][1])
            assert main==RIM_CLIMBS[i][j] and data['Angle']['type']==(8,7,0)[i]
            assert motion(fsm[main][1])==motion(fsm[idle][1])==459+j
            assert data.get('ChangeMotionSpeed',{}).get('_MotionSpeed',data['PlayerPlayMotion2']['v5_Speed'])==0
            st=dict(fsm[main][1])['StepClimbMove']
            assert st['_climpType']==j and st['mDansaStartFrame']==0
            pair=[int(st['mDansaEndFrame']),int(st['mDansaStandStartFrame'])]
            if not i:times.append(pair)
            assert pair==times[j]
            end,=[t for t,k,*_ in fsm[main][2] if k=='state']
            if i<2:
                join,=[(t,c,b)for t,k,c,v,b,d in fsm[end][2] if k=='state']
                assert join[:2]==(RIM_START[end],'Fsm2ConditionMotionEnd') and join[2][0]==16
                assert motion(fsm[end][1])==463
                end=RIM_START[end]
                assert dict(fsm[end][1])['PlayerPlayMotion2']['v10_NotResetWhenSameID']
            else:assert end==RIM_BACK[j]
            assert dict(fsm[end][1])['Angle']['type']==(5,6,2)[i]
            assert motion(fsm[end][1])==(463,463,462)[i]
            assert [(t,b[:3])for t,k,c,v,b,d in fsm[end][2] if k=='state']==[
                (806,[30,16,10] if i==2 else [20,28,10]),(231,[0,0,10])]
    assert times==[[10,12],[18,26],[30,36]]
    return times

def verify_stairs(fsm):
    # Common StepClimbData limits are shared with W12 terrain_data.climbs.
    # The selected leaf, order at each boundary and entry frames are W13.
    for i in (232,235,247,2945):
        rows=[(v['CmdType'],t,v['CkFrame'],v['_CkEndFrame'],b[:3])
              for t,k,c,v,b,d in fsm[i][2] if k=='state' and c=='Stick' and t in (239,240,241)]
        order=(2,1,0) if i==2945 else (0,1,2)
        assert rows==[(28+j,239+j,0.,999.,[0.,0.,10.])for j in order],(i,rows)
    times=[]
    for j,root in enumerate((532,533,534)):
        assert [t for t,k,*_ in fsm[239+j][2] if k=='start']==[root]
        st=dict(fsm[root][1])['StepClimbMove']
        assert st['_climpType']==j and not st['mDansaStartFrame']
        times.append([int(st['mDansaEndFrame']),int(st['mDansaStandStartFrame'])])
    assert times==[[12,26],[18,40],[42,70]]
    assert [t for t,k,*_ in fsm[534][2] if k=='start']==[779]
    return times
FIELD_NODES.update(KICK_NODES)
def cliff_target(fsm,n,t):
    # Intermediates with no action point to the actual attack or exit.
    if n==472 and t==473:return 236
    if n not in CLIFF_DRAWN:return t
    edges=fsm[t][2]
    if 535<=t<=584 and len(edges)==1 and not edges[0][2]:
        return edges[0][0]
    return t
COMMANDS={0:'aim',1:'A',2:'X',3:'X/A',5:'K+A',6:'K+X',7:'K+X+A',12:'mark',
 23:'Y',24:'B',37:'ZL+X',38:'ZL+A',61:'forward X',62:'back X',80:'forward A',
 81:'back A',138:'move A',139:'move X',142:'neutral A',143:'neutral X',155:'K+B',
 167:'mark shot',174:'aimed',196:'ZL+X+A'}
COMMANDS.update({21:'draw X',22:'draw K+X+A',39:'ZL+ZR',256:'wall sprint',257:'K+ZL release'})
def reference(run,fsm,hits):
    routes=[];attacks=[]
    for n,(p,actions,edges) in enumerate(fsm):
        if not (p.startswith('root.atk.') or p.startswith('root.atk_start.') or
                p.startswith('root.utsusemi_MR') or any(t in (4,269,287,288,282,295,296,317,318) for t,*_ in edges)):continue
        m=next(((x['v3_BankID'],x['v4_MotionID']) for k,x in actions if k=='PlayerPlayMotion2'),('',''))
        for order,(t,k,c,v,tim,ev) in enumerate(edges):
            s=v.get('StartFrame',v.get('_StartFrame',v.get('CkFrame','')))
            end=v.get('EndFrame',v.get('_EndFrame',v.get('_CkEndFrame','')))
            cmd=v.get('CmdType','')
            label=COMMANDS.get(cmd,'') if 'CommandInsectGlaive' in c else ''
            if c=='PlayerFsm2CommandInsectGlaive' and t in (298,4161):
                label='wall contact' if t==298 else 'wall sprint'
            if c=='PlayerFsm2CommandInsectGlaive' and t==4166 and v.get('_commandWpEnum')==4:
                label=COMMANDS[257]
            routes.append([n,p.replace('\ufeff',''),*m,order,k,c,cmd,label,s,end,v.get('PreFrame',''),
                        v.get('atkType',''),v.get('replaceType',''),v.get('_ConditionWpEnum',''),
                        t,fsm[t][0].replace('\ufeff',''),*(tim or ['']*4),json.dumps(v,separators=(',',':')),
                        json.dumps(ev,separators=(',',':'))])
        for k,v in actions:
            if k!='PlayerHitAction2':continue
            h=hits[v['_hitIndex']]
            attacks.append([n,*m,h['id'],h['name'].strip(),v['_workId'],v['_isDelete'],h['group'],
                     h['_HitStartDelay'],h['_HitIDUpdateDelaies'],h['_HitEndDelay'],h['_BaseDamage'],
                     h['_SubRate'],h['_DebuffRate'],h['_PartsBreakRate'],h['_HitStopTime'],h['_ReduceSharpnessRate']])
    table(run/'source_routes.csv','node source Bank MOT priority type gate cmd control begin end pre atkType replaceType condition target target_path cut offset blend flags raw events',routes)
    table(run/'source_hits.csv','node Bank MOT request name work delete group start renew length MV element status part stop sharp',attacks)
    print('Reference edges',len(routes),'hit rows',len(attacks))

def cfloat(x):return '%.7ff'%x
def angle(events,turns,position):
    opts=[v for c,v in events if c.endswith('StateInitOption') and v.get('v1_Enabled')]
    if not opts:return 0
    v=opts[0]
    assert all((o['_AngleSetType'],o['_LimitAngle'])==(v['_AngleSetType'],v['_LimitAngle']) for o in opts)
    turns[position]=v['_AngleSetType']
    return 180 if v['_AngleSetType'] in (1,3) else int(v['_LimitAngle'])
def fall_tables(f,fsm,nodes):
    # A FallOverLoopCheck condition by itself does not start the timer.
    # A child may restart it and still inherit the parent's escape edge.
    timers={n:p for n,(p,a,_) in enumerate(fsm) if 'FallOverLoopCheck' in dict(a)}
    def timer(n):
        name=fsm[n][0]
        sources=sorted((i for i,p in timers.items() if n==i or name.startswith(p+'.')),
                       key=lambda i:len(timers[i]),reverse=True)
        if not sources:return 0
        exits=[t for i in sources for t,k,c,*_ in fsm[i][2] if k=='state' and c=='FallOverLoopCheck']
        if not exits and n in (2288,2771,2772,2774,2776,2832):
            # Wall fall loops start their own timer without an additional
            # EmergencyEscape edge. Keep the same finite GU handoff cap.
            assert sources==[n]
            return n
        assert exits and all('EmergencyEscape' in dict(fsm[t][1]) for t in exits),(n,sources,exits)
        return sources[0]
    active={i:timer(n) for i,n in enumerate(nodes,1)}
    item_frames={n:v['_StartFrame'] for n in nodes for t,k,c,v,*_ in fsm[n][2]
                 if k=='state' and c=='ItemUse' and t==8 and v['v2_Condition'] and not v['_EndFrame']}
    assert item_frames=={1901:8,1904:14,2943:70,2951:70,**dict.fromkeys(slope_ig.SLOPE_ITEMS,0)}
    # A zero starting frame still represents a real, immediately usable gate.
    print('static const unsigned char item_frame[sizeof(moves)/sizeof(moves[0])]={' +
          ','.join('[%d]=%d'%(i,item_frames[n]+1) for i,n in enumerate(nodes,1) if n in item_frames)+'};',file=f)
    assert [timer(i) for i in (2423,2424,2425,4052,4053,4092)]==[2419,2419,2419,277,4053,4092]
    print('static const unsigned short fall_guard[sizeof(moves)/sizeof(moves[0])]={' +
          ','.join('[%d]=%d'%(i,g) for i,g in active.items() if g)+'};',file=f)
    print('enum { IG_DIVE_GUARD=%d };'%timer(2423),file=f)
    def commands(n):
        return [(t,v) for t,k,c,v,*_ in fsm[n][2] if k=='state' and c=='PlayerFsm2Command']
    def fall(n):
        loop=nodes[n][7]
        def after(x):
            state,=[t for t,k,c,v,*_ in fsm[x][2] if c=='HunterWireJumpUpEnd' and v['v2_Condition']]
            return state
        state=after(n)
        assert state==after(loop)
        check,=[e for p,_,e in fsm if p==fsm[state][0]+'.check_motion']
        start,= [t for t,k,c,*_ in check if k=='state' and c=='CheckMotionID']
        dest,= [t for t,k,c,*_ in check if k=='state' and not c]
        assert nodes[dest][0]==nodes[loop][0] and timer(dest)==state
        assert commands(start)==commands(dest) and {37,38,39}<={v['CmdType'] for _,v in commands(dest)}
        return dest
    loops=[[fall(n) for n in row] for row in ((1171,1173,1128),(1071,1135,1122))]
    assert loops==[[1169,1176,1130],[1074,1133,1125]]
    print('static const unsigned short pull_fall[2][3]={'+','.join(vals(row) for row in loops)+'};',file=f)
def playback_table(f,fsm,nodes):
    # The same MOT122/123 are played faster only after Silkbind Vault.
    # A ChangeMotionSpeed action overrides the initial PlayMotion2 value.
    speeds={}
    for n in nodes:
        a=dict(fsm[n][1])
        value=a.get('PlayerPlayMotion2',{}).get('v5_Speed',1.)
        speeds[n]=a.get('ChangeMotionSpeed',{}).get('_MotionSpeed',value)
    assert {n:round(rate,4) for n,rate in speeds.items() if rate!=1}=={
        1930:1.3,3991:1.2,3993:1.2,3994:1.2,4061:1.3,4062:1.1,4154:1.2}
    print('static const float move_rates[]='+vals(cfloat(v) for v in [1.,*speeds.values()])+';',file=f)
def emit(run):
    from kinsect_data import emit as emit_kinsect
    emit_kinsect(run)
    read=lambda file:json.loads((run/(file+'.json')).read_text())
    fsm=read('fsm');hits=read('hits')
    if any(i!=h['id'] for i,h in enumerate(hits)):raise ValueError('RCOL request order')
    reference(run,fsm,hits)
    shape={(m,g):i for m,g,i in read('shape_map')}
    params=read('params')[0]
    q=run/'playeruserdataquestcommon.user.2'
    timers=struct.unpack_from('<12f',q.read_bytes(),1088)
    data=(run/'playeruserdatawireskillsubtractgage.user.2').read_bytes()
    rs,_=parse_rsz(data,data.index(b'RSZ\0'))
    charge=[r['fields']['_SubtractGauge'] for r in rs if '_SubtractGauge' in r.get('fields',{})]
    assert charge[20]==charge[21]==1 and charge[28]==0
    with (run/'slots.csv').open(encoding='utf-8-sig') as file:
        lengths={int(r['MOT']):int(r['frames']) for r in csv.DictReader(file)}
    available=set(lengths)
    stairs=verify_stairs(fsm)
    rim=rim_checks(fsm)
    supported={2,3,7,231,232,233,234,235,238,247,248,2943,2945,2946,2947,2948,2949,2950,2951,2954,2955}
    supported.update(i for i in range(3991,4227) if motion(fsm[i][1]) in available)
    supported.update(FIELD_NODES)
    supported.update({4170,4171})
    import w13_bank_rules as rules
    cliff=rules.cliff_report(run)
    table(run/'cliff_routes.csv',' '.join(cliff[0]),cliff[1:])
    rules.verify_fsm(run)
    gates=[];turns={};strikes=[];nodes={};audit=[];samples=set()
    landing_blends=[0]
    # Keep the initial 243 leaf indices stable for saved trace comparisons.
    for n in [*sorted(supported.difference(FIELD_TURNS,KICK_NODES,SLIDE_TURNS,slope_ig.SLOPE_NODES)),472,*sorted(CLIFF_DRAWN),
              *FIELD_TURNS,*KICK_NODES,*ROLL_EXITS,*STAIRS,*RIM_NODES,*SLIDE_TURNS,*slope_ig.SLOPE_NODES]:
        p,actions,edges=fsm[n]
        mid=motion(actions)
        if n in KICK_PARENTS:
            parent=KICK_PARENTS[n]
            assert p.startswith(fsm[parent][0]+'.')
            edges=edges+[edge for edge in fsm[parent][2] if edge[2] in ('PlayerFsm2Command','IsGround')]
            if n in (2287,2831):
                actions=actions+[a for a in fsm[parent][1] if a[0]=='PlayerFsm2AccelSet']
        if n in (231,232,247,248):mid={231:1,232:4,247:5,248:8}[n]
        if n in (4170,4171):
            mid=108
            edges=fsm[4049][2]
        if n in (4176,4177,4178):
            edges=edges+[e for e in fsm[4168][2] if e[2]=='PlayerFsm2CommandInsectGlaive']
        if n in (546,570):
            # Both resolve via 1890 into the same MOT8 brake. Keep its
            # F10 restart while honoring the landing commands above it.
            assert any(t==1890 and k=='state' and not c for t,k,c,*_ in edges)
            assert any(t==1888 and not c for t,k,c,*_ in fsm[1890][2])
            assert motion(fsm[1888][1])==mid==8
            turn,=[e for e in fsm[1888][2] if e[0]==1892 and e[2]=='Stick']
            assert turn[3]['CmdType']==3 and turn[3]['CkFrame']==10
            edges=edges+[turn]
        if mid not in available:raise ValueError((n,p,mid))
        first=len(gates);hit=len(strikes)
        roll=0;flight=0;cost=0;inv=0.;cut=0;exit=0;entry=0;blend=0;land=0;land0=0
        land_blend=0
        accel=[0.]*6;start=0;gravity=0
        if n==4113:actions=actions+fsm[280][1]
        for c,v in actions:
            if c=='PlayerFsm2EscapeMutekiTimer':inv=timers[v['Type']]
            if c=='PlayerFsm2MutekiTimer':inv=v['_AddTime']
            if c in ('SubStamina','SubStaminaForUtsusemi'):
                assert v['_frame']==0
                cost=round(v['_staminaValue']*.2)
            if c=='PlayerFsm2AccelSet':
                accel=v['Accel']+v['AccelResist'];start=int(v['_ApplyFrame']);flight=1
            if c=='PlayerFsm2AccelSetFrame':
                accel=v['_Accel']+v['_AccelResist'];start=int(v['_StartFrame']);flight=1
            if c=='PlayerHitAction2':
                req=v['_hitIndex'];h=hits[req];samples.add(req)
                assert not h['_HitIdUpdateLoopNum']
                offset=h['_HitStartDelay'];end=h['_HitEndDelay']
                # Diving Wyvern carries its unique work from the root-driven
                # descent to the real landing. An explicit close ends it.
                if not end:
                    assert req==19
                    end=9999
                for duration in [*h['_HitIDUpdateDelaies'],end]:
                    data=[req,offset,duration,h['_BaseDamage'],h['_BasePiyoValue'],h['_BaseStaminaDamage'],
                        h['_HitStopTime'],round(h['_SubRate']*100),round(h['_DebuffRate']*100),
                        round(h['_PartsBreakRate']*100),int(h['_ReduceSharpnessRate']>0),v['_workId'],
                        int(not v['_isDelete']),shape[mid,h['group']]]
                    strikes.append(data)
                    audit.append([n,mid,*data])
                    offset+=duration
        for t,k,c,v,tim,events in edges:
            if k!='state':continue
            t=cliff_target(fsm,n,t)
            if c=='Fsm2ConditionMotionEnd':
                if n in RIM_LAND and t==806:
                    gates.append([t,255,int(tim[0]),0,0,int(tim[1]),int(tim[2]),0,0,0])
                    continue
                exit,entry,cut,blend=t,round(tim[1]),round(tim[0]),round(tim[2])
                if (tim[3]&15)==1:cut=0
                if (tim[3]&15)==3:
                    # Relative to motion end. Absolute F20 would drop
                    # the F26/F50 command gates on the step.
                    assert n in (532,533,780) and cut in (18,20)
                    cut=lengths[mid]-1-cut
            if c in ('IsGround','isGroundMoveMotionTrans'):
                land,land0=t,int(tim[1])
                land_blend=int(tim[2])
            if c=='Stick' and t in (247,806,1897,1898):
                gates.append([t,255,int(v['CkFrame']),0,0,int(tim[1]),int(tim[2]),0,0,0])
            if c=='Stick' and t==1892 and n in (546,570):
                gates.append([t,255,int(v['CkFrame']),0,0,int(tim[1]),int(tim[2]),0,0,0])
            if n==235 and c=='Stick' and t in ROLL_EXITS:
                assert v['CmdType']==(15 if t==303 else 3)
                assert (v['CkFrame'],v['_CkEndFrame'])==(28.,40.)
                gates.append([t,255,int(v['CkFrame']),int(v['_CkEndFrame']),0,
                              int(tim[1]),int(tim[2]),0,0,0])
            if c=='Stick' and n==4165 and t==4169:
                assert (v['CmdType'],v['CkFrame'],v['_CkEndFrame'])==(3,20,999)
                gates.append([t,255,int(v['CkFrame']),0,0,int(tim[1]),int(tim[2]),0,0,0])
            if c=='PlayerFsm2Command' and n in (535,536) and v['CmdType']==41:
                assert t==76 and v['_ConditionCommonEnum']==2
                gates.append([t,41,round(v['StartFrame']),round(v['EndFrame']),round(v['PreFrame']),0,6,0,0,0])
            if c=='InsectGlaiveSuccessMarkingAttack':
                gates.append([t,12,int(v['_StartFrame']),int(v['_EndFrame']),0,0,10,0,0,0])
            if c=='IsWallRunEndIG' and v['_IsCancelButton']:
                assert n in (4155,4156) and t==4162
                gates.append([t,24,0,0,0,int(tim[1]),int(tim[2]),0,0,0])
            if c=='PlayerFsm2CommandInsectGlaive_ReplaceCheck':
                assert n in (4221,4222) and t==4013 and (v['CmdType'],v['atkType'],v['replaceType'],
                    v['atkType_2'],v['replaceType_2'])==(37,6,0,0,0)
            if c in ('PlayerFsm2CommandInsectGlaive','PlayerFsm2CommandInsectGlaive_ReplaceCheck') or (c=='PlayerFsm2Command' and (n in range(2943,2956) or n in FIELD_NODES or n==472 or n in CLIFF_SWAPS)):
                cmd=v['CmdType']
                if c=='PlayerFsm2Command' and n in CLIFF_SWAPS:
                    assert (cmd,t,v['_ConditionCommonEnum'],v['_WireSkill'])==(196,117,0,28)
                if t in (298,4161):
                    assert cmd==0 and v['_commandWpEnum']==(1 if t==298 else 2)
                    # A real climb contact has no button. The second
                    # weapon command is the transition to a wall sprint.
                    if t==4161:cmd=256
                if t==4166 and cmd==0:
                    assert v['_commandWpEnum']==4  # AtkZRZLRelease
                    cmd=257
                if (cmd not in COMMANDS and not (n in slope_ig.SLOPE_NODES and cmd==152)
                    and not (n in (677,678) and cmd in (29,40))
                    and not (n==5 and cmd==32 and t==10)):continue
                if cmd==62:
                    assert n==4148 and t==4150 and not v['_IsOptionDirectionType']
                if cmd in (61,80,81):assert v['_IsOptionDirectionType']
                gates.append([t,cmd,round(v['StartFrame']),round(v['EndFrame']),round(v['PreFrame']),
                              int(tim[1]),int(tim[2]),angle(events,turns,len(gates)),v.get('replaceType',0),v.get('_ConditionWpEnum',0)])
        if 4004<=n<=4009:
            # The parent common to the takeoff and its loop owns IsGround.
            parent=3999+(n-4004)//2
            assert p.startswith(fsm[parent][0]+'.')
            (land,_,_,_,tim,_),=[e for e in fsm[parent][2] if e[2]=='IsGround']
            land0,land_blend=map(int,tim[1:3])
            assert (land,land0,land_blend)==(3998-(n-4004)//2,0,4)
        if n==4157:
            # The animation belongs to the parent. Impulse and terrain
            # tests live in the second child and run on its local clock.
            assert [t for t,k,*_ in edges if k=='start']==[4163]
            (after,_,c,_,tim,ev),=fsm[4163][2]
            assert after==4164 and c=='Fsm2ConditionMotionEnd' and tim[0]==24
            rotation=dict(ev)['PlayerFsm2EventStateInitOption']
            impulse=dict(fsm[after][1])['PlayerFsm2AccelSet']
            assert rotation['v1_Enabled'] and rotation['_AngleSetType']==18 and impulse['_CoordType']==1
            start=int(tim[0]+impulse['_ApplyFrame']);flight=1
            accel=impulse['Accel']+impulse['AccelResist']
            (land,_,c,_,tim,_),=fsm[after][2]
            assert c=='IsGround' and land==4125 and tim[2]==10
            land0,land_blend=map(int,tim[1:3])
        assert land_blend in (0,4,10)
        landing_blends.append(land_blend)
        nodes[n]=[mid,first,len(gates)-first,hit,len(strikes)-hit,cost,cut,exit,entry,blend,land,land0,
                  flight,start,cfloat(inv),vals(cfloat(x*100) for x in accel)]
    assert [fsm[i][2][0][0] for i in (298,297,242)]==[297,4155,536]
    assert [(t,v.get('CmdType')) for t,_,_,v,*_ in fsm[4161][2]]==[(4158,12),(4159,11),(4160,None)]
    assert [(t,v.get('CmdType')) for t,_,_,v,*_ in fsm[4162][2]]==[(4157,6),(242,None)]
    assert sum(g[0]==298 for g in gates)==19
    assert nodes[460][6:8]==[18,461] and nodes[460][0]==nodes[2287][0]
    assert dict(fsm[2287][1])['PlayerPlayMotion2']['v10_NotResetWhenSameID']
    assert [dict(fsm[n][1])['CountJumpTimer']['_LargeStartTime'] for n in (460,413,415)]==[120]*3
    for n in KICK_PARENTS:
        off,count=nodes[n][1:3]
        assert nodes[n][10]==439
        assert {g[1] for g in gates[off:off+count]}=={1,2,37,38,39}
        assert nodes[n][12]==int(n in (2287,2831,2769,2770,2773,2775))
    assert sum(g[0]==4166 and g[1]==257 for g in gates)==22
    assert nodes[302][5:10]==[0,24,232,26,16] and nodes[303][5:10]==[0,46,232,4,14]
    assert nodes[302][0]==14 and nodes[303][0]==15
    for branch in (1897,1898):
        assert [(t,b[:3])for t,k,c,v,b,d in fsm[branch][2]if not c]==[(1891,[0,0,20])]
    assert motion(fsm[1891][1])==5 and motion(fsm[806][1])==4
    assert [(nodes[n][0],*nodes[n][6:10])for n in STAIRS]==[
        (71,31,806,28,16),(72,51,806,34,16),(73,0,780,18,0),(72,53,806,34,16)]
    for n,when in ((532,26),(533,50),(780,50)):
        off,count=nodes[n][1:3]
        assert [g[1:3]+[g[4]] for g in gates[off:off+count]]==[
            [cmd,when,18]for cmd in (155,24,7,6,5,12,1,2)]
    assert any(t==4186 and b[0]==30 for t,k,c,v,b,d in fsm[4185][2])
    for n in (4155,4156):
        start,count=nodes[n][1:3]
        assert [g[:2] for g in gates[start:start+count]]==[[4157,3],[4162,24],[4161,256]]
    assert samples==set(range(58)),set(range(58))-samples
    assert nodes[4091][6:9]==[88,4094,89] and nodes[4036][7:9]==[4038,18]
    # A selector's transition does not supply the blend of the clip it selects.
    for selector,targets,b in ((1900,[1901,1899],4),(1902,[1904,1903],4),(1929,[1928,1930],4),
                               (1906,[1925,1924,1923,1907],10),(539,[544,538],4),(548,[549,547],4),
                               (573,[572,574],10),(568,[567,569],4)):
        assert [(t,*tim[1:3]) for t,k,c,v,tim,ev in fsm[selector][2] if k=='state']==[(t,0,b) for t in targets]
    assert [(t,*tim[1:3]) for t,k,c,v,tim,ev in fsm[4059][2]]==[(4058,48,0),(4075,0,4)]
    assert fsm[4059][2][0][3]['_EndFrame']==28
    assert [nodes[n][0] for n in SLIDE_TURNS]==[1116,1117,1118,1115,1114,1113,1110,1111,1112,1014,1013,1012]
    assert [x[3]['CmdType'] for x in fsm[1906][2] if x[2]=='Stick']==[15,12,11]
    for src,test,at,seq in ((1907,1920,30,[1922,1921,1926]),(1923,1911,32,[1909,1910,1908]),
                            (1924,1912,32,[1914,1913,1915]),(1925,1919,32,[1917,1918,1916])):
        edge,=[v for t,k,c,v,*_ in fsm[src][2] if t==test and c=='Stick']
        assert (edge['CmdType'],edge['CkFrame'],edge['_CkEndFrame'])==(2,at,at)
        assert [(t,v.get('CmdType'),b[2]) for t,k,c,v,b,_ in fsm[test][2] if k=='state']==list(zip(seq,[17,16,None],[4,4,10]))
    if any(len(g)!=10 or any(v!=int(v) or v<0 or v>(65535 if i<2 else 255)
              for i,v in enumerate(g)) for g in gates):
        raise ValueError('W13 command outside struct Gate range')
    assert nodes[2954][0]==619 and nodes[4109][5]==200 and nodes[4107][5]==300
    begin,count=nodes[472][1:3]
    assert tuple(map(tuple,gates[begin:begin+count]))==rules.recoil_gates(fsm),gates[begin:begin+count]
    assert nodes[536][7:11]==[535,0,0,540] and nodes[561][7:11]==[563,0,0,562]
    assert nodes[547][6:9]==[14,546,0] and nodes[572][7:9]==[806,24]
    for n,(begin,pre) in CLIFF_SWAPS.items():
        start,count=nodes[n][1:3]
        assert [g[:5]for g in gates[start:start+count] if g[1]==196]==[[117,196,begin,0,pre]]
    for n,first,pre in ((535,0,0),(536,30,10),(561,None,None),(563,None,None)):
        start,count=nodes[n][1:3]
        assert [g[:5]for g in gates[start:start+count]if g[1]==41]==([] if first is None else [[76,41,first,0,pre]])
    for n in (4176,4177,4178):
        start,count=nodes[n][1:3]
        assert [g[:5] for g in gates[start:start+count]if g[1]==24]==[[235,24,8,0,8]]
    for n,cmd,begin,pre in ((5,32,40,0),(1899,24,20,5),(1903,24,20,0)):
        start,count=nodes[n][1:3]
        assert [g[:5] for g in gates[start:start+count] if g[1]==cmd]==[[10,cmd,begin,0,pre]]
    table(run/'attack_windows.csv','node MOT request first frames MV KO exhaust stop element status part sharp work carry shapeOffset',audit)
    costs=[]
    for i in (4010,4200,3992,4141,4213,509,524,833,1079):
        info=dict(fsm[i][1])['HunterWire']
        costs.append([info['_useNum'] or charge[info['_WireSkill']],int(info['_recastTime'])])
    assert costs==[[1,600],[1,750],[1,1200],[1,1200],[1,950],[1,350],[1,350],[1,480],[1,960]]
    # Read the same CB camera calibration, floor helpers and GU reaction
    # allowlist as the other weapons. Windows remain W13 FSM data.
    sys.path.append(str(HERE.parent/'rise_hammer'))
    from silk_data import field_helpers
    wire=bm.MotionList((run/'wire.motlist.528').read_bytes())
    field_helpers(run,HERE.parent/'rise_charge_blade',bm.wire_wait_lines(wire))
    table(run/'field_windows.csv','node target cmd begin end pre entry blend angle replace cond',
          ([n,*g] for n in sorted(FIELD_NODES) for g in gates[nodes[n][1]:sum(nodes[n][1:3])]))
    with (run/'routes.h').open('w') as f:
        for typ,name,items in [('Gate','gates',gates),('Strike','strikes',strikes),('Cost','wire_cost',costs)]:
            print('static const struct '+typ+' '+name+'[]={',file=f)
            for x in items:print(vals(x)+',',file=f)
            print('};',file=f)
        print('static const struct Move moves[]={ {0},',file=f)
        for x in nodes.values():print(vals(x)+',',file=f)
        print('};\nstatic const unsigned short move_index[4363]={'+','.join('[%d]=%d'%(n,i) for i,n in enumerate(nodes,1))+'};',file=f)
        assert len(landing_blends)==len(nodes)+1
        print('static const unsigned char landing_blend[]='+vals(landing_blends)+';',file=f)
        fall_tables(f,fsm,nodes)
        import hang_ig
        hang_ig.emit(run,fsm,f)
        slope_ig.emit(run,fsm,nodes,f)
        playback_table(f,fsm,nodes)
        print('static const unsigned char step_frames[3][2]='+vals(vals(row)for row in stairs)+';',file=f)
        print('static const unsigned char rim_frames[3][2]='+vals(vals(row)for row in rim)+';',file=f)
        print('static const unsigned short rim_climbs[3][3]='+vals(vals(row)for row in RIM_CLIMBS)+';',file=f)
        stowed=FIELD_NODES|set(KICK_NODES)|{2943,2949,2950,2951}
        assert stowed.issubset(nodes) and not stowed.intersection(set(STAIRS)|CLIFF_DRAWN)
        print('static const unsigned char field_leaf[]='+vals([0,*(int(n in stowed)for n in nodes)])+';',file=f)
        assert all(turns[i] in (1,2,3,4,18) for i,g in enumerate(gates) if g[7])
        print('static const unsigned char gate_turn[]='+vals(turns.get(i,0) for i in range(len(gates)))+';',file=f)
        for key,symbol in [('_AerialAttackRate','air_mv'),('_AerialAttackRate_Kouryuu','dive_mv'),
                         ('_AerialAttackElementRate','air_element'),('_AerialAttackDebuffRate','air_status')]:
            print('static const float '+symbol+'[]='+vals(cfloat(v) for v in params[key])+';',file=f)
        jumps=[v for c,v in fsm[4107][1] if c=='InsectGlaiveTargetJump']
        assert [j['_ApplyFrame'] for j in jumps]==[0,6] and all(j['AccelZ']==j['AccelYRate'] for j in jumps)
        for name,value in [('slash_reach',params['_InsectSlashTargetDistance']*100),
                        ('slash_height',params['_InsectSlashMarginalAltitude']*100),
                        ('slash_first',jumps[0]['AccelZ']*100),('slash_second',jumps[1]['AccelZ']*100),
                        ('slash_g',jumps[1]['AccelResist'][1]*100)]:
            print('static const float '+name+'='+cfloat(value)+';',file=f)
        counters={k:tuple(i for i,(_,a,_) in enumerate(fsm) if k in dict(a))
                  for k in ('InsectGlaiveAddAerialBonusCount','InsectGlaiveAddAerialCount','InsectGlaiveAddInsectSlashAerialCount')}
        assert list(counters.values())==[(4010,4012),(4134,4221,4222),(4105,)]
        assert params['_InsectSlashAerialMaxCount']==2
        assert all(len(params[k])==4 for k in ('_AerialAttackRate','_AerialAttackRate_Kouryuu',
                                              '_AerialAttackElementRate','_AerialAttackDebuffRate'))
        print('enum { AERIAL_LIMIT=3, SLASH_LAST_INDEX=%d };'%params['_InsectSlashAerialMaxCount'],file=f)
    print('Commands',len(gates),'leaves',len(nodes),'windows',len(strikes),'wire skills',costs)
    from w13_guard_rules import emit as guard_tables
    guard_tables(run)
if __name__=='__main__':emit(checked(sys.argv[1]))
