"""Keep the mod's native tooltips in sync with its level-based loadout.

Only rewrite existing unlabelled GMD tables inside the local test package.
The input archives, game, textures, member IDs and save files stay intact.
"""
import json
import struct
import zlib
from pathlib import Path
from .gu_catalog import native_data, native_root, item_text

LANGS = {"chS","chT","eng","fre","ger","ita","spa"}


def originals(lang,name):
    data=(native_root()/lang/"table"/(name+"_"+lang+".gmd")).read_bytes()
    length=struct.unpack_from("<I",data,32)[0]
    text=data[-length:].decode().split("\0")
    if text[-1] or (len(text)-1) not in (412,656):
        raise ValueError("Unexpected GU skill text")
    return text[:-1]


def _gmd(data, lang, labels, retired):
    count, extra, size, length = struct.unpack_from('<4I', data, 24)
    pos = 41 + length
    name = data[40:pos-1].decode()
    if data[:4] != b'GMD\0' or extra or pos + size != len(data) or data[pos-1] != 0:
        raise ValueError('unsupported GU text table')
    lines = data[pos:].decode().split('\0')
    if len(lines) != count+1 or lines[-1]:
        raise ValueError('inconsistent number of text entries')
    if name in ("skillData","skillTypeData"):
        original=originals(lang,name)
        lines[:len(original)]=original
        if name=="skillTypeData" and lang in ("chS","chT"):
            for tid in range(332,349):
                i = 2*tid+1
                lines[i] = lines[i].split('。')[0] + '。Lv.1 – Lv.4，' + (
                    '满级发动大秘传。' if lang=="chS" else '滿級發動大秘傳。')
    elif name == 'itemData' and lang in ('chS','chT'):
        lines[2*2638:2*2889]=item_text(lang)[2*2638:2*2889]
        for item, obj in labels.items():
            if item * 2 + 1 >= count:
                continue
            lines[item*2] = obj["name"][lang]
            lines[item*2+1] = obj["description"][lang]
    else:
        return data
    payload = '\0'.join(lines).encode()
    header = bytearray(data[:pos])
    struct.pack_into('<I', header, 32, len(payload))
    return bytes(header) + payload


def level_archive(data, lang, labels, retired, tables=None):
    if data[:4] != b'ARC\0' or struct.unpack_from('<H',data,4)[0] != 17:
        raise ValueError('unexpected archive')
    entries = struct.unpack_from('<H',data,6)[0]
    start = struct.unpack_from('<I',data,12+76)[0]
    out = bytearray(data[:start])
    for i in range(entries):
        offset = 12 + 80*i
        name, _, length, size, pos = struct.unpack_from('<64sIIII',data,offset)
        if pos != start:
            raise ValueError('unexpected archive alignment')
        start += length
        packed = data[pos:start]
        member=name.split(b"\0")[0].decode()
        if tables and member in tables:
            raw=tables[member]
            packed=zlib.compress(raw,9)
            size=(size&0xc0000000)|len(raw)
        elif name.startswith((lang+'\\table\\').encode()):
            raw = _gmd(zlib.decompress(packed),lang,labels,retired)
            packed = zlib.compress(raw,9)
            size = (size & 0xc0000000) | len(raw)
        struct.pack_into('<III',out,offset+68,len(packed),size,len(out))
        out.extend(packed)
    out.extend(data[start:])
    return bytes(out)


def update_resources(files, prefix, retired):
    catalog = json.loads(files[prefix+'gu_levels_rm.json'])
    jewels = {o['item_id']:o for o in catalog['items'] if o.get('category') in ('复合珠','冰原珠','秘传珠')}
    labels = {x['id']: x for x in json.loads(files[prefix+'secret.json'])['items'] if x['id'] in jewels}
    files[prefix+'levels.bin'] = level_names(files[prefix+'levels.bin'],labels)
    for name, data in list(files.items()):
        if Path(name).name.startswith('resident_') and name.endswith('.arc'):
            lang=Path(name).stem.split('_')[-1]
            if lang in LANGS:
                files[name] = level_archive(data,lang,labels,retired)
    # Legacy GU records remain valid for old saves. The active catalog is
    # independent. The mod's own metadata must not advertise old tier values.
    name=prefix+'romfs/nativeNX/table/decoData.deco'
    deco = bytearray(files[name])
    for item, entry in jewels.items():
        if 'level' not in entry:
            continue
        pos = 8+5*(item-2638)
        if deco[pos+1] + 256*deco[pos+3] != entry['tree_id']:
            raise ValueError(f"tree mismatch on {item}")
        # GU's original slots field is a width (max 3), not the new socket
        # grade (max 4). Only the new module interprets graded sockets.
        deco[pos+2] = entry['level']
    # Preserve byte-for-byte GU rows including negative secondary traits.
    # GU reads both the loose files and the packed resident copies.
    native=native_data("decoData.deco",251,5)
    deco[8:8+len(native)]=native
    files[name] = bytes(deco)
    skill_name=prefix+'romfs/nativeNX/table/skillTypeData.skt'
    raw=bytearray(files[skill_name])
    native=native_data('skillTypeData.skt',206,19)
    raw[8:8+len(native)]=native
    files[skill_name]=bytes(raw)
    tables={r"table\decoData":files[name],r"table\skillTypeData":files[skill_name]}
    arc=prefix+'romfs/nativeNX/loc/arc/resident.arc'
    files[arc]=level_archive(files[arc],'loc',labels,retired,tables)
    # Allow the game to load its own 275 rows directly.
    del files[prefix+'romfs/nativeNX/arc/facility/blacksmith.arc']


def level_names(data, labels):
    """Sync the bilingual fallback name table, preserving every FRM2 offset."""
    if (data[:4] != b'FRM2' or len(data) != 115265 or
            zlib.crc32(data[:-4]) != int.from_bytes(data[-4:], 'little')):
        raise ValueError('unexpected FRM2 catalog')
    out = bytearray(data)
    offset = 6
    for _ in range(struct.unpack_from('<H', data, 4)[0]):
        item = struct.unpack_from('<I',data,offset+4)[0]
        start = offset + 52
        end = start
        for field in range(4):
            end = data.index(0,end)+1
        offset = end
        if item not in labels or not (3240 <= item <= 3245 or 3331 <= item <= 3500):
            continue
        obj = labels[item]
        parts = [obj[key][lang].encode() for lang in ('chS','chT') for key in ('name','description')]
        if item == 3241:
            parts[1], parts[3] = '技能等级+2'.encode(), '技能等級+2'.encode()
        space = end-start-4-sum(map(len,parts))
        if space<0:
            raise ValueError(f"FRM2 name too long for {item}")
        # Space-pad the two descriptions, keeping the game-owned table
        # boundaries and the following bilingual records exactly in place.
        parts[1] += b' '*(space//2)
        parts[3] += b' '*(space-space//2)
        out[start:end] = b'\0'.join(parts)+b'\0'
    if offset != len(out)-4:
        raise ValueError("unexpected FRM2 length")
    struct.pack_into('<I',out,offset,zlib.crc32(out[:offset]))
    return bytes(out)
