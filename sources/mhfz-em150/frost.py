"""em150 SDT hit volumes, GU ice-shell callbacks and Frontier emitter banks."""
from struct import pack, pack_into, unpack_from
from PIL import Image
from combat import u16,u32,array_c,decode_audio
from effects import Bank,compile_routes
from particle_mesh import MeshBank,untile,SIDE

# Native shell callbacks omitted by the generic converter. Keep the original
# powers, guard flags, element, delay, lifetime and collision primitive. GU
# controls projectile travel, ground sampling, child spawns and hit history.
EXTRA=(13,20,21,23,24,25,26,27,28,29,30,31,32,33,34,35,41,43,51,52,53)

def strikes(q,arc,data,sdt):
    family=next(i for i in range(0,0x1000,28) if u16(sdt,i+2)==150)
    _,species,count,groups,offset,aux,ptr,parameters,n=unpack_from('<4H5I',sdt,family)
    assert (species,count,groups,n)==(150,87,29,84)
    hde,hts=[bytearray(next(fn() for name,k,_,_,fn in q.members(arc) if k==kind))
             for kind in (0x70bb64ba,0x5653c1b0)]
    ids=data['source_rows']
    directions=list(data['directions'])
    assert u32(hde,8)==len(ids)==len(directions) and len(hde)==16+32*len(ids)
    groups=[hts[u32(hts,p+4):u32(hts,p+4)+48*u32(hts,p)] for p in range(16,16+8*u32(hts,8),8)]
    records={}
    for index,i in enumerate([*ids,*EXTRA]):
        raw=sdt[offset+40*i:offset+40*i+40]
        delay,life,power,reaction,_,flags=unpack_from('<6H',raw)
        row=dict(row=index,delay=delay,life=life,power=power,element=raw[15]&254)
        # Only these two source damage flags set the hunter's pending
        # freeze bits. Ice element and the knockback class are independent.
        row['freeze']=(u32(raw,20)>>22)&3
        records[i]=row
        if i in ids:
            at=16+32*index
            assert unpack_from('<3H',hde,at)==(delay,life//2*2,power)
            assert u32(hde,at+12)==row['element'] and hde[at+25]<len(groups)
        else:
            at=u32(sdt,ptr+32*u16(raw,16))
            joint,kind,_,_,_,_,radius,*points=unpack_from('<6H7f',sdt,at)
            assert joint in (121,126,127) and u16(sdt,at+40)==65535
            assert raw[15]==0x81 and power and life>0 and reaction in (1,2,3)
            assert u32(raw,20)&5==0 and raw[12]==0
            group=pack('<HHH2xH2xf3f4x3f4x',65534 if joint==121 else 65535,65535,kind,0,radius,*points)
            if group not in groups:groups.append(group)
            r=bytearray(32)
            pack_into('<3HB',r,0,delay,life,power,min(2,reaction))
            r[8]=16*(flags&6==4)+32*bool(flags&128)
            r[9]=bool(flags&0x600)
            r[11]=raw[14]
            r[12]=128
            r[25]=groups.index(group)
            r[29]=min(raw[33],127)
            r[31]=0 if power<35 else 3 if power<55 else 4 if power<75 else 5 if power<95 else 6
            hde.extend(r)
            directions.append({'hunter':-16384} if flags&256 else {'owner':0} if flags&2 else 'native')
        if i in EXTRA or i in (16,19,22,47,55):
            at=u32(sdt,ptr+32*u16(raw,16))
            joint,kind,_,_,_,_,radius,*points=unpack_from('<6H7f',sdt,at)
            row.update(radius=radius,start=points[:3],end=points[3:] if kind else points[:3])
            row['parameters']=unpack_from('<4f4i',sdt,parameters+32*i)
    assert {i:r['freeze'] for i,r in records.items() if r['freeze']}=={
        16:2,20:1,21:2,23:1,41:2,43:1,55:1,83:2}
    pack_into('<I',hde,8,len(records))
    hts=hts[:16]+bytes(len(groups)*8)
    pack_into('<I',hts,8,len(groups))
    for i,group in enumerate(groups):
        pack_into('<II',hts,16+8*i,len(group)//48,len(hts))
        hts.extend(group)
    return records,directions,{0x70bb64ba:hde,0x5653c1b0:hts}

def patterns(rows,emd,data):
    out=[]
    def add(clip,frame,shell,bank,sel,*,joint=255,pos=(0,0,0),angle=0,delay=None,life=None,
            scale=None,speed=0,source='GU'):
        raw=rows[shell]
        r=raw['radius']*(1 if scale is None else scale)
        assert 0<r<=2048 and raw['power']>0
        out.append(dict(clip=clip,frame=frame,shell=shell,bank=bank,sel=sel,joint=joint,angle=angle,
            offset=pos,radius=r,delay=raw['delay'] if delay is None else delay,life=life or raw['life'],
            start=raw['start'],end=raw['end'],velocity=(0,0,speed),row=raw['row'],source=source))
    base=u32(emd,u32(emd,12)+192*150+176)
    def params(i):return unpack_from('<8f4h',emd,base+40*i)
    # 46/130 launch rates and radii use SDT +20. FZ velocities are per
    # 30 Hz tick, while the GU commands advance in 60 Hz scene samples.
    for move,t,shell in [(46,76,52),(130,128,32)]:
        scale,velocity=rows[shell]['parameters'][:2]
        add(move,t,shell,1263,8,joint=38,scale=scale,speed=velocity/2,source='callback')
    add(130,240,34,1263,3,scale=rows[34]['parameters'][0],source='callback')
    # A directed stream extends along the mouth's bearing. Cap every
    # segment at its own lifetime. No continuous damage on old positions.
    for frame in range(112,241,16):
        add(47,frame,16,1263,11,joint=38,speed=27,life=36)
    for move in (55,56):
        for i in range(3):
            add(move,58+6*i,13,1262,1,pos=((1 if move==55 else -1)*(300+220*i),0,180-i*250),
                scale=rows[13]['parameters'][0]*.5)
    # 100-102 are a charge followed by a ring of shards.
    for i in range(4):
        add(100,162+i*16,20,1261,4,pos=(0,0,600+i*440),scale=2.4)
    add(101,68,19,1264,13,scale=rows[19]['parameters'][0])
    # Three markers are emitted in 110. The original positions reside
    # in EMD 111. Their explosion is timed by 111's frame-6 callback.
    tri=params(111)
    assert tuple(round(x) for x in tri[:6])==(0,1100,953,-550,-953,-550)
    first=int(params(110)[0])
    delay=data['clips'][110]-1-first+6+rows[51]['delay']
    for x,z in zip(tri[:6:2],tri[1:6:2]):
        add(110,first,51,1261,3,pos=(x,0,z),delay=delay,scale=4,source='marker')
    add(111,6,51,1261,5,scale=4,source='callback')
    for i in range(8):
        add(120,146+i*26,21,1261,6,pos=((i%2*2-1)*320,0,350+i*270),scale=2.2)
    add(121,20,24,1261,2,scale=rows[24]['parameters'][0],source='callback')
    # Three successive crossed ice walls. FZ marker rows 58..64 carry
    # no damage. Their SDT children 25..31 are the seven live capsules.
    a,b=params(125),params(126)
    x,z,k=a[:3]
    for i,(t,dx,dz) in enumerate([(a[4],0,x),(b[4],0,-x),(a[5],-z,0),(b[5],z,0),
                                (a[6],k,-k),(b[6],0,0),(b[7],-k,k)]):
        add(125,int(t),25+i,1264,0,pos=(dx,0,dz),
            delay=int(a[8+(0 if i<2 else 1 if i<4 else 2)]-t)+(0,20,0,20,0,20,40)[i],
            angle=45 if i>=4 else 0,source='marker')
    add(155,100,43,1261,13,pos=(0,0,-1300),source='callback')
    for clip in (141,142):
        for i in range(5):
            add(clip,186+i*8,41,1260,i%3,pos=((i-2)*400,0,620),scale=4)
    for i in range(4):
        add(150,int(params(151)[4+i]),47,1264,12,pos=(0,0,360+370*i),scale=3.4)
    for i in range(3):
        add(160,66+i*32,23,1261,22,pos=(0,0,-350),scale=2)
    # These are visual phases relative to the same ground trace. No new
    # attack rows or extra ray casts. Travel contacts have their own clock.
    for shot in out:
        row=shot['shell']
        clip=shot['clip']
        delay=shot['delay']
        phases=shot['phases']=[]
        def phase(t,bank,sel,scale=1,turn=0,limit=0):
            xyz=list(scale) if isinstance(scale,tuple) else [scale]*3
            assert t>=0 and all(0<x<=8 for x in xyz)
            phases.append([t,bank,sel,xyz,turn,limit])
        def start(*args,**kwargs):
            phase(0,shot['bank'],shot['sel'],*args,**kwargs)
        if shot['velocity'][2]:
            if row==52:
                phase(0,1263,12)
                shot['contact']=[1263,9,1]
            elif row==32:
                shot['contact']=[1263,1,rows[33]['parameters'][1]]
            continue
        if 25<=row<=31:
            i=row-25
            # Marker setup 58..64. In GU the last three capsules already
            # carry the diagonal bearing. Apply it once, to both phases.
            turn=90 if i in (2,3) else 0
            start((.85,1,.8) if i>=4 else 1,turn)
            lead=rows[row]['delay'] if i in (0,2,4) else 4
            phase(delay-lead,1264,(5,6,5,6,7,9,8)[i],rows[row]['parameters'][0],turn)
        elif row==19:
            # setup_19 starts the frost ring. update_19 attaches the
            # solid pair and breaks it when the extended timer reaches +18.
            size,_,chips,ripple,extra,lead,remain,_=rows[row]['parameters']
            start(size/3)
            phase(0,1264,24,ripple)
            solid=delay-lead
            finish=delay+shot['life']+extra-remain
            phase(solid,1264,14,limit=finish-solid)
            phase(finish,1264,15,chips)
        elif row in (13,20,34):
            start(rows[row]['parameters'][1])
        elif row==43:
            start(rows[row]['parameters'][:3],90)
        elif row==47:
            # GU has no persistent shell object. Dispose of the pillar
            # with its owning SDT row, leaving the bank's chip spray.
            end=delay+shot['life']
            start(limit=end)
            phase(end,1264,16)
        elif row==41:
            # 56 -> 75 transfers the same three-way model choice. The
            # source EMD changes shell at 230, SDT 56 breaks it near 274.
            # Reuse the five traced GU positions, without new collision.
            start(limit=46)
            variant=shot['sel']
            handoff=params(142)[11]-2-shot['frame']
            finish=268-shot['frame']
            phase(0,1261,9+variant,limit=handoff)
            phase(handoff,1261,29+variant,limit=finish-handoff)
            phase(finish,1261,18+variant)
            phase(finish,1261,21)
            phase(finish,1261,22,.8)
            phase(finish+4,1261,24,.8)
        elif clip==110:
            start(rows[20]['parameters'][2],limit=delay)
        elif clip==111:
            # setup_49 is a visual ring, independent of the row 51 hit.
            phase(int(tri[6])-shot['frame'],1261,5)
        else:
            start()
    return sorted(out,key=lambda r:(r['clip'],r['frame']))

class IceMeshes(MeshBank):
    silver=False
    tag='em150_00'
    def priority(self,bank,sel,number):
        # Prioritize the unbroken surfaces and slab silhouettes. The many
        # individual chips must not force the slabs down to four faces.
        return (number in (3,7,23,24,25,28,36,44,45,48,50,51,52,55,74,75,87,88,99,103,132,133,136)
                or 130<=number<=131 or 168<=number<=174
                or 208<=number<=210 or (bank in (1260,1263) and number in (62,63,64,65)))
    def layer_priority(self,bank,sel,number,animated,wide):
        # Ground plates share the screen with the six rising wall meshes.
        # Keep each plate and each large fractured piece, but simplify these
        # before the silhouettes. The smaller sprays can shed extra copies.
        if 115<=number<=129 or 153<=number<=167:return 1
        if 108<=number<=111 or 146<=number<=149 or 175<=number<=199:return 2
        if number in (32,33,49,90,91,92,94,95,98):return 3
        return super().layer_priority(bank,sel,number,animated,wide)
    def texture(self,name):
        if name not in self.tiles:
            # The top half holds four scrolling local textures. The bottom
            # leaves (0,896)..(128,1024) free for the hit warning sprite.
            layout={'t3':(0,0,72,6,6),'t2':(432,0,96,3,3),
                    't0':(720,0,96,3,2),'t1':(720,192,96,3,2)}
            for n,id in enumerate([32768,32769,32771,32772,32773,32777,32778,32779]):
                layout[f't{id}']=(224*(n%4),440+224*(n//4),112,2,2)
            x,y,sz,w,h=layout[name]
            im=untile(self.assets[0x241f5deb,name])
            im=im.resize((sz,sz),Image.Resampling.LANCZOS)
            curve=[round(255*((i/255+.055)/1.055)**2.4) if i>10 else round(i/12.92) for i in range(256)]
            im=im.point(curve*3+list(range(256)))
            assert x+sz*w<=SIDE and y+sz*h<=896
            for i in range(w):
                for j in range(h):self.atlas.paste(im,(x+i*sz,y+j*sz))
            self.tiles[name]=(x,y,sz,w*sz,h*sz)
        return self.tiles[name]

def emit_sound(q,arc,mod,out,data,ids):
    active={i:ev for i,ev in data['audio'].items() if i in ids}
    cues=[[i,t,c] for i,ev in active.items() for t,c,j in ev]
    assert all(t<data['clips'][i] for i,t,c in cues)
    pages,sounds,audit=decode_audio(q,arc,{c for i,t,c in cues})
    assert len(pages)==2 and max(map(len,pages))<=8*1024*1024
    header=f'#define SAMPLE_COUNT {max(map(len,pages))//2}\n'
    header+='static const unsigned sounds[][5]='+array_c(sounds)+';\n'
    header+='static const unsigned pages[]='+array_c([len(p)//2 for p in pages])+';\n'
    for i,p in enumerate(pages):q.emit(mod,f'em150_{i}.pcm',p)
    (out/'voice.h').write_text(header)
    return cues,audit

def emit_scene(q,arc,mod,out,data,inputs,cues,shots,rows,emd,sdt):
    base=u32(emd,u32(emd,12)+192*150+176)
    def params(i):return unpack_from('<8f4h',emd,base+40*i)
    family=next(i for i in range(0,0x1000,28) if u16(sdt,i+2)==150)
    parameters=u32(sdt,family+20)
    def shell(i):return unpack_from('<4f4i',sdt,parameters+32*i)
    import math
    assets={(k,n.split('\\')[-1]):fn() for n,k,_,_,fn in q.members(arc)
            if n.startswith('effect\\') and k in (0x58a15856,0x2749c8a8,0x241f5deb)}
    banks={k:Bank(inputs[f'bank-{k}.bin'],local_count=211) for k in range(1260,1265)}
    # Motion-specific callback emitters and simple environmental layers.
    events=[]
    def fx(m,t,j,bank,sel,flags=8,life=0,scale=1):
        assert 0<=t<data['clips'][m]
        events.append([m,t,j,bank,sel,flags,life,[0,0,0],scale])
    for m,t,j,bank,sel,life in [
            (32,62,38,1262,23,76),(46,24,38,1263,11,54),(46,76,38,1263,13,34),
            (47,36,38,1263,11,76),(47,112,38,1263,11,134),(48,2,38,1263,11,58),
            (55,42,31,1262,24,42),(56,42,26,1262,32,42),(59,52,37,1262,23,84),
            (60,22,38,1263,13,48),(110,66,2,1262,0,64),(111,172,38,1262,23,72),
            (120,44,38,1262,23,106),(130,100,38,1263,11,30),(140,72,37,1262,23,52),
            (141,146,37,1262,24,50),(142,146,37,1262,32,50),(150,62,37,1262,23,64),
            (155,90,17,1262,3,32),(155,206,17,1262,3,40),(160,62,37,1262,23,82),
            (165,84,38,1262,4,100),(68,420,37,1263,13,40)]:
        fx(m,t,j,bank,sel,8,life)
    # 46 queues five copies of SDT 74 on joint 37. The size is driven
    # by the move sample, not by the age of each individual copy.
    charge=shell(74)
    mouth=params(46)
    for i in range(mouth[11]):
        fx(46,int(mouth[0])+mouth[10]*i,37,1263,10,8|256,50)
        events[-1][7]=[0,0,30]
    # 100 applies SDT 80 to the two distal wing joints. 1264:21 repeats
    # on both the distal and proximal joints until frame 162. The two
    # releases (19) take a ground snapshot at joints 26 and 31.
    wing=params(101)
    for joint in (25,30):
        fx(100,int(wing[4]),joint,1264,20,8|1024,data['clips'][100]-int(wing[4]))
        for first,last,step,j in ((wing[5],wing[6],wing[7],joint),
                                  (wing[8],wing[9],wing[10],joint-1)):
            for t in range(int(first),int(last),int(step)):
                fx(100,t,j,1264,21,0)
        fx(100,int(params(100)[2]),joint+1,1264,19,512,70)
    for t in (66,122,186,246,300):
        fx(120,t,255,1261,23,512,50)
    # Camera-independent callbacks which do not create GU damage volumes.
    # FZ 49 and 50 change to 21 and 22, while the three 48s change to 20.
    lift,land=params(110),params(111)
    for t,bank,sel,scale in [(land[9],1261,6,1),(lift[5],1261,7,1),
                            (lift[1],1260,3,lift[3]),(land[10],1261,8,1)]:
        fx(111,int(t),255,bank,sel,512,scale=scale)
    # The breath haze helper emits 1262:16 at .1 scale every 30 PC ticks.
    for m,start,end in [(59,params(59)[9],data['clips'][59]),(100,params(100)[8],data['clips'][100]),
                        (111,params(112)[8],params(112)[9]),(120,params(120)[9],params(120)[10])]:
        for t in range(start,end,2*params(6)[8]):
            fx(m,t,255,1262,16,0,scale=.1)
    # The original 101 callback reads a separate action clock. Preserve
    # the four pairs per EMD row, their 46-sample spacing and their order.
    # Align the first wave with the GU centre marker, not a later clip.
    patch=[]
    for i in range(1,5):
        row=params(i)
        for j,t in enumerate(row[8:]):
            if t>=0:patch.append([t,row[2*j],row[2*j+1]])
    patch.sort()
    core=next(i for i,s in enumerate(shots) if s['shell']==19)
    shift=patch[0][0]-shots[core]['frame']
    for r in patch:r[0]-=shift
    assert len(patch)==12 and patch[-1][0]<data['clips'][101]
    # setup_54 summons four falling blocks. The target may replace the
    # first EMD corner. setup_35 launches eight independent radial shards.
    fall=params(59)
    corners=[[x,0,z] for x,z in zip(params(60)[:8:2],params(60)[1:8:2])]
    drop=shell(54)
    fan=params(130)
    assert fall[4]>0 and drop[1]<0 and shell(52)[4]>0 and rows[35]['parameters'][1]>0
    # 10ec5b40 creates persistent, harmless SDT 11 markers. Motion 150
    # uses up to five points, filling unused hunter slots from EMD 153.
    # 160/161 read triples (x,z,time) and skip negative sample times.
    seed=shell(11)
    seed_life=u16(sdt,u32(sdt,family+8)+11*40+2)
    seed_sites=[[x,0,z] for x,z in zip(params(153)[:10:2],params(153)[1:10:2])]
    seed_trail=[]
    for i in (20,21,22):
        r=params(i)
        for start in (0,4,8):
            x,z,t=r[start:start+3]
            if t>=0:seed_trail.append([161 if i==22 else 160,t,x,z])
    assert len(seed_sites)==5 and len(seed_trail)==3 and seed[4]>0 and seed_life>0
    # The projectile and its contact are independent routes. Trace once
    # and retain the origin through all delayed ground phases.
    needed={(e[3],e[4]) for e in events}|{(s['bank'],s['sel']) for s in shots}
    for s in shots:
        needed.update((bank,sel) for t,bank,sel,*_ in s['phases'])
        if 'contact' in s:needed.add(tuple(s['contact'][:2]))
    needed.update((1262,i) for i in (8,9,18,20))
    special={'SEED':(1262,0),'BLOOM':(1262,1),'BLOCK':(1262,6),'BREAK':(1262,29),'VAPOR':(1262,30),
             'CHILL':(1262,19),'PLUME':(1262,35),'MIST':(1262,34),
             'DUST':(1262,33),'FOG':(1262,22),'TRAIL':(1263,14),
             'MARK':(1263,2),'IMPACT':(1262,1),'TRIPLET':(1261,4)}
    needed.update((1263,i) for i in range(4,8))
    needed.update(special.values())
    meshes=IceMeshes(assets)
    ids,report,linked,seq,layers,children,routes,keys,drifts=compile_routes(banks,needed,meshes)
    payload=keys+drifts+meshes.vertices+meshes.indices
    assert len(payload)<8*1024*1024
    q.emit(mod,'frost.rgba',meshes.atlas.tobytes())
    q.emit(mod,'frost.bin',payload)
    center,=[s for s in shots if s['clip']==111 and s['shell']==51]
    header=(f"#define LANDING_HIT {center['frame']+center['delay']}\n"
            f'#define KEYS {len(keys)//56}\n#define DRIFTS {len(drifts)//36}\n'
            f'#define VERTS {len(meshes.vertices)//24}\n#define INDICES {len(meshes.indices)//2}\n'
            f'#define ATLAS_SIDE {SIDE}\n#define LODS 7\n')
    def add(typ,name,values):
        nonlocal header
        header+='static const '+typ+' '+name+'='+array_c(values)+';\n'
    for name,pair in special.items():
        header+=f'#define ICE_{name} {ids[pair]}\n'
    header+=(f'#define ICE_PATCH {core}\n#define ICE_FALL {fall[8]}\n#define ICE_RELEASE {drop[4]}\n'
             f'#define ICE_HEIGHT {fall[4]}\n#define ICE_RANGE {fall[5]}\n#define ICE_SPEED {-drop[1]}\n'
             f'#define ICE_MIST_TIME {drop[5]}\n#define ICE_TRAIL_STEP {shell(52)[4]}\n'
             f'#define ICE_FAN {fan[10]}\n#define ICE_FAN_Y {fan[1]}\n#define ICE_FAN_Z {fan[2]}\n'
             f'#define ICE_FAN_SPEED {shell(35)[1]/2}\n#define ICE_FAN_LIFE {rows[35]["life"]}\n'
             f'#define ICE_MARK_END {fan[11]}\n#define ICE_TRIPLET_TIME {land[8]}\n'
             f'#define ICE_TRIPLET_SCALE {shell(20)[1]:.8f}f\n')
    header+=(f'#define ICE_PLANT {params(150)[0]}\n#define ICE_REACH {params(150)[5]}\n'
             f'#define ICE_SEED_LIFE {seed_life}\n#define ICE_SEED_PERIOD {seed[4]*2}\n'
             f'#define ICE_SEED_SIZE {seed[0]}\n#define ICE_BLOOM_TIME {seed[1]}\n'
             f'#define ICE_BLOOM_SIZE {shell(13)[1]}\n')
    header+=(f'#define ICE_SWELL_FROM {charge[4]}\n#define ICE_SWELL_TO {charge[5]}\n'
             f'#define ICE_SWELL_SIZE {charge[0]:.8f}f\n')
    add('unsigned char','ice_haze[]',[int(n in (32,33,49)) for n in meshes.meshes])
    add('float','ice_sites[][3]',seed_sites)
    add('float','ice_trail[][4]',seed_trail)
    add('float','ice_corners[][3]',corners)
    add('float','ice_patches[][3]',patch)
    add('unsigned char','frost_kind[]',[v['freeze'] for v in sorted(rows.values(),key=lambda r:r['row'])])
    add('unsigned','frost_routes[]',[ids[1262,i] for i in (8,9,18,20)])
    add('Mesh','mesh[]',meshes.records)
    add('Layer','layers[]',layers)
    add('Child','children[]',children or [[0,0,0,0,[0,0,0]]])
    add('Route','routes[]',routes)
    add('Effect','effects[]',[[m,t,j,ids[bank,sel],flags,life,pos] for m,t,j,bank,sel,flags,life,pos,_ in events])
    add('float','event_scale[]',[e[-1] for e in events])
    add('unsigned','ice_fan[]',[ids[1263,i] for i in range(4,8)])
    add('Cue','cues[]',cues)
    fields=('clip','frame','shell','joint','angle','row','life','delay','radius','offset','start','end','velocity')
    add('Shot','shots[]',[[0,*[s[k] for k in fields],ids[s['bank'],s['sel']]] for s in shots])
    spans,stages=[],[]
    for shot in shots:
        contact=shot.get('contact')
        spans.append([len(stages),len(shot['phases']),ids[tuple(contact[:2])] if contact else 0,
                      contact[2] if contact else 1])
        stages.extend([t,ids[bank,sel],scale,angle,limit] for t,bank,sel,scale,angle,limit in shot['phases'])
    add('IceSpan','ice_spans[]',spans)
    add('IceStage','ice_stages[]',stages)
    add('float','sine[91]',[round(math.sin(math.radians(i)),8) for i in range(91)])
    (out/'events.h').write_text(header)
    print('Ice',len(events),'events,',len(shots),'shells,',len(layers),'layers,',len(meshes.meshes),'meshes')
    return dict(events=events,patches=patch,corners=corners,sites=seed_sites,trail=seed_trail,routes=report,keys=len(keys)//56,sequences=seq,children=linked,
                meshes=list(meshes.meshes),textures=list(meshes.tiles))
