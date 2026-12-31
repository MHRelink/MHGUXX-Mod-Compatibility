"""Resolve HammerSetAttackEffect, including the parent and level forks."""
import csv,json
from pathlib import Path
import sys
import ground

def resolve(run):
    fsm={int(k):v for k,v in json.loads((run/'fsm.json').read_text(encoding='utf8')).items()}
    levels={}
    for node,(_,actions,_) in fsm.items():
        for action,args in actions:
            if action!='HammerSetAttackEffect':continue
            if node in levels or args['_ChargeLv'] not in (0,1,2):raise ValueError((node,args))
            levels[node]=args['_ChargeLv']
    def children(node):
        return {n for n,kind,*_ in fsm[node][2] if kind=='child'}
    def finishes(node):
        return any(action=='HammerFinishEffect' for action,_ in fsm[node][1])
    assert children(281)=={4078,4079} and children(282)==set(range(4080,4085))
    assert not finishes(4079) and finishes(4084)
    # 4079 drops into 4078. 4084 cancels the parent cue on entry and
    # then continues with 4080. Never re-trigger inside the same parent.
    parents={281:(4078,4079),282:(4080,)}
    branches={}
    for selector,parent in ((4439,4339),(4474,4418),(4467,4461)):
        assert selector in children(parent)
        table={args['_ChargeLevel']:n for n,kind,cond,args,*_ in fsm[selector][2]
               if kind=='state' and cond=='HammerCheckChargeLevel' and args['v2_Condition']}
        if set(table)=={0,1} and fsm[selector][2][-1][1:3]==['state','']:
            table[2]=fsm[selector][2][-1][0]
        if set(table)!={0,1,2}:raise ValueError(table)
        for lv,node in table.items():
            if node not in children(parent) or levels[node]!=lv:raise ValueError((node,lv))
            # Dash has three distinct compiled moves. The other two
            # read wire_level, saved when the release button was lifted.
            if node not in ground.nodes:branches[node]=(parent,parent!=4461)
    if set(levels)-set(ground.nodes)!=set(parents)|set(branches):
        raise ValueError('unresolved attack effect action')
    records=[]
    for source,lv in levels.items():
        if source in parents:
            records.extend((source,node,lv,'parent') for node in parents[source])
        elif source in branches:
            node,dynamic=branches[source]
            records.append((source,node,lv,'wire_level' if dynamic else 'alias'))
        else:records.append((source,source,lv,'entry'))
    if {r[0] for r in records}!=set(levels):raise ValueError('missing program effect')
    return sorted(records)

def emit(run):
    rec=resolve(run)
    table=[0]*(len(ground.nodes)+1)
    with (run/'release-aura.csv').open('w',newline='',encoding='utf-8-sig') as stream:
        w=csv.writer(stream)
        w.writerow(('source','node','level','route','epv_normal','epv_alt','uid_normal','uid_alt'))
        for source,node,level,kind in rec:
            value=4 if kind=='wire_level' else level+1
            idx=ground.nodes.index(node)+1
            if table[idx] and (value!=4 or table[idx]!=value):raise ValueError(node)
            table[idx]=value
            w.writerow((source,node,level,kind,130+level,120+level,hex(0x4700+level*4),hex(0x471f+level)))
    header='static const unsigned char attack_aura[]={'+','.join(map(str,table))+'};'
    (run/'hm_release_fx.h').write_text(header+'\n',encoding='ascii')
    return len({r[0] for r in rec}),len(rec),sum(i!=0 for i in table)

if __name__=='__main__':
    run=Path(sys.argv[1]).resolve()
    if run.parent!=Path(__file__).resolve().parents[2]/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():
        raise ValueError(run)
    print('Actions, routes, entries:',*emit(run))
