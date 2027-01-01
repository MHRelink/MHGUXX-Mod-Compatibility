"""Run the upstream C menu against the built TSV and all six EXT files."""
import os, sys, shutil, subprocess, tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from birds import MOD, OUT, ROOT, SDK, checked

def verify():
    menu=ROOT.parent/'menu'
    for path,sha in [('collections.c','9e497fca5b7a956f666851057d58408b96ab85ce0dda3c0d886ea3dec57b674f'),
                     ('registry.h','256c7616178a65f7aea0a4f9ea90f3b86c5cbb190ab2c8dec02b747f5b534a8c'),
                     ('summary.h','ec71c4c5f4a8a694573c43ac63fd3e6fc1a7f3742d0cf657b3e4a29a2cc2abbf'),
                     ('tests/registry_test.c','1a017f7fda2f2cb744e3bc49050f2fa1bbd2bf164d8e2fe9e5ee1db60c367a56')]:
        checked(menu/path,sha)
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        dest=Path(tmp)
        shutil.copyfile(MOD.parent/'hunt-collections/hunts.tsv',dest/'hunts.tsv')
        for root in [MOD,MOD.parent/'mhfz-em140',MOD.parent/'mhfz-em150']:
            for p in (root/'romfs/nativeNX/loc/quest/questData').glob('*.ext'):
                assert not (dest/p.name).exists()
                shutil.copyfile(p,dest/p.name)
        assert len(list(dest.glob('*.ext')))==6
        for src in [menu/'tests/registry_test.c', ROOT/'tests/pub.c']:
            exe=dest/(src.stem+('.exe' if os.name=='nt' else ''))
            cc=os.environ.get('HOST_CC') or shutil.which('cc') or 'clang'
            subprocess.run([cc,'-std=c17','-O2','-Wall','-Werror','-I',menu,'-I',SDK,src,'-o',exe],check=True)
            subprocess.run([exe],cwd=dest,check=True)

if __name__=='__main__':verify()
