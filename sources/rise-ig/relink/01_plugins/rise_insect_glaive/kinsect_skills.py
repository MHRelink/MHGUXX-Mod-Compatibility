"""Map GU growth paths to Sunbreak Kinsect actions. Only the active
quest uses the mapping. The equipped ID and the save format stay in GU."""
from ig_source import s,parse_rsz
from motions_ig import table,vals

# Explicit policy for the two catalogs, independent of their row numbers.
# A GU species with no special action still uses GU's own passive bonuses.
BASIC,QUICK,DUST,ASSIST=0,1,2,3
LABELS=('heal','dual_def','economy','triple','dual_atk','dual_spd','auto_speed',
        'recovery','multi','quick','hover','extract_cloud','vortex','max','stock')
SOURCE_TYPE=(0,3,2,1)
def counterpart(trait):
    i,kind,family,*_=trait
    if not i:return 14
    if family==QUICK:
        # GU 58/24 and the advanced speed lines can charge away from
        # the wrist. Distinguish the pure-speed and multiple-hit paths.
        if i in (4,15):return 3
        if i in (5,16):return 8
        if i in (9,20):return 9
        if i in (10,21,24,28,31):return 10
    if family==DUST:
        if i in (7,18):return 6
        if i in (8,19):return 12
        if i in (26,29):return 2
        if i in (27,30):return 7
    if family==ASSIST:
        if i in (2,13):return 4
        if i in (3,14):return 1
        if i in (6,17):return 5
        if i in (11,22,23):return 11
    if family==BASIC and i in (1,12,25):return 0
    raise ValueError(trait)

def emit_skills(run,f,traits,params,owner,g,byid):
    aux=run/'insect_aux'
    if aux.resolve()!=aux:raise ValueError(aux)
    aux.mkdir(exist_ok=True)
    raw=aux/'insectbasedata.user.2'
    if not raw.is_file():s.extract(aux,['data/define/player/weapon/insect/'+raw.name])
    data=raw.read_bytes()
    rows=parse_rsz(data,data.index(b'RSZ\0'))[0]
    catalog={}
    for row in rows[1:-1]:
        p=row['fields']
        catalog[p['_InsectButtleType'],p['_InsectAtkType'],p['_InsectSkillId']]=(p['_SortId'],p['_DustType'])
    assert len(catalog)==26
    skills=[];audit=[];dust=[]
    for trait in traits:
        i,kind,family=trait[:3]
        skill=counterpart(trait)
        which,powder=catalog[SOURCE_TYPE[family],kind-1,skill] if skill!=14 else (-1,0)
        assert i==len(skills)
        skills.append(skill);dust.append(powder)
        audit.append([i,kind,family,which,skill,LABELS[skill],powder])
    assert set(r[3]for r in audit[1:])==set(range(26))
    table(run/'kinsect_skills.csv','species gu_kind family rise_sort skill action powder',audit)
    assert dict(owner[4226][1])['InsectGlaiveRequestChangeInsectState']['_State']==5
    commands=[(n,t,v) for n,(_,_,edges) in enumerate(owner) for t,k,c,v,_,_ in edges
              if t in (319,320) and c=='PlayerFsm2CommandInsectGlaive']
    assert len(commands)==64 and all(v['CmdType']==7 and v['_ConditionWpEnum']==7 for n,t,v in commands)
    assert [dict(g[n][1])['IG_InsectHitAction']['_hitType'] for n in (2,6,19)]==[0,4,82]
    assert dict(g[19][1])['IG_InsectHoverChargeUpdateHitID']['_workId']==0
    assert [dict(g[n][1])['Fsm2ActionPlayMotion']['v4_MotionID']for n in (9,17,11,16)]==[11,12,10,7]
    assert [byid[i]['_BaseDamage']for i in (4,44,46,48,82)]==[65,8,15,65,32]
    print('static const unsigned char kin_bonus[]='+vals(skills)+';',file=f)
    print('static const unsigned char kin_dust[]='+vals(dust)+';',file=f)
    names=('ARM_RATE','HOVER_RATE','AUTO_RATE','HIT_CAP','HIT_PERIOD','ARM_RESUME',
           'ABSORB_DRAIN','SHELL_TRIGGER','SHELL_HIT','SHELL_MISS','HEAL')
    keys=('ChargeSpeed','HoverChargeSpeed','HoverChargeAutoSpeed','HoverChargeMaxHit',
          'HoverChargePeriodicUpdateHitIdFrame','HoverChargeRecoveryValue','AbsorbStaminaReduse',
          'ExtractShellMaxHitCount','ExtractShellSuccessHitCount','ExtractShellMissHitCount',
          'InsectHealSkillHealValue')
    values=[params['_'+key] for key in keys]
    assert values==[20,56,35,5,10,56,12,36,3,1,30]
    print('enum { '+', '.join(f'KIN_{k}={int(v)}'for k,v in zip(names,values))+' };',file=f)
    print('Kinsect skill gates',len(commands),'source',len(catalog),'GU',len(audit)-1)
