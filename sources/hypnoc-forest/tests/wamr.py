"""Optional Linux x86_64 runtime test with the locally vendored WAMR 2.3.0."""
from pathlib import Path
import os, platform, subprocess, sys, tempfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from birds import MOD, OUT, ROOT, BUILD

def run():
    if sys.platform!='linux' or platform.machine()!='x86_64':
        raise SystemExit('Optional Linux x86_64 runtime test')
    cc=os.getenv('HOST_CC','cc')
    relink=Path(os.getenv('RELINK_SOURCE', ROOT.parents[1]/'MHGUXX-Relink')).resolve()
    core=Path(os.getenv('WAMR_CORE',relink/'third_party/wamr/core')).resolve()
    if not (relink/'runtime/runtime_mod_scene.h').is_file() or not (core/'iwasm/include/wasm_export.h').is_file():
        raise SystemExit('Set RELINK_SOURCE to a Relink checkout with third_party/wamr/core, or also specify WAMR_CORE.')
    flags=['_GNU_SOURCE','BH_PLATFORM_LINUX','BH_MALLOC=wasm_runtime_malloc','BH_FREE=wasm_runtime_free',
           'WASM_ENABLE_INTERP=1','WASM_ENABLE_FAST_INTERP=1','WASM_ENABLE_BULK_MEMORY=1',
           'WASM_ENABLE_REF_TYPES=1','WASM_DISABLE_HW_BOUND_CHECK=1','WASM_DISABLE_STACK_HW_BOUND_CHECK=1',
           'APP_THREAD_STACK_SIZE_DEFAULT=1048576','APP_THREAD_STACK_SIZE_MIN=24576']
    combined=BUILD/'runtime_mods/mhfz-em140'
    unified=(combined/'fz-monters.wasm').is_file()
    if unified:
        flags.append('FZ_UNIFIED')
    folders=['shared/platform/common/libc-util','shared/platform/common/memory','shared/platform/linux',
             'shared/platform/common/posix','shared/mem-alloc','shared/mem-alloc/ems','shared/utils','iwasm/common']
    inc=['.','iwasm/include','iwasm/interpreter','shared/platform/include',*folders]
    sources=[p for d in folders for p in sorted((core/d).glob('*.c'))]
    sources.extend(['iwasm/common/arch/invokeNative_em64.s','iwasm/interpreter/wasm_loader.c',
                    'iwasm/interpreter/wasm_runtime.c','iwasm/interpreter/wasm_interp_fast.c'])
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        exe=Path(tmp)/'host'
        subprocess.run([cc,'-O1','-std=gnu11',*('-D'+s for s in flags),*('-I'+k for k in inc),
                        '-I',relink/'runtime',*sources,ROOT/'tests/wamr.c','-pthread','-lm',
                        '-l:libdl.so.2','-o',exe],cwd=core,check=True)
        subprocess.run([exe],cwd=combined if unified else MOD,check=True)

if __name__=='__main__':run()
