"""Prepare the local Switch 16.0.1 Dual Blades effect bank for Recomp.

Only the requested EFX groups and their visual dependencies are emitted.
The raw data stays in the isolated workspace. No game installation is edited.
"""
from pathlib import Path
import csv, math, struct, sys, json
import numpy as np
from PIL import Image, ImageFilter
import source
from sunbreak_fx import load, read_dump, DUMP, crop
from sunbreak_fx.textures import astc_decoder, unpack_effect_texture

# EPV provider, resource, group. The two blades share a resource but
# have distinct child IDs 20 and 21, two frames apart.
RANGES={
    '0-0':'RISE', '0-11':'SKID', '0-20':'STEP', '0-50':'TOUCH',
    '50-0':'START', '50-1':'HIT', '50-2':'DRILL', '50-3':'FINISH',
    '50-4':'LAND', '50-5':'DASH', '50-6':'KICK', '50-10':'SHARP',
    '50-11':'LEFT', '50-12':'RIGHT', '50-500':'FERAL',
}
GROUPS={
    'ON':(0,'発動'), 'OFF':(0,'解除'), 'AURA':(1,''), 'FERAL':(2,''), 'ELECTRIC':(10,''),
    'SHARP':(4,''), 'LEFT':(5,'Shine'), 'RIGHT':(5,'Shine'), 'BUFF':(5,'バフ効果中'),
    'START':(6,'START'), 'DASH':(6,'START_AFTER'), 'HIT':(6,'HIT'), 'DRILL':(6,'HITLOOP'),
    'FINISH':(6,'FINISH'), 'LAND':(6,'LAND'), 'KICK':(7,'01_soil'),
    'RISE':('01_0000','Lv.1&&&01_soil'), 'STEP':('01_0100','01_soil'),
    'SKID':('01_0101','Lv.2&&&01_soil'), 'TOUCH':('01_0001','01_soil'),
    'WIRE':('00_9192',''), 'KNOT':('00_9102',''), 'TRAIL':('00_9110',''),
    'COIL':('00_9120',''), 'SEND':('00_9130',''), 'BLAST':('00_9140',''), 'GLINT':('00_9900',''),
    'RETURN':('00_9150',''), 'CUT':('00_0000','101:Slash_S_Op'), 'STRIKE':('00_0000','100:Slash_L_Op'),
    # Shell 000 attaches the knot. 001 is the finisher, 002 the extra hit.
    'PIN':('00_9170',''), 'PIERCE':('00_9180',''), 'DETONATE':('00_9181',''),
    'POLISH':('00_9020',''), 'ANCHOR':('00_9100',''), 'FORK':('00_9101',''),
    'AIKI':('00_0502',''),
}
def path(k):
    file=('pl/efd_d-bld/efd_0004_d-bld_01_%04d'%k if isinstance(k,int) else 'cm/efd_0004_cm_'+k)
    return 'vfx/editor/efd_'+file+'.efx.2818730'

def f(x):
    if isinstance(x,(list,tuple,np.ndarray)):return '{'+','.join(f(v)for v in x)+'}'
    if isinstance(x,(int,np.integer)):return str(x)
    if isinstance(x,str):return x
    if not math.isfinite(x):raise ValueError('non-finite parameter')
    return format(x,'.8g')+('f' if any(v in format(x,'.8g')for v in '.e')else '')
def named(**fields):
    return '{'+','.join('.'+k+'='+f(v) for k,v in fields.items())+'}'

def timeline(run):
    data=run/'fx_raw/effects.json'
    if not data.exists():
        import signals
        signals.tracks(run)
    rows=[]
    for mid,props in json.loads(data.read_bytes()):
        d={k:(v,children) for k,v,children in props}
        keys=d['EffectId'][0]
        if not keys:continue
        start,key=keys[0]
        if key not in RANGES or len(keys)>2 or keys[-1][1]!=key:raise ValueError((mid,keys))
        def vec(n,zero):
            fields={axis:kv[0][1] for axis,kv,_ in d.get(n,([],[]))[1] if kv}
            return tuple(fields.get(j,zero) for j in 'xyz')
        offset=vec('Offset',0)
        pitch,yaw,roll=vec('Rotation',0)
        scale=vec('Scale',1)
        if pitch or roll or start!=int(start):raise ValueError((mid,key,pitch,roll))
        rows.append((mid,int(start),int(keys[-1][0]-start),RANGES[key],offset,math.radians(yaw),scale,key))
    rows.sort()
    if {q[3]for q in rows}!=set(RANGES.values()):raise ValueError('missing VFXRangeTrack')
    with (run/'db_fx_keys.h').open('w') as out:
        print('static const struct DbFxKey fx_keys[]={',file=out)
        for mid,start,span,tag,offset,angle,scale,_ in rows:
            print(f([mid,start,span,'FX_'+tag,offset,angle,scale])+',',file=out)
        print('};',file=out)
    source.s.table(run/'db_fx_keys.csv','motion frame span name x y z angle sx sy sz epv',
                   [(m,t,d,g,*p,a,*s,k)for m,t,d,g,p,a,s,k in rows])
    return len(rows)

def texture(data,decoder):
    # Two Switch 16.0.1 sheets use BCn in a Tegra block-linear layout
    # (including the 04_0040 sharpening fragments). GOB columns are 16 B.
    magic,version,w,h,depth,_,fmt,layout=struct.unpack_from('<4sI4HII',data)
    if fmt not in (72,99):return unpack_effect_texture(data,decoder)
    if (magic,version,depth,layout)!=(b'TEX\0',28,1,1) or not 0<w<=4096 or not 0<h<=4096:
        raise ValueError('unsupported BC texture')
    pos,stored,padded=struct.unpack_from('<QII',data,40)
    if not 0<stored<=padded<=32*1024*1024 or pos+stored>len(data):raise ValueError('BC mip size')
    width=((w+3)//4)*(8 if fmt==72 else 16)
    height=(h+3)//4
    y,x=np.indices((height,(width+15)//16))
    gx,gy=1<<data[33],1<<(data[32]&15)
    sx=4*gx
    region=(y//(8*gy))*((x.shape[1]+sx-1)//sx)+x//sx
    gob=region*gx*gy+(x//4%gx)*gy+y//8%gy
    inside=((x&2)<<3)|((y&6)<<1)|((x&1)<<1)|(y&1)
    ix=(gob*32+inside)*16
    if ix.max()+16>padded:raise ValueError('BC block outside mip')
    buf=np.frombuffer(data[pos:pos+stored].ljust(padded,b'\0'),np.uint8)
    linear=buf[ix[...,None]+np.arange(16)].reshape(height,-1)[:,:width].tobytes()
    return Image.frombytes('RGBA',(w,h),linear,'bcn',(1,'BC1') if fmt==72 else (7,'BC7'))

def rgba(luma,rgb=1.):
    out=np.ones((*luma.shape,4),np.float32)
    out[:,:,:3]*=rgb
    out[:,:,3]=luma
    return Image.fromarray(np.rint(np.clip(out,0,1)*255).astype(np.uint8))

def feather(a,r):
    plane=Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8))
    return np.asarray(plane.filter(ImageFilter.GaussianBlur(r)),np.float32)/255

def material(tag,src,cutout=False):
    channels=np.asarray(src,np.float32)/255
    a=channels[:,:,3]
    if cutout:
        # 9180/81 use Billboard3DCutout. The packed spark cells have a
        # nonzero grey floor, so blending the raw alpha reveals the quad.
        # Feather that threshold in the atlas, including the outer texels.
        y,x=np.ogrid[:src.height,:src.width]
        border=np.minimum(np.minimum(x,src.width-1-x),np.minimum(y,src.height-1-y))
        edge=np.clip((border-1)/9.,0,1)
        core=np.clip((a-.24)/.57,0,1)
        heat=np.clip(channels[:,:,:3].max(axis=2)*3.1,0,1)
        return rgba(core*(.28+.72*heat)*edge*edge*(3-2*edge))
    if tag=='07_0101':
        # Preserve the source's forks. The bright inner red and the wide
        # low-energy glow would otherwise clip to the same SDR texel.
        core=a**.74
        inner=feather(core,1.35)
        outer=feather(core,4.5)
        value=1.36*core+inner*.82+outer*.76
        hot=np.clip((core-.24)*1.24,0,1)
        return rgba(value,np.stack([np.ones_like(a),.07+.59*hot,.035+.41*hot],axis=2))
    if tag=='04_0040':return rgba(a**.75+.65*feather(a,2))
    if tag=='06_0051':return rgba(np.clip((a-.05)/.47,0,1)**1.42)
    if tag in ('06_0052','06_0061','06_0053'):
        return rgba(a**.75+feather(a,1)*.45)
    if tag.startswith('01_'):
        return rgba(a**.82,.42+.58*channels[:,:,:3])
    if tag.startswith('02_'):
        return rgba(a,.64+.36*channels[:,:,:3])
    if tag=='03_0101':
        # Grinding sparks use AlphaCorrection.LowPass=.4. Keep the
        # disconnected grains rather than lighting up the entire sheet.
        return rgba(np.clip((a-.4)/.6,0,1)**.8)
    if tag=='05_0002':
        # Mesh 0003 uses a clipped, opaque flame. Below the threshold,
        # leave gaps in the folds so the armour stays visible.
        cut=np.clip((a-.49)/.45,0,1)
        return rgba(cut*cut*(3-2*cut),np.stack([np.ones_like(a),cut,cut**2],axis=2))
    if tag=='05_0006':return rgba(np.minimum(1,1.33*a+.21*channels[:,:,0]))
    if tag in ('10_2001','10_2002','10_2000'):
        return rgba(np.minimum(1,a**.73+feather(a,max(1,src.width*.052))*.8))
    return rgba(a**.84)

class Atlas:
    def __init__(self,scene,decoder):
        self.files=scene.blobs
        self.seqs=scene.sequences
        self.decoder=decoder
        self.images={}
        self.maps={}
        self.tiles=[]
        self.lenses={}
    def read(self,p):
        if p not in self.images:self.images[p]=texture(self.files[p],self.decoder)
        return self.images[p]
    def mask(self,path,img,frame=0,cutout=False):
        key=(path,frame,cutout)
        if key in self.maps:return self.maps[key]
        tag=path.split('0004_cm_')[-1][:7]
        if tag in ('05_0052','05_0055'):
            self.lenses[tag]=img.resize((256,256),Image.Resampling.BILINEAR)
            return -1
        if tag in ('10_2000','10_2001','10_2002') and img.width>96:
            # Trim only fully transparent columns of the silk cross section.
            box=img.getchannel('A').getbbox()
            if box:img=img.crop((max(0,box[0]-4),0,min(img.width,box[2]+4),img.height))
        dst=material(tag,img,cutout)
        size=64 if tag=='02_0114' else 96 if tag in ('01_0100','01_0112','02_1100','03_0101','01_0108','02_0107') else 256
        dst.thumbnail((size,size),Image.Resampling.LANCZOS)
        i=len(self.tiles)
        self.tiles.append((path,frame,dst))
        self.maps[key]=i
        return i
    def source(self,a):
        if 'UVSequence' in a:
            uv=a['UVSequence']
            p=uv['UVSPath'].lower()+'.7'
            start,n=uv['PatternNo']
            seq=self.seqs[p]
            if uv['SequenceNo']!=[0,1]:raise ValueError(p)
            pats=seq.sequences[0].patterns
            # The wire impact names [2,3] on a four-cell spark sheet.
            # Keep the two authored cells; never sample an adjacent tile.
            cutout=p.endswith('01_0108.uvs.7') and (start,n,len(pats))==(2,3,4)
            if cutout:
                if not a['EffectShader']['shaderPath'].endswith('Billboard3DCutout.vsdf'):
                    raise ValueError(('wire spark shader',p))
                n=2
            if not 0<=start<start+n<=len(pats):raise ValueError((p,start,n,len(pats)))
            cells=[]
            for j in range(start,start+n):
                pat=pats[j]
                tex=seq.textures[pat.texture_index].path.lower()+'.28'
                cells.append(self.mask(p,crop(self.read(tex),pat),j,cutout))
            if cells[0]==-1:return 0,0,0
            if cells!=list(range(cells[0],cells[0]+n)):
                raise ValueError(('noncontiguous UV frames',p,cells))
            return cells[0],n,uv['PlaySpeed'][0]
        if 'TypeMesh' in a:
            p=a['TypeMesh']['texPaths'][0].lower()+'.28'
            return self.mask(p,self.read(p)),1,0
        raise ValueError('unknown layer')
    def tile(self,short):
        return next(i for i,(p,j,img)in enumerate(self.tiles)if short in p and not j)
    def emit(self,run,out):
        width=1536
        order=sorted(range(len(self.tiles)),key=lambda i:-self.tiles[i][2].height)
        x=y=line=0
        offsets=[None]*len(order)
        for i in order:
            im=self.tiles[i][2]
            if x+im.width+4>width:x=0;y+=line;line=0
            offsets[i]=(x+2,y+2)
            line=max(line,im.height+4)
            x+=im.width+4
        height=(y+line+15)&~15
        if not 0<height<=2048 or 4*width*height+20>8*1024*1024:raise ValueError(('atlas size',width,height))
        atlas=Image.new('RGBA',(width,height))
        rows=[]
        print('#define DB_ATLAS_W',width,'\n#define DB_ATLAS_H',height,file=out)
        print('static const ReTile fx_tiles[]={',file=out)
        for i,((p,frame,img),(x,y)) in enumerate(zip(self.tiles,offsets,strict=True)):
            atlas.paste(img,(x,y))
            print(f([(x+.5)/width,(y+.5)/height,(img.width-1)/width,(img.height-1)/height,'NULL',0,1])+',',file=out)
            rows.append([i,p,frame,x,y,img.width,img.height])
        print('};',file=out)
        for short in ['04_0001','04_0004','04_0051','04_0052','04_0063','10_2000','10_2001','10_2002','07_0101']:
            print('#define TILE_'+short+' (fx_tiles+%d)'%self.tile(short),file=out)
        source.s.table(run/'db_uv.csv','id path pattern x y w h',rows)
        # Crop geometry only. UVs here map texel centres, not texel edges.
        # Keep three clear samples for filtering, including very faint texels.
        # The strand renderer uses only the symmetric part of the U margins.
        bounds=[]
        for i,(_,_,img) in enumerate(self.tiles):
            w,h=img.size
            l,t,r,b=img.getchannel('A').getbbox() or (0,0,w,h)
            bounds.append([max(0,k-3)/max(1,n-1) for k,n in ((l,w),(t,h),(w-r,w),(h-b,h))])
        print('static const float fx_clear_border[][4]='+f(bounds)+';',file=out)
        # V17 grants 8 MiB per asset. The shader slot takes a copy at first use.
        with (run/'db_effects.rgba').open('wb')as dest:
            dest.write(struct.pack('<4s4I',b'DBX1',width,height,len(rows),0x60001))
            dest.write(atlas.tobytes())
        for tag,img in self.lenses.items():img.save(run/('warp_'+tag+'.png'))
        if set(self.lenses)!={'05_0052','05_0055'}:raise ValueError('missing distortion maps')
        print('Dual Blades EFX atlas',width,height,len(rows),'cells')

def components(faces,count):
    edges=[set() for _ in range(count)]
    for t in faces:
        for i in t:edges[i].update(t)
    todo=set(range(count))
    while todo:
        q=[min(todo)];todo.remove(q[0])
        for j in q:
            for i in sorted(edges[j]&todo):q.append(i);todo.remove(i)
        yield np.array(q)

def mesh_data(model,key):
    pos=np.array(model.positions).reshape(-1,3)
    uv=np.array(model.uv0).reshape(-1,2)
    tint=np.array(model.colors).reshape(-1,4)
    tri=np.array(model.faces).reshape(-1,3)
    if len(uv)!=len(pos) or len(pos)!=len(tint) or tri.min()<0 or tri.max()>=len(pos):
        raise ValueError(key)
    # Keep every section across a source ribbon, including its transparent
    # edges and bright centre. Traverse each disconnected strip separately.
    if key in ('1104','1105','1111','1114','1205','1302','1303','1305','1306','2012'):
        faces=[]
        strips=[]
        for c in components(tri,len(pos)):
            u,v=map(np.unique,uv[c].T)
            knot=key in ('1302','1303','1305','1306')
            # Knots may split one vertex at the UV seam. Both rails
            # must still have a sample at every longitudinal position.
            if len(u)*len(v)!=len(c) and (not knot or len(u)!=2 or
                any(not np.array_equal(np.unique(uv[c[uv[c,0]==a],1]),v)for a in u)):
                raise ValueError((key,'unexpected UV topology'))
            ix=np.empty((len(u),len(v)),np.int32)
            ix[np.searchsorted(u,uv[c,0]),np.searchsorted(v,uv[c,1])]=c
            if knot:
                step=4 if len(v)>=24 else 2
                ix=ix[:,np.unique(np.r_[0:len(v):step,len(v)-1])]
            elif key=='2012':
                ix=ix[::2,::2]
            elif key=='1205':
                ix=ix[::4,:]
            elif key=='1114':
                ix=ix[:,::2]
            else:
                ix=ix[:,::3 if len(v)==25 else 4]
            strips.append((ix.shape[0]-1)*(ix.shape[1]-1)*6)
            for i in range(ix.shape[0]-1):
                for j in range(ix.shape[1]-1):
                    a,b,c0,d=ix[i:i+2,j:j+2].ravel()
                    faces.extend(((a,b,c0),(b,d,c0)))
        # During a drill with an attached kunai, render a subset of
        # these full, independent turns. Never cut through a triangle fan.
        turns={'1104':4,'1105':4,'1111':6,'1114':4}
        if key in turns and (len(strips)!=turns[key] or len(set(strips))!=1):
            raise ValueError(('uneven wind strips',key,strips))
        tri=np.array(faces)
    keep,rev=np.unique(tri.ravel(),return_inverse=True)
    rows=[]
    for i in keep:
        p,t,c=pos[i],uv[i],tint[i]
        rows.append([p,t,int(c[3]),int(c[0])])
    if len(rows)>512 or len(rev)>2400:raise ValueError(('mesh budget',key))
    return rows,rev

def put_meshes(out,meshes):
    for ident,(rows,indices) in meshes.items():
        print('static const struct FxVertex vertices_'+ident+'[]={',file=out)
        for row in rows:print(f(row)+',',file=out)
        print('};',file=out)
        print('static const uint16_t indices_'+ident+'[]='+f(indices)+';',file=out)
    print('static const struct FxMesh fx_meshes[]={',file=out)
    for ident,(rows,indices) in meshes.items():
        print(f(['vertices_'+ident,'indices_'+ident,len(rows),len(indices),int(ident)])+',',file=out)
    print('};',file=out)

def record(scene,i,atlas,meshes):
    name,a=list(scene.layers())[i]
    if 'Spawn' not in a or 'TypeNoDraw'in a:return None
    path=next(k for k in a if k.startswith('Type'))
    kind={'TypeBillboard3D':'CARD','TypeNodeBillboard':'NODE','TypeMesh':'MESH','TypeRibbonChain':'CHAIN',
            'TypeRibbonFollow':'FOLLOW','TypeStrainRibbon':'STRAIN','TypeRibbonLightweight':'RIBBON',
            'TypeGpuBillboard':'POINTS','TypeRibbonLength':'LENGTH'}[path]
    b=a[path]
    tx,n,rate=atlas.source(a)
    slot=0
    t=a['Transform3D']
    local=a.get('ParentOptions',{}).get('ParticleUseLocal',0)
    scalar=[1,0];size=[1,1,1]
    v=a.get('Velocity3D',{})
    spin=a.get('RotateAnim',{})
    scale=a.get('ScaleAnim',{})
    shape=a.get('EmitterShape3D',{})
    life=a['Life'];spawn=a['Spawn']
    def axes(d,key,default=0):
        return [d.get(key+axis,[default,0])[0] for axis in 'XYZ']
    def ranges(d,key):
        return [d.get(key+axis,[0,0])[1] for axis in 'XYZ']
    angles=t['LocalRotation'].copy()
    turn=axes(spin,'RotationAdd')
    count=spawn['SpawnNum'][0]
    color=b.get('Color',b.get('color0',b.get('color1',0xffffffff)))
    strength=b.get('ColorRate',1)
    card_angle=spread=0
    node=[]
    if kind=='MESH':
        key=b['MeshPath'].split('_')[-1][:-5]
        if key not in meshes:meshes[key]=mesh_data(scene.mesh(a),key)
        slot=list(meshes).index(key)
        angles=[a+b for a,b in zip(angles,axes(b,'Rotation'))]
        spread=b['RotationY'][1]
        size=axes(b,'Scale',1)
        scalar=b['ScaleMultiplier']
    elif kind=='CARD':
        # EFX.2818730 has no field between alpha and rotation. The editor
        # names after +24 are shifted one float in this REasy revision.
        card_angle=b['EdgeBlendRange']
        spread=b['Rotation'][0]
        scalar=[b['Rotation'][1],b['SizeScalar'][0]]
        size=[b['SizeScalar'][1],b['SizeX'][1],1]
        turn[2]=turn[0]
    elif kind=='NODE':
        node=[b['Area%dPosition'%x] for x in range(4)]+[b['Area%dSize'%x]for x in range(4)]
        count=b['MaxParticles']
        color=b['Area0Color']
        scalar=b['ParticleSize']
        rate=b['Speed'][0]
        strength=max(1,b['Area0BlendParam'][0])
        if b['Stretch']:size[1]=1+b['StretchSize'][0]
    elif kind=='POINTS':scalar=[.044,.01]
    elif kind=='LENGTH':
        size=[b['Length'][0],b['Width'][1],1]
        scalar=[b['SizeScalar'][1],b['SizeScalar'][0]]
    if 'Distortion' in a:kind='WARP'
    div=spawn['IntervalFrame'][0];loops=spawn['LoopNum'][0]
    if count>128:raise ValueError(('particles',count))
    fields=dict(geom='G_'+kind,index=i,tile=tx,frames=n,mesh=slot,local=local,
                delay=spawn['EmitterDelayFrame'][0],gap=div,loops=loops,cap=spawn['MaxParticles'],count=max(1,count),
                rise=life['AppearFrame'][0],hold=life['KeepFrame'][0],fade=life['VanishFrame'][0],rate=rate,
                color=hex(color)+'u',power=strength,flags=a.get('UVSequence',{}).get('Flags',0),
                pos=t['LocalPosition'],rot=angles,spin=turn,roll=card_angle,variation=spread,
                scale=scalar,size=size,at=a.get('ScaleAnimDelayFrame',{}).get('frameDelay',0),
                grow=scale.get('SizeScalarAdd',[0])[0],coef=scale.get('SizeScalarCoef',[1])[0],
                growXY=[scale.get('Size'+k+'Add',[0])[0] for k in 'XY'],
                decayXY=[scale.get('Size'+k+'AddCoef',[1])[0] for k in 'XY'],
                velocity=axes(v,'DirectionVector'),cone=ranges(v,'DirectionVector'),
                speed=v.get('Speed',[0,0]),drag=v.get('SpeedCoef',[1])[0],box=ranges(shape,'Range'))
    if 'FadeByDepth' in a:
        d=a['FadeByDepth']
        fields['depth']=[d[k]for k in ('NearStart','NearEnd','FarStart','FarEnd')]
        if not (0<=fields['depth'][0]<=fields['depth'][1] and 0<=fields['depth'][2]<=fields['depth'][3]):
            raise ValueError((name,'invalid FadeByDepth'))
    if node:fields['cloud']=node
    return fields

def swap_glint(run,scene):
    # PlayerFsm2ActionCallUtsusemiEffect.start dispatches 100:4500.
    # The provider has no page-colour multiplier. Its scheduler delay
    # is relative to the RE action and is not another delay after GU swap.
    from silk_sources import fields
    file='vfx/provider/epv_pl/epv_pl-cm/epvs-prg_0004_pl-cm_00_0000.pfb.17'
    epv,=[r for r in fields(read_dump(DUMP,[file])[file]) if r.get('ID')==4500]
    if (epv['ColorEnable'] or epv['ExternParameters'] or
            epv['v0']!=[path('00_9900').rsplit('.',1)[0]] or epv['RelationChildId']!=91):
        raise ValueError('unknown Swap effect owner or tint')
    levels={}
    rows=[]
    for i,(name,entry) in enumerate(scene.layers()):
        if 'TypeBillboard3D' not in entry:continue
        src=entry['TypeBillboard3D']
        brightness=entry.get('ShaderSettings',{}).get('ColorBrightness',1.)
        if not 0<brightness<=1:raise ValueError(('unexpected glint brightness',i,brightness))
        levels[i]=brightness
        rows.append([100,4500,epv['RelationChildId'],epv['DelayFrame'],epv['RelationMotionSpeed'],
                     epv['ColorEnable'],i,name,*src['Color'].to_bytes(4,'little'),
                     src['ColorRate'],brightness,src['ColorRate']*brightness])
    if {i for i,v in levels.items() if v!=1.} != {1,2}:raise ValueError('unexpected non-unit swap layers')
    source.s.table(run/'db_glint.csv','provider id child delay motion_speed tint layer name r g b a rate brightness effective_rate',rows)
    return levels

def action_curves(run,scenes):
    # The incoming bug is a follow ribbon. Its emitter scale contracts
    # on three independent tracks, not a billboard born at the hand.
    layers=list(scenes[GROUPS['RETURN'][0]].layers())
    bug=layers[1][1]
    ribbon=bug['TypeRibbonFollow']
    trail=list(scenes[GROUPS['TRAIL'][0]].layers())[1][1]['TypeRibbonFollow']
    for attr in ('HeadColor','ColorPlace1','ColorPlace2','ColorPlace1Ratio',
                 'HeadScale','ScalePlace1','ScalePlace2','ScalePlace1Ratio'):
        if trail[attr]!=ribbon[attr]:raise ValueError(('different bug trail',attr))
    for attr in ('Scale','Color'):
        if (ribbon[attr+'Place1Ratio']!=.5 or ribbon[attr+'Place1']!=ribbon[attr+'Place2']):
            raise ValueError(('unexpected bug gradient',attr))
    transform=bug['Transform3DClip']
    curve=transform['clipData']
    times=[k['frameTime'] for k in curve['frames']]
    duration=curve['clipDuration']
    if (transform['clipBits']!=[448] or times!=[0,29,60]*3 or duration!=60 or
            layers[2][1]['Spawn']['EmitterDelayFrame'][0]!=duration):
        raise ValueError('unexpected return path or flash offset')
    scale=[[curve['frames'][i+3*j]['value'] for j in range(3)] for i in range(3)]
    glint=list(scenes[GROUPS['GLINT'][0]].layers())[3][1]
    if (glint['Spawn']['EmitterDelayFrame'][0]!=9 or glint['Life']['VanishFrame'][0]!=10 or
            not glint['UVSequence']['UVSPath'].endswith('05_0052.uvs')):
        raise ValueError('unexpected 00_9900 distortion')
    with (run/'db_fx_keys.h').open('a') as out:
        print('enum { RETURN_LEAD=%u, GLINT_DELAY=%u };'%
              (duration,glint['Spawn']['EmitterDelayFrame'][0]),file=out)
    return (scale,times[1],duration,ribbon)

def prepare(run):
    # Read the highest resident patch once per rebuild and only ask for
    # material TEX files actually referenced by the requested meshes.
    keys=list(dict.fromkeys(x for x,g in GROUPS.values()))+['00_9190','00_9191']
    scenes=dict(zip(keys,load([path(k)for k in keys]),strict=True))
    blobs=scenes[0].blobs
    def wanted(tag):
        key,group=GROUPS[tag]
        doc=scenes[key].document
        if tag=='AIKI':
            # EPV 100/360 at Cog. Two six-frame Cutouts and the trailing
            # ribbon only. The ordinary swap distortion belongs to 9900.
            ids=(1,2,4)
            assert [doc['entries'][i]['name'] for i in ids]==['発動1','発動2','待ち受け2']
            return ids
        if not group:return range(len(doc['entries']))
        return sorted(next(g['indices']for g in doc['groups'] if g['name']==group))
    need=set()
    for tag,(key,_) in GROUPS.items():
        entries=list(scenes[key].layers())
        for i in wanted(tag):
            geom=entries[i][1].get('TypeMesh')
            if geom:need.update(t.lower()+'.28'for t in geom['texPaths'] if t)
    if need-set(blobs):blobs.update(read_dump(DUMP,sorted(need-set(blobs))))
    total=timeline(run)
    curve,knot,span,ribbon=action_curves(run,scenes)
    glint=swap_glint(run,scenes[GROUPS['GLINT'][0]])
    from build_wire_line import write_aiki_ribbon_data
    aiki=list(scenes[GROUPS['AIKI'][0]].layers())[4][1]
    write_aiki_ribbon_data(run/'db_aiki.h',(None,aiki))
    import silk_sources
    silk_sources.emit(run,f)
    layers=[]
    meshes={}
    groups={}
    rows=[]
    with astc_decoder(run)as decoder:
        atlas=Atlas(scenes[0],decoder)
        for tag,(key,group) in GROUPS.items():
            s=scenes[key];doc=s.document
            first=len(layers)
            # Texture dependencies are deduplicated by path and actual UV frame.
            for idx in wanted(tag):
                rec=record(s,idx,atlas,meshes)
                if rec is None:continue
                if tag=='GLINT':rec['power']*=glint[idx]
                layers.append(named(**rec))
                rows.append((tag,Path(s.path).name,group,idx,doc['entries'][idx]['name'],rec['geom'],
                             rec['delay'],rec['gap'],rec['loops'],rec['rise'],rec['hold'],rec['fade'],rec['tile'],rec['frames']))
            if first==len(layers):raise ValueError(tag)
            groups[tag]=(first,len(layers)-first)
        with (run/'db_effects.h').open('w')as out:
            atlas.emit(run,out)
            print('static const ReVec fx_recall_scale[3]='+f(curve)+';',file=out)
            print('enum { FX_RECALL_BEND=%u, FX_RECALL_FRAMES=%u };'%(knot,span),file=out)
            print('static const uint32_t fx_recall_colors[2]={%uu,%uu};'%
                  (ribbon['HeadColor'],ribbon['ColorPlace1']),file=out)
            print('static const float fx_recall_taper[2]='+f([ribbon['HeadScale'],ribbon['ScalePlace1']])+';',file=out)
            import rim_data
            rim_data.emit(run,scenes,out,f)
            silk_sources.curves(scenes,out,f)
            put_meshes(out,meshes)
            print('static const struct FxLayer fx_layers[]={\n'+',\n'.join(layers)+'\n};',file=out)
            print('static const struct FxGroup fx_groups[FX_COUNT]={',file=out)
            for tag,pair in groups.items():print('[FX_'+tag+']='+f(pair)+',',file=out)
            print('};',file=out)
    source.s.table(run/'db_efx.csv','name file group index layer kind delay interval loops appear keep fade tile frames',rows)
    print('Dual Blades EFX',len(scenes),'files',len(layers),'layers',len(meshes),'meshes',total,'motion ranges')

if __name__=='__main__':
    prepare(source.checked(sys.argv[1]))
