#!/usr/bin/env python3
"""Ship one linked WASM combat mod and the original Pub plugin in one ZIP."""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT/'tests'), str(ROOT/'src/shared')]
from build import build_controllers
from build_support import compile_guest
from verify_payloads import HUNTS, check, digest
from verify_wasm import MOD, ENTRY, PARTS, PUB, check_archive, check_bundle, encode

DEFAULT = ROOT/'dist/纯WASM/FZ-Monters-WASM.zip'


def build_wasm(stage, relink):
    """No menu build, no intermediate mod manifests or separate WASM binaries."""
    env = build_controllers(stage, dict(os.environ, FZ_RELINK_SOURCE=str(relink)), unified=True)
    folder = stage/'runtime_mods'/MOD
    folder.mkdir(parents=True)
    out = stage/'combat'
    out.mkdir()
    content = dict(items=[], monsters=[], maps=[], quests=[])
    objects = []
    for owner, (unit, species) in PARTS.items():
        source = stage/'parts'/owner
        part = json.loads((source/'content.json').read_bytes())
        check([m['id'] for m in part['monsters']] == species, owner)
        for key, values in part.items():
            content[key].extend(values)
        objects.append(stage/unit/'controller.o')
        for path in sorted(source.rglob('*')):
            if not path.is_file() or path == source/'content.json':
                continue
            target = folder/path.relative_to(source)
            check(not target.exists(), f'Combat asset collision: {target}')
            target.parent.mkdir(parents=True, exist_ok=True)
            path.rename(target)
    blob = encode(content)
    for dest in (out, folder):
        (dest/'content.json').write_bytes(blob)
    literal = json.dumps(blob.decode('utf-8'), ensure_ascii=False)
    (out/'registration.h').write_text('static const char content[]='+literal+';\n', encoding='utf-8')
    shutil.copyfile(ROOT/'src/combat/mod.ini', folder/'mod.ini')
    # Optional Effekseer V1 assets. They are supplementary and the existing
    # scene path remains available on old hosts.
    shutil.copytree(ROOT/'assets/vfx/effects', folder/'effects', symlinks=True)
    compile_guest(ROOT/'src/combat/main.c', out, folder/ENTRY, objects=objects, relink=relink)
    return folder.parent, env


def stage_pub(runtime):
    """Keep the plugin intact and route the six packaged hunts through one ID."""
    source = ROOT/'assets'/PUB
    target = runtime/PUB
    target.mkdir()
    for name in ('mod.ini', 'collections.dll', 'libcollections.so'):
        shutil.copyfile(source/name, target/name)
    # mod_loaded() compares exact IDs. Preserve all unrelated rows and line endings.
    owners = {name.encode() for name in PARTS}
    quests = {str(qid).encode() for qid in HUNTS}
    with (target/'hunts.tsv').open('xb') as out:
        for line in (source/'hunts.tsv').read_bytes().splitlines(keepends=True):
            owner, sep, rest = line.partition(b'\t')
            if owner in owners and rest.partition(b'\t')[0] in quests:
                line = MOD.encode() + sep + rest
            out.write(line)
        # Active since the pinned Pub inputs (Monster-Ports 05da9059).
        # The original plugin ignores this row when Black Gravios isn't loaded.
        out.write(b'black-gravios\t12000261\t261\tmh.legacy\t3\t17\n')


def pack(path, runtime, hashes, notice):
    # Extract directly into runtime_mods. Keep the SDK notice in the ZIP comment.
    with ZipFile(path, 'x') as archive:
        archive.comment = notice
        for name in sorted(hashes):
            info = ZipInfo(name, (2027, 1, 2, 0, 0, 0))
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, (runtime/name).read_bytes(), compress_type=ZIP_DEFLATED, compresslevel=6)
    check_archive(path, hashes, notice)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--relink', type=Path,
                        default=os.getenv('FZ_RELINK_SOURCE') or os.getenv('RELINK_SOURCE') or ROOT.parent/'MHGUXX-Relink',
                        help='MHGUXX-Relink source checkout with the V2 monster API')
    parser.add_argument('--out', type=Path, default=DEFAULT, help='destination ZIP')
    parser.add_argument('--test', action='store_true', help='exercise the linked guest with Node')
    parser.add_argument('--rust', action='store_true', help='also sample reaction tracks with Relink and offline Cargo')
    parser.add_argument('--wamr', action='store_true', help='also test with Relink WAMR on Linux x86_64')
    args = parser.parse_args()
    relink = args.relink.resolve()
    sdk = relink/'sdk/runtime-mod'
    for file in (sdk/'rmod_check.py', sdk/'wasm/rmod_wasm.h', sdk/'rmod_grip.py',
                 relink/'runtime/mod_native_monster.h', relink/'LICENSE'):
        if not file.is_file():
            parser.error(f'Missing Relink input {file}')
    if 'RM_ACTION_REACTION_TRACK' not in (relink/'runtime/mod_native_monster.h').read_text('utf-8'):
        parser.error('This Relink checkout lacks the reaction tracks used by Toa')
    target = args.out.absolute()
    if target.suffix.lower() != '.zip' or target.is_symlink():
        parser.error('Choose a regular .zip destination')
    target.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix='.fz-wasm-', dir=target.parent) as temp:
        stage = Path(temp)
        runtime, env = build_wasm(stage, relink)
        stage_pub(runtime)
        hashes = check_bundle(runtime, relink)
        if args.test or args.rust or args.wamr:
            extra = [flag for flag, enabled in (('--rust', args.rust), ('--wamr', args.wamr)) if enabled]
            subprocess.run([sys.executable, '-B', ROOT/'tests/run_wasm.py', '--build', stage, *extra],
                           cwd=ROOT, env=env, check=True)
        ready = stage/target.name
        pack(ready, runtime, hashes, b'MHGUXX-Relink SDK\n' + (relink/'LICENSE').read_bytes())
        if target.exists() and target != DEFAULT:
            check(digest(target) == digest(ready), f'Existing ZIP differs, choose a new --out: {target}')
        else:
            ready.replace(target)
    print(f'{target} ({target.stat().st_size:,} bytes)')
    print(f'SHA-256 {digest(target)}')


if __name__ == '__main__':
    main()
