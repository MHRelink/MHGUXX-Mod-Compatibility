"""W12 StepClimbMove data. Keep the source's Stick order at shared bounds."""
import csv,struct
from source import task,sys

# 2783/2786/... perform only an instantaneous angle change. The three
# heights have their own paths. Side exits preserve their MOT463 frame.
FORWARD=(508,509,755,756)
SHEATHED=(222,470,751,752)
BACK=(2781,2782,2800,2801,2811,2812)
SIDE=(2784,2787,2785,2788,2791,2789,2796,2799,2797,2792,2795,2793,
      2807,2810,2808,2803,2806,2804)
NODES=FORWARD+SHEATHED+BACK+SIDE
EXTRA=(459,460,461,462,463,2061,2062,2063)
CELLS=(15,16,17,18,14,5,9,10)
# Sources reached through an external GU gait as well as custom actions.
SOURCES=(5,33,34,68,69,232,233,234,235,238,247,279,1841,1844,1847,1851,
         1885,1888,1905,1906,1910,1912,2928)

def measure():
    # The two comparisons in Switch 16.0.1 at 4224da0/4224ea4 reject
    # below min and above min+width. 180 and 280 can satisfy two tests.
    from inspect_rise import db,data
    raw=struct.unpack_from('<6f',data,0xd9b39f9-db)
    bases=struct.unpack_from('<3f',data,0xd9ac610+0x48d4-db)
    if [round(x*100) for x in raw]!=[30,150,180,100,280,22] or bases!=(1.,2.,3.):
        raise ValueError('unexpected StepClimbMove height table')
    return [(round(low*100),round((low+width)*100),round(reference*100))
            for low,width,reference in zip(raw[::2],raw[1::2],bases,strict=True)]

def endpoints(d):
    from source import sa
    result={}
    for src,bank,mids in (('plw_horn_100',0,(71,72,73,459,460,461,462,463)),
                          ('plc_field_000',2000,(61,62,63))):
        data=sa.bm.MotionList((d/(src+'.motlist.528')).read_bytes())
        for mid in mids:
            clip=data.motions[mid]
            assert clip['fps']==60 and int(clip['frames'])==clip['frames']
            result[bank+mid]=int(clip['frames'])
    return result

def collect(g):
    from routes import mot
    def leaf(i):
        while True:
            starts=[j for j,kind,*_ in g[i][2] if kind=='start']
            if not starts:return i
            i,=starts
    def acts(i):return dict(g[i][1])
    routes={}
    for src in SOURCES:
        edges=[]
        for target,kind,key,v,blend,_ in g[src][2]:
            if kind!='state' or key!='Stick' or v['CmdType'] not in (28,29,30):continue
            size=v['CmdType']-28
            assert blend[:3]==[0.,0.,10.] and v['_CkLayer']==0
            if target in (113,114,115):
                target,=[j for j,k,c,*_ in g[target][2] if k=='state' and not c]
            node=leaf(target)
            angle=0
            if 'Angle' in acts(node):
                start=node
                node,=[j for j,k,c,*_ in g[start][2] if k=='state' and not c]
                assert mot(g,start)==mot(g,node)
                angle=acts(start)['Angle']['type']
                assert angle=={233:8,234:7,238:0}[src]
                angle={8:16384,7:49152,0:32768}[angle]
            track=acts({751:507,755:510}.get(node,node))['StepClimbMove']
            times=tuple(round(track['mDansa'+key+'Frame']) for key in ('Start','End','StandStart'))
            assert track['_climpType']==size and node in NODES
            assert mot(g,node)==(459 if angle else 2061 if node in SHEATHED else 71)+size
            edges.append((size,node,angle,int(v['CkFrame']),int(v['_CkEndFrame']),*times))
        assert len({r[2:5] for r in edges})==1 and sorted(r[0] for r in edges)==[0,1,2]
        routes[src]=edges
    # Every movement, large-step handoff, rotated completion and option
    # for settled idle must refer to the exact W12 graph.
    for i in NODES:
        j,_,_,_,t,_=next(e for e in g[i][2] if e[2]=='Fsm2ConditionMotionEnd')
        assert j in NODES+(231,782,1841)
        if j in SIDE and 'Angle' in acts(j):
            assert mot(g,i)==mot(g,j)==463 and acts(j)['PlayerPlayMotion2']['v10_NotResetWhenSameID']
            assert t[:3]==[16.,0.,20. if i==2806 else 0.]
        if i in SIDE+BACK and j==782:
            assert [e[0] for e in g[i][2]]==[782,231]
    return routes

def poses(tracks,lines):
    from routes import ints
    assert set(tracks)=={71,72,73,459,460,461,2061,2062,2063}
    offsets=[]
    values=[]
    for mid,heights in tracks.items():
        # Store height in millimetres, including the final key. The
        # actual support remains GU's terrain and is sampled every tick.
        offsets.append(ints((mid,len(values),len(heights)-1)))
        values.extend(round(10*(v-heights[0])) for v in heights)
        start=2061 if mid>=2000 else 459 if mid>=459 else 71
        if abs(heights[-1]-heights[0]-100*(1+mid-start))>2:
            raise ValueError(('unexpected step rise',mid))
    lines.append('static const struct StairTrack {unsigned short mid,offset,last;} stair_tracks[]={' +
                 ','.join(offsets)+'};')
    lines.append('static const short stair_y[]='+ints(values)+';')

def write_gates(d,g,lines):
    from routes import mot,ints
    bands=measure()
    links=collect(g)
    starts=list(dict.fromkeys(r[1] for edges in links.values() for r in edges))
    assert len(starts)==15
    rows=[('src','priority','cmd','from','to','step','mot','heading','low','high','reference','start','end','stand')]
    lines.append('static const struct StairEntry {unsigned short src,first,last,angle,choice[3];} stair_entry[]={')
    for src,edges in links.items():
        _,_,angle,lo,hi,*_=edges[0]
        lines.append('{%d,%d,%d,%d,%s},'%(src,lo,hi,angle,ints(starts.index(e[1]) for e in edges)))
        for order,(size,node,angle,lo,hi,*times) in enumerate(edges):
            rows.append((src,order,size+28,lo,hi,node,mot(g,node),angle,*bands[size],*times))
    lines.append('};')
    lines.append('static const struct StairPath {unsigned short node,low,high,reference,start,end,stand;} stair_path[]={')
    for node in starts:
        key,={(e[0],*e[5:]) for edges in links.values() for e in edges if e[1]==node}
        lines.append(ints((node,*bands[key[0]],*key[1:]))+',')
    lines.append('};')
    with (d/'stairs.csv').open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f).writerows(rows)
    print('W12 steps',len(links),'sources',len(starts),'ascents',len(NODES),'motion states')

if __name__=='__main__':
    from routes import get_rows
    run=task(sys.argv[1])
    write_gates(run,get_rows(run),[])
