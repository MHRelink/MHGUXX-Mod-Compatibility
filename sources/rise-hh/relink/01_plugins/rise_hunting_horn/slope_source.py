"""Derive the on-foot slide routes from W12's tree and quest-common data."""
import csv,math,struct
from source import META,parse_rsz,sa,json

# No route enters 895. Crawl spaces (903) remain GU-owned. Both jump
# clips already belong to W12's normal ledge jumps.
NODES=(1850,892,893,894,896,899,900,901,902,904,463,462)
MIDS=(2094,2095,2096,2098,2099,2100,2101,2102,2121)
TURN=(2098,2099,2100,2101)
FALL=(463,462)
BANK_SIZE=306+len(MIDS)
def common(d):
    schemas={k:dict(v,fields=[dict(s,type='Vec4') if s['type']=='Float4'else s
                              for s in v['fields']]) for k,v in META.items()}
    raw=(d/'playeruserdataquestcommon.user.2').read_bytes()
    rs,_=parse_rsz(raw,raw.index(b'RSZ\0'),schemas=schemas)
    fields,=[r['fields']for r in rs if r['type']=='snow.player.PlayerUserDataQuestCommon']
    return {k[8:]:v for k,v in fields.items() if k.startswith('_Sliding')}

def turn_condition(d,g):
    from gate_frames import variables
    expr=variables(d,{str(k):v for k,v in g.items()})['slidingEndStick']
    # The UVAR holds typed RSZ callbacks. Follow each GUID to its
    # actual 43 record, not the reference inside the UVAR.
    raw=(d/'horn.motfsm2.43').read_bytes()
    ids={n.node_id:(n.name,[v.value for v in n.parameters]) for n in expr.nodes}
    assert len(ids)==4 and ids[3]==('LogicNode',[0]) and ids[2]==('NotNode',[])
    assert {(v.src_node,v.src_port,v.dst_node,v.dst_port)for v in expr.relations}=={
        (3,0,0,0),(3,1,2,0),(2,0,1,0)}
    for i,cls in enumerate(('Stick','IsForceSit')):
        typ,(kind,layer,guid)=ids[i]
        assert typ=='CallbackNode' and not layer
        assert META['%x'%kind]['name']=='snow.player.fsm.PlayerFsm2Condition'+cls
        pos=raw.index(guid.bytes)+16
        assert raw[pos]==1
        if not i:
            assert struct.unpack_from('<Iff',raw,pos+4)==(25,0.,999.)
    enums=json.loads((sa.REASY/'source/resources/data/enums/mhrise_enums.json').read_text('utf-8-sig'))
    def names(k):return {v['value']:v['name']for v in enums[k]}
    s=names('snow.player.fsm.PlayerFsm2ConditionStick.Command')
    assert names('via.userdata.LogicNode.Operation')[0]=='And'
    assert [s[k] for k in (25,15,26,27,11,12)]==['AXISL_2WAY_BACK','AXISL_BACK','AXISL_2WAY_RIGHT',
        'AXISL_2WAY_LEFT','AXISL_RIGHT','AXISL_LEFT']
    assert names('snow.player.fsm.FsmCommandBase.CommandFsm')[152]=='SlidingJump'
    for n,vals in ((897,[(898,15),(901,11),(902,12)]),(898,[(899,26),(900,27)])):
        assert [(dst,p['CmdType'])for dst,_,k,p,*_ in g[n][2]if k=='Stick']==vals

def write_gates(d,g,lines,mot):
    assert tuple(mot(g,i) for i in NODES)==(2094,2094,2095,2096,2102,2100,2101,2098,2099,2121,2079,2080)
    assert not any(j==895 for n in g.values() for j,q,*_ in n[2] if q!='child')
    assert [j for j,q,k,*_ in g[41][2] if q=='start'and not k]==[893]
    turn_condition(d,g)
    values=common(d)
    for k in ('StartSpeed','EscapeStartSpeed','MaxSpeed','AddSpeed','SubSpeed','FlySubSpeed','KeepTime'):
        lines.append('static const float slope%s=%.9ff;'%(k,values[k]))
    for k in ('Start','End'):
        lines.append('static const float slopeSin%s=%.10ff;'%(k,math.sin(math.radians(values[k+'Angle']))))
    actions=lambda n:dict(g[n][1])
    jump=actions(463)['PlayerFsm2AccelVariableSetSpeed']
    assert jump['Accel'][0]==jump['AccelResist'][0]==jump['AccelResist'][2]==0
    for k,v in (('Up',jump['Accel'][1]),('Forward',jump['Accel'][2]),('Gravity',jump['AccelResist'][1])):
        lines.append('static const float slopeJump%s=%.9ff;'%(k,v*100))
    assert actions(463)['CountJumpTimer']==actions(455)['CountJumpTimer']
    for n in (893,894,463,462):
        assert 'SlidingAddSpeed' in actions(n)
    assert all('SlidingIgnoreChangeMotionSpeed' in actions(i) for i in (904,462,463))
    assert all(actions(i)['SlidingResetSpeed']['_Timing']==1 for i in FALL)
    assert all(actions(i)['AngleSpeed']['_Type']==5 for i in (893,894,904))
    entries=[]
    for n in (5,33,34,1912,1844,896,1885,1888,466,487,504,820,823,1097):
        dst,_,k,v,t,ev=next(e for e in g[n][2] if e[2]in ('IsSliding','IsSlidingForJump'))
        assert v['v2_Condition'] and v['_EndFrame']==999 and t[:3]==[0,0,10]
        assert any(w=='PlayerFsm2EventSlidingSetSpeedFromEscape' for w,_ in ev)==(n==5)
        entries.append((n,dst,v['_StartFrame'],int(k=='IsSlidingForJump')))
    assert entries[:6]==[(5,894,40,0),(33,894,16,0),(34,894,16,0),(1912,894,40,0),
                         (1844,1850,0,0),(896,892,0,0)]
    assert all(e[1:]==(904,0,1)for e in entries[6:])
    def table(rows):
        return '{'+','.join('{'+','.join(str(int(x))for x in r)+'}'for r in rows)+'}'
    lines.append('static const unsigned short slopeEntrances[][4]='+table(entries)+';')
    runs=[]
    for src in (896,899,900,901,902):
        v,=[p for to,_,k,p,*_ in g[src][2]if to==1844 and k=='Stick']
        assert v['CmdType']==1 and v['_CkEndFrame']==999
        runs.append((src,int(v['CkFrame'])))
    lines.append('static const unsigned short slopeRun[][2]='+table(runs)+';')
    with (d/'slope.csv').open('w',newline='',encoding='utf8')as f:
        w=csv.writer(f);w.writerow(('parameter','value'))
        w.writerows(values.items())
        w.writerow(('source','to','first','air'))
        w.writerows(entries)
        w.writerow(('source','run'))
        w.writerows(runs)
