#!/usr/bin/env python3
"""Run the original combat test vectors against the one linked WASM guest."""
from pathlib import Path
import argparse
import os
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--wamr', action='store_true', help='also exercise the vendored Relink interpreter')
    parser.add_argument('--rust', action='store_true', help='also sample the freeze tracks with relink-gu')
    args = parser.parse_args()
    root = args.build.resolve()
    if not (root/'runtime_mods/mhfz-em140/fz-monters.wasm').is_file():
        parser.error('Expected the unified build directory')
    relink = Path(os.getenv('FZ_RELINK_SOURCE') or os.getenv('RELINK_SOURCE') or ROOT.parent/'MHGUXX-Relink')
    env = dict(os.environ, FZ_BUILD=str(root), FZ_RELINK_SOURCE=str(relink), RELINK_SOURCE=str(relink),
               PYTHONDONTWRITEBYTECODE='1', PYTHONUTF8='1')
    def run(*argv):
        subprocess.run(argv, check=True, cwd=ROOT, env=env)
    for test in ('tests/check_combined.cjs', 'tests/test_target.cjs', 'tests/test_vfx.cjs', 'src/hypnoc/tests/wasm.mjs', 'src/shiginryu/test_ai.cjs',
                 'src/shiginryu/test_effects.cjs', 'src/toa/test_combat.cjs', 'src/toa/test_freeze.cjs'):
        run('node', test)
    run(sys.executable, '-B', 'tests/check_toa_tracks.py', *(['--relink', relink] if args.rust else []))
    if args.wamr:
        run(sys.executable, '-B', 'src/hypnoc/tests/wamr.py')


if __name__ == '__main__':
    main()
