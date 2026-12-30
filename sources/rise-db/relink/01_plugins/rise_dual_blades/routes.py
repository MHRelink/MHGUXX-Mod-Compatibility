"""Compile enabled DB edges and RCOL request IDs. Timings stay in source motion frames."""
import json, csv
from source import s
from motions import values,cfloat

CMD={1:'A',2:'X',3:'空中X/A',4:'X+A',8:'鬼人',23:'收刀',24:'B',37:'ZL+X',38:'ZL+A',196:'ZL+X+A',
     56:'X不含A',59:'右X',60:'左X',62:'后X',63:'正X',64:'右X',65:'左X',139:'方向X'}
def quest(raw):
    import struct
    from source import parse_rsz
    # The shared reader already supports the same four float lanes via Vec4.
    at=raw.index(b'RSZ\0')
    schemas={}
    ic=struct.unpack_from('<I',raw,at+12)[0]
    io=struct.unpack_from('<Q',raw,at+24)[0]
    for i in range(ic):
        key='%x'%struct.unpack_from('<I',raw,at+io+i*8)[0]
        data=parse_rsz.__kwdefaults__['schemas'][key]
        schemas[key]=dict(data,fields=[dict(v,type='Vec4') if v['type']=='Float4' else v for v in data['fields']])
    entries,_=parse_rsz(raw,at,schemas=schemas)
    return entries

def defense(run,data,params):
    from source import FSM
    from inspect_rise_fsm import parse_nodes
    nodes,_=parse_nodes((run/FSM).read_bytes(),include_tags=True)
    index={n['id']:i for i,n in enumerate(nodes)}
    assert len(index)==len(nodes)==len(data)
    assert sum(0x60a1358b in n['tags'] for n in nodes)==89
    assert not any(0x3b6d77f0 in n['tags'] for n in nodes)
    def light(i):
        seen=set()
        while i is not None and i not in seen:
            if 0x60a1358b in nodes[i]['tags']:return i
            seen.add(i)
            i=index.get(nodes[i]['parent'])
        return -1
    assert light(4190)==136 and light(4009)==-1 and light(2941)==2941
    rows=[];entries=[]
    for i,(name,actions,_) in enumerate(data):
        if not name.startswith(('root.atk.','root.atk_kijin.','root.atk_start','root.utsusemi')):continue
        action=dict(actions)
        timer=action.get('SuperArmorSetTimer',{})
        assert timer.get('_AddFrame',0)==0
        ticks=int(timer.get('_AddTime',0))
        source=light(i)
        reflex=action.get('DualBladesDamageReflex',{})
        kind=reflex.get('_EscapeType',-1)
        start=end=0
        if kind>=0:
            assert kind<=8
            start=int(params[kind]['_StartFrame'] if kind<8 else reflex['StartFrame'])
            end=int(params[kind]['_EndFrame'] if kind<8 else reflex['EndFrame'])
            if kind==8:assert start==action['PlayerFsm2MutekiTimer']['_AddFrame']
        if kind<0 and not ticks and source<0:continue
        assert 0<=ticks<=255
        rows.append([i,name,source,ticks,kind,start,end])
        entries.append(f'[{i}]='+values([int(source>=0),ticks,kind+1,start]))
    s.table(run/'defense.csv','节点 路径 轻抗来源 轻抗计时 回避类别 开始帧 原结束字段',rows)
    return entries

def jump_landing_limit(run,condition):
    # 4300 reads an expression tree. It has no transition-frame limit.
    # Resolve its GUID in the original FSM and check the typed comparison.
    import struct,uuid
    from source import FSM
    raw=(run/FSM).read_bytes()
    key=uuid.UUID(condition['v3_Expression']).bytes_le
    at=raw.find(key,raw.index(b'RSZ\0'))
    while at>=0 and at+40<=len(raw):
        tree,=struct.unpack_from('<Q',raw,at+32)
        if (0<tree<=len(raw)-288 and raw[tree+192:tree+203]==b'CompareNode'
                and raw[tree+224:tree+233]==b'ValueNode' and raw[tree+256:tree+268]==b'CallbackNode'):
            op,=struct.unpack_from('<I',raw,tree+216)
            kind,limit=struct.unpack_from('<If',raw,tree+244)
            enums=json.loads((s.REASY/'source/resources/data/enums/mhrise_enums.json').read_text('utf-8-sig'))
            cmp={v['value']:v['name'] for v in enums['via.motion.tree.CompareNode.Operation']}
            if condition['v2_Condition'] and cmp.get(op)=='Le' and kind==10 and limit==18:
                return int(limit)
            raise ValueError(('jump landing comparison',op,kind,limit))
        at=raw.find(key,at+len(key))
    raise ValueError('jump landing expression missing')

def backspin_followups(node,mid,strikes):
    """GU bonus cuts for the two attached nodes only, in motion frames."""
    if node==4317:
        expected=(199,[(122,26,6,14),(123,24,10,15)])
        # Both original blades have cleared their respective works.
        extra=((122,32,6),(123,34,6))
    elif node==4316:
        expected=(200,[(124,0,6,14),(125,4,6,15),(126,8,6,14),(127,12,17,15)])
        # The original left and right windows end at F10 and F14.
        # Use their free intervals before F12 and the next turn's F0.
        extra=((125,10,2),(126,14,4))
    else:
        return []
    actual=(mid,sorted((s[9],s[0],s[1],s[8]) for s in strikes))
    if actual!=expected:
        raise ValueError(('unexpected backspin hit layout',node,actual))
    original={s[9]:s for s in strikes}
    result=[]
    for request,start,length in extra:
        cut=original[request].copy()
        cut[0:2]=[start,length]
        # New GU hit ID and collision, same blade and damage. The original
        # strikes alone drive gauge gain and the existing sharpness budget.
        cut[7]=cut[10]=0
        result.append(cut)
    return result

def emit(run):
    data,hits,params=[json.loads((run/(s+'.json')).read_text()) for s in ('fsm','hits','params')]
    req={h['id']:h for h in hits}
    midset={int(row['motion']) for row in csv.DictReader((run/'slots.csv').open(encoding='utf-8-sig'))}
    import reactions
    reactions.emit(run,data,midset)
    rows=[];events=[];gates=[];moves=[];fire=[];steps=[];field=[];jog=[];escapes=[]
    def angle(events):
        active=[(v['_AngleSetType'],v['_LimitAngle']) for k,v in events
                if k=='PlayerFsm2EventStateInitOption' and v['v1_Enabled']]
        # Some slide branches repeat the same enabled event twice.
        assert len(set(active))<=1 and all(0<=d<=180 for _,d in active)
        return active[0] if active else (0,0.)
    # A switch skill can set its angle on the selector's outgoing edge.
    # Keep this separate from the incoming command. The normal-mode A
    # shares 303/280 with the Archdemon branch, but does not enter 275.
    for i in (275,4054):
        assert [angle(e) for *_,e in data[i][2]]==[(3,0.),(3,0.)]
    for i,ends in ((298,[295,238]),(307,[295,238]),(4108,[4038,4092])):
        assert [t for t,*_ in data[i][2]]==ends
    for i in (302,4068):
        assert [angle(e) for *_,e in data[i][2]]==[(1,0.)]
    for i in (304,4095,4238,1850,1851,*range(4070,4086)):
        assert dict(data[i][1])['PlayerFsm2HormDir']['mType']==0
    for i in (235,4035,*range(4070,4086)):
        assert dict(data[i][1])['AngleSpeed']['_Type']==1
    for i in (1851,1863,1864,1867):
        assert dict(data[i][1])['AngleSpeed']['_Type']==0
    assert dict(data[4171][1])['AngleSpeed']['_Type']==10
    assert dict(data[4244][1])['AngleSpeed']['_Type']==8
    # Jumping Double Slash uses child states, not a 999-frame attack.
    # 4301 has a strike but deliberately has no motion of its own.
    air_end=dict(data[4298][1])['PlayerHitDeleteAction2']
    land_end=dict(data[4299][1])['PlayerHitDeleteAction2']
    assert air_end['_WorkId']==land_end['_WorkId']==1
    assert data[4297][2][0][0]==4298 and data[4297][2][0][4][0]==air_end['_Frame']==30
    assert [(t,k) for t,_,k,*_ in data[4300][2]]==[(4301,'ConditionUserVariable'),(4299,'')]
    assert dict(data[4301][1])['PlayerHitAction2']['_hitIndex']==113
    jump_limit=jump_landing_limit(run,data[4300][2][0][3])
    assert req[71]['_HitStartDelay']==jump_limit and req[113]['_HitStartDelay']==0
    assert req[113]['_HitEndDelay']==land_end['_Frame']==12
    assert req[71]['group']==req[113]['group']==1
    assert [v['_hitIndex'] for k,v in data[4028][1] if k=='PlayerHitAction2']==[70,71]
    assert req[70]['_HitStartDelay']<req[71]['_HitStartDelay']
    assert not any('HitAction' in k for k,v in data[4030][1])
    # The next state after these nodes is unconditional. Keep the
    # original command window and the target of the final jump.
    aliases={4097,4098,4099,4101,4102,4103,4120,4121,4126,4132,4133,308,4069,4086}
    def terminal(t):
        if t not in aliases:return t
        next_=[d for d,l,k,v,ti,ev in data[t][2] if not k]
        if len(next_)!=1:raise ValueError(('run transition',t,next_))
        return next_[0]
    into_run={236,237,238,241,293,295,296,297,4036,4037,4038,4041,4090,4091,4092,4094,
              4195,4197,4235,4236,4241,4242}
    from source import parse_rsz
    raw=(run/'playeruserdatawireskillsubtractgage.user.2').read_bytes()
    gauge,_=parse_rsz(raw,raw.index(b'RSZ\0'))
    costs=[gauge[i]['fields']['_SubtractGauge'] for i in gauge[-1]['fields']['_SkillData']]
    import source,struct
    shells=s.collisions(run,source.SHELL)
    def props(i,k):
        buf=(run/f'dualbladesshell00{i}_{k}.user.2').read_bytes()
        rows,_=parse_rsz(buf,buf.index(b'RSZ\0'))
        return next(x['fields'] for x in rows if x.get('fields'))
    mark=props(0,'move')
    final=props(1,'move')
    extra=props(2,'move')
    assert [props(i,'hit')['_hitDataIDList'] for i in range(3)]==[[0],[0],[1]]
    assert [x['_BaseDamage']for x in shells]==[75,4] and all(x['_SubRate']==0 for x in shells)
    raw=(run/'playeruserdataquestcommon.user.2').read_bytes()
    assert len(raw)==1832
    common=quest(raw)
    # Stand and airborne wirefall use the common damage-cancel timer.
    # Do not reuse roll/Swap Evade invulnerability or its equipment bonus.
    wire_types={i:dict(a)['PlayerFsm2EscapeMutekiTimer']['Type'] for i,(_,a,_) in enumerate(data)
                if dict(a).get('PlayerFsm2EscapeMutekiTimer',{}).get('Type')==1}
    assert wire_types=={1079:1,1086:1}
    escape_timers=common[-1]['fields']['_EscapeMutekiTimer']
    wire_inv=common[escape_timers[wire_types[1086]]]['fields']['_MutekiTimer']
    assert wire_inv==24
    drain=common[-1]['fields']['_DualBladesUseKijinStamina']
    assert drain==2 and ['SubStaminaDualBlades',{}] in data[136][1]
    normal,beast,swap=[struct.unpack_from('<f',raw,1088+4*i)[0] for i in (0,4,9)]
    assert abs(normal-7.9)<.001 and normal==beast and swap==28
    for i,(name,actions,edges) in enumerate(data):
        if i not in (1850,1851) and not name.startswith(('root.atk.','root.atk_kijin.','root.atk_start','root.utsusemi','root.wp_','root.esc_',
                'root.air_escape.','root.hunter_wire','root.escape_damage_','root.jump.','root.fall.','root.land.')):continue
        plays=[v for k,v in actions if k=='PlayerPlayMotion2']
        if len(plays)>1:raise ValueError((i,plays))
        play=plays[0] if plays else {}
        bank=play.get('v3_BankID',-1)
        mid=play.get('v4_MotionID',0)+{100:0,4:1000,0:2000}.get(bank,-10000)
        if mid not in midset:mid=0
        scale=play.get('v5_Speed',1.)
        first=len(gates)
        fields={}
        stop=entry=end=blend=0
        for j,(t,kind,k,v,timing,events2) in enumerate(edges):
            cut,start,mix,flags=timing or (0,0,0,0)
            cmd=v.get('CmdType',0)
            if (i not in into_run and 0<mid<1000 and k=='Stick' and cmd in (2,3)
                    and t in (4141,4142,4136,2968,2969,4035,250,806)):
                # A gate at F0 and a missing gate are distinct. The swap
                # branches test the live demon flag after applying the book.
                jog.append([i,cmd,int(v['CkFrame']),int(v['_CkEndFrame']),t,int(start),int(mix)])
            if i in into_run and k=='Stick' and cmd in (2,3,11,12,15):
                target=terminal(t)
                if target==4240:
                    # Shrouded Vault in normal mode chooses a left, right
                    # or forward running transition after the stick gate.
                    branch=[(d,p.get('CmdType',cmd),ti) for d,l,typ,p,ti,ev in data[t][2]
                            if l=='state' and typ in ('Stick','')]
                    assert [(d,key) for d,key,ti in branch]==[(4237,17),(4239,16),(4238,2)]
                    for d,key,ti in branch:
                        jog.append([i,key,int(v['CkFrame']),int(v['_CkEndFrame']),d,int(ti[1]),int(ti[2])])
                else:
                    assert target in (301,304,806,4095,4136,4141,4142,4238,4243) or 4070<=target<=4085
                    jog.append([i,cmd,int(v['CkFrame']),int(v['_CkEndFrame']),target,int(start),int(mix)])
            if i<3000 and k.startswith('PlayerFsm2Command') and (mid>=1000 or i==465):
                bit={37:0,38:1,39:2,21:3,2:3,22:4,24:5,1:6,196:7,29:5}.get(cmd)
                if bit!=None and bit not in fields:
                    fields[bit]=[1,int(v.get('StartFrame',0)),int(v.get('PreFrame',0))]
            if k=='Fsm2ConditionMotionEnd' and not end:
                stop,entry,end,blend=cut,start,t,mix
                # These landing links carry the original cut, blend and
                # planted foot through a single transition override.
                if t in (555,556,557,558,559,579,580,581,582,583,584):
                    branch=[(d,ti) for d,l,typ,_,ti,_ in data[t][2] if l=='state' and not typ]
                    assert len(branch)==1 and branch[0][1][:3]==timing[:3],(i,t,branch)
                    end=branch[0][0]
            nums=[int(v.get(x,0)) for x in ('StartFrame','EndFrame','PreFrame')]
            alt=[int(v.get('Kijin'+x,nums[j])) for j,x in enumerate(('StartFrame','EndFrame','PreFrame'))]
            wp=v.get('_ConditionWpEnum',0)
            if k.startswith('PlayerFsm2Command') and cmd in CMD:
                az,degrees=angle(events2)
                dest=terminal(t) if 4070<=i<=4085 or i==4095 else t
                if i in (4265,4270) and t in (313,4125) and cmd==37:
                    # Accept the short stick+ZL/X press before the F30
                    # gate without moving the actual launch any earlier.
                    nums[2]=max(nums[2],12)
                    alt[2]=max(alt[2],12)
                if i==4270 and t==4172 and cmd==1:
                    # Allow the second A during the ascent. A subsequent
                    # command can replace it right up to the F55 gate.
                    assert nums[0]==alt[0]==55
                    nums[2]=alt[2]=40
                row=[dest,cmd,*nums,*alt,int(start),int(mix),wp,az,round(degrees*65536/360)]
                gates.append(row)
                rows.append([i,name,bank,play.get('v4_MotionID',''),round(scale,3),j,CMD[cmd],*nums,*alt,wp,t,data[t][0],start,mix,az,degrees])
        # GU adaptation. The source end action (4313) has no command
        # before the floor test. Keep the F16 final pair, then allow a
        # deliberately requested aerial Spiral Slash on the active book.
        if i==4313:
            assert mid==201 and len(gates)==first
            gates.append([4125,37,17,0,16,17,0,16,0,6,0,1,0])
            rows.append([i,name+' [GU]',bank,mid,scale,0,'ZL+X',17,0,16,17,0,16,0,4125,data[4125][0],0,6,1,0])
        aim=[]
        if fields:
            field.append(f'[{i}]={{'+','.join('[%d]=%s'%(bit,values(x)) for bit,x in fields.items())+'}')
        for k,v in actions:
            if k in ('PlayerHitAction2','DualBladesHitAction2'):
                aim.append((v['_hitIndex'],v['_workId'],v['_PadType'],v['_CameraType'],not v['_isDelete']))
            if k=='PlayerHitAction2OverrideUsedHitAction':
                for j,rid in enumerate(v['_hitIndexArray']):
                    aim.append((rid,j,v['_PadType'][j],v['_CameraType'][j],False))
        strikes=[]
        for hid,work,pad,cam,carry in aim:
            h=req[hid]
            pos=h['_HitStartDelay']
            times=[pos]
            for delay in h['_HitIDUpdateDelaies']:
                pos+=delay
                times.append(pos)
            assert not h['_HitIdUpdateLoopNum'],(hid,h)
            for j,at in enumerate(times):
                duration=times[j+1]-at if j+1<len(times) else h['_HitEndDelay']
                if i==4028 and hid==71:
                    assert work==1 and carry and len(times)==1
                    duration=int(air_end['_Frame'])-at
                if not duration and len(times)>1:
                    duration=times[-1]-times[-2]
                hit=[at,duration,h['_BaseDamage'],round(100*h['_SubRate']),round(100*h['_DebuffRate']),
                     round(100*h['_PartsBreakRate']),h['_HitStopTime'],h['_SpecialPoint'],12+h['group'],hid,
                     h['_ReduceSharpnessRate']*100,work,pad,cam,int(carry)]
                strikes.append([int(x) for x in hit])
                events.append([i,mid,hid,h['name'],h['group'],at,duration,h['_BaseDamage'],round(h['_SubRate'],3),
                    round(h['_DebuffRate'],3),h['_SpecialPoint'],pad,cam])
        for cut in backspin_followups(i,mid,strikes):
            strikes.append(cut)
            hid=cut[9]
            events.append([i,mid,hid,'[GU 追加] '+req[hid]['name'],cut[8]-12,cut[0],cut[1],
                           cut[2],cut[3]/100,cut[4]/100,cut[7],cut[12],cut[13]])
        if i==4190:assert len(strikes)==16
        cost=sum(v['_SubGuage'] for k,v in actions if k=='DualBladesSubKijinKyoukaGuage')
        stamina=sum(v['_staminaValue'] for k,v in actions if k in ('SubStamina','SubStaminaForUtsusemi'))
        action=dict(actions)
        # Escape owns the elemental/blast event. MutekiTimer and the DB
        # reflex type describe other mechanics, even on the same motion.
        if mid and 'Escape' in action:
            cue=action['Escape']
            kind=cue['_EscapeType']
            frame=cue['_ElementDebuffReduceFrame']
            assert kind in (0,2,3) and 0<=frame<=255 and frame==int(frame)
            # GU uses the full roll tier for Roll and Air and half for Step.
            escapes.append([i,name,bank,play['v4_MotionID'],kind,int(frame),int(kind==2)])
        inv=action.get('PlayerFsm2MutekiTimer',{})
        if i in wire_types:
            assert not inv
            inv={'_AddFrame':0,'_AddTime':wire_inv}
        wire=action.get('HunterWire',{})
        impulse=action.get('PlayerFsm2AccelSet',{})
        land=next((t for t,l,k,v,tim,ev in edges if k=='IsGround'),0)
        if wire or inv or impulse or land:
            num=wire.get('_useNum',0) or (costs[wire['_WireSkill']] if wire else 0)
            t=[int(inv.get('_AddFrame',0)),int(inv.get('_AddTime',0)),num,int(wire.get('_recastTime',0)),land]
            force=[*impulse.get('Accel',[0]*3)[1:3],impulse.get('AccelResist',[0]*3)[1]]
            steps.append(f'[{i}]='+values(t+[cfloat(y*100) for y in force]))
        if mid or first!=len(gates) or strikes:
            moves.append(f'[{i}]='+values([mid,first,len(gates)-first,len(fire),len(strikes),cost,
                          int(stamina),int(stop),int(end),int(entry),int(blend),cfloat(scale)]))
        fire.extend(sorted(strikes,key=lambda x:x[0]))
    assert {r[0] for r in escapes}=={5,465,236,237,238,241,293,295,296,297,4036,4037,4038,4041,
                                      4090,4091,4092,4094,*range(2943,2947),*range(2974,2978)}
    s.table(run/'escape.csv','node name bank mot EscapeType ElementDebuffReduceFrame GU_mode',escapes)
    resist=defense(run,data,params)
    with (run/'moves.h').open('w') as header:
        print(f'enum {{ JUMP_LAND_LIMIT={jump_limit} }};',file=header)
        print(f'enum {{ BIND_TIME={round(mark["_lifeTime"]*60)}, BIND_ADD={mark["_addDamage"]}, '
              f'BIND_MV={shells[0]["_BaseDamage"]}, BIND_EXTRA={shells[1]["_BaseDamage"]}, '
              f'BIND_FINISH_DURATION={shells[0]["_HitEndDelay"]}, BIND_EXTRA_DURATION={round(extra["_lifeTime"]*60)}, '
              f'BIND_CAMERA={final["_CameraType"]}, BIND_PAD={final["_PadType"]} }};',file=header)
        print('#define ESCAPE_INV '+cfloat(normal)+'\n#define PIONEER_INV '+cfloat(swap),file=header)
        print('#define KIJIN_DRAIN '+cfloat(drain*.2),file=header)
        print('static const struct Gate gates[]={\n'+',\n'.join(map(values,gates))+'};',file=header)
        assert set(x[0] for x in jog)==into_run|{545,571,4202,2943,2944,2945,2946,2952,2953,2962,2963,2974,2975,2976,2977}
        for n in (2968,2969):
            assert [(t,k) for t,l,k,v,_,_ in data[n][2]]==[(4035,'DualBladesIsKijin'),(250,'')]
        assert any(i==545 and start==0 for i,_,start,*_ in jog)
        print('static const struct Jog {unsigned short from,key,start,end,to,entry,blend;} jog[]={\n'+',\n'.join(map(values,jog))+'};',file=header)
        print('static const struct Strike strikes[]={\n'+',\n'.join(map(values,fire))+'};',file=header)
        print('static const struct Move moves[4602]={\n'+',\n'.join(moves)+'};',file=header)
        print('static const struct FieldGate {unsigned char valid,start,pre;} field_gate[3000][8]={\n'+',\n'.join(field)+'};',file=header)
        print('static const struct Special {unsigned short start,inv,cost,time,land;float up,ahead,gravity;} special[4602]={\n'+',\n'.join(steps)+'};',file=header)
        print('static const struct Defense {unsigned char light,time,evade,first;} defense[4602]={\n'+',\n'.join(resist)+'};',file=header)
        print('static const struct DbEscape {unsigned short id;unsigned char frame,mode;} db_escapes[]={\n'+
              ',\n'.join(values([r[0],*r[-2:]]) for r in escapes)+'};',file=header)
        for key,value in params[-1].items():
            if key.startswith('_SharpnessRecoveryBuffEscapeFrameSetting'):continue
            print('#define DB'+key,cfloat(value),file=header)
    s.table(run/'routes.csv','前节点 路径 库 MOT 倍速 顺序 输入 起 止 预约 鬼人起 鬼人止 鬼人预约 武器条件 目标节点 目标路径 起播 混合 转向 限角度',rows)
    s.table(run/'jog.csv','前节点 摇杆 起 止 目标节点 起播 混合',jog)
    s.table(run/'hits.csv','节点 动作 请求 名称 形状 开始 持续 动作值 属性 异常 鬼人槽 震动 镜头',events)
    print('Source commands',len(rows),'hit windows',len(events),'configured nodes',len(moves))
if __name__=='__main__':
    import sys
    from source import checked
    emit(checked(sys.argv[1]))
