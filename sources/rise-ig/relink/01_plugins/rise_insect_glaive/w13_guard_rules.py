"""W13 local-source situation ownership, per real inherited MOTFSM tags."""
from pathlib import Path
import csv,json,re,sys
IG=Path(__file__).resolve().parent

def collect(source,run):
    sys.path.insert(0,str(IG))
    import ig_source as ig
    s=ig.s
    raw=json.loads((source/'fsm.json').read_text(encoding='utf8'))
    labels=json.loads((s.REASY/'source/resources/data/enums/mhrise_enums.json').read_text(encoding='utf-8-sig'))['snow.player.Situation']
    keys=('SuperArmor','HyperArmor','IgnoreKan','NorecoverStamina','HunterWireNotRecover')
    names={v['value']&0xffffffff:v['name'] for v in labels if v['name'] in keys}
    if len(names)!=len(keys) or names.get(4234667294)!='IgnoreKan' or names.get(1621177739)!='SuperArmor':
        raise ValueError(names)
    doc=s.MotfsmFile()
    doc.set_rsz_type_info_path(s.REASY/'source/resources/data/dumps/rszmhrise.json')
    doc.read((source/ig.FSM).read_bytes())
    doc.type_registry.get_type_info(0x320b4a45)['crc']='15902356'
    nodes=s.MotfsmGraph(doc).nodes
    by_id={(n.id_hash,n.ex_id):i for i,n in enumerate(nodes)}
    if len(by_id)!=len(nodes) or len(nodes)!=len(raw):raise ValueError('W13 source graph changed')
    table=(run/'routes.h').read_text(encoding='ascii')
    indices=dict((int(a),int(b)) for a,b in re.findall(r'\[(\d+)\]=(\d+)',table.split('move_index[4363]=',1)[1].split('};',1)[0]))
    if len(indices)<227 or set(indices.values())!=set(range(1,len(indices)+1)):raise ValueError('review W13 route index')
    def tags(i):
        result={};seen=set()
        while i is not None:
            if i in seen:raise ValueError(i)
            seen.add(i);n=nodes[i]
            for k in n.tags:
                if k in names:result.setdefault(names[k],i)
            i=None if n.parent in (0,0xffffffff) else by_id[n.parent,n.parent_ex]
        return result
    rows={i:tags(i)for i in indices}
    with (source/'attack_windows.csv').open(encoding='utf-8-sig')as f:
        attacks={int(r['node']) for r in csv.DictReader(f) if int(r['request'])!=52}
    timers=[(i,k,v)for i in sorted(indices)for k,v in raw[i][1]if k in ('SuperArmorSetTimer','HyperArmorSetTimer','DamageReduce')]
    want=[(4148,'SuperArmorSetTimer',{'_AddFrame':66,'_AddTime':52})]
    for node in (4202,4210):
        v={'_AddFrame':5,'_AddTime':20}
        want.extend([(node,'HyperArmorSetTimer',v),(node,'DamageReduce',dict(v,_ReduceRate=50))])
    if timers!=want:raise ValueError(timers)
    if [i for i in rows if 'HyperArmor'in rows[i]]!=[4218]:raise ValueError('review throw chase')
    if [i for i in sorted(rows) if 'HunterWireNotRecover'in rows[i]]!=[677,678]:raise ValueError('review wire hang')
    if len(attacks)!=43 or len([i for i in attacks if 'IgnoreKan'not in rows[i]])!=19:raise ValueError('review melee recoil eligibility')
    if sum('SuperArmor'in row for row in rows.values())!=53:raise ValueError('light armor changed')
    mask=[0]*(len(indices)+1)
    for i,row in rows.items():
        mask[indices[i]]=(1*('SuperArmor'in row)+2*('HyperArmor'in row)+4*(i in attacks and 'IgnoreKan'not in row)+
                          8*('NorecoverStamina'in row)+16*('HunterWireNotRecover'in row))
    out=['/* W13 move_index order. 1 light, 2 heavy, 4 deflectible, 8 stamina, 16 wire. */','static const unsigned char situations[]={']
    out+=['    '+','.join(map(str,mask[i:i+24]))+',' for i in range(0,len(mask),24)]
    out.append('};')
    out.append('static unsigned situation(unsigned n){return n<ARRAY_SIZE(move_index)&&move_index[n]<ARRAY_SIZE(situations)?situations[move_index[n]]:0;}')
    report=[('node','index','damage',*keys,'mask')]+[(i,indices[i],int(i in attacks),*[row.get(k,'') for k in keys],mask[indices[i]]) for i,row in sorted(rows.items())]
    return '\n'.join(out)+'\n',report

def emit(run):
    text,rows=collect(run,run)
    with (run/'w13_traits.h').open('w',encoding='ascii',newline='\n') as f:f.write(text)
    with (run/'w13_situations.csv').open('w',encoding='utf-8-sig',newline='') as f:csv.writer(f).writerows(rows)
    print('Inherited W13 profiles',len(rows)-1)
