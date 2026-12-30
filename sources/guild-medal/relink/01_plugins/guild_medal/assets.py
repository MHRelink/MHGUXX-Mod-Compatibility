"""Convert the user's Iceborne charm081 into a private, skinned MHGU model."""
import struct
import sys
from pathlib import Path
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT/'01_plugins/foldstring_blade'))
from make_models import KINDS, append_bones, members, write_mod, read_mod, encode_tex, write_arc
from mrl import material_scaffold, material_bindings, remap_textures
from light import illuminated, stream_tex, light_rig, falloff_texture, dye_atlas

SRC = ROOT/'04_assets/MHW_extract/wp/charm/charm081/mod'
ROM = ROOT/'04_assets/MHGU_romfs/romfs/nativeNX'
NAME = r'weapon\gm194\crystal'
BASE = NAME + '_b'
AUX = NAME + '_s'


def read_tex(suffix):
    data = (SRC/f'charm081_{suffix}.tex').read_bytes()
    w,h,layers,fmt = struct.unpack_from('<4I',data,24)
    offset, = struct.unpack_from('<Q',data,184)
    assert data[:4] == b'TEX\0' and layers == 1 and fmt in (31,23,22)
    return Image.frombytes('RGBA',(w,h),data[offset:],'bcn',7 if fmt==31 else 1)


def atlas():
    bm = read_tex('BM')
    em = np.asarray(read_tex('EM').resize(bm.size,Image.Resampling.BILINEAR))[:,:,0]/255.
    xm = np.asarray(read_tex('XM').resize(bm.size,Image.Resampling.BILINEAR))[:,:,2]/255.
    albedo = np.array(bm)
    original = albedo[:,:,:3].astype(float)/255
    albedo[:,:,3] = 255
    stream_tex(albedo,original,xm,em>.88)
    dye_atlas(albedo)
    # texwrite packs BGRA. Recomp samples this GU 0x07 as RGBA.
    return encode_tex(albedo[:,:,[2,1,0,3]],fmt='RGBA8',mip_count=6)


def source_meshes():
    data = (SRC/'charm081.mod3').read_bytes()
    assert struct.unpack_from('<4s4H',data)==(b'MOD\0',237,40,22,2)
    bone,_,_,records,vertices,faces = struct.unpack_from('<6Q',data,48)
    bones=[struct.unpack_from('<HBBI4f',data,bone+24*i) for i in range(30)]
    assert [b[0] for b in bones]==[1,*range(50,66),*range(73,86)]
    # Both strands share the cord and the crystal. Alternate meshes 10/11
    # have rigid weights for the static display pose. Never draw both sets.
    output=[]
    for part in [0,1,2,8,9]:
        at=records+80*part
        flags,n,group,mat,lod=struct.unpack_from('<4HI',data,at)
        first,rel,layout,idx,count=struct.unpack_from('<5I',data,at+16)
        assert flags==17 and group in (0,98) and mat==int(part>=8) and lod==1
        assert layout==0xf637401c and data[at+14]==32 and not rel and count%3==0
        start=vertices+32*first
        def field(offset,dtype,length):
            return np.ndarray((n,length),dtype,data,start+offset,(32,np.dtype(dtype).itemsize))
        xyz=field(0,'<f4',3).astype(float)
        normals=field(12,'i1',3).astype(float)/127.
        uv=field(20,'<f2',2).astype(float)
        uv[:,1]=1-uv[:,1]
        packed=field(24,'<u4',1)
        weight=((packed>>np.arange(0,30,10))&1023)/1023.
        weight=np.c_[weight,np.maximum(0.,1-weight.sum(axis=1))]
        weight/=weight.sum(axis=1,keepdims=True)
        ids=field(28,'u1',4).copy()
        ids[weight==0]=0
        tri=np.frombuffer(data,'<u2',count,faces+idx*2).astype(int).reshape(-1,3)-first
        assert tri.max()<n and tri.min()>=0 and ids.max()<30
        output.append(dict(positions=xyz.tolist(),normals=normals.tolist(),uv=uv.tolist(),
                           bone_indices=ids.tolist(),weights=weight.tolist(),
                           triangles=tri.tolist(),material_index=2 if mat else 1))
    return bones,output


def build(path):
    bones,meshes=source_meshes()
    dye, glow = light_rig(bones,meshes[3:])
    meshes = [*meshes[:3], dye, *meshes[3:], glow]
    original=members('arc/weapon/w01/001.arc')
    rig=original[r'weapon\w01\one001\one001',KINDS['.mod']]
    rig=bytearray(append_bones(rig,[b[1] for b in bones[2:]]))
    offset=struct.unpack_from('<I',rig,36)[0]
    # Keep the rest matrices explicit. All World translations are in the
    # same unit as the converted mesh. Only the draw pose scales the model.
    for i,bone in enumerate(bones):
        parent=bone[1]
        local=np.eye(4,dtype='<f4')
        local[3,:3]=bone[5:8]
        struct.pack_into('<4B5f',rig,offset+i*24,i,parent,i,0,0.,np.linalg.norm(local[3,:3]),*local[3,:3])
        struct.pack_into('<16f',rig,offset+len(bones)*24+64*i,*local.ravel())
    rig,mat,layout,aux,_=material_scaffold(ROM,bytes(rig),BASE)
    assert len(aux)==1
    mat=remap_textures(mat,{aux[0][0]:AUX})
    assert material_bindings(rig,mat)==[2,1,0]
    mat=illuminated(mat,BASE,0)
    mat=illuminated(mat,AUX,2)
    model=write_mod(rig,meshes,layout)
    check=read_mod(model)
    assert [len(m['triangles']) for m in check['meshes']]==[len(m['triangles']) for m in meshes]
    lengths=[-b[7] for b in bones]
    positions=[0.]
    for b,x in zip(bones[1:],lengths[1:]):
        positions.append(positions[b[1]]+x)
    print('Nodes',np.round(positions,3))
    print('Geometry',len(bones),'bones',sum(len(m['positions']) for m in meshes),'vertices',
          sum(len(m['triangles']) for m in meshes),'triangles')
    tex=atlas()
    assert tex[:4]==b'TEX\0'
    write_arc(path,{(BASE.encode(),'.tex'):tex,(AUX.encode(),'.tex'):falloff_texture(),
                    (NAME.encode(),'.mrl'):mat,(NAME.encode(),'.mod'):model})
    print('Private ARC',path.stat().st_size)


if __name__ == '__main__':
    build(Path(sys.argv[1])/'romfs/nativeNX/arc/forge/guild_medal.arc')
