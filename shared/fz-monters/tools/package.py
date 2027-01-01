#!/usr/bin/env python3
"""Build the WASM and Windows x64 releases independently of any installed game."""
import argparse
import json
import re
from pathlib import Path
from hashlib import sha256
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from stage_win64 import stage

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
from verify_payloads import RELEASE, ENTRIES, HUNTS, VERSIONS, check_dist, digest, files

STAMP = tuple(map(int, RELEASE.partition('-')[0].split('.'))) + (0, 0, 0)


def emit_json(path, data):
    path.write_bytes((json.dumps(data, ensure_ascii=False, sort_keys=True, indent=2) + '\n').encode())


def make_zip(path, paths):
    with ZipFile(path, 'x') as archive:
        for name, source in sorted(paths.items()):
            info = ZipInfo(name, STAMP)
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, source.read_bytes(), compress_type=ZIP_DEFLATED, compresslevel=6)
    print('Packed', path.name, path.stat().st_size, 'bytes', flush=True)


def release(build, out):
    out.mkdir()
    common = dict(release=RELEASE, modules=VERSIONS, quest_ids=sorted(HUNTS))
    archives = {}
    for variant in ENTRIES:
        base = out / f'FZ-Monters-{variant}'
        runtime = base / 'runtime_mods'
        if variant == 'WASM':
            shutil.copytree(build / 'runtime_mods', runtime)
        else:
            stage(build, runtime)
        emit_json(base / 'manifest.json', dict(common, variant=variant, game='1.4.0',
                  native_abi=17, requires=['controller.reaction_tracks', 'RM_ACTION_REACTION_TRACK'],
                  sha256=files(runtime)))
        note = (ROOT / 'docs/安装与切换.md').read_text(encoding='utf-8')
        note = note.replace('# FZ Monters · 安装与切换', f'# FZ Monters · {variant} · {RELEASE}', 1)
        (base / 'README.md').write_bytes(note.encode())
        shutil.copytree(ROOT / 'licenses', base / 'licenses')
        archive = out / f'FZ-Monters-Integrated-{variant}-{RELEASE}.zip'
        make_zip(archive, {p.relative_to(base).as_posix(): p for p in base.rglob('*') if p.is_file()})
        archives[archive.name] = digest(archive)
    emit_json(out / 'manifest.json', dict(common, sha256=archives))
    (out / 'SHA256SUMS.txt').write_bytes(''.join(
        f'{h}  {name}\n' for name, h in sorted(archives.items())).encode())
    check_dist(out)


def archive_previous(dist):
    """Move verified previous outputs together and leave unrelated files in place."""
    index=dist/'manifest.json'
    if index.is_symlink():raise ValueError(f'Unexpected symlink {index}')
    if not index.exists():return None
    record=json.loads(index.read_bytes())
    previous=record.get('release','')
    if not re.fullmatch(r'[0-9]{4}\.[0-9]{2}\.[0-9]{2}(?:-toa\.[1-9][0-9]*)?',previous) or previous>RELEASE:
        raise ValueError('Cannot archive an unknown or newer release')
    dest=dist/'history'/previous
    if previous!=RELEASE and (dest.parent.is_symlink() or dest.is_symlink() or dest.exists()):
        raise ValueError(f'History destination unavailable: {dest}')
    paths=[index,dist/'SHA256SUMS.txt']
    zipped=record['sha256']
    expected={f'FZ-Monters-Integrated-{v}-{previous}.zip' for v in ENTRIES}
    if expected!=zipped.keys():raise ValueError('Previous archive names differ')
    if paths[1].is_symlink() or paths[1].read_text()!= ''.join(f'{h}  {name}\n' for name,h in sorted(zipped.items())):
        raise ValueError('Previous checksums differ')
    for variant in ENTRIES:
        folder=dist/f'FZ-Monters-{variant}'
        path=dist/f'FZ-Monters-Integrated-{variant}-{previous}.zip'
        if folder.is_symlink() or path.is_symlink() or digest(path)!=zipped[path.name]:
            raise ValueError(f'Previous package changed {path}')
        with ZipFile(path) as z:
            if len(z.namelist())!=len(set(z.namelist())) or files(folder)!={n:sha256(z.read(n)).hexdigest() for n in z.namelist()}:
                raise ValueError(f'Local changes in {folder}')
            manifest=json.loads(z.read('manifest.json'))
            if manifest['variant']!=variant or any(record[k]!=manifest[k] for k in ('release','modules','quest_ids')):
                raise ValueError(f'Mismatched release metadata in {folder}')
        paths.extend([folder,path])
    if previous==RELEASE:return None
    src=dist/f'FZ-Monters-Source-{previous}.zip'
    side=src.with_suffix('.zip.sha256')
    if src.is_symlink() or side.is_symlink():
        raise ValueError('Link in previous source outputs')
    if src.exists() or side.exists():
        if side.read_text().strip()!=f'{digest(src)}  {src.name}':
            raise ValueError('Previous source archive changed')
        paths.extend([src,side])
    if any(p.is_symlink() for p in paths):raise ValueError('Link in previous outputs')
    dest.mkdir(parents=True)
    try:
        for p in paths:p.rename(dest/p.name)
    except BaseException:
        restore(dest,dist)
        raise
    return dest


def restore(previous,dist):
    if previous:
        for path in previous.iterdir():path.rename(dist/path.name)
        previous.rmdir()


def publish(out, dist):
    """Replace only these named outputs. Preserve other releases, user files and backups."""
    dist.mkdir(parents=True, exist_ok=True)
    old = out.parent / 'rollback'
    old.mkdir()
    managed=(dist/'manifest.json').is_file()
    previous = archive_previous(dist)
    done = []
    try:
        for src in sorted(out.iterdir()):
            target = dist / src.name
            if target.is_symlink():
                raise ValueError(f'Unexpected symlink {target}')
            if target.exists():
                if not managed or previous is not None:
                    raise ValueError(f'Unmanaged output {target}')
                if target.is_dir():
                    index = target / 'manifest.json'
                    if not index.is_file() or json.loads(index.read_bytes()).get('release') != RELEASE:
                        raise ValueError(f'Unmanaged directory {target}')
                    before = files(target / 'runtime_mods')
                    if before != json.loads(index.read_bytes())['sha256'] or set(files(target)) != set(files(src)):
                        raise ValueError(f'Back up local changes in {target} before publishing')
                target.rename(old / src.name)
            done.append(src.name)
            src.rename(target)
        check_dist(dist)
    except BaseException:
        for name in reversed(done):
            if (dist / name).exists():
                (dist / name).rename(out / name)
            if (old / name).exists():
                (old / name).rename(dist / name)
        restore(previous,dist)
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dist', type=Path, default=ROOT / 'dist')
    args = parser.parse_args()
    dest = args.dist.resolve()
    dest.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dest.parent, prefix='.fz-release-') as temp:
        work = Path(temp)
        build = work / 'build'
        subprocess.run([sys.executable, '-B', ROOT / 'build.py', '--build', build, '--win64'], check=True)
        release(build, work / 'ready')
        publish(work / 'ready', dest)


if __name__ == '__main__':
    main()
