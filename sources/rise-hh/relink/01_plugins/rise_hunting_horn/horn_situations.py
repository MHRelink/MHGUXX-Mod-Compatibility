"""Resolve W12 body tags through the actual parent IDs, never a path string."""
from source import sa,json
from routes import select

def collect(d,g):
    enums=sa.REASY/'source/resources/data/enums/mhrise_enums.json'
    tags=json.loads(enums.read_text(encoding='utf-8-sig'))['snow.player.Situation']
    expected={'IgnoreKan':4234667294,'SuperArmor':1621177739,'HunterWireNotRecover':1780053704,
              'NorecoverStamina':0x5d93cef6}
    keys={v['name']:v['value']&0xffffffff for v in tags if v['name'] in expected}
    if keys!=expected:raise ValueError(keys)
    doc=sa.MotfsmFile()
    doc.set_rsz_type_info_path(sa.REASY/'source/resources/data/dumps/rszmhrise.json')
    doc.read((d/'horn.motfsm2.43').read_bytes())
    doc.type_registry.get_type_info(0x320b4a45)['crc']='15902356'
    graph=sa.MotfsmGraph(doc)
    nodes=graph.nodes
    index={(n.id_hash,n.ex_id):i for i,n in enumerate(nodes)}
    if len(index)!=len(nodes):raise ValueError('duplicate parent ID')
    def owners(i):
        tags={};seen=set()
        while i is not None:
            if i in seen:raise ValueError('parent cycle')
            seen.add(i)
            n=nodes[i]
            for k,key in keys.items():
                if key in n.tags:tags.setdefault(k,i)
            i=None if n.parent in (0,0xffffffff) else index[n.parent,n.parent_ex]
        return tags
    rows={i:owners(3997 if i in (4251,4252) else i) for i in select(g)}
    attacks={i for i in rows if any(k=='PlayerHitAction2' for k,_ in g[i][1])}
    eligible={i for i in attacks if 'IgnoreKan' not in rows[i]}
    if eligible!={3973,3977,3990,3998,3999,4001,4006,4011,4012,4022,4104,4105,4107,4108}:
        raise ValueError(('review W12 contact tags',eligible))
    if any('SuperArmor' not in rows[i] for i in attacks-{4116}):raise ValueError('armor tag')
    if {i for i in rows if 'HunterWireNotRecover' in rows[i]}!={653,654}:
        raise ValueError('review Horn wire recovery flags')
    denied={i for i in rows if 'NorecoverStamina' in rows[i]}
    if denied!={5,33,34,233,234,235,238,443,2401,2402,2407,2408,2409,2928,2929,2930,2931}:
        raise ValueError(('review Horn natural stamina tags',denied))
    from wall_source import PHASE
    passive={i:owners(i) for i in (1844,1847)+PHASE}
    if any(passive[i].get('NorecoverStamina')!=i for i in (1844,1847)):raise ValueError('Horn sprint tags')
    for i in PHASE:
        if bool(passive[i].get('NorecoverStamina'))!=('SubStaminaDashWallRun' in dict(g[i][1])):
            raise ValueError(('Horn wall stamina',i))
        assert 'HunterWireNotRecover' not in passive[i]
    sa.table(d/'horn_situations.csv','node physical '+' '.join(expected),
             [(i,int(i in attacks),*(r.get(k,'') for k in expected))
              for i,r in {**rows,**passive}.items()])
    return rows,eligible
