"""Exercise only isolated release copies, including a failure after history was archived."""
from pathlib import Path
import argparse
import json
import shutil
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import package as package
from upgrade import fingerprint


def verify(ready,previous):
    with TemporaryDirectory(prefix='fz-dist-test-') as td:
        work=Path(td)
        dist=work/'dist'
        release=json.loads((previous/'manifest.json').read_bytes())['release']
        if release not in ('2026.12.31','2027.01.01'):
            raise ValueError('Choose a previous integrated release')
        history=dist/'history'/release
        shutil.copytree(previous,dist)
        sentinel=dist/'keep.txt'
        sentinel.write_bytes(b'not a release file')
        def publish():
            with TemporaryDirectory(dir=work) as next_build:
                stage=Path(next_build)/'ready'
                shutil.copytree(ready,stage,ignore=shutil.ignore_patterns('history','*Source*','*Icons*','keep.txt'))
                package.publish(stage,dist)
        def reject(cause):
            before=fingerprint(dist)
            try:publish()
            except (ValueError,OSError) as exc:
                if cause not in str(exc):raise
            else:raise AssertionError('Unsafe publication accepted')
            assert before==fingerprint(dist)
        history.mkdir(parents=True)
        reject('History destination unavailable')
        history.rmdir()
        for file in [dist/'FZ-Monters-WASM/README.md',dist/'FZ-Monters-Windows-x64/runtime_mods/hunt-collections/hunts.tsv']:
            raw=file.read_bytes()
            file.write_bytes(raw+b'\n# local edit')
            reject('Local changes')
            file.write_bytes(raw)
        other=dist/f'FZ-Monters-Integrated-WASM-{package.RELEASE}.zip'
        other.write_bytes(b'unrelated')
        reject('Unmanaged output')
        other.unlink()
        old=fingerprint(dist)
        with patch.object(package,'check_dist',side_effect=OSError('staged verification failed')):
            reject('staged verification failed')
        assert not history.exists() and fingerprint(dist)==old
        publish()
        for p in previous.iterdir():
            if 'Icons-Only' in p.name:assert fingerprint(p)==fingerprint(dist/p.name)
            else:assert fingerprint(p)==fingerprint(history/p.name)
        assert sentinel.read_bytes()==b'not a release file'
        copy=fingerprint(dist)
        publish()
        assert fingerprint(dist)==copy
        file=dist/'FZ-Monters-WASM/README.md'
        file.write_bytes(file.read_bytes()+b'\n# local edit')
        reject('Local changes')
    print('PASS: release archival, repeated publication, modified/unmanaged output refusal, failure rollback')


if __name__=='__main__':
    if not __debug__:raise SystemExit('Enable assertions')
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--ready',type=Path,default=ROOT/'dist')
    args.add_argument('--previous',type=Path,default=ROOT/'dist/history/2027.01.01')
    opt=args.parse_args()
    verify(opt.ready,opt.previous)
