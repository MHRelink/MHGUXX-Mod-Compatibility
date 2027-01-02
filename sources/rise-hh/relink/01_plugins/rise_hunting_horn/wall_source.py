"""Horn-specific wall phases, flight commands and root coordinates.
Read W12's own graph, including the non-motion control nodes in between.
"""
import csv
PHASE=(128,382,384,385,387,388,389,402,403,406,413,414,415,421,422,
       423,426,428,429,431,432,435,436)
KICK=(437,2271,2272,2753,2754,2755,2756,2757,2758,2759,2760,2814,2815)
LOOP=(402,403,406,426,429)
CONT={410:406,411:402,412:403,425:426,430:429}
CREST=2420
MIDS=(1030,1029,1039,1031,1035,1074,1076,1075,1119,1120,1121,1123,1124,1135,
      1136,1132,1133,1137,1134,1034,1056,1042,1038,CREST)
LOOP_MIDS=(1074,1076,1075,1136,1133,1056)
FALL=(160,161,443,451,452,453,455,456,457,462,463,386,390,392,439)
WIRE=(1049,1050,1052,1054,1058,1100,1101,1103,1105,1106,1108,
      1111,1113,1114,1147,1149,1150,1151,1152,1154)

def inherit(g):
    # Only the parent owns the X / ZL / A windows after a wall kick.
    # Do not move them up into the separate MOT34 F0..18 plant.
    for n in KICK[1:]:
        name,acts,edges,p=g[n]
        assert p in (386,390,392,439)
        extra=[edge for edge in g[p][2] if edge[1:3]==['state','PlayerFsm2Command']]
        assert [edge[3]['CmdType']for edge in extra]==[2,37,38]+([153]if p in (390,392)else[])+[48,1,39]
        assert not any(e[2]=='PlayerFsm2Command'for e in edges)
        g[n]=[name,acts,edges+extra,p]

def gates(g):
    from routes import mot,motion_cut
    assert tuple(dict.fromkeys(mot(g,n)for n in PHASE+KICK+(394,) if mot(g,n) not in (1055,1108,1109)))==MIDS
    top=dict(g[394][1])
    assert mot(g,394)==CREST and top['PlayerPlayMotion2']['v5_Speed']==1
    assert top['StepClimbMove']=={'mDansaStartFrame':2,'mDansaEndFrame':20,
                                 'mDansaStandStartFrame':40,'_climpType':4}
    assert [(t,v['CmdType'],int(v['CkFrame']),int(b[1]),int(b[2]))
            for t,_,k,v,b,*_ in g[394][2] if k=='Stick']==[(1844,1,30,25,10),(1841,2,30,0,10)]
    for n in (383,433,441,424,427):
        choice=[(e[0],e[3].get('CmdType')) for e in g[n][2]]
        assert choice=={383:[(433,55),(382,None)],433:[(384,26),(385,None)],
                        441:[(423,26),(428,None)],424:[(423,51),(387,None)],
                        427:[(428,52),(389,None)]}[n]
    assert tuple(mot(g,n)for n in LOOP)==LOOP_MIDS[:5]
    def edge(n,cond):
        row,=[e for e in g[n][2]if e[2]==cond]
        return row
    for n in FALL+WIRE:
        t,_,_,v,*_=edge(n,'ToWallRunFromAir' if n in FALL else 'IsWallRun')
        if t!=18:assert any(j==18 and not k for j,kind,k,*_ in g[t][2])
        if n in FALL:assert v['_WallDeg']==(65 if n==443 else 60) and v['_ToWallAngle']==60
    for n in (1828,1844,1851):
        e=edge(n,'ToWallRun')
        assert (e[0],e[3]['_ToWallAngle'],e[3]['_WallDeg'])==((18,10,50)if n==1828 else (128,10,0))
    assert edge(443,'IsWallTsuta')[3]['_ckFrame']==30
    assert [(e[0],e[3]['Min'],e[3]['Max'])for e in g[440][2]]==[(441,0,75),(388,75,90)]
    for n,t in CONT.items():
        assert g[n][2][0][:3]==[t,'state','Stick'] and g[n][2][0][3]['CmdType']==10
    for n,t in ((418,437),(419,392),(420,390),(399,283),(408,46),(409,48),(398,47)):
        assert g[n][2][0][:3]==[t,'state','']
    for n in (390,392,438):
        assert edge(n,'Stick')[3]['CmdType']==4
    assert motion_cut(edge(437,'Fsm2ConditionMotionEnd')[4])==18
    assert [dict(g[n][1])['Angle']['type']for n in (437,386,439,390,392)]==[2,2,2,4,3]
    assert [edge(n,'IsGround')[0]for n in (386,390,392,439)]==[416]*4
    assert [e[0]for e in g[416][2]]==[1913,1886]
    assert all(dict(g[n][1])['CountJumpTimer']['_LargeStartTime']==120 for n in (437,390,392))
    phases=[];turns=[]
    for n in PHASE:
        mid=mot(g,n)
        first=len(turns)
        ops=dict(g[n][1])
        charge=ops.get('SubStaminaDashWallRun',{}).get('_Add',0)
        assert charge in (0,32)
        vec=ops['WallRunWallVec']['_moveType']
        cut=to=entry=blend=kick=pre=start=0
        for t,kind,k,v,b,*_ in g[n][2]:
            if k=='Fsm2ConditionMotionEnd':
                to=CONT.get(t,t)
                assert to in PHASE+(424,427,440)
                cut,entry,blend=motion_cut(b),int(b[1]),int(b[2])
            elif k=='PlayerFsm2Command':
                assert v['CmdType']==24 and not v['EndFrame'] and t in (418,419,420)
                kick=t;start=int(v['StartFrame']);pre=int(v['PreFrame'])
            elif k=='Stick':
                assert v['CmdType'] in (16,17,50,51,52,53,54) and t in PHASE
                assert v['_CkEndFrame']==999 and not v['_CkLayer']
                turns.append((t,v['CmdType'],int(v['CkFrame']),int(b[1]),int(b[2])))
        assert (n in LOOP)==(not to)
        phases.append((n,mid,vec,first,len(turns)-first,to,cut,entry,blend,kick,start,pre,int(charge),int(n in LOOP)))
    assert len(turns)==60
    return phases,turns

def crest_tracks(track,lines):
    # Bank 0 MOT420. The GU body clip has a zeroed root, as do the
    # other wall motions. Integrate the measured rise and advance once.
    from routes import ints
    assert len(track)==73
    for name,axis in [('lip_y',1),('lip_z',2)]:
        values=[round(10*(p[axis]-track[0][axis])) for p in track]
        assert values[0]==0 and max(values)<32768 and min(values)>=0
        assert (1410<values[6]<1430 if axis==1 else 2350<values[-1]<2370)
        lines.append('static const short %s[]=%s;'%(name,ints(values)))

def emit(d,g,tracks,lines):
    phases,turns=gates(g)
    crest_tracks(tracks[CREST],lines)
    from routes import ints
    x=[];y=[];base={}
    for mid in dict.fromkeys(p[1] for p in phases):
        v=tracks[mid]
        base[mid]=len(x)
        for row in v:
            x.append(round(10*(row[0]-v[0][0])))
            y.append(round(10*(row[1]-v[0][1])))
    k=tracks[1034]
    z=[round(10*(p[2]-k[0][2])) for p in k]
    rise=[round(10*(p[1]-k[0][1]))for p in k]
    assert all(-32768<=v<32768 for v in x+y+z+rise)
    for name,values in [('wall_x',x),('wall_y',y),('recoil_z',z),('recoil_y',rise)]:
        lines.append('static const short %s[]=%s;'%(name,ints(values)))
    for name,values in [('wall_fall',FALL),('wall_wire',WIRE)]:
        lines.append('static const unsigned short %s[]=%s;'%(name,ints(values)))
    lines.append('static const struct WallPhase {unsigned short node,mid,vec,first,count,to,cut,entry,blend,kick,begin,pre,cost,loop,root;} wall_phases[]={'+
                 ','.join(ints((*p,base[p[1]]))for p in phases)+'};')
    lines.append('static const struct WallTurn {unsigned short to,cmd,begin,entry,blend;} wall_turns[]={'+
                 ','.join(map(ints,turns))+'};')
    with (d/'wall.csv').open('w',encoding='utf-8-sig',newline='')as f:
        w=csv.writer(f)
        w.writerow('node mot vec first count to cut entry blend kick begin pre cost loop turns'.split())
        for p in phases:
            w.writerow([*p,'|'.join('/'.join(map(str,t)) for t in turns[p[3]:p[3]+p[4]])])
