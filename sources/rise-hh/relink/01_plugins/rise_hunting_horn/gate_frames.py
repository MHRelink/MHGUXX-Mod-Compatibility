"""Read W12's local motion-tree variables, including condition order and ties."""
import json,re,struct,sys,uuid
from source import sa,read,task

def variables(d,g):
    def expr(src,dst):
        e,=[e for e in g[str(src)][2] if e[0]==dst and e[2]=='ConditionUserVariable']
        assert e[1]=='state' and e[3]['v2_Condition'] is True
        return uuid.UUID(e[3]['v3_Expression']).bytes_le
    keys={expr(659,658):'wireStopForward',expr(4058,4059):'wire_strike_hit'}
    sliding=expr(894,897)
    assert expr(893,897)==expr(904,897)==sliding
    keys[sliding]='slidingEndStick'
    assert [e[0] for e in g['659'][2]]==[658,656]
    assert g['659'][2][1][2]==''
    for src in ('653','654'):
        destinations=[e[0] for e in g[src][2]]
        assert destinations.index(659)<destinations.index(662)
    from file_handlers.uvar.base_model import FileHandler
    from file_handlers.uvar.uvar_file import UVarFile
    raw=(d/'horn.motfsm2.43').read_bytes()
    version,magic,_,base,end=struct.unpack_from('<I4sQQQ',raw)
    if version!=43 or magic!=b'mfs2' or not 0<base<end<=len(raw):raise ValueError('MFS2 tree offsets')
    tree=raw[base:end]
    reader=FileHandler(tree)
    result={}
    # Node-local and tree-local UVAR stores have independent tables.
    for header in re.finditer(b'\x03\x00\x00\x00uvar',tree):
        start=header.start()
        variable_table=struct.unpack_from('<Q',tree,start+16)[0]
        count=struct.unpack_from('<H',tree,start+44)[0]
        if not count or not any(key in tree[variable_table:variable_table+48*count] for key in keys):continue
        reader.seek(start)
        for v in UVarFile(reader).variables:
            if v.guid.bytes not in keys:continue
            if keys[v.guid.bytes]!=v.name or v.name in result:raise ValueError((v.name,v.guid))
            result[v.name]=v.expression
    if sorted(result)!=sorted(keys.values()):raise ValueError(('missing W12 variables',list(result)))
    return result

def limits(d):
    v=variables(d,read(d,'fsm'))
    enum=json.loads((sa.REASY/'source/resources/data/enums/mhrise_enums.json').read_text(encoding='utf-8-sig'))
    cmp={int(i['value']):i['name'] for i in enum['via.motion.tree.CompareNode.Operation']}
    logic={int(i['value']):i['name'] for i in enum['via.userdata.LogicNode.Operation']}
    def extract(expr):
        nodes={n.node_id:n for n in expr.nodes}
        links={(r.src_node,r.src_port):r.dst_node for r in expr.relations}
        assert len(links)==len(expr.relations) and all(r.dst_port==0 for r in expr.relations)
        def walk(i):
            n=nodes[i]
            values=[p.value for p in n.parameters]
            if n.name=='ValueNode':
                x,=values
                assert x==int(x)
                return int(x)
            if n.name=='CallbackNode':
                if values==[0,468890093]:return 'frame'
                if values[:2]==[1166714811,0] and len(values)==3:return 'hit'
                raise ValueError(values)
            op,=values
            name={'CompareNode':cmp,'LogicNode':logic}[n.name][op]
            return name,walk(links[i,0]),walk(links[i,1])
        # Switch 16.0.1 stores the highest assigned ID here. Follow
        # the port graph: wire_strike_hit has its result at node 0
        # although its last assigned node 6 is just the literal 1.
        assert expr.output_node_id==max(nodes)
        root,=set(nodes)-set(links.values())
        return walk(root)

    motion=extract(v['wireStopForward'])
    quake=extract(v['wire_strike_hit'])
    def interval(node):
        tag,lo,hi=node
        assert tag=='And' and lo[:2]==('Ge','frame') and hi[:2]==('Lt','frame')
        return lo[2],hi[2]
    assert motion[0]=='Or' and quake[0]=='And' and quake[1][:2]==('Gt','frame') and quake[2]==('Eq','hit',1)
    first,second=interval(motion[1]),interval(motion[2])
    assert 0<first[0]<first[1]<second[0]<second[1] and 0<quake[1][2]<256
    return *first,*second,quake[1][2]

def emit(d):
    a,b,c,e,q=limits(d)
    text=('#pragma once\n'
          'static unsigned hang_release_node(float frame){\n'
          f'    return (frame>={a}.f&&frame<{b}.f)||(frame>={c}.f&&frame<{e}.f)?658:656;\n'
          '}\n'
          f'static bool quake_follow(float frame){{return frame>{q}.f;}}\n')
    (d/'hh_gate_frames.h').write_text(text,encoding='utf8',newline='\n')

if __name__=='__main__':
    print('W12 hang [start,end) x2, Earthshaker >',limits(task(sys.argv[1])))
