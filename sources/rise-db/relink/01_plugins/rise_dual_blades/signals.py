"""Sunbreak Dual Blades. Build only the mod's private sound requests and controller events."""
from pathlib import Path
import csv,struct,json,collections,sys
import source
from source import s
import feedback_source as fs

WEAPON='pl_wp_d_bld_'
WIRE='pl_wire_action'
PREF='sound/asset/pl/pl_wp/d_bld/eventlist/'+WEAPON
MEDIA=[WEAPON+k for k in ('com_media','com_khk_media','epv_madia','epv_khk_media','oneoff_110_media')]+[WIRE+'_media',WIRE+'_khk_media','buff_khk_media']
MEDIA+=['ui_com_khk_media','ui_com_media']
MEDIA+=['pl_prop_media']
BANKS=[WEAPON+'com',WIRE,'buff','init','ui_com_khk','pl_prop','ui_com']
# The game dispatches these independently of SoundTriggerTracks. The
# recorded context describes the previous pose (for example 177 F45).
# Keep both WEL 3 and 10 even though their source sample is shared.
LIVE={
    'ef2':(338819266,4270549011,'demon_off'),
    'ef3':(446489838,237762226,'demon_on'),
    'ef10':(3023237135,853660026,'feral_on'),
    'ef7':(1516375072,3042816493,'feral_177_45'),
    'bug16':(2017868554,1992402952,'wire_restored'),
    'ui29':(3269438806,2817556911,'swap_input'),
    'bug24':(3434582022,1546253860,'swap_39'),
}
def assets(run):
    d=run/'fx_raw'
    d.mkdir(exist_ok=True)
    paths=[PREF+k+'.wel.11' for k in ('com','epvsp')]+['sound/asset/pl/pl_com/eventlist/pl_wire_action.wel.11']
    paths.append('sound/asset/ui/ui_common_khk/eventlist/ui_common_khk.wel.11')
    paths.append('sound/asset/pl/pl_com/eventlist/pl_prop.wel.11')
    paths+=['sound/wwise/'+name+'.bnk.2.nsw' for name in BANKS+MEDIA]
    paths+=['vibration/userdata/vibrationlistdata.user.2']
    missing=[p for p in paths if not (d/Path(p).name).is_file()]
    if missing:
        from build_weapon_audio import read_dump,RISE_PAK
        for p,buf in read_dump(RISE_PAK.parent,missing).items():
            (d/Path(p).name).write_bytes(buf)
    return d

def refs(d):
    refs={}
    for prefix,stem in (('wp',WEAPON+'com'),('ef',WEAPON+'epvsp'),('bug',WIRE),
                        ('prop','pl_prop')):
        b=(d/(stem+'.wel.11')).read_bytes()
        if (len(b)-516)%62:raise ValueError(stem)
        for i in range(516,len(b),62):
            t,e=struct.unpack_from('<II',b,i)
            if t!=0xffffffff:
                refs[t]=[prefix,(i-516)//62,e]
    return refs

def flatten(prop):
    return [prop.name,[(k.frame,k.value) for k in prop.keys],[flatten(c) for c in prop.children]]
def tracks(run):
    d=assets(run)
    mapping=refs(d)
    mids={int(x['motion']) for x in csv.DictReader((run/'slots.csv').open(encoding='utf-8-sig'))}
    cues=[];camera=[];effects=[];extra=collections.Counter()
    for offset,file in ((0,source.BODY),(1000,'wire.motlist.528')):
        doc=fs.codec.parse((run/file).read_bytes(),label=file)
        for obj in doc.slots:
            mid=offset+obj.motion_id
            if not obj.payload or mid not in mids:continue
            for seq in obj.payload.value.sequences:
                for n in fs.nodes(seq.clip.root):
                    kind=n.name.rsplit('.',1)[-1]
                    if 'CameraTrack' in kind or 'Vibration' in kind:
                        camera.append([mid,kind,[flatten(prop) for prop in n.properties]])
                    if kind=='VFXRangeTrack':
                        effects.append([mid,[flatten(prop) for prop in n.properties]])
                    for prop in n.properties:
                        if prop.name not in ('_TriggerId','_StopTriggerId'):continue
                        for j,k in enumerate(prop.keys):
                            if k.value not in mapping:
                                extra[k.value]+=1
                                continue
                            cues.append([mid,k.frame,*mapping[k.value],k.value,kind,prop.name,j])
    (d/'events.json').write_text(json.dumps(sorted(cues)))
    (d/'camera.json').write_text(json.dumps(camera,default=str))
    (d/'effects.json').write_text(json.dumps(effects,default=str))
    hits=collections.defaultdict(list)
    for m,f,label,i,*_ in cues:hits[label+str(i)].append((m,f))
    print('MOT triggers',len(cues),'unmatched',len(extra),'camera',len(camera))
    for t,v in sorted(hits.items()):print(t,len(v),','.join(str(m)+'@'+str(int(f)) for m,f in v[:6]))
    print(collections.Counter(k for _,k,_ in camera))

RESOURCE=r'sound\se\rise_db\snd_db'
# Only the explicit action tracks. Never substitute the generic prop
# bake/culling tracks or the material-dependent landing/slide switches.
PROP_KEYS={48,71,85,100,117,119,161,188,202,230}
def schedule(d):
    out=[]
    for mid,frame,family,index,event,trigger,track,attr,key in json.loads((d/'events.json').read_text()):
        if family=='wp':
            if index in (0,10,16,17):continue
        if family=='prop' and (track!='SoundTriggerTracks' or index not in PROP_KEYS):continue
        if track.endswith('SoundLoopTriggerTracks'):
            if (attr=='_TriggerId')!=(key==0):continue
        if int(frame)!=frame:raise ValueError((mid,frame))
        tag=family+str(index)
        out.append((mid,int(frame),tag,trigger,event))
    return sorted(out)

def air_windows(d):
    # The release of a wiredash triggers a stop AND a separate short
    # tail. Preserve the original two end events in the evidence table.
    # Use the fall loop only on the wire actions, not ordinary ledges.
    pairs={91:2,110:42}
    rows=collections.defaultdict(dict)
    for mid,f,family,index,event,trigger,track,attr,key in json.loads((d/'events.json').read_text()):
        if mid<1000 or family!='prop' or track!='SoundLoopTriggerTracks':continue
        if (attr,key) not in (('_TriggerId',0),('_StopTriggerId',1)):continue
        if key in rows[mid] or int(f)!=f:raise ValueError(('air loop',mid,f))
        rows[mid][key]=(int(f),index,trigger,event)
    for mid,edges in sorted(rows.items()):
        start,i,t,e=edges[0]
        end,j,stop,release=edges[1]
        if start>=end or pairs.get(i)!=j:raise ValueError((mid,edges))
        yield mid,start,end,'prop'+str(i),t,e,'prop'+str(j),stop,release

def action_leaves(g,event):
    # WEL prop2 has both ActionStop and ActionPlay. Only the latter has
    # a sample. No traversal into SwitchCntr (ground, clothing, water).
    for action in fs.fields(g[event],'ulActionID'):
        if g[action].get('name')=='CAkActionStop':continue
        if g[action].get('name')!='CAkActionPlay':raise ValueError(action)
        for target in fs.fields(g[action],'idExt'):
            if g[target].get('name')!='CAkRanSeqCntr':raise ValueError(target)
            yield from fs.leaves(g,target)

LEVEL={'bug9':(-23,-10),'bug15':(-25,-11),'bug24':(-24,-10),'bug26':(-23,-9),'bug30':(-23,-9),
       'bug31':(-32,-14),'bug32':(-24,-10),'swap':(-22,-9),
       'aiki':(-21,-10),'confirm':(-24,-13),
       'bug16':(-25,-11),'ui29':(-22,-10),'ef2':(-23,-10),'ef3':(-21,-9),'ef10':(-21,-9),'ef7':(-19,-8),
        'ef4':(-24.5,-12),'ef8':(-20.5,-9),'ef9':(-18,-8),'wp14':(-20,-9),'wp13':(-24,-11),
       # The GU flight can land 9–14 ticks into these long, quiet ramps.
       # Keep the original attack and loop points. Leave headroom for the
       # wire launch and for the primary spiral sound playing over prop48.
       'prop91':(-29,-14),'prop2':(-28,-13),'prop110':(-29,-15),
       'prop161':(-26,-12),'prop48':(-24,-11),'prop71':(-24,-11),'prop117':(-27,-13)}
# Keep the entire original SRQR for legacy runtimes. These seven events
# also occur in Demon attacks, Spiral Slash and Ironshine Silk. Only the
# ordinary three-stage X chain may select the alternate request table.
X_CUES={101:((2,'wp13'),(7,'wp1'),(17,'wp8')),
        102:((5,'wp8'),(23,'wp15')),
        103:((1,'wp12'),(33,'wp3'))}
X_GAIN_DB=3.
def x_requests(run,base,cues,ids):
    selected=[(m,f,t) for m,f,t,*_ in cues if m in X_CUES]
    if selected!=[(m,f,t) for m,rows in X_CUES.items() for f,t in rows]:
        raise ValueError('review ordinary X cues')
    offsets={}; rows=[]; report=[]
    for _,_,tag in selected:
        if tag in offsets:continue
        offsets[tag]=len(rows)
        first,n=ids[tag]
        for old in range(first,first+n):
            row=bytearray(base[52+132*old:52+132*(old+1)])
            if struct.unpack_from('<H',row)[0]!=old or row[8]!=1 or row[2]!=36+old:
                raise ValueError(('source request',old,tag))
            dry,aux=struct.unpack_from('<2f',row,36)
            # The sends are parallel. Keep the original dry-to-aux ratio,
            # pitch, per-voice cap and overlap group. Never boost the DSP.
            struct.pack_into('<H',row,0,len(rows))
            struct.pack_into('<2f',row,36,dry+X_GAIN_DB,aux+X_GAIN_DB)
            report.append((tag,old,len(rows),row[2],dry,dry+X_GAIN_DB))
            rows.append(row)
    if len(rows)!=10:raise ValueError('review ordinary X variants')
    directory=52+132*len(rows)
    bank=RESOURCE.encode('ascii')+b'\0'
    end=(directory+4+len(bank)+15)&~15
    header=bytearray(base[:52])
    struct.pack_into('<I',header,8,len(rows))
    struct.pack_into('<5I',header,32,directory,end,end,end,end)
    result=header+b''.join(rows)+struct.pack('<I',directory+4)+bank
    s.table(run/'db_x_requests.csv','cue original alternate key original_dB alternate_dB',report)
    return bytes(result).ljust(end,b'\0'),offsets,len(rows)

STOPS=(('ef4','ef0'),('bug31','bugstop'),('prop91','dashstop'),('prop110','fallstop'),
       ('ef8','polishstop'),('ef9','spiralstop'),('bore','borestop'))

def voices(run, *, reuse=None):
    from stage_cb_source_audio import loop_bounds
    from stage_cb_audio_balance import WAVE_TYPE,native_loop_wave,samples,short_rms,peak
    d=assets(run)
    cues=schedule(d)
    windows=list(air_windows(d))
    events={tag:e for m,f,tag,t,e in cues if tag!='ef0' and not tag.startswith('prop')}
    events.update(bug24=LIVE['bug24'][1],swap=826545896)
    wel=refs(d)
    ui=(d/'ui_common_khk.wel.11').read_bytes()
    t,e=struct.unpack_from('<II',ui,516+62*29)
    wel[t]=['ui',29,e]
    for tag,(trigger,event,_) in LIVE.items():
        family,index,e=wel[trigger]
        if family+str(index)!=tag or e!=event:raise ValueError(('unexpected WEL',tag,trigger,e))
    banks={k:fs.graph(d,d,k) for k in BANKS}
    media={i:buf for k in MEDIA for i,buf in fs.bank_media((d/(k+'.bnk.2.nsw')).read_bytes()).items()}
    layout={};ids={};pitch={};notes=[]
    requests=dict(sorted(events.items()))
    requests.update({tag:row[1] for tag,row in LIVE.items()})
    props={tag:e for m,f,tag,t,e in cues if tag.startswith('prop')}
    props.update({tag:e for m,f,end,tag,t,e,*_ in windows})
    props['prop2'],={row[-1] for row in windows if row[6]=='prop2'}
    # WEL 71 and 85 are two triggers for one event, with identical takes.
    if props.pop('prop85')!=props['prop71']:raise ValueError('spiral event changed')
    requests.update(sorted(props.items()))
    for tag,event in requests.items():
        g=banks['pl_prop' if tag in props else 'ui_com_khk' if tag=='ui29' else 'buff' if tag=='swap' else WIRE if tag.startswith('bug') else WEAPON+'com']
        first=len(layout)
        leaves=action_leaves(g,event) if tag in props else fs.leaves(g,event)
        for leaf in leaves:
            wem,=fs.fields(g[leaf],'sourceID')
            mix=fs.hierarchy(g,banks['init'],leaf)
            gain=min(0.,mix['actor_db']+mix['bus_db'])-2.
            cents=mix['pitch_cents']
            if wem not in media or pitch.setdefault(wem,cents)!=cents:raise ValueError((tag,wem))
            i=len(layout)
            layout[i]=[(wem,gain)]
            notes.append((i,tag,event,wem,cents))
        if len(layout)==first:raise ValueError((tag,event))
        ids[tag]=(first,len(layout)-first)
    ids['prop85']=ids['prop71']
    import silk_mix
    original=len(layout)
    if original!=56:raise ValueError('review DB v0.8 request slots')
    # Gameplay-only builds keep the existing bank and the deterministic
    # cue order of silk_mix.prepare, without running Windows media tools.
    mixed=(silk_mix.prepare(run,media,notes.copy()) if reuse is None else
           ((name,5000000000+i) for i,name in enumerate(silk_mix.CUES)))
    for cue,local in mixed:
        idx=len(layout)
        layout[idx]=[(local,0.)]
        ids[cue]=(idx+4,1)
        notes.append((idx,cue,0,local,0))
    # Redirection shares the three wire-restored takes. Keep its contact
    # and UI confirmation separate from the ordinary swap release.
    for cue,bank,event,expected in [('aiki','buff',867282596,554501145),
                                    ('confirm','ui_com',2458617415,273995900)]:
        g=banks[bank]
        leaf,=fs.leaves(g,event)
        wem,=fs.fields(g[leaf],'sourceID')
        if wem!=expected or wem not in media:raise ValueError((cue,wem))
        mix=fs.hierarchy(g,banks['init'],leaf)
        idx=len(layout)
        pitch[wem]=mix['pitch_cents']
        layout[idx]=[(wem,min(0.,mix['actor_db']+mix['bus_db'])-2.)]
        ids[cue]=(idx+4,1)
        notes.append((idx,cue,event,wem,pitch[wem]))
    if reuse is not None:
        return reuse_requests(run,reuse,cues,windows,ids,notes,original)
    arc=d/'private_requests.arc'
    fs.write_audio(arc,media,fs.GU,d,events=layout,resource=RESOURCE,pitch_by_wem=pitch,first_key=36,downmix_channels=1)
    blob=arc.read_bytes()
    members=fs.entries(blob)
    key=RESOURCE.replace('\\','/'),fs.REQUEST_TYPE
    flags,req=members[key]
    req=bytearray(req)
    levels=[]
    for i,tag,event,wem,cents in notes:
        wavekey='sound/se/rise_db/wav/w'+str(wem),WAVE_TYPE
        wf,wave=members[wavekey]
        # The ironshine sustain has a stop event but its 3.39 s sample
        # covers the entire F18–130 window without a waveform loop.
        if tag in ('bug31','prop91','prop110'):
            loop=loop_bounds(media[wem])
            wave,_=native_loop_wave(wave,d/(str(wem)+'.wav'),loop)
            members[wavekey]=((wf&0xc0000000)|len(wave),wave)
        pcm=samples(wave)
        target,ceiling=silk_mix.LEVEL.get(tag,LEVEL.get(tag,(-27.,-12.) if tag in props else (-23.,-10.)))
        gain=min(target-short_rms(pcm),ceiling-peak(pcm))
        struct.pack_into('<2f',req,52+132*i+36,gain,gain)
        levels.append((i if i<original else i+4,tag,event,wem,cents,round(gain,2),round(short_rms(pcm)+gain,2),round(peak(pcm)+gain,2)))
    count=len(notes)
    directory=52+132*count
    for i,(start,stop) in enumerate(STOPS):
        assert ids[start][1]==1
        off=52+132*ids[start][0]
        row=req[off:off+132]
        index=original+i if i<4 else count
        row[8]=2
        req[52+132*index:52+132*index]=row
        directory+=132
        ids[stop]=(index,1)
        count+=1
    for i in range(count):struct.pack_into('<H',req,52+132*i,i)
    struct.pack_into('<I',req,8,count)
    struct.pack_into('<I',req,directory,directory+4)
    end=(directory+len(RESOURCE)+5+15)&~15
    struct.pack_into('<5I',req,32,directory,end,end,end,end)
    members[key]=((flags&0xc0000000)|end,bytes(req[:end]).ljust(end,b'\0'))
    dest=run/'RiseDualBlades/romfs/nativeNX/arc/rise_db/actions.arc'
    dest.parent.mkdir(exist_ok=True,parents=True)
    # An extra SRQR can refer to the original SBKR by name. The archive
    # grows by one metadata member, with no second copy of the media.
    from stage_world_style_visuals import pack
    x_table,x_start,x_count=x_requests(run,members[key][1],cues,ids)
    members[(key[0]+'_x',key[1])]=((flags&0xc0000000)|len(x_table),x_table)
    dest.write_bytes(pack({(path.replace('/','\\'),kind):v for (path,kind),v in members.items()}))
    s.table(run/'db_voices.csv','request WEL event WEM cents gain_dB rms80_dB peak_dB',levels)
    emit_requests(run,dest,cues,windows,ids,count,x_start,x_count)

def reuse_requests(run,dest,cues,windows,ids,notes,original):
    import re
    from stage_rise_audio import BANK_TYPE,WAVE_TYPE
    members=fs.entries(dest.read_bytes())
    name=RESOURCE.replace(chr(92),'/')
    req=members[name,fs.REQUEST_TYPE][1]
    bank=members[name,BANK_TYPE][1]
    count=len(notes)+len(STOPS)
    if (struct.unpack_from('<4s2I',req)!=(b'SRQR',5,count) or
        struct.unpack_from('<4s3I',bank)!=(b'SBKR',4,1,len(notes))):
        raise ValueError('Different Dual Blades audio bank')
    paths=[p.decode().replace(chr(92),'/') for p in re.findall(rb'sound[^\x00]+(?=\x00)',bank)]
    expected=['sound/se/rise_db/wav/w'+str(row[3]) for row in notes]
    if paths!=expected:raise ValueError('Dual Blades voice order changed')
    for i,tag,event,wem,cents in notes:
        idx=i if i<original else i+4
        off=52+132*idx
        if ((expected[i],WAVE_TYPE) not in members or
            struct.unpack_from('<HB',req,off)!=(idx,36+i) or req[off+8]!=1 or
            struct.unpack_from('<i',req,off+44)[0]!=cents):
            raise ValueError(('Different play request',tag,idx))
    for i,(start,stop) in enumerate(STOPS):
        idx=original+i if i<4 else len(notes)+i
        row=52+132*idx
        if (struct.unpack_from('<H',req,row)[0]!=idx or req[row+8]!=2 or
            req[row+2]!=req[52+132*ids[start][0]+2]):
            raise ValueError(('Different stop request',stop))
        ids[stop]=(idx,1)
    x_table,x_start,x_count=x_requests(run,req,cues,ids)
    if x_table!=members[name+'_x',fs.REQUEST_TYPE][1]:
        raise ValueError('Different normal attack sound requests')
    emit_requests(run,dest,cues,windows,ids,count,x_start,x_count)

def emit_requests(run,dest,cues,windows,ids,count,x_start,x_count):
    import silk_mix
    cues.append((177,45,'ef7',*LIVE['ef7'][:2]))
    cues.sort()
    s.table(run/'db_live.csv','condition cue trigger event first variants',
            [(key,tag,t,e,*ids[tag]) for tag,(t,e,key) in LIVE.items()])
    s.table(run/'db_sound.csv','motion frame cue trigger event first variants',[(*q,*ids[q[2]]) for q in cues])
    s.table(run/'db_air.csv','motion start end cue trigger event release stopTrigger stopEvent',windows)
    with (run/'db_sound.h').open('w') as out:
        print('enum { DB_AUDIO_COUNT=%u,DB_X_COUNT=%u,'%(count,x_count),file=out)
        for name in ('bug30','bug31','bugstop','ef0','ef4','swap','prop91','prop2','prop110','dashstop','fallstop',
                     'ef8','ef9','polishstop','spiralstop','borestop','aiki','confirm',*silk_mix.CUES,*LIVE):
            print('SND_'+name+'='+str(ids[name][0])+',',file=out)
        print('SND_bug16_count='+str(ids['bug16'][1])+',',file=out)
        print('};\nstatic const struct SoundKey sound_keys[]={',file=out)
        for mid,f,tag,_,_ in cues:
            alt=x_start[tag]+1 if mid in X_CUES else 0
            print('{%u,%u,%u,%u,%u},'%(mid,f,*ids[tag],alt),file=out)
        print('};\nstatic const struct AirSound air_sounds[]={',file=out)
        for mid,start,end,tag,*_ in windows:
            print('{%u,%u,%u,SND_%s},'%(mid,start,end,tag),file=out)
        print('};',file=out)
    print('Sound:',len(cues),'cues',len(windows),'air windows',count,'requests',dest.stat().st_size,'bytes')

def camera(run):
    import build_rumble
    data=assets(run)
    names=build_rumble.vibration_list((data/'vibrationlistdata.user.2').read_bytes())
    params=json.loads((run/'params.json').read_text())
    assert params[8]['_PadType']==27
    pads=sorted({int(t[11]) for t in list(csv.reader((run/'hits.csv').open(encoding='utf-8-sig')))[1:]}-{255}|{13,21,27})
    assert pads==[7,10,13,16,17,21,27]
    wave=run/'db_waves.h'
    build_rumble.write_rumble_data(wave,{p:('db_'+str(p),Path(names[p]).stem) for p in pads})
    with wave.open('a') as out:
        print('static const uint32_t *const db_waves[]={'+','.join(f'[{p}]=rumble_db_{p}' for p in pads)+'};',file=out)
    def props(v):
        return {k:dict(val) if val else props(children) for k,val,children in v}
    curves=['Linear','InOutSine','OutSine','InCubic','OutQuad','OutQuart','InQuad']
    fields=['_CameraOfsAdd','_TargetOfsAdd','_FovAdd']
    keys=[];shakes=[]
    for m,k,tree in json.loads((data/'camera.json').read_text()):
        v=props(tree)
        for frame,enabled in v.get('_Enable',{}).items():
            if not enabled:continue
            assert int(frame)==frame
            if 'Vibration' in k:
                p=v['_ParamPosition'];rot=v['_ParamRoll']
                assert p['_IsUse'][frame] and p['_StartTime'][frame]==0 and p['_CurveType'][frame]=='Linear'
                xyz=[p['_Amplitude'][axis][frame] for axis in 'xyz']
                assert rot['_Frequency'][frame]==p['_Frequency'][frame]
                roll=rot['_RollDegree'][frame] if rot['_IsUse'][frame] else 0
                shakes.append((m,int(frame),p['_EndTime'][frame],p['_Frequency'][frame],*xyz,roll))
            elif k.endswith('_Trigger'):
                idx=next(i for i,name in enumerate(fields) if name in v)
                obj=v[fields[idx]]
                xyz=[obj[axis][frame] for axis in 'xyz'] if idx<2 else [obj[frame],0,0]
                ground=v['_CheckGroundCancelLength'][frame] if v['_IsNearGroundCancel'][frame] else 0
                keys.append((m,int(frame),idx,curves.index(v['_CurveType'][frame]),v['_Time'][frame],ground,*xyz))
    keys.sort()
    shakes.sort()
    with (run/'db_lens.h').open('w') as out:
        for stem,rows in [('CameraKey',keys),('PulseKey',shakes)]:
            print('static const struct '+stem+' '+stem.lower()+'s[]={',file=out)
            for q in rows:print('{'+','.join(map(str,q))+'},',file=out)
            print('};',file=out)
    s.table(run/'db_camera.csv','motion frame track curve duration gate x y z',keys)
    s.table(run/'db_pulses.csv','motion frame length Hz x y z angle',shakes)
    print('Camera:',len(keys),'position/aim/FOV',len(shakes),'pulses')
def build(run):
    tracks(run)
    camera(run)
    voices(run)
if __name__=='__main__':
    build(source.checked(sys.argv[1]))
