"""Compile command windows, resource costs and Hammer-only buff dispatch."""
import json,csv

def generate(run,data,raw,lines,angle,travel,walk):
    def acts(i):return dict(raw[str(i)][1])
    def row(values):return '{'+','.join(str(int(v)) for v in values)+'}'
    keys={117:196,4486:37,4264:37,4477:38,326:38}
    rows=[['node','source','link','command','start','end','pre','entry','blend','angle']]
    lines.append('static const struct WireGate {unsigned char valid,start,end,pre,entry,blend,angle;} wires[][5]={')
    for idx,i in enumerate([232,*data]):
        # 4464 and 4465 are hit selectors nested under the same 172
        # motion. All charge levels inherit the parent's scroll window.
        source=walk.get(i,{234:335,235:336,239:337,4464:4461,4465:4461}.get(i,i))
        gates={}
        for t,kind,k,v,L in raw[str(source)][2]:
            if kind!='state' or k not in ('PlayerFsm2Command','PlayerFsm2CommandHammer') or keys.get(t)!=v['CmdType']:continue
            if k=='PlayerFsm2CommandHammer':
                # Both forward-roll exits have Hammer-specific subclasses.
                assert source in (338,340) and not (v['_ConditionWpEnum'] or v['_commandWpEnum'])
                assert (v['atkType'],v['replaceType'])=={117:(0,0),4486:(5,1),4264:(5,0),4477:(6,1),326:(6,0)}[t]
            q=list(keys).index(t)
            start=v['StartFrame']
            if i in (234,235,239):start=max(start,50 if i==239 else 35)
            values=[start,v['EndFrame'],v['PreFrame'],L[1],L[2],angle(source,t)]
            assert all(0<=n<=255 and n==int(n) for n in values),(i,t,values)
            assert q not in gates,(i,t)
            gates[q]='[%d]=%s'%(q,row([1,*values]))
            rows.append([i,source,t,v['CmdType'],*map(int,values)])
        lines.append('[%d]={%s},'%(idx,','.join(gates.values()) or '{0}'))
    lines.append('};')
    with (run/'wire_windows.csv').open('w',newline='') as f:csv.writer(f).writerows(rows)
    for i in (2982,2983,2984,2985):
        assert 'HunterWire' not in acts(i) and 'SubStaminaForUtsusemi' in acts(i)
    for i in (2980,2986,2987,2988,2991,2992):
        assert acts(i)['DamageReflex_EquipSkill210']=={'_Type':10,'_IsBatto':i in (2991,2992)}
    assert acts(2984)['PlayerFsm2EscapeMutekiTimer']['Type']==9
    for i in (234,235,236,239,4269,2982,2983,2984,2985,497):
        assert acts(i)['Escape']=={'_EscapeType':3 if i==497 else 0,'_ElementDebuffReduceFrame':0.0}
    assert acts(5)['Escape']=={'_EscapeType':0,'_ElementDebuffReduceFrame':22.0}
    assert acts(5)['PlayerFsm2EscapeMutekiTimer']['Type']==0
    costs=json.loads((run/'wire_cost.json').read_text())
    lines.append('static const struct WireCost {unsigned count,frames;} wire_cost[]={')
    values=[]
    for i in (4336,4333,4285,4229,4476,1118,542,557,870):
        w=acts(i)['HunterWire']
        amount=w['_useNum'] or costs[w['_WireSkill']-8]
        assert 1<=amount<=2
        values.append([i,w['_WireSkill'],amount,int(w['_recastTime'])])
        lines.append(row(values[-1][2:])+',')
    lines.append('};')
    with (run/'wire_cost.csv').open('w',newline='') as f:
        csv.writer(f).writerows([['node','skill','count','recast'],*values])
    duration=json.loads((run/'hammer_user.json').read_text())['ImpactPullsTimeMax']*60
    assert duration==3600
    lines.append('enum { BURST_TIME=%d };'%duration)
    rates=[acts(i)['ChangeMotionSpeed']['_MotionSpeed'] for i in (4434,4432,4433)]
    lines.append('static const float spin_rate[]={'+','.join('%.5ff'%x for x in rates)+'};')
    speed=acts(4339)['PlayerPlayMotion2']['v5_Speed']
    assert abs(speed-1.3)<.0001
    lines.append('static const float spin_start_rate=%.5ff;'%speed)
    sway=[v['StartFrame'] for n in (4484,4485) for t,l,k,v,L in raw[str(n)][2] if t==4488 and k=='PlayerFsm2Command']
    assert sway==[68.,68.] and acts(4285)['PlayerFsm2MutekiTimer']['_AddTime']==26.
    lines.append('enum { SWAY_RETURN=%d };'%sway[0])
    inputs=[]
    # Distinguish one-shot steering, R-held starts and ordinary motion
    # completion. In particular 1958 is not permission to run on F31.
    routes=[]
    for i in (5,33,34,1937,1939,1941,1942,1945,1959,1960,1964,1965,1966,1968,2456):
        for t,l,k,v,L in raw[str(i)][2]:
            if l!='state' or t not in (1889,1890,1903,1906):continue
            assert k=='Fsm2ConditionMotionEnd' or (k=='Stick' and v['_CkEndFrame']==999 and v['CmdType'] in (1,2))
            route=(i,t,v.get('CmdType',0),v.get('CkFrame',0),*L)
            assert all(int(q)==q and 0<=q<256 for q in route[2:])
            routes.append(route)
    assert len(routes)==24,len(routes)
    assert acts(94)['Escape']['_EscapeType']==1 and 'SubStamina' in acts(94)
    assert raw['94'][2][-1][:2]==[2455,'start']
    assert [(j,k) for j,l,k,v,L in raw['2457'][2] if l=='start']==[(2463,'BaseIsPlEquipSkill096'),(2461,'')]
    assert [(i,j) for i in (2459,2460) for j,l,k,v,L in raw[str(i)][2] if k=='PlayerFsm2Command' and v['CmdType']==24]==[(2459,5),(2460,94)]
    assert [(i,j,L[2]) for i in (2455,2461,2463) for j,l,k,v,L in raw[str(i)][2] if k=='Fsm2ConditionMotionEnd']==[(2455,2457,10),(2461,2462,10),(2463,2462,10)]
    assert 'PlayerFsm2AccelPreviousSet' in acts(2462)
    assert [(r[1],r[2],r[3]) for r in routes if r[0]==2456]==[(1906,1,90),(1903,0,0)]
    lines.append('static const struct FieldRoute {unsigned short from,to;unsigned char key,first,cut,entry,blend;} field_routes[]={'+','.join(map(row,routes))+'};')
    pivots=[(i,t,v['CmdType'],v['CkFrame'],v['_CkEndFrame']) for i in (5,1945,1966)
            for t,l,k,v,L in raw[str(i)][2] if k=='Stick' and t in (35,1958,1965)]
    assert pivots==[(5,35,15,39,46),(1945,1958,2,30,30),(1966,1965,25,30,34)]
    assert [(t,v.get('CmdType'),L[2]) for t,l,k,v,L in raw['1958'][2]]==[(1960,17,4),(1959,16,4),(1964,None,10)]
    assert [(t,v.get('CmdType')) for t,l,k,v,L in raw['35'][2]]==[(34,1),(33,None)]
    for i in (33,34,1959,1960,1965):assert acts(i)['Angle']=={'type':2}
    for i,m,rate in ((1903,6,1),(2459,7,1.25),(2460,122,1.35)):
        act=acts(i)['PlayerPlayMotion2OverrideTransition']
        assert (act['v3_BankID'],act['v4_MotionID'])==(0 if i==2460 else 50,m)
        assert abs(act['v5_Speed']-rate)<.001
    for i,m in ((1889,22),(1890,20)):
        assert acts(i)['PlayerPlayMotion2']['v4_MotionID']==m
    lines.append('static const struct FieldGate {unsigned char cmd,start,pre;unsigned short to;} field_gates[][8]={')
    for idx,i in enumerate(data,1):
        if i not in travel:continue
        chans={}
        edges=data[i][2]
        if i in (33,34):
            # Turn's child becomes active at F15 and accepts B at F28.
            child=1512 if i==33 else 1515
            assert any(t==child and k=='Fsm2ConditionMotionEnd' and L[0]==15 for t,l,k,v,L in raw[str(child-2)][2])
            edges=edges+[e for e in raw[str(child)][2] if e[0]==5]
        for t,l,k,v,L in edges:
            if l!='state' or k!='PlayerFsm2Command':continue
            cmd=v['CmdType']
            if cmd==2 and t in (1142,162,515):cmd=21
            if cmd==32 and t==10:q=5
            elif cmd in (37,38,39,21,22,24,1,196):q=[37,38,39,21,22,24,1,196].index(cmd)
            else:continue
            start,pre=int(v['StartFrame']),int(v['PreFrame'])
            if t==10:assert (cmd,start,pre)=={5:(32,40,0),1937:(24,20,5),1941:(24,20,0)}[i]
            if i==2456:assert (t,cmd,start,pre)==(5,24,96,4)
            if cmd==196:
                assert t==(2989 if i in (1937,1941,1968) else 2990)
                assert [a[0] for a in raw[str(t)][2]]==([2988,2980] if t==2989 else [2987,2986])
            if q in chans:continue
            chans[q]='[%d]=%s'%(q,row([cmd,start,pre,t]))
            inputs.append([i,t,cmd,start,pre])
        if chans:lines.append('[%d]={%s},'%(idx,','.join(chans.values())))
    lines.append('[%d]={{0}}};'%(len(data)+1))
    with (run/'field_windows.csv').open('w',newline='') as out:
        csv.writer(out).writerows([['node','to','cmd','start','pre'],*inputs])
    lines.append('static const float impulses[][3]={')
    for idx,i in enumerate(data,1):
        a=acts(i).get('PlayerFsm2AccelSet')
        if not a:continue
        vec=[*a['Accel'][1:],a['AccelResist'][1]]
        lines.append('[%d]={%s},'%(idx,','.join('%.6ff'%(v*100) for v in vec)))
    lines.append('};')
    state=[(name+'.',v['_ShellLv']) for name,a,e in raw.values() for k,v in a if k=='HammerSetImpactPullsShellInfo']
    lines.append('static const struct Landing {unsigned short target;unsigned char entry,blend,clear;} touchdown[]={')
    for idx,(i,(_,a,e)) in enumerate(data.items(),1):
        ends=[(t,L[1],L[2]) for t,l,k,v,L in e if k=='IsGround' and t in data and i not in travel]
        if i==4419:ends=[(4468,0,0)]
        if i==4337:ends=[(4213,0,0)]
        cut=next((v['_Frame'] for k,v in a if k=='PlayerHitDeleteAction2' and v['_WorkId']==0),0)
        lines.append('[%d]=%s,'%(idx,row([*(ends[0] if ends else [0,0,0]),cut])))
    lines.append('};')
    for parent in (311,312):
        targets=sorted((v['_ChargeCount'],t)for t,l,k,v,L in raw[str(parent)][2] if k=='HammerCheckBraveChargeCount')
        assert [i for i,t in targets]==[0,1,2]
        ids=[next(u for u,l,*_ in raw[str(t)][2] if l=='start') for _,t in targets]
        lines.append('static const unsigned brave_air_%d[]='%parent+row(ids)+';')
    bonus=[]
    for i in data:
        path=raw[str(4466 if i==4461 else i)][0]+'.'
        options=[(len(prefix),lv+3) for prefix,lv in state if path.startswith(prefix)]
        bonus.append(max(options,default=(0,0))[1])
    lines.append('static const unsigned char burst_index[]='+row([0,*bonus])+';')
    lines.append('static const unsigned char is_travel[]='+row([0,*[i in travel for i in data]])+';')
    for i,key in ((4333,'DASH_WINDUP'),(4461,'DASH_ATTACK')):
        a=acts(i)['HyperArmorSetTimer']
        lines.append('enum { %s_START=%d, %s_TIME=%d };'%(key,a['_AddFrame'],key,a['_AddTime']))
    reduce=acts(4461)['DamageReduce']
    assert reduce=={'_AddFrame':0,'_AddTime':100,'_ReduceRate':50}
    rise=acts(4339)['PlayerFsm2AccelSetFrame']
    crater=acts(4231)['PlayerFsm2AccelSet']
    assert all(acts(i)['PlayerFsm2AccelSet']==crater for i in (4236,4243))
    assert [acts(i)['ChangeMotionSpeed']['_MotionSpeed'] for i in (4438,4436,4437)]==rates
    for name,prefix,obj in (('spin_jump','_',rise),('crater_jump','',crater)):
        values=[obj.get('_StartFrame',obj.get('_ApplyFrame')),*obj[prefix+'Accel'][1:],obj[prefix+'AccelResist'][1]]
        lines.append('static const float %s[]={%s};'%(name,','.join('%.6ff'%(v*100 if n else v) for n,v in enumerate(values))))
    assert acts(4484)['PlayerPlayMotion2']['v4_MotionID']==194
    return dict(zip(data,bonus,strict=True))

def field_helpers(run,cb,lift):
    # Share the proven LS/CB reticle projection, slope correction math and
    # GU reaction whitelist without adding a dependency on their plugins.
    source=(cb/'wiredash.inc').read_text(encoding='utf8')
    slope=(cb/'field_slope.inc').read_text(encoding='utf8')
    def fragment(src,first,last):
        i=src.index(first)
        return src[i:src.index(last,i)]
    src='\n'.join(lift)
    src+=fragment(source,'struct WireRecoveryMotion {','static struct {')
    src+=fragment(source,'struct WireTrajectory {','struct WireDropRule {')
    src+=fragment(slope,'static float field_atan(float ratio)\n','\n}')+'\n}\n'
    src+=fragment(source,'static float wire_wait_height(float frame)','static float wire_anchor_vector(')
    src=src.replace('hopper_sine','hm_hud_sine').replace('actor, HEADING','actor, 0xfec').replace('actor, VELOCITY','actor, 0x1010')
    src=src.replace('dash_bound(actor) && (wiredash.phase == DASH_PULL || wiredash.phase == DASH_FALL)','bound(actor) && field.pulling').replace('wiredash.camera_age','field.age')
    if 'wiredash.' in src or 'HEADING' in src:raise ValueError('review the wire projection changes')
    (run/'hm_ray.inc').write_text(src,encoding='utf8')
