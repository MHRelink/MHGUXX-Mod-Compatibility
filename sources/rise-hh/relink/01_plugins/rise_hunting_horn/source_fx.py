"""Lower a local Switch HunterWireBase and selected EFX/UVS layers to GU cards."""
from source import sa
import struct
import numpy as np
from PIL import Image, ImageOps
import texture2ddecoder as codec


def astc(data,w,h,bx,by,srgb,out):
    pixels=codec.decode_astc(data,w,h,bx,by)
    out.raw=Image.frombytes('RGBA',(w,h),pixels,'raw','BGRA').tobytes()

def texture(data):
    fmt=struct.unpack_from('<I',data,16)[0]
    if fmt not in (71,72):
        from sunbreak_fx.textures import unpack_effect_texture
        return unpack_effect_texture(data,astc)
    # Switch BC1 stores two consecutive 4x4 blocks per 16-byte GOB unit.
    assert struct.unpack_from('<4sIHH',data)==(b'TEX\0',28,256,256)
    off,n,size=struct.unpack_from('<QII',data,40)
    assert data[32:34]==b'\3\0' and size==32768 and 0<n<=size
    y,x=np.indices((64,32))
    gob=(x//4)*8+y//8
    inner=((x&2)<<3)|((x&1)<<1)|((y&6)<<1)|(y&1)
    raw=np.frombuffer(data[off:off+n].ljust(size,b'\0'),np.uint8)
    linear=raw[(gob*32+inner)[...,None]*16+np.arange(16)].tobytes()
    return Image.frombytes('RGBA',(256,256),codec.decode_bc1(linear,256,256),'raw','BGRA')

def insect_source(d):
    base='item/acc/acc027/mod/acc027'
    other='item/acc/acc032/mod/acc032'
    files=['player/prefab/hunterwirebase.pfb.17',base+'.mesh.2008058288',base+'.mdf2.19',
           base+'_emi.tex.28',other+'_albd.tex.28',other+'_nrmr.tex.28']
    print(sa.extract(d,files))
    pf=(d/'hunterwirebase.pfb.17').read_bytes().decode('utf-16le','ignore').lower()
    mat=(d/'acc027.mdf2.19').read_bytes().decode('utf-16le','ignore').lower()
    assert base+'.mesh' in pf and base+'.mdf2' in pf and all(s[:-3] in mat for s in files[3:])
    m=(d/'acc027.mesh.2008058288').read_bytes()
    assert m[:4]==b'MESH' and len(m)==46448
    table,start,index=struct.unpack_from('<3Q',m,struct.unpack_from('<Q',m,80)[0])
    streams={k:(b,start+o) for k,b,o in struct.iter_unpack('<HHI',m[table:start])}
    def field(k,fmt,count):
        stride,offset=streams[k]
        assert stride==np.dtype(fmt).itemsize*count
        return np.frombuffer(m,fmt,890*count,offset).reshape(-1,count).astype(float)
    xyz=field(0,'<f4',3)
    uv=field(2,'<f2',2)
    groups=[]
    for offset in (0x100,0x128,0x150):
        nv,nf=struct.unpack_from('<II',m,offset+8)
        count,at,first=struct.unpack_from('<III',m,offset+20)
        assert count==nf
        faces=np.frombuffer(m,'<u2',nf,index+at*2).reshape(-1,3)
        assert faces.max()<nv
        groups.append(faces+first)
    assert sum(len(g) for g in groups)==958
    emi,albedo,normal=[np.asarray(texture(d.joinpath(s.split('/')[-1]).read_bytes()),float)/255 for s in files[3:]]
    return xyz,uv,groups,emi,albedo,normal

def bug(d):
    xyz,uv,groups,emi,albedo,normal=insect_source(d)
    # Bake the bind pose into a camera-facing card for GU. The two outer
    # mesh groups are the wings. Change their elevation around the roots.
    for phase in (0,1):
        pos=xyz.copy()
        if phase:
            span=np.maximum(0,abs(pos[594:,0])-.045)
            pos[594:,1]+=span*.47
            pos[594:,0]*=.84
        u,v,w=pos.T
        screen=np.stack([.5+u*1.5,.56-v*.87+w*1.14],1)*512
        depth=w*.65+v*.76
        z=np.full((512,512),-1.)
        buf=np.zeros((512,512,4))
        for group in groups:
            for ids in group:
                tri=screen[ids]
                a,b,c=tri
                mat=np.stack((b-a,c-a))
                if abs(np.linalg.det(mat))<1e-6:continue
                x0,y0=np.maximum(0,tri.min(0).astype(int))
                x1,y1=np.minimum(512,tri.max(0).astype(int)+1)
                y,x=np.mgrid[y0:y1,x0:x1]
                s,t=((np.stack([x.ravel(),y.ravel()],1)+.5-a)@np.linalg.inv(mat)).T
                bary=np.stack([1-s-t,s,t],1)
                dist=bary@depth[ids]
                ok=(bary.min(1)>=0)&(dist>z[y,x].ravel())
                iy,ix=y.ravel()[ok],x.ravel()[ok]
                z[iy,ix]=dist[ok]
                tx,ty=((bary[ok]@uv[ids]*256).astype(int)%256).T
                shade=.65+.32*normal[ty,tx,1:2]
                buf[iy,ix,:3]=albedo[ty,tx,:3]*shade+emi[ty,tx,:3]*[1,1.25,1.6]
                buf[iy,ix,3]=1 if ids[0]<594 else .88
        img=Image.fromarray(np.uint8(buf.clip(0,1)*255)).resize((256,256),Image.Resampling.LANCZOS)
        yield 'bug'+str(phase),np.asarray(img)/255.

# EFX layers identified by their source node, never by a guessed atlas index.
LAYERS={
    '9900':{'sign_light':'sign','line2':'line','core':'core'},
    '0502':{'待ち受け1':'ready','発動1':'aiki_line','発動2':'aiki_core','砕け粒8':'shard'},
    '9006':{'gpu0':'powder'},'9009':{'gpu':'spray'},'9010':{'bag1':'finish'},
    'hrn_00_0000':{'インパクト1':'impact'},
    'hrn_00_0010':{'インパクト':'hit'},
    'hrn_00_5501':{'繭光':'cocoon','繭フラッシュ1横':'flash'},
    'hrn_00_5505':{'繭光':'bloom'},
}
def artwork(d):
    import build_pin_fx as p
    yield from bug(d)
    for tag,names in LAYERS.items():
        prefix='pl/efd_hrn/efd_0004_' if tag.startswith('hrn') else 'cm/efd_0004_cm_00_'
        path='vfx/editor/efd_'+prefix+tag+'.efx.2818730'
        raw=p.read_dump(sa.bm.RISE_PAK.parent,[path])[path]
        rows=p.document_data(p.read_efx(raw,path))['entries']
        for name,label in names.items():
            row,=(r for r in rows if r['name']==name)
            uv,=(a['fields'] for a in row['attributes'] if a['type']=='UVSequence')
            img=p.source_particle_pattern(uv,astc)
            fit=ImageOps.contain(img,(256,256),Image.Resampling.LANCZOS)
            mask=np.ones((256,256,4))
            mask[:,:,3]=0
            x,y=(256-fit.width)//2,(256-fit.height)//2
            alpha=(np.asarray(fit.convert('L'))/255*np.asarray(fit.getchannel('A'))/255)**.72
            if not alpha.max():raise ValueError(label)
            mask[y:y+fit.height,x:x+fit.width,3]=alpha
            print(label,uv['UVSPath'],img.size,alpha.max(),alpha.mean())
            yield label,mask
