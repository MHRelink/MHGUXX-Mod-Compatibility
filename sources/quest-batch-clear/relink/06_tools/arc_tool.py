"""Read the ARC members required by the local asset build."""
import struct
import zlib


HDR_SIZE = 0x0C


ENTRY_SIZE = 0x50


NAME_SIZE = 0x40


def read_entries(path):
    data = open(path, 'rb').read()
    if len(data) < HDR_SIZE or data[:4] != b'ARC\0':
        raise ValueError('不是 ARC 文件 (magic=%r)' % data[:4])
    version, count = struct.unpack_from('<HH', data, 4)
    table = HDR_SIZE
    if table + count * ENTRY_SIZE > len(data):
        raise ValueError('条目表超出文件大小 (count=%d)' % count)

    entries = []
    for i in range(count):
        off = table + i * ENTRY_SIZE
        raw = data[off:off + NAME_SIZE].split(b'\0')[0]
        name = raw.decode('utf-8', 'replace')
        h, csize, sz, foff = struct.unpack_from('<4I', data, off + NAME_SIZE)
        entries.append({
            'index': i,
            'name': name,
            'hash': h,
            'csize': csize,
            'dsize': sz & 0x3FFFFFFF,
            'flags': sz & 0xC0000000,
            'offset': foff,
        })
    return data, version, entries


def unpack_one(data, ent):
    blob = data[ent['offset']:ent['offset'] + ent['csize']]
    try:
        return zlib.decompress(blob), 'zlib'
    except zlib.error:
        return blob, 'raw'
