"""Switch Kinsect hit catalog and the explicit GU growth mapping.
No saved equipment records or character data are used to generate this table.
"""
from pathlib import Path
import struct,sys
from ig_source import s,checked,parse_rsz,collisions,actions
from motions_ig import bm,arc_tool,table,vals

USER='playeruserdataig_insect.user.2'
COL='ig_insect.rcol.20'
FSM='ig_insect.motfsm2.43'
FAMILY=['Normal','Quick','Dust','JointStruggle']
def families():
    raw=(bm.GU_ROMFS/'nativeNX/table/insectData.isd').read_bytes()
    # Serialized type is u32. mIndex, then mType ... mEx[5], mSkill[5].
    if len(raw)!=1512 or struct.unpack_from('<I',raw,4)[0]!=32:raise ValueError('GU InsectData')
    for index in range(32):
        r=raw[8+47*index:8+47*(index+1)]
        assert struct.unpack_from('<I',r)[0]==index and r[4] in (0,1,2)
        ex,skill=r[21:26],r[26:31]
        family=2 if (15 in skill or 16 in skill) else 3 if (15 in ex or 14 in skill) else 1 if (
            7 in skill or 8 in skill or 12 in skill) else 0
        # Map additional GU growth branches to the six Rise forms which
        # have no skill-tag match. Nothing is written to insectData.isd.
        if index in (2,3,6,13,14,17):family=3
        if index in (26,27,29,30):family=2
        yield (index,r[4],family,*r[14:17],':'.join(map(str,ex)),':'.join(map(str,skill)))

def emit(run):
    missing=[p for p in ['player/userdata/'+USER,'player/hit/'+COL,'player/fsm/insectglaive/'+FSM]
             if not (run/Path(p).name).is_file()]
    if missing:s.extract(run,missing)
    import json
    cache=run/'insect_fsm.json'
    if not cache.exists():cache.write_text(json.dumps(actions(run,FSM),default=str),encoding='utf8')
    graph=json.loads(cache.read_text(encoding='utf8'))
    assert len(graph)==43 and dict(graph[8][1])['IG_InsectHitAction']['_hitType']==42
    assert dict(graph[14][1])['IG_InsectInsectThrowUpdateHitID']['_workId']==1
    owner=json.loads((run/'fsm.json').read_text(encoding='utf8'))
    escape=[dict(owner[i][1])['InsectGlaiveRequestWireEscapeSameAttack']for i in (3999,4000,4001)]
    assert escape[0]==escape[1]==escape[2]
    raw=(run/USER).read_bytes()
    rows,_=parse_rsz(raw,raw.index(b'RSZ\0'))
    params=rows[-1]['fields']
    hit,shape=collisions(run,COL)
    assert len(hit)==82 and shape[0][0][2]==1 and shape[0][0][-1]==100.
    byid={k['id']:k for k in hit}
    reach=json.loads((run/'params.json').read_text())[0]['_InsectDashSuccessDistance']
    loops=[dict(owner[i][1]) for i in (4202,4210)]
    accel,back='InsectGlaiveInsectDashAccel','InsectGlaiveInsectDashReturnOrder'
    assert all(loops[0][k]==loops[1][k]for k in (accel,back))
    def state(i):return dict(owner[i][1])['InsectGlaiveRequestChangeInsectState']['_State']
    assert [state(i)for i in (4200,4201,4207,4209)]==[4,4,3,3]
    wire='InsectGlaiveInsectDashWireCreate'
    delays=[dict(owner[i][1])[wire]['_DelayFrame']for i in (4200,4201,4207,4209)]
    assert delays==[0,0,20,30]
    d=loops[0][accel];pickup=loops[0][back];late=dict(owner[4204][1])[back]
    glide=[round(100*v)for v in (reach,params['_InsectDashAttackLength'],params['_InsectDashAttackDawnLength'],
             params['_InsectDashAttackSpeed'],pickup['_Distance'],pickup['_Speed'],late['_Distance'],late['_Speed'],
             d['TargetPos'][2],dict(owner[4209][1])[wire]['_EndPos'][1])]
    glide+=list(map(int,[d['_TargetReachTime'],d['_NoTargetReachTime'],d['_UpdateEndFrame'],*delays[2:]]))
    assert glide==[2000,1300,200,65,300,80,200,200,1000,150,25,20,25,20,30]
    assert [round(d[k]*100,2)for k in ('_TargetGravity','_NoTargetGravity')]==[-1,-.8]
    traits=list(families())
    # GU's native flight work is based on the shell hit table, with
    # in-game power, Kinsect type, element and equipment already applied.
    raw,v,entries=arc_tool.read_entries(bm.GU_ROMFS/'nativeNX/arc/shell/pl/w13.arc')
    hdp,=[arc_tool.unpack_one(raw,e)[0]for e in entries if e['name'].endswith('pl_w13_000_hitdata')]
    if v!=17 or hdp[:4]!=b'HDS\0' or struct.unpack_from('<H',hdp,20)[0]!=22:raise ValueError('GU base Kinsect work')
    audit=[]
    for fi,name in enumerate(FAMILY):
        level=rows[params['_InsectThrow'+name+'Insect']]['fields']
        for count in range(4):
            data=rows[level['Level'+str(count)]]['fields']
            for blunt in (0,1):
                request=data['_HitIndex']+blunt
                h=byid[request]
                assert request==50+fi*2+count*8+blunt and h['group']==0
                assert h['_SubRate']==1 and h['_DebuffRate']==1
                audit.append([fi,count,blunt,request,data['_MaxHit'],round(data['_PeriodicUpdateHitIdFrame']),
                    h['_BaseDamage'],h['_BasePiyoValue'],h['_BaseStaminaDamage'],round(h['_PartsBreakRate']*100)])
    table(run/'kinsect_species.csv','id type family power weight speed extract_preference skill',traits)
    table(run/'kinsect_throw.csv','family count blunt request hits interval mv stun exhaust part',audit)
    table(run/'kinsect_hits.csv','id name mv stun exhaust part',
          [[r['id'],r['name'],r['_BaseDamage'],r['_BasePiyoValue'],r['_BaseStaminaDamage'],r['_PartsBreakRate']] for r in hit])
    with (run/'kin_data.h').open('w',encoding='ascii')as f:
        print('static const unsigned char insect_family[]='+vals(r[2]for r in traits)+';',file=f)
        print('static const unsigned char insect_kind[]='+vals(r[1]for r in traits)+';',file=f)
        names='RANGE LENGTH DROP SPEED NEAR BACK LATE FAST REACH HEIGHT TARGET FREE END AIR GROUND'.split()
        print('enum { '+', '.join(f'GLIDE_{k}={v}' for k,v in zip(names,glide))+' };',file=f)
        print('static const struct ThrowSpec{unsigned char req,hits,interval,mv,stun,exhaust,part;} throw_specs[]={',file=f)
        for r in audit:print(vals(r[3:])+',',file=f)
        print('};',file=f)
        print('enum { GU_KIN_BASE=22, THROW_LENGTH=%d, THROW_SPEED=%d, RETURN_HEAL=%d, RETURN_TIME=%d };'%(
            round(100*params['_InsectThrowAttackLength']),round(100*params['_InsectThrowAttackSpeed']),
            params['_WireEscapeHeal'],round(60*params['_WireEscapeStaminaBuffTimer'])),file=f)
        assert params['_WireEscapeStaminaBuffRate']==.5 and byid[42]['_BaseDamage']==byid[43]['_BaseDamage']
        print('enum { RETURN_REACH=%d, RETURN_RADIUS=%d, RETURN_SWEEP=%d, RETURN_MV=%d, RETURN_KO=%d, RETURN_DRAIN=%d };'%(
            round(100*escape[0]['_FrontLength']),round(100*escape[0]['_Radius']),round(escape[0]['_Time']),
            byid[42]['_BaseDamage'],byid[43]['_BasePiyoValue'],byid[43]['_BaseStaminaDamage']),file=f)
        from kinsect_tracks import emit_tracks
        emit_tracks(run,f,owner,byid,json.loads((run/'params.json').read_text())[0])
        from kinsect_skills import emit_skills
        emit_skills(run,f,traits,params,owner,graph,byid)
        from kinsect_shells import emit_shells
        emit_shells(run,f,params)
    print('Kinsect',len(traits)-1,'species',len(hit),'hits',len(audit),'throw rows')

if __name__=='__main__':emit(checked(sys.argv[1]))
