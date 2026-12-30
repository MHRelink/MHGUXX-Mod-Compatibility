import struct
from arc_tool import read_entries, unpack_one


PRIMARY_TEXTURE_INDEX=1


def material_scaffold(native,model,texture_identity):
    """Reuse the tested material family while retaining the target MOD skeleton."""
    from pathlib import Path
    from templates import parse_mod
    data,_,entries=read_entries(Path(native)/'arc/player/com/f/001/body.arc')
    payload=[(entry,unpack_one(data,entry)[0]) for entry in entries]
    donor=next(raw for _,raw in payload if raw[:4]==b'MOD\0')
    material=bytearray(next(raw for _,raw in payload if raw[:4]==b'MRL\0'))
    original=parse_mod(model);reference=parse_mod(donor)
    if reference['material_count']!=3 or struct.unpack_from('<I',material,12)[0]!=2:
        raise ValueError('已验证材质预设的结构发生变化。')
    offset=struct.unpack_from('<I',model,44)[0];end=offset+original['material_count']*128
    donor_offset=struct.unpack_from('<I',donor,44)[0]
    names=donor[donor_offset:donor_offset+3*128]
    raw=bytearray(model[:offset]+names+model[end:]);delta=len(names)-(end-offset)
    struct.pack_into('<H',raw,10,3)
    for pointer in (48,52,56,60):struct.pack_into('<I',raw,pointer,struct.unpack_from('<I',model,pointer)[0]+delta)
    textures=struct.unpack_from('<I',material,20)[0];slot=textures+PRIMARY_TEXTURE_INDEX*76+12
    previous=material[slot:slot+64].split(b'\0')[0].decode('ascii')
    encoded=texture_identity.encode('ascii')
    if len(encoded)>=64:raise ValueError('主颜色资源路径超出材质名称容量。')
    if texture_identity!=previous:material[slot:slot+64]=encoded.ljust(64,b'\0')
    mesh_offset=struct.unpack_from('<I',donor,48)[0]
    layout=next(donor[mesh_offset+i*48:mesh_offset+(i+1)*48] for i in range(reference['mesh_count'])
                if donor[mesh_offset+i*48+10]==28 and struct.unpack_from('<I',donor,mesh_offset+i*48+20)[0]==0x14d40022)
    auxiliary=[(entry['name'],entry['hash'],value) for entry,value in payload
               if value[:4]==b'TEX\0' and entry['name']!=previous]
    texture_type=next(entry['hash'] for entry,value in payload if value[:4]==b'TEX\0')
    return bytes(raw),bytes(material),layout,auxiliary,texture_type


def remap_textures(raw,replacements):
    result=bytearray(raw)
    count=struct.unpack_from('<I',raw,12)[0]
    start=struct.unpack_from('<I',raw,20)[0]+12
    for index in range(count):
        at=start+76*index
        identity=raw[at:at+64].split(b'\0',1)[0].decode('ascii')
        if identity in replacements:
            name=replacements[identity].encode('ascii')
            if len(name)>=64:raise ValueError('防具贴图资源路径过长。')
            result[at:at+64]=name.ljust(64,b'\0')
    return bytes(result)


def material_bindings(model,material):
    from export_checks import identity
    count=struct.unpack_from('<H',model,10)[0];off=struct.unpack_from('<I',model,44)[0]
    desc=struct.unpack_from('<I',material,24)[0];n=struct.unpack_from('<I',material,8)[0]
    identities=[struct.unpack_from('<I',material,desc+i*60+4)[0] for i in range(n)]
    result=[]
    for i in range(count):
        name=model[off+i*128:off+(i+1)*128].split(b'\0')[0].decode('ascii')
        name_hash=identity(name.encode('ascii'))
        if identities.count(name_hash)!=1:
            raise ValueError(f'材质槽 #{i}（{name}）与 MRL 身份没有唯一配对。')
        result.append(identities.index(name_hash))
    return result


def alpha_variant(descriptor,block,mode):
    """MRL34 state/function records checked against the local GU shader package.

    Values come from original em058_00 (cutout) and em009_00 (blend); runtime
    compatibility with the chosen material family is validated separately.
    """
    descriptor=bytearray(descriptor);block=bytearray(block)
    if mode=='opaque':return descriptor,block
    if mode not in ('mask','blend'):raise ValueError('未知透明模式。')
    count=struct.unpack_from('<I',descriptor,24)[0]&0xfff
    functions={};buffers={}
    for i in range(count):
        off=i*12;a,value,word=struct.unpack_from('<3I',block,off)
        if a&15==0:functions[word&0xfff]=off+4
        elif a&15==1:buffers[word&0xfff]=value
    if not {0x57d,0x572}<=functions.keys() or not {0x16d,0x214}<=buffers.keys():
        raise ValueError('此材质不包含已核对的颜色、透明度和常量布局。')
    struct.pack_into('<I',block,functions[0x57d],0xa826a57e) # FAlbedoMap, includes A
    struct.pack_into('<I',block,functions[0x572],0x8e54a573) # FTransparencyAlpha
    struct.pack_into('<f',block,buffers[0x214]+12,1) # CBMaterial.fTransparency
    struct.pack_into('<f',block,buffers[0x16d],.5) # $Globals.fAlphaClipThreshold
    flags=struct.unpack_from('<I',descriptor,24)[0]
    if mode=='mask':
        # Original alpha-tested material type 52, keeping descriptor count/IA bits.
        struct.pack_into('<I',descriptor,24,(flags&~(255<<21))|(52<<21))
        struct.pack_into('<I',descriptor,28,0x8d908000)
    else:
        struct.pack_into('<I',descriptor,12,0x23baf188) # BSBlendAlpha
        struct.pack_into('<I',descriptor,28,0x91900000) # no copied Bias7
    return descriptor,block


def apply_native_material(target,texture_identity,material_index,alpha_mode,unlit=False):
    raw=bytearray(target);count,tex_count=struct.unpack_from('<II',raw,8)
    tex_offset,desc=struct.unpack_from('<II',raw,20)
    if raw[:4]!=b'MRL\0' or struct.unpack_from('<I',raw,4)[0]!=34 or max(1,material_index)>=count:
        raise ValueError('标准透明材质需要 MRL34 的原始主材质槽和目标槽。')
    names=[raw[tex_offset+i*76+12:tex_offset+i*76+76].split(b'\0')[0].decode('ascii').replace('\\','/') for i in range(tex_count)]
    if names.count(texture_identity.replace('\\','/'))!=1:raise ValueError('主图材质引用不唯一。')
    selected=bytearray(raw[desc+60:desc+120]);size=struct.unpack_from('<I',selected,8)[0]
    off=struct.unpack_from('<I',selected,52)[0];block=bytearray(raw[off:off+size])
    if size!=800:raise ValueError('此标准材质块尚未核对透明转换。')
    found=0
    for k in range(struct.unpack_from('<I',selected,24)[0]&0xfff):
        a,_,word=struct.unpack_from('<3I',block,k*12)
        if a&15==3 and word&0xfff==0x371:
            struct.pack_into('<I',block,k*12+4,names.index(texture_identity.replace('\\','/'))+1);found+=1
    if found!=1:raise ValueError('标准材质主颜色采样不唯一。')
    selected,block=alpha_variant(selected,block,alpha_mode)
    if unlit:
        # Same CB layout/values as original em004_00's unlit material, confirmed
        # by CBMaterial/$Globals variable records in AppShaderPackage.mfx.
        buffers={}
        for k in range(struct.unpack_from('<I',selected,24)[0]&0xfff):
            a,value,word=struct.unpack_from('<3I',block,k*12)
            if a&15==1:buffers[word&0xfff]=value
        struct.pack_into('<3f',block,buffers[0x214],0,0,0)
        struct.pack_into('<3f',block,buffers[0x16d]+44*4,0,0,0)
        struct.pack_into('<3f',block,buffers[0x16d]+48*4,1,1,1)
    selected[4:8]=raw[desc+material_index*60+4:desc+material_index*60+8]
    while len(raw)%16:raw.append(0)
    struct.pack_into('<I',selected,52,len(raw));raw[desc+material_index*60:desc+(material_index+1)*60]=selected
    raw.extend(block);return bytes(raw)
