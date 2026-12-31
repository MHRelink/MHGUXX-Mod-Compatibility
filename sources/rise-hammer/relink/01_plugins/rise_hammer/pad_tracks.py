"""Resolve Hammer's Switch PadType declarations against the compiled attack rows."""
import csv
from itertools import groupby
import json
from pathlib import Path
import sys

here=Path(__file__).resolve().parent
root=here.parents[1]
assets={6:'b07_bump2',7:'d02_thump2',13:'s04_fadein',18:'b03_bu3',
        19:'b08_boom1',25:'b02_bu2',26:'b11_boom4'}

def extract(run):
    fsm=json.loads((run/'fsm.json').read_text(encoding='utf8'))
    hits=json.loads((run/'hits.json').read_text(encoding='utf8'))
    windows={}
    with (run/'ground.csv').open(encoding='utf-8-sig') as f:
        for n,m,kind,*body in csv.reader(f):
            rows=windows.setdefault(int(n),[])
            if kind=='hit':rows.append(int(body[0]))
    cues=[]
    for n,rows in sorted(windows.items()):
        actions=fsm[str(n)][1]
        pads=[a for c,a in actions if c=='VibrationPad']
        if pads:
            if n!=4226 or pads!=[{'_Frame':0.,'_PadType':13}]:raise ValueError((n,pads))
            cues.append((n,'enter',0,0,'','',13))
        attack=[a for c,a in actions if c=='PlayerHitAction2']
        quality=[a for a in attack if a['_PadType']!=255]
        if not quality:continue
        # The declaration ID and the filtered RCOL index are different.
        # Only these actions have a pad event, and all are in timeline
        # order. New work IDs inside the same action can retry a miss.
        groups=[(i,len(list(values))) for i,values in groupby(rows)]
        if len(quality)!=1 or len(groups)!=len(attack):raise ValueError((n,attack,groups))
        start=1
        for a,(row,count) in zip(attack,groups,strict=True):
            if count!=1+len(hits[row]['_HitIDUpdateDelaies']):raise ValueError((n,row,count))
            if a['_PadType']!=255:
                cues.append((n,'hit',start,start+count-1,a['_hitIndex'],row,a['_PadType']))
            start+=count
    if len(cues)!=23 or {x[-1] for x in cues}!=set(assets):raise ValueError(cues)
    return cues

def emit(run):
    if run.parent!=root/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():
        raise ValueError(run)
    out=run/'hm_pad.h'
    table=run/'pad_tracks.csv'
    sources=[here/'pad_tracks.py',here.parent/'rise_charge_blade/build_rumble.py',
             *(run/p for p in ('fsm.json','hits.json','ground.csv'))]
    if out.is_file() and table.is_file() and min(out.stat().st_mtime_ns,table.stat().st_mtime_ns)>=max(p.stat().st_mtime_ns for p in sources):
        return
    cues=extract(run)
    sys.path[:0]=[str(here.parent/'rise_charge_blade'),str(root/'06_tools')]
    from build_rumble import write_rumble_data
    temp=out.with_suffix('.tmp')
    write_rumble_data(temp,{i:(f'hm_{i}',s) for i,s in assets.items()})
    with temp.open('a',encoding='ascii') as f:
        print('static const uint32_t *const hm_waves[]={',file=f)
        for i in assets:print(f'    [{i}]=rumble_hm_{i},',file=f)
        print('};\nstatic unsigned hm_pad_type(unsigned n,unsigned work){\n    switch(n){',file=f)
        for n,kind,start,end,decl,idx,typ in cues:
            cond=f'work=={start}' if start==end else f'work>={start}&&work<={end}'
            print(f'    case {n}:return {cond}?{typ}:0;',file=f)
        print('    default:return 0;\n    }\n}',file=f)
    with table.open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f).writerows([('node','event','first','last','declared_hit','rcol','pad','pattern'),
                                 *[(*r,assets[r[-1]]) for r in cues]])
    temp.replace(out)

if __name__=='__main__':emit(Path(sys.argv[1]).resolve())
