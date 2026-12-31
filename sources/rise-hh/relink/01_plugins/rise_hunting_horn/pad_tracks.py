"""Resolve enabled W12 pad events separately from camera tracks."""
import csv,re,sys
from source import HERE,ROOT,read,task

ASSETS={6:'b07_bump2',15:'b06_bump1'}
# W12 has individual hit declarations for all four Trio contacts.
EXPECTED=[(4028,0,11,15,46),(4029,0,24,15,46),
          (4030,0,12,15,12),(4030,1,13,15,38),(4030,2,14,15,70),
          (4030,3,17,15,102),(4111,255,255,6,5)]

def extract(d):
    g=read(d,'fsm')
    hits=read(d,'hits')
    table=(d/'moves.h').read_text(encoding='utf8').split('static const struct Move moves[]=',1)[1]
    rows=[]
    for n,(path,actions,*_) in g.items():
        seq=0
        for k,values in actions:
            if k.startswith('off.') or values.get('_PadType',255)==255:
                if k=='PlayerHitAction2':seq+=1
                continue
            typ=values['_PadType']
            if k=='VibrationPad':
                tick=values['_Frame']
                if int(tick)!=tick or not 0<=tick<=255:raise ValueError((n,tick))
                rows.append((int(n),255,255,typ,int(tick)))
            elif k=='PlayerHitAction2':
                row=values['_hitIndex']
                if seq!=values['_workId'] or hits[row]['_HitIDUpdateDelaies']:
                    raise ValueError((n,values))
                line=re.search('^{'+str(n)+r',[^{}]*\{([0-9,]*)\}',table,re.M)
                if not line or int(line[1].split(',')[seq])!=row+1:
                    raise ValueError(('compiled W12 row mismatch',n,seq,row))
                rows.append((int(n),seq,row,typ,hits[row]['_HitStartDelay']))
                seq+=1
            else:raise ValueError((path,k,values))
    if rows!=EXPECTED:raise ValueError(('review W12 pad tracks',rows))
    return rows

def emit(d):
    sources=[HERE/'pad_tracks.py',HERE.parent/'rise_charge_blade/build_rumble.py',
             d/'fsm.json',d/'hits.json',d/'moves.h']
    out=d/'hh_pad.h';table=d/'pad_tracks.csv'
    if out.is_file() and table.is_file() and min(x.stat().st_mtime_ns for x in (out,table))>=max(x.stat().st_mtime_ns for x in sources):return
    cues=extract(d)
    sys.path[:0]=[str(HERE.parent/'rise_charge_blade'),str(ROOT/'06_tools')]
    from build_rumble import write_rumble_data
    tmp=out.with_suffix('.tmp')
    write_rumble_data(tmp,{k:('hh_'+str(k),v) for k,v in ASSETS.items()})
    with tmp.open('a',encoding='ascii')as f:
        print('static const uint32_t *const hh_waveforms[]={',file=f)
        for typ in ASSETS:print(f'[{typ}]=rumble_hh_{typ},',file=f)
        print('};\nstatic const struct HhPadCue hh_cues[]={',file=f)
        for row in cues:print('{'+','.join(map(str,row))+'},',file=f)
        print('};',file=f)
    tmp.replace(out)
    with table.open('w',encoding='utf8',newline='')as f:
        w=csv.writer(f);w.writerow('node condition work row type first pattern'.split())
        for n,k,row,typ,first in cues:
            w.writerow((n,'frame' if k==255 else 'contact','' if k==255 else k,
                        '' if k==255 else row,typ,first,ASSETS[typ]))
    print('W12 pad',len(cues),'events, two 200 Hz patterns')
if __name__=='__main__':emit(task(sys.argv[1]))
