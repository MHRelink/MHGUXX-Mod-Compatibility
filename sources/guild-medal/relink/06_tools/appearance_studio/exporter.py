import struct
import numpy as np
from templates import parse_mod


def write_mod(template, meshes, layout_template=None):
    raw=bytearray(template)
    info=parse_mod(raw)
    count=info['bone_count'];bone_off=struct.unpack_from('<I',raw,36)[0]
    group_off,mat_off,mesh_off,vtx_off,face_off,tail_off=struct.unpack_from('<6I',raw,40)
    old_mesh_count=info['mesh_count']
    header=bytearray(raw[:mesh_off])
    entries=bytearray();vertices=bytearray();faces=bytearray()
    points=np.concatenate([np.asarray(m['positions']) for m in meshes]) if meshes else np.zeros((1,3))
    minimum,maximum=points.min(0),points.max(0)
    center=(minimum+maximum)/2
    extent=max(float((maximum-minimum).max())*.55,1)
    scale=extent/32767
    dequant=np.eye(4);dequant[:3,:3]*=extent;dequant[:3,3]=center
    # Empty equipment still supplies attachment transforms (including weapons).
    # Preserve its original skeleton and bounds when removing only geometry.
    if meshes:
        for i,bone in enumerate(info['bones']):
            inverse=np.linalg.inv(bone['world'])@dequant
            struct.pack_into('<16f',header,bone_off+count*88+i*64,*inverse.T.reshape(-1))
        radius=max(float(np.linalg.norm(points-center,axis=1).max()),1)
        struct.pack_into('<4f',header,64,*center,radius)
        struct.pack_into('<3f',header,80,*minimum);struct.pack_into('<3f',header,96,*maximum)
        for off in range(group_off,mat_off,32):
            if off+32<=mat_off:struct.pack_into('<4f',header,off+16,*center,radius)
    candidates=[raw[mesh_off+i*48:mesh_off+(i+1)*48] for i in range(old_mesh_count)
                if raw[mesh_off+i*48+10]==28 and struct.unpack_from('<I',raw,mesh_off+i*48+20)[0]>>12==0x14d40]
    if layout_template is not None:candidates=[layout_template]
    if meshes and not candidates:raise ValueError('模板缺少已支持的四权重布局。')
    total_vertices=0
    for mesh in meshes:
        material_index=mesh.get('material_index',1)
        if not 0<=material_index<info['material_count']:raise ValueError('目标模板没有所需的材质槽。')
        # Each imported corner is independent, so chunking cannot split a vertex's attributes.
        triangles=mesh['triangles']
        for start in range(0,len(triangles),16000):
            piece=triangles[start:start+16000]
            old_indices=sorted({i for tri in piece for i in tri});mapping={i:j for j,i in enumerate(old_indices)}
            entry=bytearray(candidates[0]);relative=len(vertices);first_face=len(faces)//2
            quantized=np.rint((np.array([mesh['positions'][i] for i in old_indices])-center)/scale).astype(int)
            if np.any(quantized < -32767) or np.any(quantized >32767):raise ValueError('坐标量化越界，未截断。')
            normals=np.array([mesh['normals'][i] for i in old_indices],dtype=float)
            normals/=np.maximum(np.linalg.norm(normals,axis=1,keepdims=True),1e-9)
            axes=np.zeros_like(normals);upright=np.abs(normals[:,1])<.9
            axes[upright,1]=1;axes[~upright,0]=1
            tangents=np.cross(normals,axes);tangents/=np.linalg.norm(tangents,axis=1,keepdims=True)
            normals=np.rint(normals*127).astype(int);tangents=np.rint(tangents*127).astype(int)
            for row,i in enumerate(old_indices):
                quant=quantized[row];normal=normals[row];tangent=tangents[row]
                indices=list(mesh['bone_indices'][i]);weights=list(mesh['weights'][i])
                if len(indices)>4 or any(b>=count for b in indices):raise ValueError('顶点骨引用越界。')
                while len(indices)<4:indices.append(indices[0]);weights.append(0)
                # Put the largest weight last; rounding of the implicit fourth
                # weight then cannot turn a nominal zero weight negative.
                order=sorted(range(4),key=lambda k:weights[k])
                indices=[indices[k] for k in order];weights=[weights[k] for k in order]
                rec=bytearray(28)
                struct.pack_into('<3hh',rec,0,*quant,round(weights[0]*32767))
                struct.pack_into('<4b',rec,8,*normal,127)
                struct.pack_into('<4b',rec,12,*tangent,127)
                rec[16:20]=bytes(indices)
                u,v=mesh['uv'][i];struct.pack_into('<4e',rec,20,u,1-v,weights[1],weights[2])
                vertices.extend(rec)
            for tri in piece:faces.extend(struct.pack('<4H',*(mapping[i] for i in tri),65535))
            struct.pack_into('<H',entry,2,len(old_indices));struct.pack_into('<H',entry,5,material_index<<4)
            struct.pack_into('<II',entry,12,0,relative)
            struct.pack_into('<II',entry,24,first_face,len(piece)*4)
            struct.pack_into('<HH',entry,40,0,len(old_indices)-1)
            entries.extend(entry);total_vertices+=len(old_indices)
    # Preserve the template gap and footer, but recalculate all moving offsets.
    gap=raw[mesh_off+old_mesh_count*48:vtx_off]
    new_vtx=mesh_off+len(entries)+len(gap);new_faces=new_vtx+len(vertices);new_tail=new_faces+len(faces)
    struct.pack_into('<H',header,8,len(entries)//48)
    struct.pack_into('<II',header,12,total_vertices,len(faces)//2)
    struct.pack_into('<I',header,24,len(vertices))
    struct.pack_into('<III',header,52,new_vtx,new_faces,new_tail)
    return bytes(header+entries+gap+vertices+faces+raw[tail_off:])
