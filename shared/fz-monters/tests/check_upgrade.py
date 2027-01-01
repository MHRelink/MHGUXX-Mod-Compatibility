"""Exercise previews, safe merges, upgrades, rollbacks and conflicts without an installed game."""
import argparse
import json
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch
from zipfile import ZipFile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import upgrade as u


def refuse(function, *args):
    try:
        function(*args)
    except ValueError:
        return
    raise AssertionError('Expected a conflict')


def migration(base, previous, current):
    for kind, target in current.items():
        game=base/f'2026.12.31-{kind}'
        runtime=game/'runtime_mods'
        shutil.copytree(previous/f'FZ-Monters-{kind}/runtime_mods',runtime)
        assert not (runtime/u.TOA).exists()
        table=runtime/u.TABLE
        initial=table.read_bytes()+b'# example personal quest\r\nother\t17000120\t902\tmh.legacy\t2\t3\r\n'
        table.write_bytes(initial)
        digests={name:u.fingerprint(runtime/name) for name in (u.BIRD,u.DRAGON)}
        assert 11915001 not in u.parse(initial)
        old=u.fingerprint(game)
        assert u.install(game,target,False) is None and u.fingerprint(game)==old
        backup=u.install(game,target,True)
        assert backup and (backup/u.TABLE).read_bytes()==initial
        assert not (backup/u.TOA).exists()
        assert all(u.fingerprint(backup/name)==digest for name,digest in digests.items())
        assert table.read_bytes()==u.merge(initial) and table.read_bytes().startswith(initial)
        assert u.parse(table.read_bytes())[11915001]==u.ROWS[11915001]
        assert all(u.fingerprint(runtime/name)==v for name,v in u.CURRENT[kind].items())
        installed=u.fingerprint(game)
        assert not u.install(game,target,True) and u.fingerprint(game)==installed
        print(f'PASS: {kind} 2026.12.31 -> {u.RELEASE}, preserved previous two modules and custom TSV')


def balance_update(base, previous, current):
    """The first six-hunt release and its balance revision share module versions."""
    for kind,target in current.items():
        game=base/f'old-rates-{kind}'
        runtime=game/'runtime_mods'
        shutil.copytree(previous/f'FZ-Monters-{kind}/runtime_mods',runtime)
        table=runtime/u.TABLE
        personal=table.read_bytes()+b'# keep custom rows\r\nother\t17000120\t902\tmh.legacy\t2\t3\r\n'
        table.write_bytes(personal)
        digests={name:u.fingerprint(runtime/name) for name in u.HUNTERS}
        assert all(d in u.KNOWN[k] and d!=u.CURRENT[kind][k] for k,d in digests.items())
        old=u.fingerprint(game)
        assert u.install(game,target,False) is None and old==u.fingerprint(game)
        backup=u.install(game,target,True)
        assert backup and {f.name for f in backup.iterdir()}==set(u.HUNTERS)
        assert all(u.fingerprint(backup/k)==d for k,d in digests.items())
        assert all(u.fingerprint(runtime/k)==d for k,d in u.CURRENT[kind].items())
        assert table.read_bytes()==personal
        installed=u.fingerprint(game)
        assert not u.install(game,target,True) and installed==u.fingerprint(game)
        print(f'PASS: {kind} previous six-hunt balance revision, 3 modules updated, custom TSV unchanged')


def hunter_update(base, before, current):
    """Only the Toa controller and resources change in this revision."""
    for variant, target in current.items():
        game=base/f'hunter-{variant}'
        runtime=game/'runtime_mods'
        shutil.copytree(before/f'FZ-Monters-{variant}/runtime_mods',runtime)
        table=runtime/u.TABLE
        personal=table.read_bytes()+b'# personal menu note\r\nother\t17000120\t902\tmh.legacy\t2\t3\r\n'
        table.write_bytes(personal)
        old={name:u.fingerprint(runtime/name) for name in u.MODULES}
        assert old[u.TOA] in u.KNOWN[u.TOA] and old[u.TOA]!=u.CURRENT[variant][u.TOA]
        assert u.install(game,target,False) is None
        assert all(u.fingerprint(runtime/k)==v for k,v in old.items())
        backup=u.install(game,target,True)
        assert backup and {f.name for f in backup.iterdir()}=={u.TOA}
        assert u.fingerprint(backup/u.TOA)==old[u.TOA]
        assert u.fingerprint(runtime/u.TOA)==u.CURRENT[variant][u.TOA]
        assert all(u.fingerprint(runtime/k)==v for k,v in old.items() if k!=u.TOA)
        assert table.read_bytes()==personal
        installed=u.fingerprint(game)
        assert u.install(game,target,True) is None and u.fingerprint(game)==installed
        print(f'PASS: {variant} em150 0.1.0 -> 0.2.0, only Toa updated, other modules and TSV unchanged')


def check(dist, original=None, previous=None, before_balance=None, before_toa=None):
    wasm, = dist.glob('FZ-Monters-Integrated-WASM-*.zip')
    win, = dist.glob('FZ-Monters-Integrated-Windows-x64-*.zip')
    raw = b'\xef\xbb\xbf# keep this line\r\nexample\t17000001\t902\tmh.spinoff\t3'
    assert u.merge(raw).startswith(raw+b'\r\n')
    assert u.merge(u.merge(raw))==u.merge(raw)
    assert len(u.parse(u.merge(raw)))==7
    assert 11915001 in u.parse(u.merge(raw))
    assert len(u.ITEM_IDS)==101 and len(u.ICON)==6
    case=dist/'FZ-Monters-WASM/runtime_mods'
    content=[json.loads((case/mod/'content.json').read_bytes()) for mod in u.HUNTERS]
    assert {x['id'] for c in content for x in c['items']}==u.ITEM_IDS
    assert {m['texture']['code'] for c in content for m in c['monsters']}==u.ICON
    assert {m['texture']['path'].replace('\\','/').lower() for c in content for m in c['monsters']}==u.ICON_KEYS
    for item in range(23139,23278):
        if item in u.ITEM_IDS:refuse(u.check_item_ids,[{'id':item}],'external')
        else:u.check_item_ids([{'id':item}],'external')
    for species in u.FORM.values():
        for rank in range(5):
            for sid in [species,{'base':species&255,'sub':species>>8}]:
                refuse(u.check_reward_ids,[dict(species=sid,rank=rank)],'external')
    refuse(u.merge,raw + b'\nduplicate 17000001 910 mh.legacy 2')
    refuse(u.merge,raw + b'\nother 11914001 330 mh.legacy 1 3')
    refuse(u.merge,raw + b'\nmhfz-em140 11914002 586 mh.legacy 4 17')
    refuse(u.merge,raw + b'\nother 11999999 174 mh.legacy 2 3')
    refuse(u.merge,raw + b'\nother 11999999 150 mh.legacy 4 3')
    refuse(u.merge,raw + b'\nother 11915001 999 mh.legacy 4 3')
    refuse(u.merge,b'#'+b'x'*191+b'\n'+raw)
    with TemporaryDirectory(prefix='FZ check ') as tmp:
        base=Path(tmp)
        if previous is None and (dist/'history/2026.12.31').exists():previous=dist/'history/2026.12.31'
        if previous is not None:
            migration(base,previous,{'WASM':wasm,'Windows-x64':win})
        if before_toa is None and (dist/'history/2027.01.01').is_dir():
            before_toa=dist/'history/2027.01.01'
        if before_toa is not None:
            hunter_update(base,before_toa,{'WASM':wasm,'Windows-x64':win})
        if before_balance is not None:
            balance_update(base,before_balance,{'WASM':wasm,'Windows-x64':win})
        game=base/'测试 01'
        runtime=game/'runtime_mods'
        runtime.mkdir(parents=True)
        enabled=runtime/'enabled.txt'
        enabled.write_bytes(b'personal\n')
        save=game/'saves/test'
        save.parent.mkdir()
        save.write_bytes(b'read-only fixture')
        initial=u.fingerprint(game)
        u.install(game,wasm,False)
        assert initial==u.fingerprint(game)
        u.install(game,wasm,True)
        menu=runtime/u.MENU
        (menu/'custom.ini').write_bytes(b'keep')
        table=runtime/u.TABLE
        table.write_bytes(raw)
        before=u.fingerprint(runtime)
        backup=u.install(game,win,True)
        assert backup.parent==game and (backup/u.TABLE).read_bytes()==raw
        assert table.read_bytes()==u.merge(raw)
        assert (menu/'custom.ini').read_bytes()==b'keep'
        for name in u.HUNTERS:
            assert u.manifest(backup/name/'mod.ini')['kind']=='wasm'
            assert u.manifest(runtime/name/'mod.ini')['kind']=='native'
        now=u.fingerprint(runtime)
        assert before!=now
        assert not u.install(game,win,True) and u.fingerprint(runtime)==now
        with TemporaryDirectory(dir=game) as td:
            stage=Path(td)
            u.unpack(wasm, stage)
            changes=u.plan(runtime, stage)
            rename=Path.rename
            def fail(self, dst):
                if self==stage/u.TOA: raise OSError('Simulated file in use')
                return rename(self,dst)
            with patch.object(Path,'rename',fail):
                try: u.commit(runtime,stage,changes)
                except OSError as ex: assert str(ex)=='Simulated file in use'
                else: raise AssertionError('Rollback test did not reach the third swap')
            assert now==u.fingerprint(runtime)
            mine=runtime/u.BIRD/'user.txt'
            mine.write_bytes(b'keep')
            refuse(u.plan,runtime,stage)
            assert mine.read_bytes()==b'keep'
            mine.unlink()
            elsewhere=runtime/'third-party'
            elsewhere.mkdir()
            for record in [{'maps':[{'id':78}]},{'monsters':[{'id':330}]},
                           {'monsters':[{'texture':{'code':19842}}]},
                           {'monsters':[{'id':150}]},{'monster_overrides':[{'id':150}]},
                           {'monsters':[{'icon_texture':{'code':19850}}]},
                           {'monsters':[{'texture':{'path':'app:/nativeNX/GUI/Toa/EM150_00.tex'}}]},
                           {'items':[{'id':23260}]},{'quests':[{'quest_id':11915001}]},
                           {'rewards':[{'species':150,'rank':4}]},
                           {'items':[{'id':23145}]},{'quests':[{'quest_id':11974002}]}]:
                (elsewhere/'content.json').write_text(json.dumps(record))
                refuse(u.plan,runtime,stage)
            (elsewhere/'content.json').unlink()
            rom=elsewhere/'romfs/nativeNX'
            for group,wrapper,row in [
                ('item','items',{'id':23275}),('quest','quests',{'quest_id':11915001}),
                ('monster_reward','rewards',{'species':{'base':150},'rank':1}),
                ('monster_reward','rewards',{'species':{'base':74,'sub':2},'rank':4}),
            ]:
                path=rom/'table'/group/'sub'/'mine.JSON'
                path.parent.mkdir(parents=True,exist_ok=True)
                for data in [[row],{wrapper:[row]}]:
                    path.write_text(json.dumps(data),encoding='utf-8-sig')
                    refuse(u.plan,runtime,stage)
                path.unlink()
            path=rom/'table/item/unclaimed.json'
            path.write_text(json.dumps([{'id':i} for i in range(23242,23249)]))
            (elsewhere/'content.json').write_text(json.dumps({'items':[{'id':23199}],
                'rewards':[{'species':151,'rank':4,'groups':[{'entries':[{'item':23260}]}]}]}))
            assert set(u.plan(runtime,stage))==set(map(Path,u.HUNTERS))
            path.unlink()
            tex=rom/'gui/shiginryu/EM074_02.tex'
            tex.parent.mkdir(parents=True)
            tex.write_bytes(b'override')
            refuse(u.plan,runtime,stage)
            tex.unlink()
            ext=next((runtime/u.DRAGON).rglob('*.ext'))
            shutil.copyfile(ext,rom/'renamed.ext')
            refuse(u.plan,runtime,stage)
        assert enabled.read_bytes()==b'personal\n' and save.read_bytes()==b'read-only fixture'
        if original is not None:
            old=base/'Original'
            gamefiles=old/'runtime_mods'
            shutil.copytree(original/'mod5/out/runtime_mods', gamefiles)
            shutil.copytree(original/'mod6/hunt/build/runtime_mods'/u.DRAGON,gamefiles/u.DRAGON)
            birds=u.fingerprint(gamefiles/u.BIRD)
            dragon=u.fingerprint(gamefiles/u.DRAGON)
            original_table=(gamefiles/u.TABLE).read_bytes()
            backup=u.install(old,win,True)
            assert u.fingerprint(backup/u.BIRD)==birds and u.fingerprint(backup/u.DRAGON)==dragon
            assert (gamefiles/u.TABLE).read_bytes()==u.merge(original_table)
            assert u.fingerprint(gamefiles/u.TOA)==u.CURRENT['Windows-x64'][u.TOA]
            print('PASS: imported mod5 0.3.1 and mod6 0.7.0, backed up both originals')
    print('PASS: preview, fresh install, variant switch, backup, conflict refusal, custom TSV, idempotence and rollback')


if __name__=='__main__':
    if not __debug__: raise SystemExit('Enable assertions')
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--dist',type=Path,default=ROOT/'dist')
    args.add_argument('--original',type=Path,help='optional parent of mod5 and mod6 for original-package migration tests')
    args.add_argument('--previous',type=Path,help='optional 2026.12.31 distribution folder')
    args.add_argument('--before-balance',type=Path,help='optional six-hunt distribution before GU balance changes')
    args.add_argument('--before-toa',type=Path,help='optional 2027.01.01 distribution with em150 0.1.0')
    options=args.parse_args()
    check(options.dist,options.original,options.previous,options.before_balance,options.before_toa)
