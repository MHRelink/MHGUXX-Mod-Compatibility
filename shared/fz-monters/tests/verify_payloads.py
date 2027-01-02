#!/usr/bin/env python3
"""Check both extracted payloads and the exact bytes stored in their ZIP files."""
import argparse
from configparser import ConfigParser
from hashlib import sha256
import json
from pathlib import Path, PureWindowsPath
import struct
import subprocess
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'src/shared'))
import frontier_quest as quest
import icon_tex
from PIL import Image

RELEASE = '2027.01.01-toa.1'
VERSIONS = {'hunt-collections': '1.3.0', 'hypnoc-forest': '0.4.0', 'mhfz-em140': '0.8.0', 'mhfz-em150': '0.2.0'}
ENTRIES = {
    'WASM': {'hypnoc-forest': 'mod.wasm', 'mhfz-em140': 'shiginryu.wasm', 'mhfz-em150': 'toa.wasm'},
    'Windows-x64': {'hypnoc-forest': 'hypnoc.dll', 'mhfz-em140': 'shiginryu.dll', 'mhfz-em150': 'toa.dll'},
}
# ID -> species, stars, map, starting room, unlock, icon, concrete model, Simplified Chinese title
HUNTS = {
    11914001: (330, 1, 3, 8, 11106, 19841, 'em074_01', '雪山流银'),
    11914002: (586, 4, 16, 1, 11408, 19842, 'em074_02', '圣域的银刃'),
    11915001: (150, 4, 3, 8, 11408, 19850, 'em150_00', '雪山冻王'),
    11974001: (174, 1, 78, 7, 11106, 19774, 'em174_00', '树海的催眠曲'),
    11974002: (430, 2, 78, 7, 11203, 19778, 'em174_01', '树海的苍蓝求偶歌'),
    11974003: (686, 3, 78, 7, 11302, 19782, 'em174_02', '银羽掠过树海'),
}
OLD_TEX = '9b8eb4874a8478f9bd4e97b4483f3f1b12f5c92563d3a7f99d877c2206df7570'


def check(ok, detail):
    if not ok:
        raise ValueError(str(detail))


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def files(path):
    result = {}
    for p in sorted(path.rglob('*')):
        check(not p.is_symlink(), f'Unexpected symbolic link {p}')
        if p.is_file():
            result[p.relative_to(path).as_posix()] = digest(p)
    check(len(result) == len({name.casefold() for name in result}), 'Case collision')
    return result


def config(path):
    parser = ConfigParser(interpolation=None)
    parser.read_string(path.read_text(encoding='utf-8-sig'))
    check(parser.sections() == ['mod'], path)
    return dict(parser['mod'])


def check_icon(nx, tex, tag, code):
    check(tex['code'] == code, tag)
    icon = nx / (tex['path'].replace('\\', '/') + '.tex')
    check(icon.stem == tag, icon)
    raw = icon.read_bytes()
    check(len(raw) == 65560 and struct.unpack_from('<II', raw, 16) == (65536, 0), icon)
    with Image.open(ROOT / 'assets/icons' / (tag + '.png')) as source:
        check(source.size == (128, 128), icon)
        check(icon_tex.decode(raw) == source.convert('RGBA').tobytes(), f'Pixel mismatch {icon}')
    if tag.startswith('em074'):
        # Restoring just the length to zero must recover the original mod6 file.
        check(sha256(raw[:16] + bytes(4) + raw[20:]).hexdigest() == OLD_TEX, icon)


def check_hunt(nx, entry, monster):
    qid = entry['quest_id']
    species, rank, stage, area, mirror, code, tag, title = HUNTS[qid]
    check(monster['id'] == entry['required_species'] == species, qid)
    check(entry['star'] == 10 + rank and entry['icons'] == [code], qid)
    check(entry['unlock'] == {'kind': 'mirror', 'quest_id': mirror}, qid)
    check_icon(nx, monster['texture'], tag, code)
    check((nx / 'arc/enemy' / (tag + '.arc')).is_file(), tag)
    ext = (nx / f'loc/quest/questData/questData_{qid}.ext').read_bytes()
    check(len(ext) == 369 and struct.unpack_from('<I', ext, 12)[0] == qid, qid)
    check(ext[18] == rank + 10 and ext[20] == stage, qid)
    check(all(struct.unpack_from('<H', ext, off)[0] == species for off in (32, 100)), qid)
    data = (nx / f'loc/arc/quest/q{qid}.arc').read_bytes()
    languages, spawns = set(), []
    suffix = {quest.MESSAGE: '.gmd', quest.EXT: '.ext', quest.LINK: '.qdl'}
    for name, kind, _, _, read in quest.members(data):
        if kind == quest.BOSS_SET and name.endswith(tag):
            spawns.append(struct.unpack_from('<I', read(), 12)[0])
        if kind in suffix:
            rel = PureWindowsPath(name).with_suffix(suffix[kind]).as_posix()
            check((nx / rel).read_bytes() == read(), rel)
        if kind == quest.MESSAGE:
            lang = name.split('\\')[0]
            languages.add(lang)
            strings = quest.quest_messages(read())[1]
            check(not any('０' <= c <= '９' for s in strings for c in s),
                  f'Full-width numeral missing from the GU quest font in {name}')
            if qid in (11914001,11915001) and lang in ('chS','chT'):
                region = '雪山8区' if lang=='chS' else '雪山8區'
                check(region in ''.join(strings), f'Missing Area 8 briefing in {name}')
            if lang == 'chS':
                check(strings[0] == title, title)
    check(spawns == [area] and languages == set('chS chT eng fre ger ita spa'.split()), qid)


def check_runtime(runtime, variant, *, archived=False):
    actual = files(runtime)
    expected = json.loads((ROOT / 'tests/expected-files.json').read_bytes())
    # Keep the archived 2027.01.01-toa.1 checks intact. A standalone
    # rebuild of current sources uses the same mesh format as the linked mod.
    if not archived:
        shared = json.loads((ROOT/'tests/expected-vfx.json').read_bytes())
        for owner, name in [('mhfz-em140','silver.bin'), ('mhfz-em150','frost.bin'), ('mhfz-em150','frost.rgba')]:
            expected[f'{owner}/{name}'] = shared[name]
    entries = ENTRIES[variant]
    paths = set(expected) | {f'{mod}/mod.ini' for mod in entries} | {
        f'{mod}/{filename}' for mod, filename in entries.items()}
    check(set(actual) == paths, f'Unexpected or missing files {paths ^ set(actual)}')
    for name, value in expected.items():
        check(actual[name] == value, f'Resource changed: {name}')
    check({p.name for p in runtime.iterdir()} == VERSIONS.keys(), 'Module directories')
    rows = {}
    for line in (runtime / 'hunt-collections/hunts.tsv').read_text(encoding='utf-8-sig').splitlines():
        if not line or line.startswith('#'):
            continue
        row = line.split('\t')
        check(len(row) == 6 and int(row[1]) not in rows, line)
        rows[int(row[1])] = row
    seen = set()
    for mod, version in VERSIONS.items():
        folder = runtime / mod
        ini = config(folder / 'mod.ini')
        check(ini['id'] == mod and ini['version'] == version and ini['game'] == '1.4.0', ini)
        if mod == 'hunt-collections':
            continue
        filename = entries[mod]
        raw = (folder / filename).read_bytes()
        check(b'Field test ' not in raw and b'MHGU_KILL_AFTER' not in raw,
              f'Instrumented test controller in release: {filename}')
        if variant == 'WASM':
            check(ini['kind'] == 'wasm' and ini['wasm'] == filename, ini)
            check(not any(k.startswith('native') for k in ini), ini)
            check(raw.startswith(b'\0asm\x01\0\0\0'), filename)
        else:
            check(ini['kind'] == 'native' and 'wasm' not in ini, ini)
            check(ini['native'] == ini['native_windows_x86_64'] == filename, ini)
            check(ini['native_abi_min'] == ini['native_abi_max'] == '17', ini)
            pe = struct.unpack_from('<I', raw, 60)[0]
            check(raw[:2] == b'MZ' and raw[pe:pe + 6] == b'PE\0\0\x64\x86', filename)
            check(all(symbol in raw for symbol in (b'rmod_abi_min\0', b'rmod_abi_max\0',
                       b'rmod_init\0', b'rm_native_register_monsters_v2\0')), filename)
        blob = (folder / 'content.json').read_bytes()
        check(raw.count(blob) == 1, f'Embedded registration mismatch in {filename}')
        data = json.loads(blob)
        if mod == 'mhfz-em150':
            controller = data['monsters'][0]['controller']
            clips = controller.get('reaction_tracks', [])
            check(controller.get('reaction_frames') == 960 and
                  [c['id'] for c in clips] == list(range(190, 196)) and
                  sum(c['frames'] for c in clips) == 676, f'Missing hunter reactions in {filename}')
        for hunt, actor in zip(data['quests'], data['monsters'], strict=True):
            qid = hunt['quest_id']
            check(qid not in seen, qid)
            seen.add(qid)
            species, rank, stage = HUNTS[qid][:3]
            check(rows[qid] == [mod, str(qid), str(species), 'mh.legacy', str(rank), str(stage)], rows[qid])
            check_hunt(folder / 'romfs/nativeNX', hunt, actor)
    check(seen == HUNTS.keys() and seen <= rows.keys(), seen)
    command = [sys.executable, '-B', ROOT / 'vendor/relink/rmod_check.py',
               *(runtime / mod for mod in VERSIONS)]
    result = subprocess.run(command, capture_output=True, text=True, encoding='utf-8')
    print(result.stdout, end='')
    check(result.returncode == 0 and 'rmod_check: 0 error(s), 0 warning(s)' in result.stdout,
          result.stderr or result.stdout)
    print(f'PASS {variant} | {len(actual)} runtime files, 6 hunts, 42 locales, 6 icon round trips')
    return actual


def check_dist(dist):
    archives = {}
    for variant in ENTRIES:
        base = dist / f'FZ-Monters-{variant}'
        runtime = base / 'runtime_mods'
        payload = check_runtime(runtime, variant, archived=True)
        manifest = json.loads((base / 'manifest.json').read_bytes())
        check(manifest['variant'] == variant and manifest['release'] == RELEASE, variant)
        check(manifest['sha256'] == payload and manifest['modules'] == VERSIONS, variant)
        check(manifest.get('requires') == ['controller.reaction_tracks', 'RM_ACTION_REACTION_TRACK'], variant)
        check(manifest['quest_ids'] == sorted(HUNTS), variant)
        path = dist / f'FZ-Monters-Integrated-{variant}-{RELEASE}.zip'
        contents = files(base)
        with ZipFile(path) as archive:
            check(archive.namelist() == sorted(contents), f'Member list differs in {path}')
            for info in archive.infolist():
                check(sha256(archive.read(info)).hexdigest() == contents[info.filename], info.filename)
        archives[path.name] = digest(path)
        print(f'PASS readback | {path.name} | {archives[path.name]}')
    sums = (dist / 'SHA256SUMS.txt').read_text(encoding='utf-8')
    check(sums == ''.join(f'{value}  {name}\n' for name, value in sorted(archives.items())),
          'SHA256SUMS.txt differs from archives')
    check(json.loads((dist / 'manifest.json').read_bytes()) ==
          {'release': RELEASE, 'modules': VERSIONS, 'quest_ids': sorted(HUNTS), 'sha256': archives},
          'Release manifest differs from archives')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dist', type=Path, default=ROOT / 'dist')
    parser.add_argument('--runtime', type=Path)
    parser.add_argument('--variant', choices=ENTRIES, default='WASM')
    args = parser.parse_args()
    if args.runtime:
        check_runtime(args.runtime, args.variant)
    else:
        check_dist(args.dist)
