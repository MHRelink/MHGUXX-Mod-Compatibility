"""Build a universal Relink stage. Package the same tested stage."""
import argparse,configparser,re,shutil,subprocess,sys
from pathlib import Path
from zipfile import ZIP_DEFLATED,ZipFile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path.append(str(ROOT/'06_tools'))
from modpack import staged_zips

BASE=Path('runtime_mods/rise-db')
DATA=Path('mods/RiseDualBlades/romfs/nativeNX/arc')
GUIDE=Path('曙光双刀-使用说明.txt')
FILES=(BASE/'mod.ini',BASE/'dual.dll',BASE/'librise_db.so',DATA/'player/quest/w11.arc',
       DATA/'rise_db/actions.arc',DATA/'rise_db/silk.arc',BASE/'effects.rgba',GUIDE)
VERSION='3.3.0'
TAG='v'+VERSION.removesuffix('.0')+'-Relink'
OUT=ROOT/'02_build/成品MOD/曙光双刀'/TAG/('曙光双刀_'+TAG+'.zip')

def validate(stage):
    from elftools.elf.elffile import ELFFile
    import pefile
    for rel in FILES:
        p=stage/rel
        if p.resolve()!=p or not p.is_file() or p.stat().st_size<=0:raise ValueError(p)
    cfg=configparser.ConfigParser(interpolation=None)
    cfg.read(stage/FILES[0],encoding='utf-8-sig')
    manifest=dict(cfg['mod'])
    if manifest!=dict(id='rise-db',name='Sunbreak Dual Blades',version=VERSION,game='1.4.0',kind='native',api='1',
                      native='dual.dll',native_windows_x86_64='dual.dll',native_android_aarch64='librise_db.so',
                      native_abi_min='17',native_abi_max='17'):
        raise ValueError(manifest)
    hooks={'rmod_init','rmod_shutdown'}
    with pefile.PE(str(stage/FILES[1]),fast_load=True) as pe:
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXPORT']])
        if pe.FILE_HEADER.Machine!=0x8664 or not hooks<={x.name.decode() for x in pe.DIRECTORY_ENTRY_EXPORT.symbols if x.name}:
            raise ValueError('Windows x64 DLL or exports')
    with (stage/FILES[2]).open('rb') as file:
        e=ELFFile(file)
        if (e['e_machine']!='EM_AARCH64' or e['e_type']!='ET_DYN' or
                not hooks<={x.name for x in e.get_section_by_name('.dynsym').iter_symbols() if x['st_shndx']!='SHN_UNDEF'} or
                any(s['p_align']<16384 for s in e.iter_segments() if s['p_type']=='PT_LOAD')):
            raise ValueError('Android ARM64 shared library, exports or page alignment')
    if (stage/GUIDE).read_text('utf-8-sig').count(TAG)!=2:raise ValueError('guide version')
    print('Windows x64 and Android ARM64, ABI 17, both exports present, 16K Android alignment')

def stage_build(run,sdk,stage):
    if not re.search(r'(?m)^#define RM_NATIVE_API_VERSION\s+1[78]\s*$',
                     (sdk/'runtime/mod_native.h').read_text('utf-8-sig')):raise ValueError('Relink SDK v17 or v18 required')
    if stage.exists():raise FileExistsError(stage)
    # Always compile both libraries from the same non-trace ARM payload.
    subprocess.run([sys.executable,'-B',HERE/'port.py',run,sdk,'--android'],check=True)
    stage.mkdir()
    for rel in FILES:
        out=stage/rel
        out.parent.mkdir(parents=True,exist_ok=True)
        if rel==GUIDE:
            out.write_text((HERE/rel).read_text(encoding='utf-8-sig'),encoding='utf-8-sig')
        else:
            src=run/('Windows' if rel.parts[0]=='runtime_mods' else 'trimmed')/rel
            if src.resolve()!=src:raise ValueError(src)
            shutil.copyfile(src,out)
    validate(stage)
    print(stage)

def package(stage):
    if not stage.is_dir():raise ValueError(stage)
    with staged_zips([OUT]) as streams,ZipFile(streams[0],'w',compression=ZIP_DEFLATED,compresslevel=7) as z:
        for rel in FILES:
            src=stage/rel
            if src.resolve()!=src or not src.stat().st_size:raise ValueError(src)
            z.write(src,rel.as_posix())
    print(OUT,OUT.stat().st_size,'bytes')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('run',type=Path)
    p.add_argument('--name',default='dist')
    which=p.add_mutually_exclusive_group(required=True)
    which.add_argument('--stage',type=Path,metavar='SDK')
    which.add_argument('--pack',action='store_true')
    opt=p.parse_args()
    run=opt.run.resolve()
    if run.parent!=ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():raise ValueError(run)
    if not re.fullmatch('dist[a-z0-9_]*',opt.name):raise ValueError(opt.name)
    stage=run/opt.name
    if stage.resolve()!=stage:raise ValueError(stage)
    if opt.pack:package(stage)
    else:stage_build(run,opt.stage.resolve(),stage)
