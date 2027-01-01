#!/usr/bin/env python3
"""Run the integration, motion, AI and resource tests on an existing build."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build',type=Path,default=ROOT/'build')
    parser.add_argument('--dist',type=Path,help='also inspect both release ZIPs and test upgrades')
    parser.add_argument('--original',type=Path,help='optional folder containing mod5 and mod6')
    parser.add_argument('--wamr',action='store_true',help='also run WAMR with a local Relink source checkout')
    options=parser.parse_args()
    if options.original and not options.dist:
        parser.error('--original requires --dist')
    stage=options.build.resolve()
    runtime=stage/'runtime_mods'
    if not runtime.is_dir():
        parser.error('Run build.py first')
    env=dict(os.environ,FZ_BUILD=str(stage),PYTHONUTF8='1',PYTHONDONTWRITEBYTECODE='1')
    def run(*args):
        subprocess.run(args,check=True,cwd=ROOT,env=env)
    def py(*args):
        run(sys.executable,'-B',*args)
    py('tests/verify_payloads.py','--runtime',runtime)
    py('tests/check_resources.py')
    py('tests/check_toa_tracks.py')
    py('tests/check_materials.py')
    py('tools/material_guide.py','--runtime',runtime,'--check')
    py('tests/check_weights.py')
    py('vendor/registry/tools/registry.py','check','--mods',runtime)
    if validator:=shutil.which('wasm-validate'):
        for f in sorted(runtime.glob('*/*.wasm')):
            run(validator,f)
            print('Validated',f.name,flush=True)
    else:
        print('Optional wasm-validate absent. Node will instantiate all three WASM files.',flush=True)
    for test in ('verify','counter','areas','route_log','poses','tail_alignment'):
        py(f'src/hypnoc/tests/{test}.py')
    if options.wamr:
        py('src/hypnoc/tests/wamr.py')
    for test in ('src/hypnoc/tests/wasm.mjs','src/shiginryu/test_ai.cjs','src/shiginryu/test_effects.cjs',
                 'src/toa/test_combat.cjs','src/toa/test_freeze.cjs'):
        run('node',test)
    if options.dist:
        dist=options.dist.resolve()
        py('tests/verify_payloads.py','--dist',dist)
        for variant in ('WASM','Windows-x64'):
            py('tools/material_guide.py','--runtime',dist/f'FZ-Monters-{variant}/runtime_mods','--check')
        py('vendor/registry/tools/registry.py','check','--mods',dist/'FZ-Monters-Windows-x64/runtime_mods')
        args=['--original',options.original.resolve()] if options.original else []
        py('tests/check_upgrade.py','--dist',dist,*args)
    print('PASS: all selected FZ Monters checks',flush=True)


if __name__=='__main__':
    main()
