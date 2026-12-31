"""Bake the physical Kinsect's authored motion relative to the moving hunter.
Read Switch data in the same order as ig_source. No animation or raw RSZ
documents are installed with the guest.
"""
from pathlib import Path
from ig_source import s,BODY
from motions_ig import bm,table,vals

BANK='wpg_insectgraive_sub_01_common_000.motlist.528'
# 154 has RCOL data but no enabled RequestSameAttack in the counter.
# 312 and 161 share a single Kinsect motion, offset by 13 frames on entry.
STEPS={102:(8,),108:(10,),111:(12,14),117:(16,18),121:(20,22,24),
       160:(28,30,32),161:(34,36,38,40),173:(),174:(6,),175:(6,),176:(6,),
       177:(),186:(),187:(46,),188:(46,)}
STARTS={102:26,108:18,111:0,117:20,121:0,160:15,161:15,173:9,174:0,
        175:0,176:0,177:0,186:0,187:0,188:0}
KIN_NODES={4026:111,4028:121,4045:161,4047:102,4049:108,4101:188,4104:188,4106:186,
           4107:187,4108:186,4109:187,4136:173,4137:174,4138:175,4139:176,4140:177,
           4148:160,4152:117,4154:161}
def emit_tracks(run,f,owner,byid,player):
    directory=run/'insect_aux'
    if directory.resolve()!=directory:raise ValueError(directory)
    directory.mkdir(exist_ok=True)
    if not (directory/BANK).is_file():s.extract(directory,['player/mot/'+BANK])
    insect=bm.MotionList((directory/BANK).read_bytes())
    hunter=bm.MotionList((run/BODY).read_bytes())
    assert len(insect.motions)==29
    requests={i:(k,v) for i,(_,actions,_) in enumerate(owner) for k,v in actions
              if k.startswith('InsectGlaiveRequest') and 'SameAttack'in k and 'WireEscape'not in k}
    assert requests.keys()==KIN_NODES.keys()
    points=[];branches=[];audit=[];stored={}
    for n,(task,q) in requests.items():
        body=dict(owner[n][1])['PlayerPlayMotion2']['v4_MotionID']
        mot=q.get('_MotionId',q.get('_ChangeMotionID',body))
        assert KIN_NODES[n]==mot and (body==mot or (n,body)==(4045,312))
        start=int(q['_Frame']);fee=int(q.get('_Stamina',0))
        assert start==(20 if n==4045 else STARTS[mot])
        prev=q.get('_PrevMotion',[])
        fallback=(2,5) if mot==187 else ()
        assert tuple(v for v in prev if v in (2,5))==fallback
        # GU does not have Rise state 2/5. A real callback reattaches the
        # creature before starting a late Slash, never on a remote order.
        valid=[v for v in prev if v not in fallback]
        assert len(valid)<=2 and (not valid)==('Next'not in task)
        assert fee==(0 if 'ReplaceD'in task or valid else 30)
        count=int(insect.motions[mot]['frames'])
        assert insect.motions[mot]['fps']==60 and count<256
        if mot not in stored:
            base=len(points)
            ref=STARTS[mot]
            c=insect.curves(mot,['Root'],allow_scale=True)['Root',0]
            h=hunter.curves(mot,['Root'],allow_scale=True).get(('Root',0))
            def delta(t):
                x=c.sample(t)
                y=h.sample(t+ref) if h else (0,0,0)
                return [x[j]-y[j] for j in range(3)]
            first=delta(0)
            for t in range(count+1):
                xyz=[round((v-first[j])*1600) for j,v in enumerate(delta(t))]
                assert max(map(abs,xyz))<32768
                points.append(xyz)
            stored[mot]=(base,count)
        base,count=stored[mot]
        seq=STEPS[mot]
        if seq:assert seq==tuple(range(seq[0],seq[0]+2*len(seq),2))
        offset=[round(v*1600)for v in q['_Offset']]
        assert len(offset)==3 and max(map(abs,offset))<32768
        for target in ((4049,4170,4171) if n==4049 else (n,)):
            branches.append((target,base,mot,start,count,fee,*(valid+[0,0])[:2],
                             seq[0] if seq else 0,len(seq),*offset))
            audit.append([target,n,body,mot,start,count,fee,*[v/16 for v in offset],
                          '|'.join(map(str,prev)),'|'.join(map(str,seq))])
    table(run/'kinsect_tracks.csv','node owner body kin frame length cost x y z requires requests',audit)
    print('static const int16_t ig_path[][3]={',file=f)
    for xyz in points:print(vals(xyz)+',',file=f)
    print('};',file=f)
    print('static const struct KinAct { uint16_t node,base; uint8_t mot,start,end,cost,p0,p1,req,n; int16_t x,y,z; } kin_acts[]={',file=f)
    for v in branches:print(vals(v)+',',file=f)
    print('};',file=f)
    print('static const struct KinHit { uint8_t start,len,mv,ko,drain,part; uint16_t element; } kin_hits[]={',file=f)
    for i,h in sorted(byid.items()):
        if i>=50 and i<82:continue
        assert h['group']==0
        values=[h[k]for k in ('_HitStartDelay','_HitEndDelay','_BaseDamage','_BasePiyoValue','_BaseStaminaDamage')]
        values.append(round(h['_PartsBreakRate']*100))
        assert all(v==int(v)and 0<=v<=255 for v in values)
        values.append(round(h['_SubRate']*100))
        assert 0<=values[-1]<=300
        print('[%d]=%s,'%(i,vals(map(int,values))),file=f)
    print('};',file=f)
    distance=round(100*player['_InsectSlashSearchDistance'])
    speed=round(100*player['_InsectSlashBackSpeed'])
    assert distance==2000 and speed==35
    print('enum { SLASH_REACH_BACK=%d, SLASH_RETURN_SPEED=%d };'%(distance,speed),file=f)
    print('Insect trajectories',len(stored),'motions',len(branches),'branches',len(points),'samples')
