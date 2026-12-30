from pathlib import Path
import os
import subprocess as sp,sys,shutil,zipfile
here=Path(__file__).resolve().parent
sdk=Path(os.environ['RELINK_SDK'])/'runtime'
out=Path(sys.argv[1]).resolve()
out.mkdir(exist_ok=False)
mod=out/'runtime_mods/asong-hp'
mod.mkdir(parents=True)
for cc,lib,flags in [
 (os.environ['RELINK_CC'],'hp.dll',[]),
 (Path(os.environ['ANDROID_NDK_ROOT'])/'toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe','libhp.so',
 ['--target=aarch64-linux-android29','-fPIC','-fvisibility=hidden','-Wl,-z,defs,-z,max-page-size=16384,-soname,libhp.so','-ldl','-lm'])]:
 sp.run([cc,'-std=c11','-shared','-O2','-Wall','-Werror','-I',sdk,here/'hp.c',*flags,'-o',mod/lib],check=True)
for f in ['mod.ini','LICENSE']:shutil.copyfile(here/f,mod/f)
if '--pack' in sys.argv:
 name='怪物血条_v1.0-Relink'
 shutil.copyfile(here/'GUIDE.md',out/(name+'.txt'))
 dest=out.parent/name
 dest.mkdir(exist_ok=False)
 with zipfile.ZipFile(dest/(name+'.zip'),'x',zipfile.ZIP_DEFLATED) as z:
  for f in out.glob('**/*'):
   if f.is_file():z.write(f,f.relative_to(out))
 print(z.filename)
