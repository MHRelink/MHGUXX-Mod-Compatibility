#!/usr/bin/env python3
"""Build the local weapon, style and armor distribution in one fresh directory."""
import argparse
from datetime import datetime
from hashlib import sha256
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

if not __debug__:
    raise SystemExit("请关闭 Python 优化模式，以便运行构建校验。")

ROOT = Path(__file__).resolve().parent
PROJECT = ROOT.parent
GU = PROJECT.parent
ARMOR = ROOT/'辿异司银龙防具'
WORK = PROJECT/'.work/haldo'
IN_TREE = PROJECT.name == 'sources' and (GU/'mods/frontier-five/mod.json').is_file()
DEFAULT_REPO = GU if IN_TREE else WORK/'MHGUXX-Mod-Compatibility'
DEFAULT_DEST = GU.parent if IN_TREE else PROJECT
FZ = Path(os.environ.get('FZ_ROOT', GU/'FZ Monters'))
BASE = PROJECT/'release/边境武器风格_完整交付包_2.0.0/边境武器风格_2.0.0/边境武器风格_单WASM_2.0.0.zip'
CONFIG = json.loads((ROOT/'整合包.json').read_text('utf-8'))
TITLE, VERSION = CONFIG['title'], CONFIG['version']
from build import compile_package
sys.path.insert(0, str(ARMOR))
from armor_data import MOD, generate, emit_tables, writejson
from check_compat import review
from verify import verify


def invoke(*args, **kwargs):
    subprocess.run(list(args), check=True, **kwargs)


def files(root):
    for p in sorted(root.rglob('*')):
        if p.is_symlink():
            raise ValueError(f'交付目录不允许符号链接 {p}')
        if p.is_file() and '__pycache__' not in p.parts:
            yield p.relative_to(root).as_posix(), p


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def save_zip(output, entries):
    sums = {}
    seen = set()
    with ZipFile(output, 'x') as archive:
        for name, path in sorted(entries):
            assert not path.is_symlink() and path.is_file()
            assert name.casefold() not in seen and not name.startswith('/') and '\\' not in name
            seen.add(name.casefold())
            assert all(s not in ('', '.', '..') for s in name.split('/'))
            info = ZipInfo(name, (2027,1,2,0,0,0))
            info.create_system = 3
            info.external_attr = (0o755 if name.endswith('.sh') else 0o644) << 16
            info.compress_type = ZIP_DEFLATED
            b = path.read_bytes()
            sums[name] = sha256(b).hexdigest()
            archive.writestr(info, b)
    with ZipFile(output) as archive:
        assert archive.namelist() == list(sums)
        for name, expected in sums.items():
            assert sha256(archive.read(name)).hexdigest() == expected, name
    return sums


def armor_models(args, tmp, mod):
    src = ARMOR/'tools/frontier'
    dest = tmp/'frontier'
    shutil.copytree(src/'src', dest/'src')
    shutil.copyfile(src/'Cargo.lock', dest/'Cargo.lock')
    path = json.dumps(str(args.converter.resolve()),ensure_ascii=False)[1:-1]
    tpl = (src/'Cargo.toml.in').read_text('utf-8')
    (dest/'Cargo.toml').write_text(tpl.replace('@CONV@',path),'utf-8')
    invoke('cargo','run','-q','--offline','--locked','--manifest-path',dest/'Cargo.toml',
           '--',args.dat,args.nx,mod/'romfs/nativeNX')


def source_files():
    suffixes = {'.py','.sh','.c','.s','.ld','.h','.md','.txt','.json','.lua','.csv','.js','.rs','.in','.lock','.ini'}
    for name, path in files(ROOT):
        if name.startswith(('assets/','output/')) or name == 'SHA256SUMS.txt':
            continue
        preview = name.startswith('辿异司银龙防具/docs/') and path.suffix == '.jpg'
        if (path.suffix in suffixes or path.name == 'LICENSE' or preview) and not any(s.startswith('.') for s in Path(name).parts):
            yield '源码/'+name, path


def checksums(root):
    data = ''.join(f'{digest(p)}  {name}\n' for name,p in files(root) if name != 'SHA256SUMS.txt')
    (root/'SHA256SUMS.txt').write_text(data,encoding='utf8')


def assemble(args, temp, release):
    sdk = args.api/'sdk/runtime-mod'
    work, output = temp/'work', temp/'build'
    mods = output/'runtime_mods'
    mod = mods/MOD
    origin = generate(args.fz,args.nx,work)
    emit_tables(work,origin)
    armor_models(args,temp,mod)
    inventory = compile_package(args,work,output,mod)
    assert CONFIG['id'] == MOD and CONFIG['kind'] == 'wasm'
    assert [p.name for p in mods.iterdir()] == [MOD]
    # Only the external material catalog is read. No dependency is copied.
    item_path = Path('runtime_mods/mhfz-em140/content.json')
    items = args.fz/'dist/FZ-Monters-WASM'/item_path
    windows = args.fz/'dist/FZ-Monters-Windows-x64'/item_path
    if windows.exists():
        assert json.loads(windows.read_bytes())['items'] == json.loads(items.read_bytes())['items']
    report = verify(mod,args.nx,origin,work/'armor.json',items)
    dev = release/'开发资料'
    dev.mkdir(parents=True)
    writejson(dev/'模型与配方.json',report)
    writejson(dev/'技能与强化来源.json',origin)
    invoke(sys.executable,'-B',sdk/'rmod_check.py',mod)
    invoke('node',ARMOR/'tests/combat.js',mod)
    result = review(args.repo,args.api,output,dev/'兼容性',args.nx,inventory)
    assert result['package'] == {MOD:{'kind':'wasm','version':VERSION}}
    assert CONFIG['optional_dependencies'] == {'mhfz-em140':'>=0.8.0'}
    player = release/f'{TITLE}_单WASM_{VERSION}.zip'
    prefix = f'runtime_mods/{MOD}/'
    payload = [(prefix+n,p) for n,p in files(mod)]
    assert len(payload)==len(inventory['files'])==38
    assert not any('/arc/enemy/' in n or '/arc/quest/' in n or
                   n.endswith(('/hunts.tsv','/content.json')) for n,_ in payload)
    assert {n for n,_ in payload if not n.startswith(prefix+'romfs/')} == {prefix+'mod.ini',prefix+'mod.wasm'}
    assert all(p.suffix.lower() in ('.ini','.wasm','.arc','.tex','.json') for _,p in payload)
    assert sum(p.suffix=='.wasm' for _,p in payload)==sum(p.name=='mod.ini' for _,p in payload)==1
    hashed = save_zip(player,payload)
    assert hashed == {prefix+k:v for k,v in inventory['files'].items()}
    stats = dict(title=TITLE,version=VERSION,game='1.4.0',api=1,modules=result['package'],
                 relink=result['relink'],registry=result['compatibility'],
                 optional_dependencies=CONFIG['optional_dependencies'],
                 zip=player.name,sha256=digest(player),entries=hashed)
    writejson(dev/'整包清单.json',stats)
    evidence = ARMOR/'tests/强化扣料记录.json'
    if evidence.is_file():
        recorded = json.loads(evidence.read_bytes())
        if (recorded['zip_sha256']==stats['sha256'] and
                recorded['wasm_sha256']==inventory['files']['mod.wasm']):
            assert {k:5*v for k,v in recorded['deducted'].items()} == report['upgrade_per_set']
            shutil.copyfile(evidence,dev/evidence.name)
    shutil.copytree(output/'audit',dev/'编译记录')
    for _,path in files(ARMOR/'docs'):
        if path.suffix in {'.txt','.md','.jpg'}:
            name = '先读我.txt' if path.name == '说明.txt' else path.name
            shutil.copyfile(path,release/name)
    licenses = dev/'许可'
    licenses.mkdir()
    shutil.copyfile(ROOT/'docs/LICENSE',licenses/'武器-MIT.txt')
    shutil.copyfile(ROOT/'tools/relink/LICENSE',licenses/'Relink-MulanPSL-2.0.txt')
    save_zip(dev/f'{TITLE}_整合源码_{VERSION}.zip',source_files())
    checksums(release)
    print(f'{len(hashed)} 个运行文件，1 个 WASM 模组，1 个安装 ZIP。',flush=True)
    print('SHA-256',stats['sha256'],flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('player',nargs='?',type=Path,default=BASE)
    p.add_argument('out',nargs='?',type=Path,default=DEFAULT_DEST/datetime.now().strftime('rebuild-%Y%m%d-%H%M%S-%f'))
    source = p.add_mutually_exclusive_group()
    source.add_argument('--from-release',type=Path)
    source.add_argument('--packs',type=Path)
    p.add_argument('--llvm-bin',type=Path)
    p.add_argument('--assets',type=Path,default=ROOT/'assets')
    p.add_argument('--out',dest='output',type=Path)
    p.add_argument('--fz',type=Path,default=FZ)
    p.add_argument('--dat',type=Path,default=Path.home()/'Downloads/Monster Hunter Frontier Online 逍遥服/dat')
    p.add_argument('--nx',type=Path,default=Path.home()/'.wine/drive_c/Games/MHGUXX-Relink/data/romfs/nativeNX')
    p.add_argument('--converter',type=Path)
    p.add_argument('--api',type=Path,default=WORK/'MHGUXX-Relink')
    p.add_argument('--repo',type=Path,default=DEFAULT_REPO)
    a = p.parse_args()
    a.converter = a.converter or a.fz/'.work/toa-tracks/converter'
    if a.from_release:
        a.player = a.from_release
    if a.packs:
        a.packs = a.packs.resolve(strict=True)
    else:
        a.player = a.player.resolve(strict=True)
    for field in ('assets','fz','dat','nx','converter','api','repo'):
        setattr(a,field,getattr(a,field).resolve(strict=True))
    dest = (a.output or a.out).absolute()
    if dest.is_symlink() or dest.exists() or dest.resolve().is_relative_to(ROOT):
        raise SystemExit(f'请使用源码之外的新输出目录 {dest}')
    dest.parent.mkdir(exist_ok=True,parents=True)
    with TemporaryDirectory(dir=dest.parent,prefix='.combined-') as td:
        temp = Path(td)
        assemble(a,temp,temp/'release')
        (temp/'release').rename(dest)
    print('交付目录',dest,flush=True)


if __name__ == '__main__':
    main()
