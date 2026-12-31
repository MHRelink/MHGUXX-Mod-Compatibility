"""Read Hammer situation tags through the real MOTFSM node parents."""
import csv
import json

SITUATIONS=(('Situation','IgnoreKan',4234667294),
            ('Situation','SuperArmor',1621177739),
            ('Situation','HunterWireNotRecover',1780053704),
            ('Situation','NorecoverStamina',1569967862),
            ('HammerTag','EnableImpactPullsShell',314059158))

def read_tags(run,graph,enums):
    from ground import nodes,hits
    source=json.loads(enums.read_text(encoding='utf-8-sig'))
    keys=[]
    for group,name,expected in SITUATIONS:
        value,=(item['value'] & 0xffffffff for item in source['snow.player.'+group] if item['name']==name)
        if value!=expected:raise ValueError((name,value))
        keys.append(value)
    no={ (n.id_hash,n.ex_id):i for i,n in enumerate(graph.nodes) }
    if len(no)!=len(graph.nodes):raise ValueError('ambiguous MOTFSM parent')
    def owners(leaf):
        result=['']*len(keys)
        seen=set()
        i=leaf
        while True:
            if i in seen:raise ValueError(('cyclic MOTFSM parent',leaf))
            seen.add(i)
            n=graph.nodes[i]
            for j,key in enumerate(keys):
                if result[j]=='' and key in n.tags:result[j]=i
            if n.parent in (0,0xffffffff):return result
            i=no[n.parent,n.parent_ex]
    # Path strings repeat across leaves, especially the three horizontal
    # attacks. The owner is the nearest matching node on this exact path.
    with (run/'situations.csv').open('w',newline='',encoding='utf8') as out:
        w=csv.writer(out)
        w.writerow(['node','attack',*(name for _,name,_ in SITUATIONS)])
        for i in dict.fromkeys([*nodes,504]):w.writerow([i,int(i in hits),*owners(i)])

def load(run,attacks):
    with (run/'situations.csv').open(encoding='utf8') as f:
        rows={int(x['node']):x for x in csv.DictReader(f)}
    if {n for n,r in rows.items() if int(r['attack'])}!=set(attacks):
        raise ValueError('re-run source.py for these Hammer attacks')
    if 'HunterWireNotRecover' in rows[714]:
        pauses={n for n,r in rows.items() if r['HunterWireNotRecover']}
        if pauses!={714,715}:raise ValueError(('review suspended motion tags',sorted(pauses)))
    can_recoil={n for n in attacks if not rows[n]['IgnoreKan']}
    if can_recoil!={4027,4029,4031,4033,4034,4038,4058,4060,4063,4066,
                    4133,4136,4147,4151,4154,4166,4169}:
        raise ValueError(('review Hammer IgnoreKan tags',sorted(can_recoil)))
    return rows

def emit_stamina(run):
    """Read inheritance per FSM leaf. Shared MOTs can have distinct owners."""
    import re
    from ground import hits,nodes
    rows=load(run,hits)
    if 'NorecoverStamina' not in rows[497] or set(rows)!=set(nodes):
        raise ValueError('re-run source.py for the current Hammer situation tags')
    head=(run/'clips.h').read_text().split('index_of[4490]={',1)[1].split('};',1)[0]
    if [(int(i),int(q)) for i,q in re.findall(r'\[(\d+)\]=(\d+)',head)]!=list(zip(nodes,range(1,len(nodes)+1))):
        raise ValueError('rebuild Hammer motion indices before compiling')
    flags=[0]+[int(bool(rows[i]['NorecoverStamina'])) for i in nodes]
    expected={5:5,33:33,34:34,2455:2455,2456:2456,2461:2457,2462:2457,2463:2457}
    if sum(flags)!=68 or any(rows[i]['NorecoverStamina']!=str(owner) for i,owner in expected.items()):
        raise ValueError('review Hammer stamina tags')
    (run/'hm_stamina.h').write_text('static const bool no_recovery[]={'+','.join(map(str,flags))+'};\n',encoding='ascii')
