#!/usr/bin/env python3
"""Generate the six hunts from local inputs in a clean, isolated build directory."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parent


def build_controllers(stage, env, *, unified=False):
    """Generate the combat assets and compile standalone guests or linkable objects."""
    env = dict(env, FZ_BUILD=str(stage), FZ_UNIFIED=str(int(unified)), PYTHONUTF8='1', PYTHONDONTWRITEBYTECODE='1')
    env.pop('TRACE', None)
    for mod in ('hypnoc', 'shiginryu', 'toa'):
        subprocess.run([sys.executable, '-B', ROOT / 'src' / mod / 'build.py'],
                       cwd=ROOT, env=env, check=True)
    return env


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=ROOT / 'build')
    parser.add_argument('--win64', action='store_true', help='also compile the Windows x64 controllers')
    args = parser.parse_args()
    target = args.build.resolve()
    if args.build.is_symlink() or target == ROOT or target in ROOT.parents:
        parser.error('Choose a dedicated build directory')
    if target.exists() and (not target.is_dir() or any(target.iterdir())):
        if not (target / '.fz-build').is_file() and target != ROOT / 'build':
            parser.error('Choose a new build directory or a previous FZ output')
        allowed = {'hypnoc', 'shiginryu', 'toa', 'runtime_mods', 'win64', '.fz-build'}
        if not {p.name for p in target.iterdir()} <= allowed:
            parser.error('Unrecognized files at build destination')
    target.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix='.fz-build-', dir=target.parent) as td:
        stage = Path(td) / 'stage'
        env = build_controllers(stage, os.environ)
        runtime = stage / 'runtime_mods'
        menu = runtime / 'hunt-collections'
        menu.mkdir()
        reviewed = ROOT / 'assets/hunt-collections'
        for name in ('collections.dll', 'libcollections.so'):
            shutil.copyfile(reviewed / name, menu / name)
        shutil.copyfile(ROOT / 'src/menu/mod.ini', menu / 'mod.ini')
        # Recreate the shared TSV from the port records and check the module IDs.
        registry = [sys.executable, '-B', ROOT / 'vendor/registry/tools/registry.py']
        subprocess.run([*registry, 'render', '--out', menu / 'hunts.tsv'], cwd=ROOT, env=env, check=True)
        for name in ('mod.ini', 'hunts.tsv'):
            if (menu / name).read_bytes() != (reviewed / name).read_bytes():
                raise ValueError(f'Review the changed menu input {name} before updating the baseline.')
        subprocess.run([*registry, 'check', '--mods', runtime], cwd=ROOT, env=env, check=True)
        subprocess.run([sys.executable, '-B', ROOT / 'tests/verify_payloads.py', '--runtime', runtime],
                       cwd=ROOT, env=env, check=True)
        if args.win64:
            subprocess.run(['bash', ROOT / 'tools/build_win64.sh'], cwd=ROOT, env=env, check=True)
        (stage / '.fz-build').write_text('Output of FZ Monters build.py\n', encoding='utf-8')
        previous = Path(td) / 'previous'
        if target.exists():
            target.rename(previous)
        try:
            stage.rename(target)
        except BaseException:
            if previous.exists():
                previous.rename(target)
            raise
    print('Built', target)


if __name__ == '__main__':
    main()
