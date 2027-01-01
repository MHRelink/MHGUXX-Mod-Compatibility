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
        add(move,t,shell,1264,11,joint=38,scale=scale,speed=velocity/2,source='callback')
    add(130,240,34,1262,5,scale=rows[34]['parameters'][0],source='callback')
    # A directed stream extends along the mouth's bearing. Cap every
    # segment at its own lifetime. No continuous damage on old positions.
    for frame in range(112,241,16):
        add(47,frame,16,1263,11,joint=38,speed=27,life=36)
    for move in (55,56):
        for i in range(3):
            add(move,58+6*i,13,1260,i,pos=((1 if move==55 else -1)*(300+220*i),0,180-i*250),
                scale=rows[13]['parameters'][0]*.5)
    # 100-102 are a charge followed by a ring of shards.
    for i in range(4):
        add(100,162+i*16,20,1261,22,pos=(0,0,600+i*440),scale=2.4)
    add(101,68,19,1262,29,scale=rows[19]['parameters'][0])
    # Three markers are emitted in 110. The original positions reside
    # in EMD 111. Their explosion is timed by 111's frame-6 callback.
    tri=params(111)
    assert tuple(round(x) for x in tri[:6])==(0,1100,953,-550,-953,-550)
    first=int(params(110)[0])
    delay=data['clips'][110]-1-first+6+rows[51]['delay']
    for x,z in zip(tri[:6:2],tri[1:6:2]):
        add(110,first,51,1260,0,pos=(x,0,z),delay=delay,scale=4,source='marker')
    add(111,6,51,1262,0,scale=4,source='callback')
    for i in range(8):
        add(120,146+i*26,21,1260,i%3,pos=((i%2*2-1)*320,0,350+i*270),scale=2.2)
    add(121,20,24,1261,2,scale=rows[24]['parameters'][0],source='callback')
    # Three successive crossed ice walls. FZ marker rows 58..64 carry
    # no damage. Their SDT children 25..31 are the seven live capsules.
    a,b=params(125),params(126)
    x,z,k=a[:3]
    for i,(t,dx,dz) in enumerate([(a[4],0,x),(b[4],0,-x),(a[5],-z,0),(b[5],z,0),
                                (a[6],k,-k),(b[6],0,0),(b[7],-k,k)]):
        add(125,int(t),25+i,1264,(0 if i<2 else 2) if i<4 else 9,pos=(dx,0,dz),
            delay=int(a[8+(0 if i<2 else 1 if i<4 else 2)]-t)+(0,20,0,20,0,20,40)[i],
            angle=45 if i>=4 else 0,source='marker')
    add(155,100,43,1262,1,pos=(0,0,-1300),source='callback')
    for clip in (141,142):
        for i in range(5):
            add(clip,186+i*8,41,1260,i%3,pos=((i-2)*400,0,620),scale=4)
    for i in range(4):
        add(150,int(params(151)[4+i]),47,1264,11,pos=(0,0,360+370*i),scale=3.4)
    for i in range(3):
        add(160,66+i*32,23,1261,22,pos=(0,0,-350),scale=2)
    return sorted(out,key=lambda r:(r['clip'],r['frame']))

class IceMeshes(MeshBank):
    silver=False
    tag='em150_00'
    def priority(self,bank,sel,number):
        return number in (62,63,64,65,76,77,134,135,200,201,202,203,204,205)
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

def emit_scene(q,arc,mod,out,data,inputs,cues,shots,rows):
    import math
    assets={(k,n.split('\\')[-1]):fn() for n,k,_,_,fn in q.members(arc)
            if n.startswith('effect\\') and k in (0x58a15856,0x2749c8a8,0x241f5deb)}
    banks={k:Bank(inputs[f'bank-{k}.bin'],local_count=211) for k in range(1260,1265)}
    # Motion-specific callback emitters and simple environmental layers.
    events=[]
    def fx(m,t,j,bank,sel,flags=8,life=0):
        assert 0<=t<data['clips'][m]
        events.append([m,t,j,bank,sel,flags,life,[0,0,0]])
    for m,t,j,bank,sel,life in [
            (32,62,38,1262,23,76),(46,24,38,1263,11,54),(46,76,38,1263,13,34),
            (47,36,38,1263,11,76),(47,112,38,1263,11,134),(48,2,38,1263,11,58),
            (55,42,31,1262,24,42),(56,42,26,1262,32,42),(59,52,37,1262,23,84),
            (60,22,38,1263,13,48),(100,88,24,1264,21,74),(100,88,29,1264,21,74),
            (100,162,38,1264,19,70),(110,66,2,1262,0,64),(111,172,38,1262,23,72),
            (120,44,38,1262,23,106),(130,100,38,1263,11,30),(140,72,37,1262,23,52),
            (141,146,37,1262,24,50),(142,146,37,1262,32,50),(150,62,37,1262,23,64),
            (155,90,17,1262,3,32),(155,206,17,1262,3,40),(160,62,37,1262,23,82),
            (165,84,38,1262,23,70),(68,420,37,1263,13,40)]:
        fx(m,t,j,bank,sel,8,life)
    for t in (66,122,186,246,300):
        fx(120,t,255,1261,23,512,50)
    for i,t in enumerate((88,108,212,232,362,382,402)):
        fx(125,t,255,1261,12,512,70)
        events[-1][-1]=next(s['offset'] for s in shots if s['shell']==25+i)
    needed={(e[3],e[4]) for e in events}|{(s['bank'],s['sel']) for s in shots}
    needed.update((1262,i) for i in (8,9,18))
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
    add('unsigned char','frost_kind[]',[v['freeze'] for v in sorted(rows.values(),key=lambda r:r['row'])])
    add('unsigned','frost_routes[]',[ids[1262,i] for i in (8,9,18)])
    add('Mesh','mesh[]',meshes.records)
    add('Layer','layers[]',layers)
    add('Child','children[]',children or [[0,0,0,0,[0,0,0]]])
    add('Route','routes[]',routes)
    add('Effect','effects[]',[[m,t,j,ids[bank,sel],flags,life,pos] for m,t,j,bank,sel,flags,life,pos in events])
    add('Cue','cues[]',cues)
    fields=('clip','frame','shell','joint','angle','row','life','delay','radius','offset','start','end','velocity')
    add('Shot','shots[]',[[0,*[s[k] for k in fields],ids[s['bank'],s['sel']]] for s in shots])
    add('float','sine[91]',[round(math.sin(math.radians(i)),8) for i in range(91)])
    (out/'events.h').write_text(header)
    print('Ice',len(events),'events,',len(shots),'shells,',len(layers),'layers,',len(meshes.meshes),'meshes')
    return dict(events=events,routes=report,keys=len(keys)//56,sequences=seq,children=linked,
                meshes=list(meshes.meshes),textures=list(meshes.tiles))
