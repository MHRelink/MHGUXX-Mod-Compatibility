"""Guard W13 field joins, directional starts, vaults and deflection with the original motion graph."""
import math,json
from pathlib import Path
import motions_ig as m
EXTRA = (2016, 2041, 2022, 2020)
STARTS = (*range(2005,2011),*range(2023,2029))


def stride_routes(g):
    rows=[]
    for i in (5,33,34,1899,1901,1903,1904,1907,1908,1909,1910,*range(1913,1919),
              *range(1921,1929),1930,2418,2943,2951):
        for j,kind,key,params,t,*_ in g[i][2]:
            if j not in (67,68,1849,1850,1863,1866):continue
            if kind!='state' or key not in ('Stick','Fsm2ConditionMotionEnd'):
                raise ValueError((i,j,key))
            if key=='Stick' and (params['_CkEndFrame']!=999 or params['CmdType'] not in (1,2,3,6)):
                raise ValueError((i,j,params))
            record=(i,j,params.get('CmdType',0),params.get('CkFrame',0),*t[:3])
            if any(x!=int(x) or not 0<=x<256 for x in record[2:]):
                raise ValueError(record)
            rows.append(tuple(map(int,record)))
    if len(rows)!=50:raise ValueError(('field joins',len(rows)))
    return ('/* W13 Quest FSM. See w13_bank_rules.stride_routes. */\n'
            'static const struct StrideRoute {unsigned short from,to;unsigned char key,begin,cut,first,mix;} joins[]={\n'+
            ''.join('    {'+','.join(map(str,r))+'},\n' for r in rows)+'};\n')

def verify_fsm(source):
    g = json.loads((source/'fsm.json').read_text(encoding='utf8'))
    header=(Path(__file__).parent/'w13_joins.inc').read_text(encoding='utf8')
    if header.strip()!=stride_routes(g).strip():raise ValueError('W13 field routes changed')
    for i,want in {1847:(50,1),1848:(50,2),1843:(50,3),1844:(50,4),1862:(0,29),
                   1863:(50,6),2421:(50,7),2422:(0,122),1869:(0,117),1851:(0,41),
                   1859:(0,16),2606:(0,14),1878:(0,39),1879:(0,40)}.items():
        entries = {(x['v3_BankID'],x['v4_MotionID']) for k,x in g[i][1]
                   if k in ('PlayerPlayMotion2','PlayerPlayMotion2OverrideTransition')}
        if want not in entries:
            raise ValueError((i,want,entries))
    for i,key in [(1866,'ChangeDashSpeed'),(1869,'SubStaminaDash'),
                  (2421,'SubStaminaDashByEnemy'),(2422,'SubStaminaDashEscape')]:
        if key not in dict(g[i][1]):
            raise ValueError((i,key))
    gates=[]
    for i,j in [(1847,1863),(1848,1863),(1843,1862),(1844,1862),(1857,1863)]:
        times, = [e[4][:3] for e in g[i][2] if e[0]==j and e[2]=='Fsm2ConditionMotionEnd']
        gates.append(tuple(times))
    if gates!=[(30,26,20),(30,0,20),(40,36,20),(40,0,20),(30,26,20)]:
        raise ValueError(gates)
    for i,j,want in [(1847,1852,(20,18,10)),(1848,1852,(20,18,10)),(1857,1852,(20,18,10)),
                     (1859,1852,(4,4,10)),(1851,1852,(4,4,10)),
                     (1859,5,(12,8,4)),(1851,5,(16,16,4))]:
        data, = [e for e in g[i][2] if e[0]==j and e[2]=='PlayerFsm2Command']
        if (data[3]['StartFrame'],data[3]['PreFrame'],data[4][2])!=want:
            raise ValueError((i,j,data))
    for i,mid in [(2417,123),(2418,126),(2423,124),(2424,125),(2425,124)]:
        motion=dict(g[i][1])['PlayerPlayMotion2']
        if (motion['v3_BankID'],motion['v4_MotionID'],motion['v5_Speed'])!=(0,mid,1):
            raise ValueError((i,motion))
    starts=[(j,k) for j,kind,k,*_ in g[2419][2] if kind=='start']
    if starts!=[(2425,'BaseIsPlEquipSkill096'),(2423,'')]:
        raise ValueError(starts)
    if [(i,j) for i in (2421,2422) for j,_,k,v,*_ in g[i][2]
            if k=='PlayerFsm2Command' and v['CmdType']==24]!=[(2421,5),(2422,94)]:
        raise ValueError('W13 escape entry changed')
    if g[94][2][-1][:2]!=[2417,'start'] or g[2417][2][0][0]!=2419:
        raise ValueError('W13 dive motion chain changed')
    for i,z in ((2423,10),(2425,13)):
        accel=dict(g[i][1])['PlayerFsm2AccelSet']
        if [round(x*100,3) for x in accel['Accel']+accel['AccelResist']]!=[0,4,z,0,-.22,0]:
            raise ValueError((i,accel))
    run,roll,end=g[2418][2]
    if (run[0],run[3]['CkFrame'],roll[0],roll[3]['StartFrame'],roll[3]['PreFrame'],end[0])!=(1866,90,5,96,4,1863):
        raise ValueError('W13 landing gates changed')
    for entry,mid,dest,frame,blend in ((1849,22,1863,0,10),(1850,20,1866,26,0)):
        starts=[v['CkFrame']for n,_,kind,v,*_ in g[5][2]if kind=='Stick'and n==entry]
        actions=[(v['v3_BankID'],v['v4_MotionID'])for k,v in g[entry][1]if k=='PlayerPlayMotion2']
        leave=[e[:3] for n,_,kind,v,e,*_ in g[entry][2] if n==dest and kind=='Fsm2ConditionMotionEnd']
        if starts!=[40] or (0,mid) not in actions or leave!=[[0,frame,blend]]:
            raise ValueError((entry,starts,actions,leave))

def field_clip(field,mid):
    key=mid-2000
    clip=m.bm.convert(field,key,fps=60)
    if mid in STARTS:
        # End at the FSM handoff. A stock GU backward start waits for the
        # physical clip end before 2/4 can advance to 2/5.
        clip['frames']=31 if mid<=2010 else 41
        for t in clip['tracks']:t['values']=t['values'][:clip['frames']]
    root,=(t for t in clip['tracks'] if t['usage']==4)
    vals=root['values']
    y=[round((v[1]-vals[0][1])*10)for v in vals]
    root['values']=m.bm.relative_root(vals,keep_y=False)
    if key in (6,7,9,10,16,24,25,27,28,41):
        # GU has already turned towards the stick. Express both pelvis
        # and root in that frame, retaining the trajectory of each foot.
        yaw=m.bm.root_turn_angles(field,key)[:clip['frames']]
        end=yaw[-1]
        expected=90 if key in (6,9,24,27) else 180
        if abs(abs(math.degrees(end))-expected)>.05:
            raise ValueError((mid,end))
        m.bm.split_root_rotation(clip,[end]*len(yaw),keep_root_track=False)
        c,s=math.cos(end),math.sin(end)
        root['values']=[(c*x-s*z,h,s*x+c*z,1.)for x,h,z,*_ in root['values']]
        if root['values'][-1][2]<=40:raise ValueError((mid,root['values'][-1]))
    clip.update(native_index=2,loop_in_engine=False)
    return clip,y,root['values'][-1][:3]

def recoil_gates(g):
    assert [e[:2] for e in g[237][2]]==[[472,'start']]
    assert [e[:2] for e in g[473][2]]==[[236,'state']]
    a,b,c,d=g[472][2]
    assert [(e[0],e[2])for e in (a,b,c,d)]==[(473,'PlayerFsm2Command'),(247,'Stick'),
        (231,'Fsm2ConditionMotionEnd'),(270,'PlayerFsm2CommandInsectGlaive')]
    def key(e):
        k=e[3]
        return (k['CmdType'],k['StartFrame'],k['EndFrame'],k['PreFrame'],*e[4][:3])
    assert key(a)==(24,55,0,8,0,0,10) and key(d)==(3,40,65,10,0,0,10)
    assert (b[3]['CmdType'],b[3]['CkFrame'],b[3]['_CkEndFrame'],*b[4][:3])==(3,90,999,0,0,4)
    assert c[4][:3]==[0,0,10]
    motion=dict(g[472][1])['PlayerPlayMotion2']
    assert (motion['v3_BankID'],motion['v4_MotionID'],motion['v5_Speed'])==(100,404,1)
    return ((236,24,55,0,8,0,10,0,0,0),(247,255,90,0,0,0,4,0,0,0),(270,3,40,65,10,0,10,0,0,0))



START={162:(0,77,161,164,60,120),474:(0,79,479,489,62,100),478:(0,79,480,489,62,100),
       536:(100,74,535,540,60,60),561:(100,75,563,562,60,60)}
DROPS={164:(1929,1902,1900),489:(1929,1902,1900),540:(539,548),562:(573,568)}
LAND={1900:(1901,1899),1902:(1904,1903),1929:(1928,1930),539:(544,538),548:(549,547),
      573:(572,574),568:(567,569)}
def cliff_report(src):
    g=json.loads((src/'fsm.json').read_text(encoding='utf8'))
    def action(i,k):
        a,=[v for t,v in g[i][1] if t==k]
        return a
    def motion(i):
        m=action(i,'PlayerPlayMotion2')
        return m['v3_BankID'],m['v4_MotionID']
    for i,(bank,mid,loop,land,med,big)in START.items():
        timer=action(i,'CountJumpTimer')
        assert motion(i)==(bank,mid) and timer==dict(_MiddleStartTime=med,_LargeStartTime=big,_Type=0)
        assert [(e[0],e[2])for e in g[i][2]if e[2]in ('IsGround','Fsm2ConditionMotionEnd')]==[(land,'IsGround'),(loop,'Fsm2ConditionMotionEnd')]
    for i,leaves in DROPS.items():
        edges=g[i][2]
        if i==489:
            assert edges[-1][0]==926 and edges[-1][2]=='IsSlidingForJump'
            edges=edges[:-1]
        assert tuple(e[0] for e in edges)==leaves
        assert [q[3].get('_CheckLandType')for q in edges]==([2,1,None]if len(leaves)==3 else [2,None])
    for i,(run,still)in LAND.items():
        assert [(e[0],e[2])for e in g[i][2]]==[(run,'Stick'),(still,'')]
    ids=[*START,*[x[2]for x in START.values()],*[i for pair in LAND.values() for i in pair],545,546,570,571]
    fields='node bank MOT rank condition command replace weapon_condition begin end pre dest direct cut entry blend flags'.split()
    rows=[]
    for i in ids:
        bank,mid=motion(i)
        for rank,(dst,kind,key,v,tm,events)in enumerate(g[i][2]):
            if kind!='state' or key not in ('PlayerFsm2Command','PlayerFsm2CommandInsectGlaive','Stick','IsGround','Fsm2ConditionMotionEnd'):continue
            via=g[dst][2]
            direct=via[0][0] if len(via)==1 and not via[0][2] else dst
            rows.append([i,bank,mid,rank,key,v.get('CmdType',''),v.get('replaceType',''),v.get('_ConditionWpEnum',''),
                v.get('StartFrame',v.get('CkFrame','')),v.get('EndFrame',v.get('_CkEndFrame','')),v.get('PreFrame',''),dst,direct,*tm])
    assert all(len(r)==len(fields) for r in rows)
    return [fields,*rows]
