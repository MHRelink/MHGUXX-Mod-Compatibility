"""Compile DB hit poses, motion cuts and wirefall availability from the hunter graph."""
from motions import values
from source import s

# Reaction state, expected bank, motion and motion-end cut (0 = condition exit).
# Guard the translation against a source revision moving an edge or a bank.
REACT={
    340:(1,1,35),345:(1,2,35),346:(1,3,35),347:(1,4,35),
    341:(100,400,35),348:(100,401,35),349:(100,402,35),342:(100,403,35),
    585:(1,5,0),590:(1,6,0),586:(1,450,56),589:(100,450,56),
    591:(1,451,50),594:(100,451,50),389:(1,15,0),396:(1,21,0),
    393:(1,30,0),401:(1,33,0),388:(1,16,0),397:(1,22,0),
    390:(1,452,70),391:(100,452,70),399:(1,453,70),400:(100,453,70),
    1137:(1,45,0),1142:(1,46,0),1139:(1,455,70),1140:(100,455,70),
    1146:(1,454,70),1147:(100,454,70),1155:(1,454,70),1157:(100,454,70),
}

def source_rows(data):
    for i,expected in REACT.items():
        path,actions,edges=data[i]
        assert path.startswith('root.damage.'),path
        p=dict(actions)['PlayerPlayMotion2']
        bank,mid=p['v3_BankID'],p['v4_MotionID']
        cut=next((int(ti[0]) for t,l,k,v,ti,_ in edges if k=='Fsm2ConditionMotionEnd'),0)
        assert (bank,mid,cut)==expected,(i,path,bank,mid,cut)
        if i in (1146,1147,1155,1157):
            parent=1148 if i<=1147 else 1156
            edge,=[ti for t,_,_,_,ti,_ in data[parent][2] if t==i]
            assert edge[1:3]==[15.,20.],(parent,i,edge)
        command=next(((t,int(v.get('StartFrame',0))) for t,l,k,v,_,_ in edges
                      if k=='DamageCancelCommand' or k=='PlayerFsm2Command' and v['CmdType']==41),(0,0))
        assert bool(command[0])==(i in (393,401,388,397,586,589,591,594,390,391,399,400))
        check=next((int(v['_StartFrame']) for k,v in actions if k=='DamageCancelCheck'),-1)
        yield [i,path,bank,mid,mid if bank==100 else 3000+mid,cut,*command,check]

def emit(run,data,midset):
    rows=list(source_rows(data))
    for i,_,_,_,mid,cut,cmd,frame,check in rows:
        if mid not in midset:raise ValueError('Rebuild DB movement and reaction assets')
    s.table(run/'reactions.csv','节点 路径 库 动作 本地动作 结束 受身目标 受身指令起 检查起',rows)
    with (run/'reaction.h').open('w') as out:
        print('static const struct ReactionPose {unsigned short mid,cut,escape,first;} reaction_pose['+str(max(REACT)+1)+']={',file=out)
        for i,_,_,_,mid,cut,cmd,frame,check in rows:
            print(f'[{i}]='+values([mid,cut,cmd,frame])+',',file=out)
        print('};',file=out)
