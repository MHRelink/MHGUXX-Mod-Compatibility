#!/usr/bin/env python3
"""Check the local release against two unmodified, trusted Git checkouts. Never push changes."""
import argparse
from collections import Counter
from configparser import ConfigParser
from hashlib import sha256
import json
import re
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT=Path(__file__).resolve().parents[1]
IDS=('hypnoc-forest','mhfz-em078','mhfz-em082','mhfz-em140','mhfz-em140-zenith','mhfz-em150')
OWNERS={'hypnoc-forest','mhfz-em140','mhfz-em150'}

MENU='hunt-collections'
IN_PACKAGE=OWNERS|{MENU}


def menu_snapshot(ports,compat):
    # The same menu is shared across packages. Check it once against both
    # registries and separately compare the distributed library payloads.
    source=ROOT/'src/menu'
    for name in ('collections.c','registry.h','summary.h','mod.ini'):
        assert (source/name).read_bytes()==(ports/'menu'/name).read_bytes(),name
    code=(source/'collections.c').read_text(encoding='utf8')
    active=re.findall(r'\{(0x[0-9a-f]+),\s*RM_HOOK_(AROUND|AFTER|BEFORE|REPLACE),\s*(\w+)\}',code)
    known=json.loads(run(compat,sys.executable,'-B','tools/team.py','list',MENU,'--json'))['modules']
    registered,=[m for m in known if m['id']==MENU]
    hooks=registered['hooks']
    keys={(int(r['offset'],0),r['phase']) for r in hooks}
    assert keys=={(int(a,0),b.lower()) for a,b,_ in active} and len(keys)==len(hooks)==len(active)==7
    assert all(r['kind']=='hook' and r['priority']==0 and r['size']==4 and not r['writes'] for r in hooks)
    cfg=ConfigParser()
    cfg.read(source/'mod.ini',encoding='utf-8-sig')
    data=cfg['mod']
    declared=json.loads((compat/'mods'/MENU/'mod.json').read_bytes())
    assert all(data[k]==declared[k] for k in ('id','version','game','kind'))
    assert data['version']==registered['version'] and int(data['api'])==declared['api']
    assert [int(data['native_abi_min']),int(data['native_abi_max'])]==declared['abi']==[17,17]
    return dict(id=MENU,version=data['version'],abi=declared['abi'],
                source_sha256=sha256((source/'collections.c').read_bytes()).hexdigest(),
                hooks=[dict(offset=a,phase=b.lower(),handler=c) for a,b,c in active],
                files={f:sha256((ROOT/'assets'/MENU/f).read_bytes()).hexdigest()
                       for f in ('collections.dll','libcollections.so','mod.ini')})


def run(directory,*args):
    p=subprocess.run(args,cwd=directory,capture_output=True,text=True,encoding='utf8')
    if p.returncode:
        raise RuntimeError(p.stdout[-1500:]+p.stderr[-1500:])
    return p.stdout.strip()

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ports',required=True,type=Path)
    parser.add_argument('--compat',required=True,type=Path)
    parser.add_argument('--runtime',type=Path,nargs='+',default=[ROOT/'build/runtime_mods'])
    parser.add_argument('--out',type=Path)
    args=parser.parse_args()
    if not __debug__:parser.error('Python assertions required')
    with TemporaryDirectory(prefix='FZ-registry-') as td:
        temp=Path(td)
        ports=temp/'ports'
        compat=temp/'compat'
        heads={}
        for folder,source in [(ports,args.ports),(compat,args.compat)]:
            ref=run(source,'git','rev-parse','HEAD')
            run(temp,'git','clone','--quiet','--local','--no-hardlinks',source.resolve(),folder)
            assert run(folder,'git','rev-parse','HEAD')==ref
            heads[source.name]=ref
        def py(path,*args):return run(path,sys.executable,'-B',*args)
        menu=menu_snapshot(ports,compat)
        baseline=json.loads(py(compat,'tools/team.py','check','--json'))
        for name in IDS:
            src=ROOT/'vendor/registry/ports'/name/'port.json'
            target=ports/'ports'/name/'port.json'
            target.parent.mkdir(exist_ok=True)
            shutil.copyfile(src,target)
        py(ports,'tools/registry.py','render','--out',temp/'hunts.tsv')
        py(compat,'tools/ports.py',ports,'--update')
        staged=json.loads(py(compat,'tools/team.py','check','--json'))
        assert all(not IN_PACKAGE.intersection(i['mods']) for i in staged['findings'])
        assert {i['key'] for i in baseline['findings']}=={i['key'] for i in staged['findings']}
        sys.path.insert(0,str(compat/'tools'))
        from ports import attach
        from registry import load,registry,resource,check_claim
        from checks import scan
        from reservations import read_plans,check_plans
        table=load(compat/'catalog/monster-ports.json')
        results=[]
        for runtime in args.runtime:
            runtime=runtime.resolve()
            print(py(ports,'tools/registry.py','check','--base','HEAD','--mods',runtime))
            assert (temp/'hunts.tsv').read_bytes()==(runtime/'hunt-collections/hunts.tsv').read_bytes()
            for file,expected in menu['files'].items():
                assert sha256((runtime/MENU/file).read_bytes()).hexdigest()==expected,file
            modules=registry(compat)
            attach(modules,table,ownership=True)
            increments=read_plans(compat)
            audits={}
            native=set()
            for owner in sorted(OWNERS):
                mod=modules[owner]
                pack=runtime/owner
                ini=ConfigParser()
                ini.read(pack/'mod.ini',encoding='utf-8-sig')
                cfg=ini['mod']
                assert cfg['id']==owner
                mod.update(group='team',game=cfg['game'],api=int(cfg['api']),version=cfg['version'],kind=cfg['kind'])
                if cfg['kind']=='native':
                    mod['abi']=[int(cfg['native_abi_min']),int(cfg['native_abi_max'])]
                files=[p.relative_to(pack/'romfs/nativeNX').as_posix() for p in sorted((pack/'romfs/nativeNX').rglob('*')) if p.is_file()]
                assert sorted(map(resource,files))==sorted(map(resource,mod['files'])),owner
                assert not native.intersection(map(resource,files))
                native.update(map(resource,files))
                claims=Counter()
                for claim in mod['claims']:
                    kind,first,last=check_claim(claim)
                    claims[kind]+=last-first+1
                audits[owner]=dict(version=cfg['version'],kind=cfg['kind'],paths=len(files),claims=dict(sorted(claims.items())))
                assert owner not in increments
                increments[owner]=dict(schema=1,id=owner,owner='a3905579045-alt',
                    purpose='Frontier hunts, items and break rewards',claims=mod['claims'],files=files)
            direct=[r for r in scan(modules) if IN_PACKAGE.intersection(r['mods'])]
            reservations=check_plans(increments,compat,ports=table)
            related=[r for r in reservations if IN_PACKAGE.intersection(r['mods'])]
            assert not direct and not related,(direct,related)
            assert len(native)==166 and sum(m['claims']['item'] for m in audits.values())==101
            results.append(dict(modules=audits,paths=len(native),release_findings=direct,reservation_findings=related))
        report=dict(git=heads,shared_menu=menu,overlaid_ports=sorted(IDS),prior_releases=baseline['releases'],plans=baseline['plans'],
                    existing_unrelated_findings=len(baseline['findings']),checked=results)
        if args.out:args.out.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
        print(json.dumps(report,ensure_ascii=False))

if __name__=='__main__':main()
