"""Run from gumod with the workspace Python and an isolated work.ps1 folder."""
import argparse
from pathlib import Path
import subprocess
import sys
import shutil
from elftools.elf.elffile import ELFFile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SUPPORT = ROOT/'01_plugins/postfx_character_light'
sys.path[:0] = [str(SUPPORT/'tools'),str(ROOT/'06_tools')]
import elf2nro
import check_relocations

VERSION='v1.2.1-Recomp'
elf2nro.MODULE_ID = b'MHGU.GuildSavior.Crystal.1.2.1'.ljust(32,b'\0')


def compile_plugin(run, native, trace):
    cc=shutil.which('arm-none-eabi-gcc') or str(sorted((ROOT/'.tools/arm-embedded-gcc').glob('*/bin/arm-none-eabi-gcc.exe'))[-1])
    elf=run/'guild_medal.elf'
    shared=SUPPORT/'src'
    command=[cc,'-std=c11','-mcpu=cortex-a57','-marm','-mfpu=neon','-mfloat-abi=softfp',
             '-O2','-fPIC','-ffreestanding','-fno-builtin','-fno-stack-protector','-fno-unwind-tables',
             '-fno-asynchronous-unwind-tables','-fvisibility=hidden','-nostdlib','-shared',
             '-Wall','-Wextra','-Werror','-I',str(shared),'-DTRACE='+str(int(trace)),
             str(HERE/'medal.c'),str(shared/'start.S'),'-Wl,-T,'+str(shared/'switch32.ld'),
             '-Wl,--hash-style=both','-Wl,--version-script='+str(shared/'exports.map'),
             '-Wl,-z,noexecstack','-Wl,--build-id=none','-Wl,-init,init,-fini,fini','-o',str(elf)]
    subprocess.run(command,check=True)
    with elf.open('rb') as f:
        e=ELFFile(f)
        imports={s.name for s in e.get_section_by_name('.dynsym').iter_symbols() if s.name and s.entry.st_shndx=='SHN_UNDEF'}
        assert imports <= {'forge_hook_create','forge_log','forge_mem_getMainTextAddr','forge_mem_getMainRodataAddr',
                           'igSliderFloat','igCheckbox','igButton','igTextUnformatted','igSeparator',
                           'forge_fs_mountSaveData','forge_fs_unmountSaveData','fopen','fclose','fread','fwrite'},imports
        assert not any((s.entry.st_value & 1) and s.entry.st_info.type=='STT_FUNC' for s in e.get_section_by_name('.symtab').iter_symbols())
    nro=native/'plugins/guild_medal.nro'
    nro.parent.mkdir(parents=True,exist_ok=True)
    nro.write_bytes(elf2nro.convert(elf.read_bytes()))
    _,info=check_relocations.describe(str(nro))
    print('Guild Medal',VERSION,'trace' if trace else 'release',nro.stat().st_size,'bytes, ARM32 relocations OK',info['total_writes'])


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('run',type=Path)
    ap.add_argument('--trace',action='store_true')
    ap.add_argument('--only',choices=['assets','plugin'])
    opts=ap.parse_args()
    run=opts.run.resolve()
    if run.parent!=ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():
        ap.error('Use a work.ps1 task folder')
    native=run/'mod/romfs/nativeNX'
    if opts.only!='plugin':
        from assets import build
        build(native/'arc/forge/guild_medal.arc')
    if opts.only!='assets':
        compile_plugin(run,native,opts.trace)
    if (HERE/'说明.txt').is_file():
        shutil.copyfile(HERE/'说明.txt',run/'mod/说明.txt')


if __name__=='__main__':
    main()
