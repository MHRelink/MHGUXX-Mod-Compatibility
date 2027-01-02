"""Check an installation archive against the locally installed GU tables."""
import configparser
from collections import Counter
import hashlib
import json
from pathlib import Path, PurePosixPath
import struct
import subprocess
import zipfile
import zlib

from newtype.build_test import VERSION, skill_index
from newtype.gu_catalog import item_text, native_data
from newtype.resources import originals

HERE = Path(__file__).resolve().parents[1]
PREFIX = 'runtime_mods/gu-levels/'


def members(data):
    assert data[:4] == b'ARC\0'
    for idx in range(struct.unpack_from('<H', data, 6)[0]):
        path, _, size, unpacked, start = struct.unpack_from('<64sIIII', data, 12 + 80 * idx)
        payload = zlib.decompress(data[start:start + size])
        assert len(payload) == unpacked & 0x3fffffff
        yield path.split(b'\0')[0].decode(), payload


def verify(path, temp):
    index = path.with_name("技能树索引.csv")
    if index.is_file():
        assert index.read_bytes() == skill_index()
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        assert z.testzip() is None and len(names) == len(set(names)) == 29
        assert all(n.startswith(PREFIX) and '..' not in PurePosixPath(n).parts and '\\' not in n for n in names)
        assert [n for n in names if n.endswith('.wasm')] == [PREFIX + 'graded.wasm']
        assert not any(n.endswith(('.log', 'recipes.bin', 'blacksmith.arc')) or 'graded-L' in n
                       or '/equipment/' in n or '/examples/' in n for n in names)

        def read(name):
            return z.read(PREFIX + name)

        cfg = configparser.ConfigParser()
        cfg.read_string(read('mod.ini').decode())
        assert cfg['mod']['version'] == VERSION and cfg['mod']['wasm'] == 'graded.wasm'
        assert cfg['mod']['id'] == 'gu-levels' and cfg['mod']['game'] == '1.4.0'
        assert read('NOTICE-mhgu-mods.txt') == (HERE / 'NOTICE').read_bytes()
        assert read('LICENSE-mhgu-ui.txt') == (HERE / 'vendor/mhgu-ui/LICENSE').read_bytes()
        wasm = temp / 'test.wasm'
        wasm.write_bytes(read('graded.wasm'))
        subprocess.run(['wasm-validate', wasm], check=True)
        assert b'GStats ' not in wasm.read_bytes()
        registry = json.loads(read('gu_levels_rm.json'))
        entries = {e['item_id']: e for e in registry['items']}
        craft = [r for r in registry['recipes'] if r.get('category') == '分级装饰品']
        assert len(craft) == 225
        assert Counter(entries[r['content_id']]['category'] for r in craft) == {
            '复合珠': 86, '冰原珠': 105, '秘传珠': 34}
        for r in craft:
            j = entries[r['content_id']]
            assert (r['grade'],r['level'],r['tree_id'],r['name']) == (
                j['slots'],j['level'],j['tree_id'],j['name'])
            assert not j['smithy']
            assert all(not 2638 <= m['item'] < 2991 for m in r['materials'])
            if j['category'] == '秘传珠':
                assert (j['slots'],j['level']) in ((2,1),(3,2))
                assert ('极' in j['name']) == (j['level'] == 2)
        fruit = [i for i,e in entries.items() if e['category'] == '技能果实']
        assert sorted(fruit) == list(range(16101,16132))
        assert all('猫猫探险' in entries[i]['description'] for i in fruit)
        assert read('secret.json') == (temp / 'secret.json').read_bytes()
        tables = {}
        for filename, count, stride in [('decoData.deco',251,5), ('skillTypeData.skt',206,19)]:
            payload = read('romfs/nativeNX/table/' + filename)
            assert payload[8:8+count*stride] == native_data(filename,count,stride)
            tables['table\\' + filename.split('.')[0]] = payload
        gmds = 0
        packed = set()
        original_decorations = set()
        original_skills = set()
        for filename in names:
            if not filename.endswith('.arc'):
                continue
            for name, member in members(z.read(filename)):
                if name in tables:
                    assert member == tables[name]
                    packed.add(name)
                if member.startswith(b'GMD\0'):
                    gmds += 1
                    lang, _, kind = name.split('\\')
                    kind = kind.removesuffix('_' + lang)
                    if kind in ('skillData','skillTypeData'):
                        native = originals(lang,kind)
                        length, = struct.unpack_from('<I',member,32)
                        assert member[-length:].decode().split('\0')[:len(native)] == native
                        original_skills.add((lang,kind))
                    elif kind == 'itemData' and lang in ('chS','chT'):
                        length, = struct.unpack_from('<I',member,32)
                        span = slice(2 * 2638, 2 * 2889)
                        assert member[-length:].decode().split('\0')[span] == item_text(lang)[span]
                        original_decorations.add(lang)
        assert packed == set(tables) and gmds >= 14
        assert original_skills == {(lang, 'skillData') for lang in ('chS', 'chT', 'eng', 'fre', 'ger', 'ita', 'spa')} | {
            ('chS', 'skillTypeData'), ('chT', 'skillTypeData')}
        assert original_decorations == {'chS','chT'}
    print(f'PASS  {path.name}  {len(names)} files, 1 WASM, {len(craft)} public recipes, '
          f'{len(fruit)} fruits, {gmds} GMD tables ({len(original_skills)} skill, '
          f'{len(original_decorations)} item verified), original signed GU rows')
    print('SHA256', hashlib.sha256(path.read_bytes()).hexdigest())
