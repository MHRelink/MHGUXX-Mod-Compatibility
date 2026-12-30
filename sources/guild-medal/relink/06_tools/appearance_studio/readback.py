import struct
import numpy as np
from templates import parse_mod


def read_mod(raw):
    info=parse_mod(raw)
    count=info['bone_count'];bones=info['bones'];bo,_,ma,me,ve,fa=struct.unpack_from('<6I',raw,36)
    amat=np.array(struct.unpack_from('<16f',raw,bo+count*88)).reshape(4,4).T
    dequant=np.array(bones[0]['world'])@amat
    names=[raw[ma+i*128:ma+(i+1)*128].split(b'\0')[0].decode('ascii') for i in range(info['material_count'])]
    meshes=[]
    for i in range(info['mesh_count']):
        o=me+i*48;n=struct.unpack_from('<H',raw,o+2)[0]
        stride=raw[o+10]
        fmt=struct.unpack_from('<I',raw,o+20)[0]
        if fmt in (0xdb7da014,0x0cb68015,0xb0983013):continue
        # D877801B shares the single-bone index and first UV with A8FAB018.
        if (fmt,stride) not in ((0xc31f201d,24),(0xa8fab018,20),(0xd877801b,32)) and not (stride==28 and fmt>>12==0x14d40):
            raise ValueError(f'尚不支持顶点格式 {fmt:08X}/{stride}。')
        start,relative=struct.unpack_from('<II',raw,o+12);face_start,face_count=struct.unpack_from('<II',raw,o+24)
        material=struct.unpack_from('<H',raw,o+5)[0]>>4
        mesh={'name':f'导出网格_{i}','positions':[],'normals':[],'uv':[],'bone_indices':[],
              'weights':[],'triangles':[],'triangle_materials':[],'materials':names}
        for j in range(n):
            v=ve+relative+(start+j)*stride
            quant=np.array([*struct.unpack_from('<3h',raw,v),32767],float)/32767
            mesh['positions'].append((dequant@quant)[:3].tolist())
            mesh['normals'].append((np.array(struct.unpack_from('<3b',raw,v+8))/127).tolist())
            u,sv=struct.unpack_from('<2e',raw,v+(20 if stride==28 else 16))
            mesh['uv'].append([u,1-sv])
            if stride in (20,32):
                ids=[struct.unpack_from('<H',raw,v+6)[0]];ws=[1.]
            else:
                w1=struct.unpack_from('<h',raw,v+6)[0]/32767
                if stride==24:
                    ids=struct.unpack_from('<2e',raw,v+20);ws=[w1,1-w1]
                else:
                    ids=raw[v+16:v+20];w2,w3=struct.unpack_from('<2e',raw,v+24);ws=[w1,w2,w3,1-w1-w2-w3]
            if min(ws)<-1e-4:raise ValueError('导出权重和超过一。')
            pairs=[(int(b),w) for b,w in zip(ids,ws) if w>1e-6]
            if not pairs or any(not 0<=b<count for b,_ in pairs):raise ValueError('模型骨骼权重索引越界。')
            mesh['bone_indices'].append([b for b,_ in pairs]);mesh['weights'].append([w/sum(ws) for _,w in pairs])
        strip=[]
        for index in struct.unpack_from(f'<{face_count}H',raw,fa+face_start*2):
            if index==65535:strip=[];continue
            index-=start
            if not 0<=index<n:raise ValueError('导出面索引越界。')
            strip.append(index)
            if len(strip)>=3:
                a,b,c=strip[-3:]
                if len(strip)%2==0:a,b=b,a
                if len({a,b,c})==3:mesh['triangles'].append([a,b,c]);mesh['triangle_materials'].append(material)
        meshes.append(mesh)
    feet=[b['world'][1][3] for b in bones if b['id'] in (16,19)]
    return {'schema_version':1,'coordinate_space':'mhgu_character_rest','ground_offset':-min(feet) if feet else 0,
             'bones':[{'name':f'GU_{b["id"]}','parent':-1 if b['parent'] in (255,i) else b['parent'],
                       'bind_world':b['world'],'bind_local':b['local'],'inverse_bind':np.linalg.inv(b['world']).tolist()} for i,b in enumerate(bones)],
             'meshes':meshes,'materials':names,'images':[],'excluded':[]}
