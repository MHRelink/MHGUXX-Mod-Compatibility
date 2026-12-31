"""W13 swing direction is a local UVAR expression, separate from stick input."""
import json,re,struct,uuid
from ig_source import FSM,s

def release_intervals(run,fsm):
    for n,f in ((677,30),(678,0)):
        edges=[e for e in fsm[n][2] if e[1]=='state']
        indices=[e[0] for e in edges]
        assert indices.index(683)<indices.index(686)
        gate=edges[indices.index(683)][3]
        assert (gate['CmdType'],gate['StartFrame'],gate['PreFrame'])==(40,f,0)
    first,other=[e for e in fsm[683][2] if e[1]=='state']
    assert first[0]==682 and first[2]=='ConditionUserVariable' and first[3]['v2_Condition']
    assert other[0]==680 and not other[2]
    return intervals(expression(run,first[3]['v3_Expression']))

def expression(run,guid):
    from file_handlers.uvar.base_model import FileHandler
    from file_handlers.uvar.uvar_file import UVarFile
    key=uuid.UUID(guid).bytes_le
    raw=(run/FSM).read_bytes()
    version,magic,_,start,end=struct.unpack_from('<I4sQQQ',raw)
    assert version==43 and magic==b'mfs2' and 0<start<end<=len(raw)
    tree=raw[start:end]
    reader=FileHandler(tree)
    matches=[]
    for match in re.finditer(b'\x03\x00\x00\x00uvar',tree):
        at=match.start()
        table=struct.unpack_from('<Q',tree,at+16)[0]
        count=struct.unpack_from('<H',tree,at+44)[0]
        if key not in tree[table:table+48*count]:continue
        reader.seek(at)
        matches.extend(v for v in UVarFile(reader).variables if v.guid.bytes==key)
    item,=matches
    return item

def intervals(item):
    assert item.name=='wireStopForward'
    expr=item.expression
    nodes={n.node_id:n for n in expr.nodes}
    links={(r.src_node,r.src_port):r.dst_node for r in expr.relations}
    assert len(nodes)==15 and len(links)==len(expr.relations)==14
    assert all(r.dst_port==0 for r in expr.relations)
    enums=json.loads((s.REASY/'source/resources/data/enums/mhrise_enums.json').read_text('utf-8-sig'))
    def operations(kind):
        return {int(e['value']):e['name'] for e in enums[kind+'.Operation']}
    cmp=operations('via.motion.tree.CompareNode')
    logic=operations('via.userdata.LogicNode')
    def select(i,kind,operation,code):
        n=nodes[i]
        assert n.name==kind and operation[n.parameters[0].value]==code
        return links[i,0],links[i,1]
    def bound(i,code):
        a,b=select(i,'CompareNode',cmp,code)
        assert nodes[a].name=='CallbackNode' and [p.value for p in nodes[a].parameters]==[0,468890093]
        assert nodes[b].name=='ValueNode'
        value=nodes[b].parameters[0].value
        assert 0<value<256 and int(value)==value
        return int(value)
    root,=set(nodes)-set(links.values())
    spans=[]
    for i in select(root,'LogicNode',logic,'Or'):
        lo,hi=select(i,'LogicNode',logic,'And')
        spans.append((bound(lo,'Ge'),bound(hi,'Lt')))
    spans.sort()
    assert spans[0][0]<spans[0][1]<spans[1][0]<spans[1][1]
    return spans

def emit(run,fsm,out):
    (a,b),(c,d)=release_intervals(run,fsm)
    print('static unsigned hang_drop(float frame){',file=out)
    print(f'    return ((frame>={a}.f&&frame<{b}.f)||(frame>={c}.f&&frame<{d}.f))?682:680;',file=out)
    print('}',file=out)
    print('W13 wireStopForward',a,b,c,d)
