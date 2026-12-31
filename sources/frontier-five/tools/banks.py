"""Check the ARC, sound references and particle tables included with this mod."""
import struct, zlib

if not __debug__: raise RuntimeError("Run without -O")

HEADER=struct.Struct('<4sHHI')
ROW=struct.Struct('<64s4I')


def records(data):
    magic,version,count,reserved=HEADER.unpack_from(data)
    assert (magic,version,reserved)==(b'ARC\0',17,0) and count
    end=12+count*80
    seen=set()
    for i in range(count):
        path,kind,n,flags,pos=ROW.unpack_from(data,12+i*80)
        name=path.split(b'\0',1)[0].decode('ascii')
        assert pos>=end and pos+n<=len(data) and (name,kind) not in seen
        seen.add((name,kind))
        blob=data[pos:pos+n]
        raw=zlib.decompress(blob) if flags&0x40000000 else blob
        assert len(raw)==flags&0x3fffffff
        yield name,kind,raw,pos


SBKR, SRQR, DSP, PEL, EFL = 0x15d782fb, 0x1bcc4966, 0x79c47b59, 0x5a525c16, 0x6d5ae854


def u32(b, i):
    return struct.unpack_from('<I', b, i)[0]


def sounds(files):
    # Join on bank path and cue ID. SBKR paths can repeat or live in common.arc.
    banks = {}
    for (name, kind), v in files.items():
        if kind != SRQR:
            continue
        bank = files[name, SBKR]
        assert v[:8] == b'SRQR\x05\0\0\0' and bank[:8] == b'SBKR\x04\0\0\0'
        count = u32(v, 8)
        end = 52 + count*132
        assert end == u32(v, 32) and count == u32(bank, 12)
        assert v[u32(v, end):].rstrip(b'\0').decode() == name
        pos, paths = 32, {}
        for i in range(1, count+1):
            stop = bank.index(0, pos)
            path = bank[pos:stop].decode()
            assert u32(bank, stop+1) == DSP and (path, DSP) in files, path
            paths[i] = path
            pos = stop + 81
        assert pos == len(bank)
        rows = {}
        for j in range(count):
            key, index = struct.unpack_from('<HB', v, 52+j*132)
            assert key not in rows and index in paths
            rows[key] = (index, paths[index])
        banks[name] = rows
    return banks


def particles(files):
    tables = {}
    for (name, kind), raw in files.items():
        if kind != PEL:
            continue
        assert raw[:8] == b'PEL\x00\x0f\0\0\0'
        p = 12
        for group in range(2):
            count = u32(raw, p)
            p += 4
            ids = {}
            for _ in range(count):
                q = p+1+raw[p]
                path = raw[p+1:q].decode()
                assert (path, EFL) in files
                # The second variable field has length 0 in GL, 1 in these GU tables.
                body = q+1+raw[q]
                key = struct.unpack_from('<H', raw, body+48)[0]
                assert key not in ids
                ids[key] = path
                p = body+160
            tables[name, group] = ids
        assert p == len(raw), name
    return tables
