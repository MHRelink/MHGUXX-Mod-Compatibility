#!/usr/bin/env python3
"""Prepare local Monster-Ports registration diffs. No checkout is edited or pushed."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_registry import IDS, ROOT, run

TOA = 'mhfz-em150'
SOURCE = ROOT / 'vendor/registry/ports'
DEFAULT_OUT = ROOT / 'verification/registration'


def ensure(ok, detail):
    if not ok:
        raise ValueError(detail)


def make(source, dest, verify):
    with TemporaryDirectory(prefix='FZ-port-check-') as tmp:
        temp = Path(tmp)
        repo = temp / 'baseline'
        fresh = temp / 'verify'
        ref = run(source, 'git', 'rev-parse', 'HEAD')
        for path in (repo,fresh):
            run(temp, 'git','clone','-q','--local','--no-hardlinks',source.resolve(),path)
            ensure(run(path,'git','rev-parse','HEAD')==ref,'stale checkout')
        def check(path):
            run(path,sys.executable,'-B','tools/registry.py','check','--base','HEAD')
        def project(module):
            return SOURCE/module/'port.json'
        def relative(module):
            return Path('ports')/module/'port.json'
        def write(module,reserve=False):
            target=repo/relative(module)
            if reserve:
                ensure(not target.exists(),'em150 already registered upstream, review it before continuing')
                target.parent.mkdir(exist_ok=True)
                obj=json.loads(project(module).read_bytes())
                obj['state']='reserved'
                target.write_text(json.dumps(obj,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
            else:
                if module!=TOA:
                    before=json.loads(target.read_bytes())
                    after=json.loads(project(module).read_bytes())
                    for field,value in before.items():
                        if field in ('items','ranks'):
                            ensure(set(value)<=set(after[field]),f'removed {field} from {module}')
                        else:ensure(value==after[field],f'upstream change at {module}.{field}')
                    ensure(before.keys()==after.keys(),module)
                shutil.copyfile(project(module),target)
            run(repo,'git','add','--',relative(module))
        patches={}
        def patch(name,previous,modules):
            check(repo)
            paths=sorted(str(relative(m)) for m in modules)
            args=['git','diff','--no-ext-diff','--cached',previous,'--',*paths]
            raw=subprocess.check_output(args,cwd=repo)
            ensure(raw.count(b'diff --git ')==len(paths),(name,paths))
            ensure(all(p.encode() in raw for p in paths),name)
            path=temp/name
            path.write_bytes(raw)
            patches[name]=raw
            for opt in (['--check'],[]):
                run(fresh,'git','apply','--index',*opt,path)
            check(fresh)
            ensure(run(repo,'git','write-tree')==run(fresh,'git','write-tree'),'patch mismatch')
            return run(repo,'git','write-tree')
        write(TOA,reserve=True)
        tree=patch('01-reserve-em150.patch','HEAD',[TOA])
        rest=sorted(set(IDS)-{TOA})
        for mod in rest: write(mod)
        tree=patch('02-existing-materials.patch',tree,rest)
        write(TOA)
        patch('03-activate-em150.patch',tree,[TOA])
        changed=set(run(fresh,'git','diff','--name-only','--cached','HEAD').splitlines())
        ensure(changed=={str(relative(m)) for m in IDS},'unexpected changes')
        for m in IDS:
            ensure((fresh/relative(m)).read_bytes()==project(m).read_bytes(),m)
        run(fresh,sys.executable,'-B','tools/registry.py','render','--out',temp/'hunts.tsv')
        ensure((temp/'hunts.tsv').read_bytes()==(ROOT/'assets/hunt-collections/hunts.tsv').read_bytes(),
               'patched menu mismatch')
        if not verify:dest.mkdir(parents=True,exist_ok=True)
        for name,raw in patches.items():
            if verify:
                ensure((dest/name).read_bytes()==raw,'patch differs '+name)
            else:
                (dest/name).write_bytes(raw)
        print('PASS: reserved and active em150, 5 existing records, 3 patches, only port.json, base',ref)


if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--ports',type=Path,required=True)
    ap.add_argument('--out',type=Path,default=DEFAULT_OUT)
    ap.add_argument('--check',action='store_true')
    args=ap.parse_args()
    make(args.ports,args.out,args.check)
