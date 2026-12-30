import struct
import numpy as np


def parse_mod(raw):
    if raw[:4] != b'MOD\0' or raw[4] != 212:
        raise ValueError('当前只支持已核对的 MOD 212。')
    count, meshes, materials = struct.unpack_from('<HHH', raw, 6)
    bone_offset = struct.unpack_from('<I', raw, 0x24)[0]
    mesh_offset = struct.unpack_from('<I', raw, 0x30)[0]
    if bone_offset + count * 152 > len(raw) or mesh_offset + meshes * 48 > len(raw):
        raise ValueError('MOD 段超出文件。')
    bones = []
    matrices = []
    for i in range(count):
        bone_id, parent = struct.unpack_from('<BB', raw, bone_offset + i * 24)
        # Files store row-vector matrices. Internally use column-vector matrices.
        matrix = np.array(struct.unpack_from('<16f', raw, bone_offset + count * 24 + i * 64)).reshape(4, 4).T
        matrices.append(matrix)
        bones.append({'id': bone_id, 'parent': parent, 'local': matrix.tolist()})
    world = {}

    def resolve(i, seen):
        if i in world:
            return world[i]
        if i in seen:
            raise ValueError('模板骨架存在循环。')
        parent = bones[i]['parent']
        result = matrices[i] if parent == i or parent == 255 else resolve(parent, seen | {i}) @ matrices[i]
        world[i] = result
        return result

    for i, bone in enumerate(bones):
        if bone['parent'] >= count and bone['parent'] != 255:
            raise ValueError('模板父骨槽位越界。')
        bone['world'] = resolve(i, set()).tolist()
    layouts = []
    for i in range(meshes):
        off = mesh_offset + i * 48
        layouts.append({'stride': raw[off + 10], 'layout_byte': raw[off + 11],
                        'fvf': struct.unpack_from('<I', raw, off + 20)[0],
                        'vertices': struct.unpack_from('<H', raw, off + 2)[0]})
    return {'version': 212, 'bone_count': count, 'mesh_count': meshes,
            'material_count': materials, 'bones': bones, 'layouts': layouts}
