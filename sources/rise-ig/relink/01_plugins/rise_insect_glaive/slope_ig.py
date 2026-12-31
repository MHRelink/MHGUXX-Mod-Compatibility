"""Read W13's own down-slope triggers, turn expression and speed data."""
import csv,json,math,struct
from ig_source import FSM,s,parse_rsz
from inspect_rise_fsm import META
from hang_ig import expression

SLOPE_CLIPS=(2094,2095,2096,2098,2099,2100,2101,2102,2121)
SLOPE_NODES=(1872,914,915,916,918,921,922,923,924,926,486,485)
SLOPE_ITEMS=(914,915,916,926)

def turn_check(run,g):
    guid,={v['v3_Expression']for n in (915,916,926) for t,k,c,v,b,ev in g[n][2]
           if t==919 and c=='ConditionUserVariable' and v['v2_Condition']}
    var=expression(run,guid)
    assert var.name=='slidingEndStick'
    graph=var.expression
    nodes={i.node_id:(i.name,[p.value for p in i.parameters])for i in graph.nodes}
    assert len(nodes)==4 and nodes[3]==('LogicNode',[0]) and nodes[2]==('NotNode',[])
    assert {(e.src_node,e.src_port,e.dst_node,e.dst_port)for e in graph.relations}=={
        (3,0,0,0),(3,1,2,0),(2,0,1,0)}
    raw=(run/FSM).read_bytes()
    for i,condition in enumerate(('Stick','IsForceSit')):
        name,(kind,layer,ref)=nodes[i]
        assert name=='CallbackNode' and layer==0
        assert META['%x'%kind]['name']=='snow.player.fsm.PlayerFsm2Condition'+condition
        pos=raw.index(ref.bytes)+16
        assert raw[pos]==1
        if i==0:assert struct.unpack_from('<Iff',raw,pos+4)==(25,0.,999.)
    enums=json.loads((s.REASY/'source/resources/data/enums/mhrise_enums.json').read_text('utf-8-sig'))
    byid=lambda key:{int(x['value']):x['name']for x in enums[key]}
    assert byid('via.userdata.LogicNode.Operation')[0]=='And'
    stick=byid('snow.player.fsm.PlayerFsm2ConditionStick.Command')
    assert [stick[k] for k in (2,25,15,26,27,11,12)]==[
        'RUN','AXISL_2WAY_BACK','AXISL_BACK','AXISL_2WAY_RIGHT','AXISL_2WAY_LEFT','AXISL_RIGHT','AXISL_LEFT']
    assert byid('snow.player.fsm.FsmCommandBase.CommandFsm')[152]=='SlidingJump'
    for i,seq in ((919,[(920,15),(923,11),(924,12)]),(920,[(921,26),(922,27)])):
        assert [(j,v['CmdType'])for j,_,c,v,*_ in g[i][2] if c=='Stick']==seq

def numbers(run):
    # The console schema aliases Float4 to Vec4 in the common quest object.
    meta={k:dict(v,fields=[dict(f,type='Vec4') if f['type']=='Float4' else f for f in v['fields']])
          for k,v in META.items()}
    raw=(run/'playeruserdataquestcommon.user.2').read_bytes()
    rows,_=parse_rsz(raw,raw.index(b'RSZ\0'),schemas=meta)
    common,=[r['fields']for r in rows if r['type']=='snow.player.PlayerUserDataQuestCommon']
    return {k[8:]:value for k,value in common.items() if k.startswith('_Sliding')}

def emit(run,g,nodes,out):
    from motions_ig import vals
    turn_check(run,g)
    assert [nodes[i][0]for i in SLOPE_NODES]==[2094,2094,2095,2096,2102,2100,2101,2098,2099,2121,2079,2080]
    assert not any(t==917 for p,a,e in g for t,k,*_ in e if k!='child')
    assert [t for t,k,c,*_ in g[41][2] if k=='start' and not c]==[915]
    assert nodes[1872][6:8]==[40,41] and nodes[914][6:8]==[40,915]
    values=numbers(run)
    params={k:values[k] for k in ('StartSpeed','EscapeStartSpeed','MaxSpeed','AddSpeed',
                                  'SubSpeed','FlySubSpeed','KeepTime')}
    for phase in ('Start','End'):
        params['Sin'+phase]=math.sin(math.radians(values[phase+'Angle']))
    move=lambda n:dict(g[n][1])
    v=move(486)['PlayerFsm2AccelVariableSetSpeed']
    assert v['Accel'][0]==v['AccelResist'][0]==v['AccelResist'][2]==0
    params.update(JumpHeight=v['Accel'][1]*100,JumpAdvance=v['Accel'][2]*100,JumpGravity=v['AccelResist'][1]*100)
    assert move(486)['CountJumpTimer']==move(478)['CountJumpTimer']
    for n in (915,916,485,486):assert 'SlidingAddSpeed' in move(n)
    for n in (485,486,926):assert 'SlidingIgnoreChangeMotionSpeed' in move(n)
    for n in (915,916,926):assert move(n)['AngleSpeed']['_Type']==5
    for key,value in params.items():
        print('static const float slide%s=%.10ff;'%(key,value),file=out)
    entries=[]
    for n in (5,33,34,1928,1866,1873,918,1901,1904,489,510,527,842,845,1119):
        (t,_,c,v,b,events),=[e for e in g[n][2] if e[2] in ('IsSliding','IsSlidingForJump')]
        assert v['v2_Condition'] and v['_EndFrame']==999 and b[:3]==[0,0,10]
        assert any(k=='PlayerFsm2EventSlidingSetSpeedFromEscape' for k,_ in events)==(n==5)
        entries.append((n,t,int(v['_StartFrame']),int(c=='IsSlidingForJump')))
    assert entries[:7]==[(5,916,40,0),(33,916,16,0),(34,916,16,0),(1928,916,40,0),
                         (1866,1872,0,0),(1873,1872,10,0),(918,914,0,0)]
    assert all(row[1:]==(926,0,1)for row in entries[7:])
    def ordered(n,*dest):
        flow=[t for t,k,c,*rest in g[n][2] if k=='state' and
              c in ('Stick','IsSliding','IsSlidingForJump','Fsm2ConditionMotionEnd')]
        assert [t for t in flow if t in dest]==list(dest),(n,flow)
    ordered(5,35,916,1850,1849)
    for n in (1901,1904):ordered(n,1866,1863,926)
    ordered(1928,1927,1866,1863,916)
    runs=[]
    for i in (918,921,922,923,924):
        v,=[v for j,k,c,v,*_ in g[i][2] if j==1866 and c=='Stick']
        assert v['CmdType']==1 and v['_CkEndFrame']==999
        runs.append((i,int(v['CkFrame'])))
    for label,data in (('slides',entries),('slide_run',runs)):
        print('static const unsigned short %s[][%d]='%(label,len(data[0]))+vals(vals(x)for x in data)+';',file=out)
    with (run/'slope_routes.csv').open('w',encoding='utf-8-sig',newline='')as stream:
        w=csv.writer(stream);w.writerow(('key','value'));w.writerows(values.items())
        w.writerow(('source','target','begin','from_air'));w.writerows(entries)
        w.writerow(('source','run'));w.writerows(runs)
