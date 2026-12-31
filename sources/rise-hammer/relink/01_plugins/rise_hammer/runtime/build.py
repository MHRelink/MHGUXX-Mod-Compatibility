"""Build the guest image and one platform-selected Relink overlay."""
from pathlib import Path
from configparser import ConfigParser
import argparse
import sys,shutil,subprocess
here=Path(__file__).resolve().parent
root=here.parents[2]
parser=argparse.ArgumentParser()
parser.add_argument('run',type=Path)
parser.add_argument('sdk',type=Path,nargs='?',default=root/'.tools/relink-runtime-sdk/1.0-preview-abi17-992')
parser.add_argument('--trace-clocks',action='store_true')
parser.add_argument('--fixture')
args=parser.parse_args()
run=args.run.resolve()
src=args.sdk.resolve()
assert run.parent==root/'02_build/latest/runs' and (run/'.mhgu-task').is_file()
trace=args.trace_clocks
outroot=run/'diagnostic' if trace else run
if args.fixture:
    if not trace or not args.fixture.isalnum():raise ValueError(args.fixture)
    fixture=run/(args.fixture+'.c')
    if fixture.resolve(strict=True)!=fixture or not fixture.is_file():raise ValueError(fixture)
    outroot=outroot/args.fixture
if outroot.resolve()!=outroot:raise ValueError(outroot)
outroot.mkdir(exist_ok=True,parents=True)
ini=(here/'mod.ini').read_text(encoding='ascii')
cfg=ConfigParser(interpolation=None)
cfg.read_string(ini)
mod=cfg['mod']
assert mod['id']=='rise-hammer' and mod['native']==mod['native_windows_x86_64']=='hammer.dll'
assert mod['native_android_aarch64']=='librise_hammer.so' and mod['native_abi_min']==mod['native_abi_max']=='17'
ndk=root/'.tools/android-ndk-r27c'
cc=shutil.which('arm-none-eabi-gcc') or next((root/'.tools/arm-embedded-gcc').glob('*/bin/arm-none-eabi-gcc.exe'))
elf=outroot/'logic.elf'
flags='-mcpu=cortex-a15 -marm -mfloat-abi=softfp -mfpu=vfpv3-d16 -O2 -fPIC -ffreestanding -fno-builtin -fno-common -fvisibility=hidden -fdata-sections -ffunction-sections -nostdlib -shared -Wl,-Bsymbolic,--gc-sections,--build-id=none'.split()
common=root/'01_plugins/rise_common'
sys.path.insert(0,str(here.parent))
import native_style
native_style.emit(run,hammer_notice=True)
import pad_tracks
pad_tracks.emit(run)
import view_tracks
view_tracks.emit(run)
import release_tracks
release_tracks.emit(run)
import situations
situations.emit_stamina(run)
shared=here.parents[1]/'rise_switch_axe/runtime'
if trace:flags.append('-DHM_TRACE_CLOCKS')
if args.fixture:
    # This source is a private copy of hammer.c outside its normal directory.
    # Quoted includes must still prefer Hammer's own silk.inc over rise_common.
    flags.extend(['-iquote',here.parent,'-DHM_EXIT_FIXTURE="'+fixture.name+'"'])
subprocess.run([cc,*flags,'-include',shared/'names.h','-I',run,'-I',common,'-I',here.parent,
    here/'entry.c','-o',elf],check=True)
from elftools.elf.elffile import ELFFile
with elf.open('rb') as f:
 e=ELFFile(f)
 segments=[s for s in e.iter_segments() if s['p_type']=='PT_LOAD']
 image=bytearray(max(s['p_vaddr']+s['p_memsz'] for s in segments))
 for s in segments:
    a=s['p_vaddr']
    image[a:a+s['p_filesz']]=s.data()
 syms=e.get_section_by_name('.dynsym')
 symbols={s.name:s['st_value'] for s in syms.iter_symbols()}
 walk_return,=e.get_section_by_name('.symtab').get_symbol_by_name('hm_walk_back')
 symbols['hm_walk_back']=walk_return['st_value']
 rel=[]
 imports=[]
 for sec in e.iter_sections():
    if sec['sh_type']!='SHT_REL':continue
    for r in sec.iter_relocations():
        typ,off=r['r_info_type'],r['r_offset']
        assert off+4<=len(image) and off%4==0
        if typ==23:rel.append(off)
        else:
            assert typ==22
            name=syms.get_symbol(r['r_info_sym']).name
            assert name.isidentifier() and not name.startswith('forge_')
            imports.append((name,off))
 services=(here/'runtime.c').read_text()+(here/'hud.inc').read_text()
 print('Services:',[n for n,_ in imports])
 missing={n for n,_ in imports if 'case svc_'+n+':' not in services}
 if missing:raise RuntimeError(f'Unimplemented guest imports: {missing}')
 print('ARM image:' ,len(image),'bytes,',len(rel),'relocations,',len(imports),'local services')
 with (outroot/'logic.h').open('w') as h:
    for name in ['init','render','hm_editor','hm_update','hm_walk_back']:
        print('#define ENTRY_'+name,symbols[name],file=h)
    print('static unsigned char image[%d] = '%len(image),file=h)
    raw=image.rstrip(b'\0')
    for i in range(0,len(raw),128): print('"'+''.join('\\x%02x'%x for x in raw[i:i+128])+'"',file=h)
    print(';\nstatic const uint32_t reloc[]={'+','.join(map(str,rel))+'};',file=h)
    print('enum { '+','.join('svc_'+n for n,_ in imports)+', svc_count };',file=h)
    print('static const uint32_t imports[]={'+','.join(str(i) for _,i in imports)+'};',file=h)
common=['-DCB_RUNTIME_ONLY','-shared','-O2','-Wall','-Werror','-I',src/'runtime','-I',outroot,here/'runtime.c']
out=outroot/'runtime_mods/rise-hammer'
out.mkdir(parents=True,exist_ok=True)
def plugin(compiler,flags,library):
    subprocess.run([compiler,*common,*flags,'-o',out/library],check=True)
    print(out/library)

plugin('clang',[],mod['native_windows_x86_64'])
if not trace:
    clang=ndk/'toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
    plugin(clang,['--target=aarch64-linux-android29','-fPIC','-fvisibility=hidden',
        '-Wl,-z,defs,-z,relro,-z,now,-z,max-page-size=16384,-soname,librise_hammer.so',
        '-ldl','-lm'],mod['native_android_aarch64'])
(out/'mod.ini').write_text(ini,encoding='ascii',newline='\n')
