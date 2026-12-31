"""W13 wall-local motions, contact prerequisites, turns and kick timing."""
from pathlib import Path
import json

CLIPS={
    405:1030,407:1030,408:1029,410:1039,411:1031,412:1035,
    425:1074,426:1076,429:1075,436:1119,437:1120,438:1121,
    444:1123,445:1124,446:1135,449:1136,451:1132,452:1133,
    454:1137,455:1134,458:1123,459:1124,
    460:1034,418:1059,419:1061,420:1060,417:2420,
    2769:1042,2773:1038,2288:1056,
}
WALL_MIDS=tuple(dict.fromkeys(CLIPS.values()))
LOOPS=(425,426,429,449,452)
ALLOW_FALL=(161,162,165,466,474,475,476,478,479,480,409,413,415,462,485,486)
ALLOW_WIRE=(1071,1072,1074,1076,1080,1122,1123,1125,1127,1128,1130,
            1133,1135,1136,1169,1171,1172,1173,1174,1176)
CONT={433:429,434:425,435:426,448:449,453:452}
# Preserve the original Stick command numbers throughout the output.
def emit(run,tracks):
    from motions_ig import vals,motion
    fsm=json.loads((Path(run)/'fsm.json').read_text(encoding='utf-8'))
    for n,mid in CLIPS.items():
        if motion(fsm[n][1])!=mid:raise ValueError(('wall motion',n))
    for n in ALLOW_FALL+ALLOW_WIRE:
        need='IsWallRun' if n in ALLOW_WIRE else 'ToWallRunFromAir'
        (t,v),=[(t,v)for t,k,c,v,*_ in fsm[n][2]if c==need]
        if t!=18 and not any(e[0]==18 and not e[2] for e in fsm[t][2]):raise ValueError((n,t))
        if need=='ToWallRunFromAir' and (v['_ToWallAngle']!=60 or v['_WallDeg']!=(65 if n==466 else 60)):
            raise ValueError((n,v))
    vine=[(n,v['_ckFrame']) for n,(_,_,edges) in enumerate(fsm)
          for t,k,c,v,*_ in edges if t==18 and c=='IsWallTsuta' and v['v2_Condition']]
    if vine!=[(466,30),(485,0),(486,0)]:raise ValueError(('vine contact',vine))
    for n,t in CONT.items():
        assert fsm[n][2][0][0]==t
    starts=[]
    for n in (4158,4159,4160):
        (t,b),=[(t,b) for t,k,c,v,b,d in fsm[n][2] if c=='Fsm2ConditionMotionEnd']
        starts.append((t,int(b[1]),int(b[2])))
    assert starts==[(429,37,0),(426,35,0),(425,169,0)]
    turns=[];phases=[];x=[];root={}
    for mid,data in tracks.items():
        root[mid]=len(x)
        x.extend(round(10*(p[0]-data[0][0])) for p in data)
    z=[round((p[2]-tracks[1034][0][2])*10)for p in tracks[1034]]
    if not all(-32768<=v<32768 for v in x+z):raise ValueError('wall-local range')
    for n,mid in CLIPS.items():
        if n>=2000 or n==417:continue
        first=len(turns)
        nxt=cut=entry=blend=pre=kick=0
        start=255
        charge=dict(fsm[n][1]).get('SubStaminaDashWallRun',{}).get('_Add',0)
        if charge not in (0,32):raise ValueError((n,charge))
        for t,k,c,v,b,d in fsm[n][2]:
            if c=='Fsm2ConditionMotionEnd':
                nxt=CONT.get(t,t)
                cut,entry,blend=map(int,b[:3])
            if c=='PlayerFsm2Command' and v['CmdType']==24:
                start,pre,kick=int(v['StartFrame']),int(v['PreFrame']),t
                assert t in (441,442,443)
            if c=='Stick':
                assert v['CmdType'] in (16,17,50,51,52,53,54) and t in CLIPS
                turns.append((t,v['CmdType'],int(v['CkFrame']),int(b[1]),int(b[2])))
        phases.append((n,mid,root[mid],first,len(turns)-first,nxt,cut,entry,blend,
                       start,pre,kick,int(bool(charge)),int(n in LOOPS)))
    assert len(turns)==60 and len(phases)==26,(len(turns),len(phases))
    with (run/'ig_climb.h').open('w',encoding='ascii') as f:
        def arr(name,rows):
            print('static const '+name+'[]={',file=f)
            for row in rows:print('    '+vals(row)+',',file=f)
            print('};',file=f)
        print('static const short climb_x[]='+vals(x)+',climb_z[]='+vals(z)+';',file=f)
        print('static const unsigned short climb_fall[]='+vals(ALLOW_FALL)+',climb_wire[]='+vals(ALLOW_WIRE)+';',file=f)
        arr('struct ClimbJoin {unsigned short to,entry,blend;} climb_joins',starts)
        arr('struct ClimbTurn {unsigned short to,cmd,start,entry,blend;} climb_turns',turns)
        arr('struct ClimbPhase {unsigned short id,mid,root,first,count,next,cut,entry,blend,start,pre,kick,charge,loop;} climb_phases',phases)
    print('W13 wall phases',len(phases),'turns',len(turns),'root frames',len(x))
