"""Sunbreak 16.0.1 hunter-wire timings, destinations and shell-to-EPV bindings."""
from pathlib import Path
import json
import source

def fields(b):
    rows,_=source.parse_rsz(b,b.index(b'RSZ\0'))
    return [row.get('fields',{})for row in rows]

def check_shells():
    from sunbreak_fx import read_dump,DUMP
    providers=['vfx/provider/epv_pl/epv_'+name+'/epvs'+tag+'_0004_'+name+'_00_0000.pfb.17'
               for name,tag in [('d-bld',''),('pl-cm','-prg')]]
    shells=[f'player/shell/dualblades/shell/dualbladesshell00{i}/user_data/effect/dualbladesshell00{i}_effect.user.2'
            for i in range(3)]
    data=read_dump(DUMP,providers+shells)
    def match(provider,idx,num):
        row,=[x for x in fields(data[provider])if x.get('ID')==idx]
        if Path(row['v0'][0]).stem!='efd_0004_cm_00_'+str(num):raise ValueError(('EPV',idx,num))
    for i,(idx,num) in enumerate(((4003,9170),(4001,9181),(4000,9180))):
        info,=[x for x in fields(data[shells[i]])if '_elementID' in x]
        if not info['_enable'] or (info['_containerID'],info['_elementID'])!=(250,idx):
            raise ValueError(('DB shell',i,info))
        match(providers[0],idx,num)
    for idx,num in [(4040,9140),(4600,9020),(4000,9100),(4001,9101)]:
        match(providers[1],idx,num)

def emit(run,f):
    check_shells()
    states=json.loads((run/'fsm.json').read_bytes())
    def actions(node,name):
        return [v for k,v in states[node][1] if k.endswith(name)]
    for i in (4236,4242):
        if not actions(i,'DrawWireBushidoJustEscapeEffect'):raise ValueError(i)
    for i in (4467,4468):
        ef,=actions(i,'SetEffect')
        if (ef['containerID'],ef['_ElementID'],ef['_Frame'])!=(100,4600,0):raise ValueError((i,ef))
    rows=[]
    with (run/'db_silk.h').open('w') as out:
        print('static const struct WireCast wire_casts[]={',file=out)
        for kind,ids in [('VAULT',(4235,4241)),('TOWER',(4244,4253,4248,4251)),('SPIRAL',(4400,4445,4405,4440))]:
            for node in ids:
                lines=sorted(actions(node,'WireCreate'),key=lambda v:v['_RegisterNo'])
                if len(lines)!=(2 if kind=='SPIRAL' else 1):raise ValueError(node)
                first=lines[0]['_StartTime']
                span=lines[0]['_MoveTime']
                release=next((v['_Time']for v in actions(node,'HunterWireDetach')),0)
                endpoints=[]
                for i,wire in enumerate(lines):
                    if (not wire['_IsCogBase'] or wire['_RegisterNo']!=i or span<=0 or
                        (wire['_StartTime'],wire['_MoveTime'])!=(first,span)):
                        raise ValueError((node,i,wire))
                    # Airborne Rasenzan refines EndPos towards TargetPos.
                    dest=[round(100*x,3) for x in wire.get('_TargetPos',wire['_EndPos'])]
                    joint=12 if wire['_IsRightHand'] else 8
                    endpoints.append([joint,dest])
                    rows.append([node,kind,i,joint,first,span,release,*dest])
                if len({q[0] for q in endpoints})!=len(lines):raise ValueError(node)
                print(f([node,'THREAD_'+kind,len(lines),first,span,release,endpoints])+',',file=out)
        print('};',file=out)
    source.s.table(run/'db_silk.csv','node kind register joint first travel detach x_cm y_cm z_cm',rows)

def curves(scenes,out,f):
    # RE's 1320 mesh is a line with zero cross section before its shader.
    # Keep the two material envelopes, applied to the moving GU curve.
    for name,tag,n in [('knot','00_9190',4),('echo','00_9191',3)]:
        m,=[v for _,v in scenes[tag].layers() if 'TypeMeshClip' in v]
        clip=m['TypeMeshClip']['clipData']
        kv=[[p['frameTime'],p['value']] for p in clip['frames']]
        if (len(kv)!=n or kv[0][0]!=0 or kv[-1]!=[clip['clipDuration'],0] or
            not m['TypeMesh']['MeshPath'].endswith('_1320.mesh')):raise ValueError((tag,kv))
        print('static const float fx_'+name+'_keys[][2]='+f(kv)+';',file=out)
    r,=[v['TypeRibbonFollow']for _,v in scenes['00_9020'].layers()if 'TypeRibbonFollow' in v]
    print('static const uint32_t fx_polish_colors[]={%uu,%uu};'%(r['HeadColor'],r['ColorPlace1']),file=out)
    print('static const float fx_polish_taper[]='+f([r['HeadScale'],r['ScalePlace1']])+';',file=out)
