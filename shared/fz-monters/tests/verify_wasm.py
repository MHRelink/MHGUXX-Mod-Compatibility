"""Verify the linked WASM combat mod and its companion Hunters' Pub plugin."""
from configparser import ConfigParser
from hashlib import sha256
import json
from pathlib import Path
import shutil
import subprocess
import sys
from zipfile import ZipFile

from verify_payloads import ROOT, HUNTS, check, check_hunt, files

MOD = 'mhfz-em140'
ENTRY = 'fz-monters.wasm'
PUB = 'hunt-collections'
# Each original registration is also the reference for a slice of the combined JSON.
PARTS = {
    'hypnoc-forest': ('hypnoc', [174, 430, 686]),
    'mhfz-em140': ('shiginryu', [330, 586]),
    'mhfz-em150': ('toa', [150]),
}


def encode(data):
    return json.dumps(data, ensure_ascii=False, allow_nan=False, separators=(',', ':')).encode()


def check_combined(folder):
    inventory = files(folder)
    expected = json.loads((ROOT/'tests/expected-files.json').read_bytes())
    resources = {}
    for path, value in expected.items():
        owner, _, name = path.partition('/')
        if owner not in PARTS or name == 'content.json':
            continue
        check(name not in resources, f'Shared asset collision: {name}')
        resources[name] = value
    updates = json.loads((ROOT/'tests/expected-vfx.json').read_bytes())
    check({k for k in updates if not k.startswith('effects/')} == {'frost.bin','frost.rgba','silver.bin'},
          'Unexpected replacements outside the effects folder')
    resources.update(updates)
    check(folder.name == MOD and set(inventory) == set(resources) | {'mod.ini', 'content.json', ENTRY},
          f'Unexpected combat payload: {set(inventory) ^ (set(resources) | {"mod.ini", "content.json", ENTRY})}')
    for name, value in resources.items():
        check(inventory[name] == value, f'Changed resource: {name}')
    ini = ConfigParser(interpolation=None)
    ini.optionxform = str
    ini.read_string((folder/'mod.ini').read_text('utf-8'))
    conflicts = (set(PARTS) - {MOD}) | {'fz-monters'}
    check(ini.sections() == ['mod', 'conflicts'] and dict(ini['conflicts']) == dict.fromkeys(conflicts, '*'), 'Conflicts')
    check(all(ini['mod'].get(k) == v for k, v in dict(id=MOD, version='1.2.0', wasm=ENTRY, kind='wasm', api='1', game='1.4.0').items()),
          'Expected one WASM entry')
    raw = (folder/ENTRY).read_bytes()
    blob = (folder/'content.json').read_bytes()
    check(raw.startswith(b'\0asm\x01\0\0\0') and raw.count(blob) == 1 and 0 < len(blob) <= 1 << 20,
          'WASM content registration')
    check(b'Field test ' not in raw and b'MHGU_KILL_AFTER' not in raw, 'Test-only controller')
    data = json.loads(blob)
    check(set(data) == {'items', 'monsters', 'maps', 'quests'}, 'Unexpected registration keys')
    for key, total in [('items',101), ('monsters',6), ('maps',1), ('quests',6)]:
        field = 'quest_id' if key == 'quests' else 'id'
        check(len(data[key]) == len({r[field] for r in data[key]}) == total, f'Duplicate or missing {key}')
    check({q['quest_id'] for q in data['quests']} == set(HUNTS), 'Quest IDs')
    check([m['id'] for m in data['maps']] == [78], 'Forest stage')
    for hunt, monster in zip(data['quests'], data['monsters'], strict=True):
        check(hunt['category']=='hub' and monster['controller']['callback'], hunt['quest_id'])
        check_hunt(folder/'romfs/nativeNX', hunt, monster)
    # Recreate the three original payloads from the single shipped registration.
    # This also checks every motion track, attack row, material and drop table.
    start = 0
    for owner, (_, species) in PARTS.items():
        n = len(species)
        count = {'hypnoc-forest': 53, 'mhfz-em140': 32, 'mhfz-em150': 16}[owner]
        part = dict(items=data['items'][start:start+count],
                    monsters=[m for m in data['monsters'] if m['id'] in species])
        if 174 in species:
            part['maps'] = data['maps']
        part['quests'] = [q for q in data['quests'] if q['required_species'] in species]
        check(len(part['monsters']) == n and sha256(encode(part)).hexdigest() == expected[owner+'/content.json'],
              f'Changed gameplay registration for {owner}')
        start += count
    silver = (folder/'silver.rgba').read_bytes()
    check(all(not any(silver[4*(y*1024+512):4*(y*1024+768)]) for y in range(768,1024)), 'Mist tile in use')
    if validator := shutil.which('wasm-validate'):
        subprocess.run([validator, folder/ENTRY], check=True)
    print(f'PASS {MOD} | {len(inventory)} files, 1 WASM, {len(blob)} registration bytes, 6 hunts, 101 items, 42 locales')
    return inventory


def check_pub(folder):
    expected = json.loads((ROOT/'tests/expected-files.json').read_bytes())
    baseline = {path.split('/', 1)[1]: value for path, value in expected.items() if path.startswith(PUB+'/')}
    source = ROOT/'assets'/PUB
    check(files(source) == baseline, 'Original Pub assets have changed')
    inventory = files(folder)
    check(inventory.keys() == baseline.keys(), 'Unexpected Pub payload')
    for name in ('mod.ini', 'collections.dll', 'libcollections.so'):
        check(inventory[name] == baseline[name], f'Changed Pub file: {name}')
    before = (source/'hunts.tsv').read_bytes().splitlines(keepends=True)
    after = (folder/'hunts.tsv').read_bytes().splitlines(keepends=True)
    check(len(after) == len(before) + 1 and after[-1] == b'black-gravios\t12000261\t261\tmh.legacy\t3\t17\n',
          'Missing or invalid Black Gravios route')
    seen = set()
    for old, new in zip(before, after[:-1], strict=True):
        original, _, tail = old.partition(b'\t')
        if original.decode() not in PARTS:
            check(old == new, 'Unrelated Pub entry changed')
            continue
        check(new == MOD.encode() + b'\t' + tail, 'Only Pub owner IDs may change')
        _, quest, species, group, stars, stage = new.decode().split()
        qid = int(quest)
        check(qid in HUNTS and qid not in seen, f'Unexpected or repeated Pub quest: {qid}')
        seen.add(qid)
        check(group == 'mh.legacy' and (int(species), int(stars), int(stage)) == HUNTS[qid][:3], new)
        check(int(species) in PARTS[original.decode()][1], f'Incorrect original owner: {qid}')
    check(seen == HUNTS.keys(), f'Unrouted Pub quests: {HUNTS.keys() - seen}')
    print(f'PASS {PUB} | original manifest and libraries, 6 FZ hunts, 7 external routes')
    return inventory


def check_sdk(relink, *folders):
    checker = relink/'sdk/runtime-mod/rmod_check.py'
    result = subprocess.run([sys.executable, '-B', checker, *folders], capture_output=True, text=True, encoding='utf-8')
    print(result.stdout, end='')
    check(result.returncode == 0 and 'rmod_check: 0 error(s), 0 warning(s)' in result.stdout, result.stderr or result.stdout)


def check_bundle(runtime, relink):
    check({p.name for p in runtime.iterdir()} == {MOD, PUB}, 'Expected one combat folder and one Pub folder')
    combat = check_combined(runtime/MOD)
    pub = check_pub(runtime/PUB)
    check_sdk(relink, runtime/MOD, runtime/PUB)
    return {f'{mod}/{name}': value for mod, inventory in ((MOD, combat), (PUB, pub))
            for name, value in inventory.items()}


def check_archive(archive, hashes, notice):
    with ZipFile(archive) as z:
        check(z.namelist() == sorted(hashes), 'Unexpected ZIP tree')
        check({p.split('/')[0] for p in hashes} == {MOD, PUB}, 'ZIP module folders')
        check([p for p in hashes if p.endswith('.wasm')] == [f'{MOD}/{ENTRY}'], 'Expected one combat WASM')
        check({p for p in hashes if p.endswith(('.dll', '.so'))} ==
              {f'{PUB}/collections.dll', f'{PUB}/libcollections.so'}, 'Only the Pub may ship native code')
        check(z.comment == notice, 'SDK licence mismatch')
        for name, expected in hashes.items():
            check(sha256(z.read(name)).hexdigest() == expected, name)
    print(f'PASS ZIP readback | 1 WASM + Pub, {len(hashes)} file hashes and CRCs')


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--relink', type=Path, default=ROOT.parent/'MHGUXX-Relink')
    args = parser.parse_args()
    if args.folder.name == MOD:
        check_combined(args.folder)
        check_sdk(args.relink, args.folder)
    else:
        check_bundle(args.folder, args.relink)
