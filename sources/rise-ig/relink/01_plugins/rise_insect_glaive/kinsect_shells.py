"""Collect Switch IG powder, charge and delayed collision data.
Order of the sub-tables is the hit request ID, not the displayed name."""
from pathlib import Path
import struct
from ig_source import parse_rsz,s
from motions_ig import table,vals
COL='insectglaive_shell_collider.rcol.20'
BODY='insectglaive_shell_body_collider.rcol.20'
MOVES={1:'poison paralyze bomb heal',2:'slash blow slash_replaced blow_replaced slash_replacee blow_replacee',
       20:'extractpowder',40:'absorb',50:'coalescence'}

def emit_shells(run,f,params):
    d=run/'insect_aux/shell'
    if d.resolve()!=d:raise ValueError(d)
    d.mkdir(parents=True,exist_ok=True)
    root='player/shell/insectglaive/shell/'
    keys=[root+'collision/'+COL]
    for family,names in MOVES.items():
        for name in names.split():
            keys.append(root+f'insectglaiveshell{family:03d}/user_data/move/{name}_move.user.2')
    fresh=[key for key in keys if not(d/Path(key).name).exists()]
    if fresh:s.extract(d,fresh)
    # The damage receiver in the powder prefab is separate from the
    # eventual blast. Do not use the 300 cm blast as the trigger volume.
    if not (d.parent/BODY).exists():s.extract(d.parent,[root+'collision/'+BODY])
    body=(d.parent/BODY).read_bytes()
    assert struct.unpack_from('<II',body,4)==(1,1)
    group,=struct.unpack_from('<Q',body,48)
    num,shape=struct.unpack_from('<I4xQ',body,group+32)
    kind,x,y,z,r=struct.unpack_from('<I4x4f',body,shape+72)
    assert num==kind==1 and not(x or y or z) and r==1.5
    print('enum { CLOUD_TOUCH='+str(round(r*100))+' };',file=f)
    def movement(key):
        data=(d/(key+'_move.user.2')).read_bytes()
        rows=parse_rsz(data,data.index(b'RSZ\0'))[0]
        return rows[-1]['fields']
    b=(d/COL).read_bytes()
    groups,_,requests=struct.unpack_from('<3Q',b,48)
    rows=s.collisions(d,COL)
    assert len(rows)==16
    audit=[]
    for i,hit in enumerate(rows):
        req,g,_,_,pos=struct.unpack_from('<4IQ',b,requests+i*48)
        count,_,shape=struct.unpack_from('<IIQ',b,groups+g*80+32)
        kind,x,y,z,r=struct.unpack_from('<I4x4f',b,shape+72)
        assert i==req and count==1 and kind==(2 if i==0 else 1) and not(x or y or z)
        name=b[pos:pos+128].decode('utf-16le',errors='ignore').split(chr(0))[0]
        def value(key):return int(hit['_'+key])
        times=list(map(int,hit['_HitIDUpdateDelaies']))
        assert not hit['_HitIdUpdateLoopNum']
        if i in (5,6,8,9,10,11):
            assert times==[10,20,4] and value('HitStartDelay')==40
            assert value('BaseDamage')==20 and value('BasePiyoValue')==(0 if i in (5,8,10)else 15)
        audit.append([req,g,name,round(100*r),value('BaseDamage'),value('BasePiyoValue'),value('BaseStaminaDamage'),
                      value('BaseDebuffType'),value('BaseDebuffValue'),value('HitStartDelay'),value('HitEndDelay'),
                      '|'.join(map(str,times))])
    assert [x[3] for x in audit]==[20,300,300,300,300,150,150,1100,150,150,150,150,450,450,450,450]
    table(run/'kinsect_shells.csv','id group name cm mv ko drain status points start end renew',audit)
    print('static const struct KinShell { unsigned short radius; unsigned char mv,ko,drain,status,points,begin,end; } kin_shells[]={',file=f)
    for row in audit:print(vals(row[3:-1])+',',file=f)
    print('};',file=f)
    healing=[int(h['_BaseAttackElementValue']) for h in rows]
    assert [(j,v) for j,v in enumerate(healing) if v]==[(4,25),(15,42)]
    assert [rows[j]['_BaseAttackElement'] for j in (4,15)]==[6,6]
    assert [(item[7],item[8]) for item in audit[1:5]]==[(8,30),(7,30),(10,30),(0,0)]
    assert [item[7:9] for item in audit[12:16]]==[item[7:9] for item in audit[1:5]]
    print('static const unsigned char kin_heal[]='+vals(healing)+';',file=f)
    grant=movement('extractpowder')
    hit=movement('poison')
    assert all(movement(n)==hit for n in MOVES[1].split())
    burst=[round(60*movement(n)['_lifeTime']) for n in MOVES[2].split()]
    assert burst==[90,90,90,90,108,108]
    print('static const unsigned char burst_life[]='+vals(burst[::2])+';',file=f)
    spread=movement('coalescence')
    constants=dict(LIFE=grant['_lifeTime']*60,RADIUS=grant['_HitRadius']*100,
        DELAY=grant['_DelayExtractGetTime'],INTERVAL=grant['_ExtractGetIntervalTime'],
        USES=grant['_ExtractGetMaxCounter'],ADD_TIME=grant['_TripleUpAddTimer']*60,
        BURST=burst[0],DUST=hit['_lifeTime']*60,DUST_WAIT=hit['_DelayDamageCollisionTime'],
        ABSORB=movement('absorb')['_lifeTime']*60,EXPLODE=spread['_ExprodeTimer']*60,
        MARK_DELAY=params['_HitToAutoAttackDelay']*60,
        START=params['_AttackStartMinStamina'],STAMINA=params['_StaminaReduse'],
        RECOVER=params['_StaminaRecover'],GATHER=hit['_moveTargetSpeed']*60,
        MERGED=spread['_lifeTime']*60)
    assert list(map(round,constants.values()))==[5400,180,60,60,2,1200,90,3600,2,90,6,90,2,7,10,90,3600]
    print('enum { '+', '.join('CLOUD_'+key+'='+str(round(val))for key,val in constants.items())+' };',file=f)
    renew=rows[5]['_HitIDUpdateDelaies']
    print('static const unsigned char burst_wait[]='+vals(map(int,renew))+';',file=f)
    print('Kinsect shell rows',len(audit),'extract radius',round(constants['RADIUS']),'cm')
