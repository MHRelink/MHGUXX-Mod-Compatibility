"""W02 sheathed locomotion. Keep the previously assigned motion cells intact."""
import csv,json
EXTRA=(*range(2005,2011),*range(2023,2032),2012,2013,2014,2016,2039,2040,2041,2082,2083,2117)
LOOPS=(2012,2013,2029,2117)
TURN=(2006,2007,2009,2010,2016,2024,2025,2027,2028,2041)

def limit_start(clip,mid):
    # Bank 50 selects one of the Bank 0 keys. Stop at W02's motion-end
    # transition, before the duplicate cycle at the end of the source key.
    if 2005<=mid<=2010 or 2023<=mid<=2028:
        n=31 if mid<2023 else 41
        assert clip['frames']>=n
        clip['frames']=n
        for track in clip['tracks']:track['values']=track['values'][:n]

def tables(run,pairs,clips,strides,vals):
    g={int(i):v for i,v in json.loads((run/'fsm.json').read_text()).items()}
    ids={1883:(50,3),1884:(50,4),1887:(50,1),1888:(50,2),1897:(50,1),1889:(0,22),
         1890:(0,20),1891:(0,41),1899:(0,16),1902:(0,29),1903:(50,6),1904:(0,82),
         1905:(0,83),1907:(0,82),1908:(0,83),1909:(0,117),1915:(0,31),1916:(0,30),
         1917:(0,14),1918:(0,39),1919:(0,40),2459:(50,7),2460:(0,122)}
    for i,bm in ids.items():
        assert bm in [(v['v3_BankID'],v['v4_MotionID']) for k,v in g[i][1] if k.startswith('PlayerPlayMotion')]
    for i,kind in ((1906,'ChangeDashSpeed'),(1909,'SubStaminaDash'),(2459,'SubStaminaDashByEnemy'),(2460,'SubStaminaDashEscape')):
        assert kind in dict(g[i][1])
    assert [round(v['v5_Speed']*100) for i in (2459,2460) for k,v in g[i][1] if k.startswith('PlayerPlayMotion')]==[125,135]
    for i,expect in ((67,[(1884,26)]),(68,[(1897,17),(1898,11),(1888,15)])):
        assert [(j,v['CmdType']) for j,l,k,v,t in g[i][2] if l=='start' and k=='Stick']==expect
    for i in (1903,1906):
        assert [(v['CkFrame'],v['_CkEndFrame'],t[2]) for j,l,k,v,t in g[i][2]
                if k=='Stick' and v['CmdType']==48]==[(26,26,20),(0,0,20)]
    def stop(i,to):
        row,=[t for j,l,k,v,t in g[i][2] if j==to and k=='Fsm2ConditionMotionEnd']
        return tuple(map(int,row[:3]))
    starts=[stop(i,to) for i,to in ((1887,1903),(1888,1903),(1883,1902),(1884,1902),
                                   (1899,1903),(1889,1903),(1890,1906),(1891,1906),
                                   (1904,1902),(1905,1902),(1907,1902),(1908,1902))]
    assert [r[0] for r in starts[:4]]==[30,30,40,40] and stop(1897,1903)==starts[0]
    def command(i,j):
        (v,t),=[(v,t) for dest,l,k,v,t in g[i][2] if dest==j and l=='state' and k=='PlayerFsm2Command']
        assert v['CmdType']==(24 if j==5 else 2) and not v['EndFrame'] and not t[0] and not t[1]
        return tuple(map(int,(v['StartFrame'],v['PreFrame'],t[2])))
    assert command(1887,1892)==command(1888,1892)
    for dst in (5,1892):assert command(1889,dst)==command(1890,dst)==command(1891,dst)
    commands=[command(src,dst) for src,dst in ((1887,1892),(1899,1892),(1899,5),(1891,5),(1897,1892))]
    mids=strides+EXTRA
    indexes=[pairs.index((m,0)) for m in mids]
    assert len(set(indexes))==len(mids) and max(indexes)<256
    with (run/'pace.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow(('bank0','clip','frames','loop'))
        w.writerows((m-2000,q,clips[q]['frames'],int(clips[q]['loop_in_engine'])) for m,q in zip(mids,indexes))
    return ['static const unsigned char pace_clips[123]={'+','.join('[%d]=%d'%(m-2000,q) for m,q in zip(mids,indexes))+'};',
            'static const struct {unsigned end,entry,blend;} field_starts[]={' + ','.join(map(vals,starts))+'};',
            'static const struct {unsigned begin,pre,mix;} pace_edges[]={' + ','.join(map(vals,commands))+'};']
