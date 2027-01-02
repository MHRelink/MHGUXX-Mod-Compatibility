#!/usr/bin/env python3
"""Read the upstream registry. Check the full local release and reserve only its delta in memory."""
from collections import Counter
from pathlib import Path
import json
import re
import shutil
import struct
import subprocess
import sys

from armor_data import MOD, writejson

ROOT = Path(__file__).resolve().parents[1]
FZ = 'mhfz-em140'
MODEL_ROOT = 'romfs/nativeNX/arc/player/com/hzx'
EVENT = 0x3da8fc


def get_revision(repo):
    return subprocess.check_output(['git','rev-parse','HEAD'],cwd=repo, text=True).strip()


def inspect_files(folder):
    archives = {}
    for f in sorted((folder/MODEL_ROOT).rglob('*.arc')):
        raw = f.read_bytes()
        assert raw[:4] == b'ARC\0'
        n = struct.unpack_from('<H', raw, 6)[0]
        paths = [raw[12+80*i:76+80*i].split(b'\0',1)[0].decode('ascii').replace('\\','/')
                 for i in range(n)]
        # The MOD and MRL use the same stem. The registry omits the type.
        assert len(set(p.casefold() for p in paths)) == n-1
        archives[f.relative_to(folder).as_posix()] = sorted(set(paths))
    assert len(archives) == 20
    return archives


def review(repo, api, build, out, native, inventory):
    sys.path.insert(0, str(ROOT/'tests'))
    from check_registry import check
    measured = check(build,repo,native,inventory)
    sys.path.insert(0, str(repo.resolve()/'tools'))
    import checks, ports, registry

    folder = build/'runtime_mods'/MOD
    cfg = registry.read_manifest(folder/'mod.ini')
    mod = cfg['mod']
    assert mod['id'] == MOD and mod['kind'] == 'wasm' and mod['wasm'] == 'mod.wasm'
    assert dict(cfg['optional_dependencies']) == {FZ:'>=0.8.0'} and 'dependencies' not in cfg
    game = (api/'runtime/runtime_mod_gameplay.c').read_text('utf-8')
    named = dict((name,int(offset,16)) for name,offset in re.findall(
        r'rm_host_point_register\("([^"]+)",\s*(0x[0-9a-fA-F]+)',game))
    assert named['game.update'] == EVENT and named['game.hit.damage'] == 0x9d6f8
    public = registry.load(ROOT/'footprint.json')
    registry.validate_data(public)
    public['hooks'] = registry.read_hooks(ROOT/'hooks.csv')
    catalog = registry.registry(repo)
    released = len(catalog)
    ports.attach(catalog,registry.load(repo/'catalog/monster-ports.json'),ownership=True)
    old = catalog[MOD]
    # A source checkout can point to either the previous release (preflight)
    # or the published registration. Preserve every old row, including writes.
    assert Counter(old['hooks']) <= Counter(public['hooks'])
    claims = [c for c in public['claims'] if c not in old['claims']]
    hooks = list((Counter(public['hooks'])-Counter(old['hooks'])).elements())
    arcs = inspect_files(folder)
    assert all(public['archives'][k] == v for k,v in arcs.items())
    assert set(public['files']) == set(old['files']) | set(arcs)
    assert set(public['archives']) == set(old['archives']) | set(arcs)
    armor_claims = [dict(type='equipment',first=1586,last=1587),dict(type='trait',first=671,last=672)]
    assert all(c in public['claims'] for c in armor_claims)
    assert measured.total() == 57
    assert sum(h.start == EVENT and h.phase == 'after' for h in public['hooks']) == 1
    added_arcs = {k:v for k,v in arcs.items() if k not in old['files']}
    delta = bool(hooks or claims or added_arcs)
    if delta:
        assert len(hooks) == 14 and len(old['hooks']) == 43 and claims == armor_claims
        assert added_arcs == arcs and all(h.kind == 'hook' for h in hooks)
    else:
        assert old['archives'] == public['archives']
        if old['version'] == public['version']:
            assert old == public, '同一版本的源码与正式登记不一致'
    # Include the retained registrations in the full scan, preserving all peers.
    catalog[MOD] = public
    external = [r for r in checks.scan(catalog) if MOD in r['mods']]
    package = {MOD:public}
    internal = checks.scan(package)
    profiles = {'external_wasm': checks.scan({MOD:public,FZ:catalog[FZ]})}
    win = catalog[FZ]['windows_native']
    alt = registry.installed_build(catalog[FZ], (win['entry'],str(win['abi'])))
    assert alt['kind'] == 'native'
    profiles['external_windows_x64'] = checks.scan({MOD:public,FZ:alt})

    def upstream(args):
        proc = subprocess.run([sys.executable, '-B', 'tools/team.py', *args, '--json'],
                              cwd=repo,capture_output=True,text=True)
        if proc.returncode not in (0,1):
            raise RuntimeError(proc.stderr or proc.stdout)
        return proc.returncode, json.loads(proc.stdout)

    baseline_status, baseline = upstream(['check'])
    status, dry = None, baseline
    if delta:
        arguments = ['reserve', MOD, '--owner', 'local', '--purpose', mod['name'], '--dry-run']
        for c in claims:
            arguments += ['--claim', f"{c['type']}:{c['first']}-{c['last']}"]
        for h in hooks:
            arguments += ['--hook', ','.join(map(str,h.record())).rstrip(',')]
        for path, members in added_arcs.items():
            for member in members:
                arguments += ['--arc',path+'#'+member]
        status, dry = upstream(arguments)
        plan = dry['proposal']
        assert plan['claims'] == claims and plan['archives'] == added_arcs and len(plan['hooks'])==len(hooks)
    affected = [r for r in dry['findings'] if MOD in r['mods']]
    assert baseline['releases'] == released and baseline['ports_only'] == len(catalog)-released
    blockers = [r for rows in [internal,external,affected,*profiles.values()] for r in rows if r['level']=='block']
    report = dict(id=MOD,version=mod['version'],registry_version=old['version'],incremental=delta,
                  relink=get_revision(api),compatibility=get_revision(repo),
                  releases=released,ports_only=baseline['ports_only'],reservations=baseline['plans'],
                  files=len(public['files']),registration_count=measured.total(),
                  registrations_by_kind=dict(Counter(h.kind for h in public['hooks'])),
                  armor=dict(files=len(arcs),members=sum(map(len,arcs.values())),
                             hooks=13,events=1,claims=armor_claims),
                  team_check_exit=baseline_status,team_reserve_dry_run_exit=status,
                  baseline_findings=len(baseline['findings']),proposal_findings=affected,
                  package={MOD:dict(kind=mod['kind'],version=mod['version'])},
                  internal=internal,external=external,optional_profiles=profiles,blockers=blockers)
    location = out/MOD
    location.mkdir(parents=True)
    shutil.copyfile(ROOT/'footprint.json',location/'mod.json')
    shutil.copyfile(ROOT/'hooks.csv',location/'hooks.csv')
    writejson(out/'check.json',report)
    print(f'{released} registered, {baseline["ports_only"]} ports-only, {baseline["plans"]} plans.')
    for category, rows in [('catalog',external),('dry-run' if delta else 'plans',affected)]:
        print(category,dict(Counter((i['level'],i['rule']) for i in rows)))
    if blockers or baseline_status or status:
        raise RuntimeError('冲突或上游登记异常。'+str(blockers or dry['findings']))
    return report
