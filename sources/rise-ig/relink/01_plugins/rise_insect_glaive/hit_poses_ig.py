"""Confirmed W13 recovery branches, except GU's fixed short-roar, tremor,
prone and forced-sheathe timers. Keep the W11 timing adapters shared read-only.
Motion 46 supplies the breathing loop, never a separately selected leaf."""
from ig_source import HERE,s
import importlib.util,sys

DAMAGE='plc_damage_001.motlist.528'
# node, stock bank, MOT, end cut, wirefall target
ROWS=(
    (342,100,400,35,0),(343,100,403,35,0),
    (589,100,450,56,80),(594,100,451,50,79),
    (392,100,452,70,80),(401,100,453,70,79),
    (1147,100,454,70,0),(1157,100,454,70,0),(1140,100,455,70,0),
    (341,1,1,35,0),(348,1,4,35,0),(585,1,5,0,0),(590,1,6,0,0),
    (390,1,15,0,0),(389,1,16,0,80),(397,1,21,0,0),(398,1,22,0,79),
    (394,1,30,0,77),(402,1,33,0,76),(1137,1,45,0,0),(1142,1,46,0,0),
    (586,1,450,56,80),(591,1,451,50,79),(391,1,452,70,80),(400,1,453,70,79),
    (1146,1,454,70,0),(1155,1,454,70,0),(1139,1,455,70,0))
CUTS={mid+(0 if bank==100 else 3000):cut for _,bank,mid,cut,_ in ROWS}
IDS=tuple(n for n in CUTS if n!=3046)
def validate(run,fsm):
    from motions_ig import table
    for i,bank,mid,cut,escape in ROWS:
        path,actions,edges=fsm[i]
        m=dict(actions)['PlayerPlayMotion2']
        assert path.startswith('root.damage.') and (m['v3_BankID'],m['v4_MotionID'])==(bank,mid)
        end=next((int(tim[0])for t,_,c,v,tim,_ in edges if c=='Fsm2ConditionMotionEnd'),0)
        command=next(((t,v.get('StartFrame',0))for t,_,c,v,*_ in edges
                      if c=='DamageCancelCommand' or c=='PlayerFsm2Command' and v['CmdType']==41),(0,0))
        assert (cut,escape,0)==(end,*command),(i,end,command)
        if cut:assert any(t==374 and k=='Fsm2ConditionMotionEnd' for t,_,k,*_ in edges)
        if mid==454:
            edge,=[z for t,_,_,_,z,_ in fsm[1148 if i<=1147 else 1156][2] if t==i]
            assert edge[1:3]==[15.,20.]
    table(run/'ig_damage.csv','source bank MOT cut escape',ROWS)
    if not (run/DAMAGE).exists():s.extract(run,['player/mot/'+DAMAGE])
    return s.bm.MotionList((run/DAMAGE).read_bytes())

def shared_timing():
    """Load the two proven GU adapters by path. Do not leave source.py
    on sys.path or let it shadow W13 or the sound/particle converters."""
    saved=sys.path[:]
    old=sys.modules.pop('source',None)
    try:
        root=HERE.parent/'rise_dual_blades'
        sys.path.insert(0,str(root))
        spec=importlib.util.spec_from_file_location('ig_db_timing',root/'motions.py')
        helper=importlib.util.module_from_spec(spec)
        spec.loader.exec_module(helper)
        return helper
    finally:
        sys.path[:]=saved
        sys.modules.pop('source',None)
        if old is not None:sys.modules['source']=old

def trim(clip,mid,damage,body,timing):
    cut=CUTS[mid]
    if mid==3045:timing.ear_hold(clip,s.bm.convert(damage,46,fps=60))
    if cut:
        assert clip['frames']>cut
        clip['frames']=cut+1
        for track in clip['tracks']:track['values']=track['values'][:cut+1]
    if mid in (3016,3022,3452,3453,452,453):
        timing.knockdown(clip,mid,damage,body)
    assert all(len(track['values'])==clip['frames'] for track in clip['tracks'])
