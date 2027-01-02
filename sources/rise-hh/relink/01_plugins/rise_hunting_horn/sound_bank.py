"""Non-musical GU requests from wire, buff, menu and wall-contact banks.

The Horn's own pl_wp12 MSS is bound in native_sounds.py. This bank does
not need pl_wp_hrn_com, instrument banks or performance media.
"""
from pathlib import Path
import csv,struct,sys
from source import sa,task
from timeline import refs,fs
from build_weapon_audio import RISE_PAK,read_dump
from stage_cb_audio_balance import WAVE_TYPE,samples,short_rms,peak,native_loop_wave
from stage_cb_source_audio import loop_bounds

ROOT=r'sound\se\forge\rise_hh'
RESOURCE=ROOT+r'\snd_hh'
# Bank, WEL/event, selected sound IDs, 80 ms level and peak in dBFS.
EVENTS={
    'CAST':('pl_wire_action',9,(660621337,),-23,-10),
    'SWING':('pl_wire_action',15,(600994906,),-25,-11),
    'REFUND':('pl_wire_action',16,(517678356,1022838137,937877979),-25,-12),
    'RETURN':('pl_wire_action',24,(673535689,),-24,-11),
    'HOLD':('pl_wire_action',26,(937169497,),-23,-10),
    'TAIL':('pl_wire_action',30,(37128694,),-24,-11),
    'LOOP':('pl_wire_action',31,(386865066,),-32,-14),
    'PULL':('pl_wire_action',32,(550284609,),-24,-11),
    'SWAP':('buff',826545896,(821241584,),-23,-11),
    'AIKI':('buff',867282596,(554501145,),-22,-11),
    'CONFIRM':('ui_com',2458617415,(273995900,),-24,-13),
}
BANKS=('pl_wire_action','buff','ui_com','init')
MEDIA=('pl_wire_action','pl_wire_action_khk','buff_khk','ui_com')

# Relative to the calibrated 0.5 bank. Redirect starts AIKI and REFUND
# together and adds CONFIRM on the next tick. Keep their gains below CAST.
BOOST=dict(CAST=4.5,SWING=4,PULL=4.5,HOLD=4,TAIL=4,LOOP=1.5,SWAP=3.5,
           RETURN=3,AIKI=2.5,REFUND=2,CONFIRM=2)
def mix_gain(label,gain,crest):
    extra=2.5 if label.startswith('WALL_') else BOOST[label]
    return min(gain+extra,-7.-crest)

def assets(work):
    names=['sound/wwise/'+name+'.bnk.2.nsw' for name in (*BANKS,*(s+'_media' for s in MEDIA))]
    missing=[name for name in names if not (work/Path(name).name).is_file()]
    if missing:
        for name,blob in read_dump(RISE_PAK.parent,missing).items():
            (work/Path(name).name).write_bytes(blob)
    db={k:fs.graph(work,work,k) for k in BANKS}
    ids={v for _,_,uses,_,_ in EVENTS.values() for v in uses}
    media={}
    for bank in MEDIA:
        raw=(work/(bank+'_media.bnk.2.nsw')).read_bytes()
        for wem,blob in fs.bank_media(raw).items():
            if wem in ids:media[wem]=blob
    if set(media)!=ids:raise ValueError(('missing wire SE',ids-set(media)))
    return db,media

def schedule(d):
    # The same stop trigger points at two events, stop and release.
    # On the last loop key the runtime stops the request once, keeping it
    # alive across the 653 -> 654 pose transition.
    by={wel:label for label,(bank,wel,*_) in EVENTS.items() if bank=='pl_wire_action'}
    cues=[];bounds={}
    with (d/'events.csv').open(encoding='utf-8-sig') as stream:
        for r in csv.DictReader(stream):
            if r['scope']!='wire':continue
            wel=int(r['request'])
            mid,f=int(r['mot']),float(r['frame'])
            if f!=int(f):raise ValueError(r)
            if wel in (29,30,31):
                bounds.setdefault((mid,int(f)),set()).add(wel)
                if wel!=31 or f>10:continue
            if wel not in by or r['field']!='_TriggerId':raise ValueError(r)
            cues.append((mid,int(f),by[wel]))
    if (set(bounds)!={(1062,6),(1062,404),(1063,0),(1063,261)}
        or any(x!={29,30,31} for x in bounds.values())):raise ValueError(bounds)
    if {(m,t,label) for m,t,label in cues if m<1000}!={(159,24,'CAST'),(159,56,'PULL'),
                                                        (170,1,'CAST'),(170,57,'PULL')}:
        raise ValueError('W12 wire keys')
    return sorted(cues)

def build(d,out,headers=None):
    import wall_audio
    from statistics import median
    if headers is None:headers=d
    work=d/'hh_sound'
    work.mkdir(exist_ok=True)
    data,media=assets(work)
    wel={index:(key,event) for key,rows in refs(d).items() for name,index,event in rows if name=='wire'}
    if wel[29]!=(3705515101,1710587905) or wel[30]!=(3705515101,3989849300):
        raise ValueError('unexpected wire stop aliases')
    voices=[];indices={};events={};pitch={}
    for label,(bank,k,expected,*_) in EVENTS.items():
        event=wel[k][1] if bank=='pl_wire_action' else k
        db=data[bank]
        first=len(voices)
        selected=[]
        for leaf in fs.leaves(db,event):
            wem,=fs.fields(db[leaf],'sourceID')
            selected.append(wem)
            mix=fs.hierarchy(db,data['init'],leaf)
            pitch[wem]=mix['pitch_cents']
            i=len(voices)
            events[i]=[(wem,0.)]
            voices.append((label,event,wem))
        if tuple(selected)!=expected:raise ValueError((label,selected))
        indices[label]=first
    # Keep the original 0..12 indices and insert the stop row at 13.
    # Terrain samples have their own material switch, unrelated to the
    # character's current floor. Their surround sources need a stereo
    # decode before the mono fold used by the GU emitter.
    stop_id=len(voices)
    if stop_id!=13:raise ValueError(indices)
    markers=wall_audio.keys(d)
    mapping,terrain=wall_audio.branches(work)
    ranges={}
    for name,wem,cents,base_gain,blob in terrain:
        if wem in media:raise ValueError(('reused wall WEM',wem))
        media[wem]=blob
        pitch[wem]=cents
        i=len(voices)
        first,count=ranges.get(name,(i+1,0))
        if first+count!=i+1:raise ValueError('non-contiguous variants')
        ranges[name]=first,count+1
        events[i]=[(wem,0.)]
        voices.append(('WALL_'+name.upper(),wall_audio.WALL_STEP_EVENT,wem))
    dest=work/'wire_requests.arc'
    fs.write_audio(dest,media,fs.GU,work,events=events,resource=RESOURCE,
                   pitch_by_wem=pitch,first_key=36,downmix_channels=2)
    raw=dest.read_bytes()
    parts=fs.entries(raw)
    key=RESOURCE.replace('\\','/'),fs.REQUEST_TYPE
    flags,req=parts[key]
    req=bytearray(req)
    audit=[]
    def levels(wem):
        pcm=samples(parts[ROOT.replace('\\','/')+'/wav/w'+str(wem),WAVE_TYPE][1])
        return short_rms(pcm),peak(pcm)
    # Use one common gain so the authored material differences remain.
    # Keep the contacts quieter than a wire launch and cap transient peaks.
    trim=-32.-median(levels(wem)[0]+gain for _,wem,_,gain,_ in terrain)
    for i,(label,event,wem) in enumerate(voices):
        wavekey=ROOT.replace('\\','/')+'/wav/w'+str(wem),WAVE_TYPE
        wf,wave=parts[wavekey]
        if label=='LOOP':
            wave,_=native_loop_wave(wave,work/(str(wem)+'.wav'),loop_bounds(media[wem]))
            parts[wavekey]=(wf&0xc0000000|len(wave),wave)
        rms,crest=levels(wem)
        if i<stop_id:
            target,limit=EVENTS[label][-2:]
            gain=min(target-rms,limit-crest)
        else:
            gain=min(trim+terrain[i-stop_id][3],-12.-crest)
            struct.pack_into('<H',req,52+132*i,i+1)
            struct.pack_into('<h',req,52+132*i+14,0x500+i+1)
        gain=mix_gain(label,gain,crest)
        struct.pack_into('<2f',req,52+132*i+36,gain,gain)
        audit.append((i+(i>=stop_id),label,event,wem,pitch[wem],round(gain,2),
                      round(rms+gain,2),round(crest+gain,2)))
    # GU type 2 stops the actor's own key. No global audio reset.
    first=52+132*indices['LOOP']
    stop=req[first:first+132]
    indices['STOP']=stop_id
    stop[8]=2
    struct.pack_into('<H',stop,0,stop_id)
    directory=52+132*len(voices)
    req[52+132*stop_id:52+132*stop_id]=stop
    directory+=132
    count=len(voices)+1
    struct.pack_into('<I',req,8,count)
    struct.pack_into('<I',req,directory,directory+4)
    end=(directory+len(RESOURCE)+5+15)&~15
    struct.pack_into('<5I',req,32,directory,end,end,end,end)
    parts[key]=(flags&0xc0000000|end,bytes(req[:end]).ljust(end,b'\0'))
    out.mkdir(parents=True,exist_ok=True)
    (out/'rise_hh_se.arc').write_bytes(fs.repack(raw,parts))
    cues=schedule(d)
    sa.table(headers/'sound_levels.csv','request label event wem cents gain peak80_dbfs peak_dbfs',audit)
    with (headers/'hh_se.h').open('w',encoding='utf8') as f:
        print('enum {'+','.join('HH_SE_%s=%d'%(k,v) for k,v in indices.items())+
              ',HH_SE_REFUNDS=3,HH_SE_COUNT=%d,HH_SE_PARTS=%d};'%(count,len(parts)),file=f)
        print('static const struct AudioKey audio_keys[]={',file=f)
        for mid,frame,name in cues:print('{%d,%d,HH_SE_%s},'%(mid,frame,name),file=f)
        print('};',file=f)
        print('static const uint8_t wall_material[50][2]={',file=f)
        for code,name in sorted(mapping.items()):
            print('[%d]={%d,%d},'%(code,*ranges[name]),file=f)
        print('};\nstatic const uint16_t wall_contact_keys[][2]={',file=f)
        for mid,frame in markers:print('{%d,%d},'%(mid,frame),file=f)
        print('};',file=f)
    print('Wire, scroll and wall',len(parts),'members,',count,'requests,',len(cues),'+',len(markers),'keys')

if __name__=='__main__':
    root=task(sys.argv[1])
    build(root,root/'sound01/mods/RiseHuntingHorn/romfs/nativeNX/arc/forge')
