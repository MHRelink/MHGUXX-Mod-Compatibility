"""Make a local, offline Frontier Five 1.2.0 copy for Rise Hammer 0.8.9."""
import argparse
from configparser import ConfigParser
import json
from pathlib import Path
import shutil
import struct
import zlib

ARC = Path('romfs/nativeNX/arc/player/quest/w02.arc')
W02 = r'player\mot\w02\w02'
HIT = r'player\hit\pl_we02_hitsize'
PRIVATE = r'player\mot\hm_fz12'
INTEGRATED = r'player\mot\fz19_hammer'


def check(ok, message):
    if not ok:
        raise ValueError(message)


def module(path, module_id, version, kind, filenames):
    ini = ConfigParser()
    ini.read(path/'mod.ini', encoding='utf-8-sig')
    actual = tuple(ini['mod'][x] for x in ('id', 'version', 'game', 'kind', 'api'))
    filename = ini['mod'][kind]
    check(actual == (module_id, version, '1.4.0', kind, '1') and filename in filenames
          and (path/filename).is_file(),
          f'Expected {module_id} {version} for GU 1.4.0, got {actual}')
    if kind == 'native':
        check(ini['mod']['native_abi_min'] == ini['mod']['native_abi_max'] == '17',
              'Expected ABI 17')


def u32(data, at):
    return struct.unpack_from('<I', data, at)[0]


class Motions:
    """Relocate one LMT67 clip, keeping track buffers, bounds and event lists."""
    def __init__(self, data):
        magic, version, count = struct.unpack_from('<4sHH', data)
        check((magic, version) == (b'LMT\0', 67), 'Expected LMT 67')
        self.data = data
        self.slots = struct.unpack_from(f'<{count}I', data, 8)

    def copy(self, index, out):
        data = self.data
        header = self.slots[index]
        pieces = {header: 64}
        refs = []

        def pointer(owner, offset, length):
            dest = u32(data, owner+offset)
            if dest:
                check(pieces.setdefault(dest, length) == length, 'Aliased LMT block size mismatch')
                refs.append((owner, offset, dest))
            return dest

        count = u32(data, header+4)
        tracks = pointer(header, 0, count*36)
        check(tracks and 0 < count < 4096, 'Invalid track table')
        for i in range(count):
            start = 36*i
            pointer(tracks, start+12, u32(data, tracks+start+8))
            pointer(tracks, start+32, 32)
        events = pointer(header, 52, 4*72)
        if events:
            for start in range(0, 288, 72):
                count = u32(data, events+start+64)
                if count:
                    check(pointer(events, start+68, count*8), 'Missing event list')
        mapping = {}
        for start, length in sorted(pieces.items()):
            check(start >= 8+4*len(self.slots) and start+length <= len(data), 'Invalid motion block')
            out.extend(bytes(-len(out) % 16))
            mapping[start] = len(out)
            out.extend(data[start:start+length])
        for owner, offset, dest in refs:
            struct.pack_into('<I', out, mapping[owner]+offset, mapping[dest])
        return mapping[header]

    def clip(self, index):
        normalized = bytearray(16)
        normalized_header = self.copy(index, normalized)
        return normalized_header, normalized


class Archive:
    def __init__(self, path, patched=False, *, integrated=False):
        self.raw = path.read_bytes()
        magic, version, count = struct.unpack_from('<4sHH', self.raw)
        check((magic, version) == (b'ARC\0', 17), f'Unexpected W02 archive version in {path}')
        self.entries = {}
        self.by_name = {}
        for index in range(count):
            raw_name, kind, size, flags, offset = struct.unpack_from('<64s4I', self.raw, 12+80*index)
            name = raw_name.split(b'\0')[0].decode('ascii').replace('/', '\\')
            if integrated:
                name = name.casefold()
                check(all(part not in ('', '.', '..') for part in name.split('\\')), 'Invalid W02 path')
            check(offset >= 12+80*count and offset+size <= len(self.raw) and
                  (name, kind) not in self.entries, f'Invalid {name}')
            self.entries[name, kind] = flags, self.raw[offset:offset+size]
            if name in (W02, HIT, PRIVATE, INTEGRATED):
                check(name not in self.by_name and (patched or name != PRIVATE), f'Conflicting {name}')
                self.by_name[name] = (name, kind)
        if integrated:
            check(set(self.by_name) == {INTEGRATED} and self.by_name[INTEGRATED][1] == 0x76820d81,
                  f'Expected private LMT only, no shared W02 motion or hit shapes in {path}')
        else:
            check(set(self.by_name) == ({W02, HIT, PRIVATE} if patched else {W02, HIT}), f'Missing W02 data in {path}')

    def get(self, key):
        flags, payload = self.entries[self.by_name[key]]
        blob = zlib.decompress(payload)
        check(len(blob) == flags & 0x3fffffff, f'Invalid {key}')
        return blob


def relocate(stock, hammer, frontier):
    banks = [Motions(a.get(W02)) for a in (stock, hammer, frontier)]
    base, rise, fz = (bank.slots for bank in banks)
    check((len(base), len(rise), len(fz)) == (256, 298, 256), 'Unexpected W02 bank layout')
    check(stock.get(HIT) == frontier.get(HIT), 'Frontier also changed the hit shapes')
    for i, p in enumerate(base):
        if p:
            native = banks[0].clip(i)
            for bank in banks[1:]:
                check(bank.slots[i] and bank.clip(i) == native,
                      f'Changed retail motion {i}')
    own = [i for i, p in enumerate(fz) if p and not base[i]]
    clashes = [i for i in own if rise[i]]
    check((sum(map(bool, base)), sum(map(bool, rise)), len(own), len(clashes)) == (88, 276, 69, 58)
          and max(own) < 128, 'Unexpected motion ownership')
    # Keep the original slot numbers but no native female-slot aliases in the new bank.
    private = bytearray(struct.pack('<4sHH1024x', b'LMT\0', 67, 256))
    for i in own:
        struct.pack_into('<I', private, 8+i*4, banks[2].copy(i, private))
    private.extend(bytes(-len(private) % 16))
    moved = Motions(private)
    for i in own:
        check(moved.clip(i) == banks[2].clip(i), f'Failed to relocate Frontier motion {i}')
    print(f'Retail 88, Rise additions 188, Frontier additions {len(own)}, overlaps {len(clashes)}')
    return private


def merged_archive(stock, frontier, hammer, private):
    # Build an ARC delta. Retail entries are supplied by the original archive.
    check(len(stock.entries) == 172 and len(frontier.entries) == 287 and
          list(frontier.entries)[:172] == list(stock.entries), 'Unexpected Frontier W02 layout')
    check(hammer.by_name == frontier.by_name == stock.by_name, 'Unexpected W02 member types')
    expected = dict(frontier.entries)
    for key in hammer.by_name.values():
        expected[key] = hammer.entries[key]
    expected[PRIVATE, stock.by_name[W02][1]] = 0x40000000 | len(private), zlib.compress(private, 9)
    delta = {k: v for k, v in expected.items() if stock.entries.get(k) != v}
    restored = stock.entries | delta
    check(len(delta) == 119 and list(restored.items()) == list(expected.items()),
          'Unexpected ARC member union')
    out = bytearray(32768)
    struct.pack_into('<4sHH', out, 0, b'ARC\0', 17, len(delta))
    for i, ((name, kind), (flags, payload)) in enumerate(delta.items()):
        struct.pack_into('<64s4I', out, 12+80*i, name.encode('ascii'), kind, len(payload), flags, len(out))
        out.extend(payload)
    print(f'W02 delta {len(delta)} entries, restored {len(restored)}, {len(out)} bytes')
    return out


def data_section(wasm):
    check(wasm[:8] == b'\0asm\x01\0\0\0', 'Unsupported WASM module')
    offset = 8
    while offset < len(wasm):
        section = wasm[offset]
        offset += 1
        length = 0
        for shift in range(0, 35, 7):
            n = wasm[offset]
            offset += 1
            length |= (n & 127) << shift
            if n < 128:
                break
        else:
            raise ValueError('Invalid WASM section size')
        check(offset+length <= len(wasm), 'Truncated WASM section')
        if section == 11:
            return offset, offset+length
        offset += length
    raise ValueError('No WASM data section')


# Explicit versions keep the private-bank checker scoped to tested releases.
CURRENT_FRONTIER = '2.2.1'
INTEGRATED_RELEASES = {'2.0.1', '2.2.0', CURRENT_FRONTIER}


def verify_integrated(source, version=CURRENT_FRONTIER):
    """Inspect a supported Frontier release without copying a Rise asset or rewriting its WASM."""
    # The legacy CLI runs standalone. Only the registry calls this verifier.
    from registry import read_manifest, same_field

    mod = read_manifest(source/'mod.ini')['mod']
    check(version in INTEGRATED_RELEASES, 'Unsupported integrated Frontier version')
    expected = {'id': 'frontier-five', 'version': version, 'game': '1.4.0',
                'kind': 'wasm', 'wasm': 'mod.wasm'}
    check(all(same_field(k, mod.get(k), v) for k, v in expected.items()) and mod.getint('api') == 1,
          f'Expected frontier-five {version} with mod.wasm for GU 1.4.0 and API 1')
    wasm = (source/'mod.wasm').read_bytes()
    a, b = data_section(wasm)
    marker = b'{"icons":'
    check(wasm.count(marker, a, b) == 1, 'Expected one embedded style batch')
    start = wasm.index(marker, a, b)
    styles = json.loads(wasm[start:wasm.index(b'\0', start, b)])['styles']
    found = [s for s in styles if s['id'] == 51002]
    check(len(found) == 1 and found[0]['weapon'] == 2 and
          found[0].get('motion_banks') == [INTEGRATED], 'Unexpected Frontier 51002 private motion route')
    moves = found[0]['moves']
    check(len(moves) == len({m['id'] for m in moves}) == 30, 'Expected 30 distinct hammer moves')
    bank = Motions(Archive(source/ARC, integrated=True).get(INTEGRATED))
    check(len(bank.slots) == 256 and sum(map(bool, bank.slots)) == 69 and not any(bank.slots[128:]),
          'Expected 69 private motions in the first half of W02')
    offsets = [v for v in bank.slots if v]
    check(len(set(offsets)) == 69 and
          all(8 + 4*len(bank.slots) <= v <= len(bank.data)-64 for v in offsets),
          'Invalid private W02 clip headers')
    for slot, ptr in enumerate(bank.slots):
        if ptr:
            bank.clip(slot)
    for move in moves:
        slot = move['motion'] - 8000
        check(0 <= slot < 128 and bank.slots[slot] and
              0 <= move.get('start', 0) < move['end'] < u32(bank.data, bank.slots[slot]+8),
              f'Invalid private motion for move {move["id"]}')


def route(wasm, private):
    # Only the fixed-width JSON data changes. No code or WASM offsets are rewritten.
    a, b = data_section(wasm)
    marker = b'{"icons":'
    check(wasm.count(marker, a, b) == 1, 'Expected one embedded style batch')
    start = wasm.index(marker, a, b)
    stop = wasm.index(b'\0', start, b)
    batch = json.loads(wasm[start:stop])
    check([w['weapon'] for w in batch['weapons']] == [16, 17] and
          [s['id'] for s in batch['styles']] == [51002, 51003, 51212, 53016, 53017],
          'Expected the standard W16/W17 release')
    style = batch['styles'][0]
    check(style['weapon'] == 2 and len(style['moves']) == 25 and 'motion_banks' not in style,
          'Unexpected hammer style')
    slots = Motions(private).slots
    used = set()
    for m in style['moves']:
        bank, slot = divmod(m['motion'], 1000)
        check(bank == 5 and slot < 128 and slots[slot] and
              struct.unpack_from('<I', private, slots[slot]+8)[0] > m['end'],
              f'Invalid private slot for move {m["id"]}')
        m['motion'] = 8000 + slot
        used.add(slot)
    check(len(used) == 15, 'Unexpected motion references')
    style['motion_banks'] = [PRIVATE]
    # Relink 1.0-preview deserializes Branch as either a map or a four-element
    # sequence. Encode the first two in field order to fit the original byte count.
    keys = ('from', 'to', 'button', 'move_id')
    branches = style['moves'][0]['branches']
    for i in range(2):
        check(tuple(branches[i]) == keys, 'Unexpected branch fields')
        branches[i] = [branches[i][key] for key in keys]
    encoded = json.dumps(batch, ensure_ascii=False, separators=(',', ':')).encode('utf8')
    check(len(encoded) <= stop-start, 'No room for the private motion route')
    print(f'Frontier 51002 routed {len(style["moves"])} moves / {len(used)} clips to {PRIVATE}')
    return wasm[:start] + encoded.ljust(stop-start) + wasm[stop:]


def build(source, out, hammer_mod, hammer_assets, stock):
    source, out, hammer_mod, hammer_assets, stock = [
        p.resolve() for p in (source, out, hammer_mod, hammer_assets, stock)]
    check(not out.exists() and not any(out.is_relative_to(p) for p in
          (source, hammer_mod, hammer_assets, stock)), 'Choose a fresh staging directory')
    module(source, 'frontier-five', '1.2.0', 'wasm', ('mod.wasm',))
    module(hammer_mod, 'rise-hammer', '0.8.9', 'native', ('hammer.dll', 'librise_hammer.so'))
    base, hm, fz = (Archive(p/ARC) for p in (stock, hammer_assets, source))
    private = relocate(base, hm, fz)
    patched = route((source/'mod.wasm').read_bytes(), private)
    archive = merged_archive(base, fz, hm, private)
    dest = out/'runtime_mods/frontier-five'

    def omit(dirname, names):
        parent = Path(dirname)
        for name in names:
            p = parent/name
            check(not (p.is_symlink() or p.is_junction()), f'Unexpected link {p}')
        return {n for n in names if (parent/n).relative_to(source) in (ARC, Path('mod.wasm'))}

    out.mkdir(parents=True)
    shutil.copytree(source, dest, ignore=omit)
    for path, data in ((dest/ARC, archive), (dest/'mod.wasm', patched)):
        with path.open('xb') as f:
            f.write(data)
    print('Local copy:', dest)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source', type=Path, help='Expanded original frontier-five directory')
    cli.add_argument('out', type=Path, help='New staging directory, outside the source and game')
    cli.add_argument('--hammer-mod', type=Path, required=True, help='Expanded rise-hammer directory')
    cli.add_argument('--hammer-assets', type=Path, required=True, help='RiseHammer containing romfs/')
    cli.add_argument('--stock', type=Path, required=True, help='GU 1.4.0 dump containing romfs/')
    args = cli.parse_args()
    build(args.source, args.out, args.hammer_mod, args.hammer_assets, args.stock)
