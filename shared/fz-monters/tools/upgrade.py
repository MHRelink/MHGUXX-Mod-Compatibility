#!/usr/bin/env python3
"""Upgrade a verified FZ Monters installation. Preview by default. Requires Python 3.10+."""
from configparser import ConfigParser
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile
import argparse
import json
import re
import sys
import tempfile

BIRD, DRAGON, TOA, MENU = 'hypnoc-forest', 'mhfz-em140', 'mhfz-em150', 'hunt-collections'
HUNTERS = (BIRD, DRAGON, TOA)
MODULES = (*HUNTERS, MENU)
RELEASE = '2027.01.01-toa.1'
VERSIONS = {BIRD:'0.4.0', DRAGON:'0.8.0', TOA:'0.2.0', MENU:'1.3.0'}
ITEM_IDS = set(range(23140,23172)) | set(range(23200,23242)) | set(range(23249,23276))
ROWS = {
    11914001: (DRAGON,11914001,330,'mh.legacy',1,3),
    11914002: (DRAGON,11914002,586,'mh.legacy',4,16),
    11915001: (TOA,11915001,150,'mh.legacy',4,3),
    11974001: (BIRD,11974001,174,'mh.legacy',1,78),
    11974002: (BIRD,11974002,430,'mh.legacy',2,78),
    11974003: (BIRD,11974003,686,'mh.legacy',3,78),
}
FORM = {q: row[2] for q, row in ROWS.items()}
ICON = {19774,19778,19782,19841,19842,19850}
ICON_KEYS = ({f'gui/hypnoc/em174_{i:02}' for i in range(3)}
             | {f'gui/shiginryu/em074_{i:02}' for i in (1,2)} | {'gui/toa/em150_00'})
REWARD_KEYS = {f'rem_{g}{q%100000:05}'.encode() for q in FORM for g in (7,8,9)}
TABLE = Path(MENU)/'hunts.tsv'

# Sorted relative names + NUL + SHA-256 of each file. Only swap intact, known trees.
CURRENT = {
    'WASM': {
        BIRD: '281076953459339cc4d7ca543854e8f135317d6790c21b4640909a9fc169bf62',
        DRAGON: 'b5667d8d12272482b61e54883dde84a8405fe3b42746d2ae56e880e6f781175a',
        TOA: '940faff53aa66a7b4494ecc1b44a854f4b94417a6ed48c05ded2b514b8797c33',
    },
    'Windows-x64': {
        BIRD: '73477ab0abf54b899ca591ab91ecc243245567ee9a1c71d68bdbad607348fd07',
        DRAGON: 'd3b52c6763da6a03fb65b6a5b59fa177c0d901407d39c8222d829781355d7823',
        TOA: '462d7cfe69b8f095332d0e51f224e9b54f9e77a44af7531e38a68385a285ea56',
    },
}
MENU_DIGEST = '4210b59b928f48c9c92597775e7aa519fd14c2457006f86347835eb51910b11c'
KNOWN = {
    BIRD: {
        '3f28f83071ede1d966ed5123ce8e03deb20a4b647d541a3caf0c47ca244dcf7d', # 2027.01.01 before GU rarity and drop balancing
        'a40ac59416c36cc49a98b39c67c95c930b1aeaab1bb5c7a602448eb98a3feb97', # 2027.01.01 before GU rarity and drop balancing
        '203b2f4e95f7492335bc41f529c11acb74ccb459cab360745240ae5a812deca8', # 0.2.0
        'ace3194d873f9f488460f940bb5e37c9f63281c85e39797e5f84efbe8fd5731c', # 0.3.0
        '4b21f2da0db3acf640050be1b5d195f34665c4be29755e78438a7eb8e5d7adc4', # 0.3.1
        'b5dec1b130c2da0cea41dbdd38445914e2b5ac03043f310f25ce0bc7a43f404f', # WASM
        'efe441e363bda95712f6ada9b94863a95125a4114e4c634e296df2ebedd42f2e', # native
    },
    DRAGON: {
        'a8f86b21f906ab43751304416417800fc874bed7a8a38504a0df636d017f1d05', # 2027.01.01 before GU rarity and drop balancing
        'af3441a306daaabdfa82825ed15acee74080dccacbbb47a043cb979b6dc22591', # 2027.01.01 before GU rarity and drop balancing
        '7be5668c62e9f8cee251174a2ab018cad03a81e9a30a80381d79f86aa9c3913f', # 2027.01.01 before Area 8 glyph fix
        'b230b793259e130e87135da9912cccac1a7a720dc969d8ccfd0b73d31d9886e4', # 2027.01.01 before Area 8 glyph fix
        '4430bb38459e39a7f3c5da708485b572c54ae312141b1af01f358dd38bee5895', # 0.3.0
        'e95827528756aacb76ac3f2258bd726abe4ecdd8983f1322b0e953e03413e434', # 0.7.0
        '8df0ed9668cb0881ee8a519988e3ffeb8cd0d0832196a93d0eb34f4deffe7e58', # 0.7.0 + icons
        '2ace09d1f7026c97fcacd3c280071456e47d84c4b92b73d967e3e5ba4d798d60', # WASM
        'fe412095ab777ee8cc16bdc03a29b8dcc16b250ac7e25db90c3ff59a3b41b9b7', # native
        '4564d48601b9e9de417f7c3930f75371f893bf1fabf993f0d85b9b10794335a0', # 2027.01.01 before corpse collision fix
        'd9afcfc334df4eec23fa68bbfeec5bf3ee85974cfb9dfd5f7ce0b204d1044798', # 2027.01.01 before corpse collision fix
    },
    TOA: {
        '92735b1e4d96cf7d38125136b45c3a57cb471ef988bc98eb1eb464ccd27bd8fa', # 2027.01.01, before hunter reactions
        '1fc7ede545ad219118d3a6200340066132076ad82baad5ce02d93ad7eca15655', # 2027.01.01, before hunter reactions
        'eb2c6c3840de88cb9b1bfd52748fe7292fe3339b6a09fa263ee766dfe73f53b3', # 2027.01.01 before GU rarity and drop balancing
        '99612a2e8fd3981877d6b0550b80482b2746cccba0c2925e79160f44fbc2761a', # 2027.01.01 before GU rarity and drop balancing
        '373c4ebee06e6281e131d06f77095429bd37c92575b43abbf2b69acf20a3473c', # 2027.01.01 before Area 8 glyph fix
        '31f84286eba1b4072f056cf39467a4641b53e334b48d7ea45d78d86e1be41fe4', # 2027.01.01 before Area 8 glyph fix
        '07e52cb8f5180cfff89ba6a9003c9b5d242b6d9136832ff3968b228792130c5b', # 2027.01.01 before corpse collision fix
        '38c15e87da4a678eff4a83e7b1325679978e6294f55d2717695f857d03161734', # 2027.01.01 before corpse collision fix
    },
}
for trees in CURRENT.values():
    for mod, value in trees.items():
        KNOWN[mod].add(value)

def require(ok,why):
    if not ok:raise ValueError(why)

def number(token,low,high):
    require(re.fullmatch('[0-9]+',token) and low<=int(token)<=high,f'酒馆数字字段无效 {token!r}')
    return int(token)

def parse(data):
    require(0<len(data)<=32768 and b'\0' not in data,'酒馆表大小或编码无效')
    text=data.decode('utf-8-sig')
    rows={}
    for line in text.split('\n'):
        require(len(line.encode())<192,'酒馆单行超过 191 字节')
        line=line.strip(' \t\r')
        if not line or line.startswith('#'):continue
        f=re.split('[ \t\r]+',line)
        require(len(f) in (5,6),f'酒馆列数无效 {line!r}')
        owner,id_,sid,group,level=f[:5]
        require(re.fullmatch('[a-zA-Z0-9_.-]{1,63}',owner),f'无效的模块名 {owner}')
        q=number(id_,10000000,99999999)
        species=number(sid,1,4095)
        star=number(level,1,8)
        stage=17 if len(f)==5 else number(f[5],1,199)
        require(stage!=100 and (len(f)==5 or not f[5].startswith('0')),f'地图号无效 {stage}')
        if group=='mh.spinoff':group='mh.legacy'
        require(group in ('mh.legacy','mh.modern'),f'酒馆分组无效 {group}')
        require(q not in rows,f'酒馆任务号重复 {q}')
        rows[q]=owner,q,species,group,star,stage
    require(0<len(rows)<=256,'酒馆任务数必须在 1 到 256 之间')
    return rows

def merge(data):
    rows=parse(data)
    for q,row in rows.items():
        if q in ROWS:
            require(ROWS[q]==row,f'已有任务 {q} 与整合包登记冲突，保留原表')
        else:
            require(row[2] not in FORM.values() and row[0].casefold() not in HUNTERS,
                    f'任务 {q} 已占用整合包物种或模块名')
    missing=[r for q,r in ROWS.items() if q not in rows]
    if not missing:return data
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    result=data+(b'' if data.endswith(b'\n') else nl)
    result+=b''.join('\t'.join(map(str,row)).encode()+nl for row in missing)
    require(parse(result)=={**rows,**ROWS},'合并校验失败')
    return result

def manifest(p):
    cfg=ConfigParser(interpolation=None,strict=False)
    cfg.read(p,encoding='utf-8-sig')
    return cfg['mod']

def linked(p):
    # Path.is_junction was added after Python 3.10. Inspect the reparse
    # attribute directly so the supported Windows versions agree.
    try:attrs=getattr(p.lstat(),'st_file_attributes',0)
    except FileNotFoundError:return False
    return bool(attrs&0x400) or p.is_symlink() or getattr(p,'is_junction',lambda:False)()

def normal_dir(p):
    require(not linked(p),f'目标是链接或联接 {p}')
    require(not p.exists() or p.is_dir(),f'目录被同名文件占用 {p}')

def files(folder):
    result = {}
    def walk(current):
        normal_dir(current)
        if not current.exists():
            return
        for entry in current.iterdir():
            require(not linked(entry), f'链接或联接需要手动检查 {entry}')
            if entry.is_dir():
                walk(entry)
                continue
            require(entry.is_file(), f'无法检查 {entry}')
            result[entry.relative_to(folder).as_posix()] = entry
    walk(folder)
    return result


def fingerprint(path):
    require(not linked(path),f'目标是链接或联接 {path}')
    if not path.exists(): return None
    if path.is_file(): return sha256(path.read_bytes()).hexdigest()
    digest = sha256()
    for name, p in sorted(files(path).items()):
        digest.update(name.encode() + bytes(1) + sha256(p.read_bytes()).digest())
    return digest.hexdigest()


def unpack(package, stage):
    total=0
    with ZipFile(package) as z:
        require(z.namelist().count('manifest.json')==1, '缺少唯一的整合包清单')
        info = json.loads(z.read('manifest.json'))
        require(info.get('release')==RELEASE and info.get('modules')==VERSIONS and
                info.get('requires')==['controller.reaction_tracks','RM_ACTION_REACTION_TRACK'] and
                info['game']=='1.4.0' and info['native_abi']==17 and
                info['variant'] in ('WASM','Windows-x64') and info['quest_ids']==sorted(ROWS),
                '请选择本版完整整合包')
        actual = {}
        for f in z.infolist():
            if not f.filename.startswith('runtime_mods/'): continue
            key = f.filename[len('runtime_mods/'):]
            parts = key.split('/')
            require(len(parts)>=2 and parts[0] in MODULES and
                    all(re.fullmatch('[a-zA-Z0-9_.-]+',p) and p not in ('.','..') for p in parts)
                    and key.casefold() not in actual and f.file_size <= 64*1024*1024,
                    f'无法使用包内路径 {key}')
            total+=f.file_size
            require(total<=128*1024*1024 and len(actual)<187, '整合包体积或文件数异常')
            raw = z.read(f)
            require(info['sha256'].get(key) == sha256(raw).hexdigest(),f'包内校验失败 {key}')
            out = stage / key
            out.parent.mkdir(parents=True,exist_ok=True)
            out.write_bytes(raw)
            actual[key.casefold()] = key
        require(len(actual)==187 and set(actual.values())==info['sha256'].keys(),'运行文件列表不完整')
    for mod in HUNTERS:
        ini = manifest(stage/mod/'mod.ini')
        expected_kind = 'wasm' if info['variant']=='WASM' else 'native'
        require(ini['id']==mod and ini['kind']==expected_kind and ini['version']==VERSIONS[mod]
                and (stage/mod/'content.json').is_file(), f'模块入口有误 {mod}')
        require(fingerprint(stage/mod)==CURRENT[info['variant']][mod], f'本次构建未登记，保留现有目录 {mod}')
    require(fingerprint(stage/MENU)==MENU_DIGEST,
            '无法识别酒馆包')
    require(merge((stage/TABLE).read_bytes())==(stage/TABLE).read_bytes(),'酒馆登记表不完整')
    return info['variant']


def check_quest_ids(rows,label):
    for quest in rows:
        qid=quest.get('quest_id')
        require(qid not in FORM,f'{label} 已登记任务 {qid}')

def check_item_ids(rows,label):
    for row in rows:
        item=row.get('id')
        require(item not in ITEM_IDS,f'{label} 已登记素材 {item}')

def check_reward_ids(rows,label):
    for row in rows:
        species=row['species']
        if isinstance(species,dict):
            species=species['base'] | (species.get('sub',0)<<8)
        rank=row['rank']
        require(species not in FORM.values() or rank not in range(5),
                f'{label} 已登记物种 {species} 的等级 {rank} 部位或捕获报酬')

def inspect_table(key,path,label):
    for directory,wrapper,check in [('item','items',check_item_ids),
                                    ('monster_reward','rewards',check_reward_ids),
                                    ('quest','quests',check_quest_ids)]:
        if f'/table/{directory}/' in key:
            obj=json.loads(path.read_text('utf-8-sig'))
            check(obj[wrapper] if isinstance(obj,dict) else obj,f'{label}/{key}')
            return

def inspect_quest(key,data,label):
    """Check identities even when a conflicting file has a different filename."""
    if key.endswith('.qdl') and len(data)==308:
        keys={data[i:i+16].split(b'\0')[0] for i in range(12,308,20)}
        require(not keys&REWARD_KEYS,f'{label} 已占用整合包任务的报酬编号')
    elif key.endswith('.ext') and len(data)==369:
        qid=int.from_bytes(data[12:16],'little')
        require(qid not in FORM,f'{label} 的 EXT 已登记任务 {qid}')
    elif '/arc/quest/' in key and key.endswith('.arc') and data[:6]==b'ARC\x00\x11\x00':
        n=int.from_bytes(data[6:8],'little')
        require(len(data)>=12+n*80,f'{label} 的任务 ARC 目录不完整')
        for pos in range(12,12+n*80,80):
            name=data[pos:pos+64].split(b'\0',1)[0].lower().replace(b'\\',b'/').split(b'/')[-1]
            require(name not in REWARD_KEYS,f'{label} 的任务 ARC 已占用整合包报酬编号')
            require(not any(name in (f'questlink_{q}'.encode(),f'questdata_{q}'.encode()) for q in FORM),
                    f'{label} 的任务 ARC 已占用整合包任务号')

def quest_file(key):
    return key.endswith(('.qdl','.ext')) or '/arc/quest/' in key and key.endswith('.arc')

def collisions(runtime,stage,legacy=False):
    paths={k.casefold() for mod in HUNTERS for k in files(stage/mod/'romfs')}
    for folder in runtime.iterdir():
        if not folder.is_dir() or not legacy and folder.name in MODULES:continue
        normal_dir(folder)
        ini=folder/'mod.ini'
        require(not linked(ini),f'模块配置需要手动检查 {ini}')
        if not legacy and ini.is_file():
            require(manifest(ini).get('id','').casefold() not in MODULES,f'重复运行包 {folder}')
        tree=files(folder/'romfs')
        overlap=paths & {k.casefold() for k in tree}
        require(not overlap,f'{folder.name} 同路径冲突 {sorted(overlap)[:3]}')
        for key,path in tree.items():
            key=key.casefold()
            if key.endswith('.json'):
                inspect_table(key,path,folder.name)
            elif quest_file(key):
                if key.endswith('.arc'):
                    with path.open('rb') as f:
                        header=f.read(12)
                        data=header+f.read(int.from_bytes(header[6:8],'little')*80)
                else:data=path.read_bytes()
                inspect_quest(key,data,folder.name)
        info=folder/'content.json'
        require(not linked(info), f'清单需要手动检查 {info}')
        if not info.is_file():continue
        obj=json.loads(info.read_text('utf-8-sig'))
        for m in [*obj.get('monsters',[]),*obj.get('monster_overrides',[])]:
            tex=m.get('texture') or m.get('icon_texture') or {}
            tex_key=tex.get('path','').replace('\\','/').casefold().removesuffix('.tex')
            tex_key=tex_key.removeprefix('app:/').removeprefix('nativenx/')
            require(m.get('id') not in FORM.values() and tex.get('code') not in ICON and tex_key not in ICON_KEYS,
                    f'{folder.name} 已登记相同物种或图标')
        check_quest_ids(obj.get('quests',[]),folder.name)
        check_item_ids(obj.get('items',[]),folder.name)
        check_reward_ids(obj.get('rewards',[]),folder.name)
        require(all(m.get('id')!=78 for m in obj.get('maps',[])),f'{folder.name} 已提供地图 78')

def plan(runtime, stage):
    normal_dir(runtime)
    if runtime.exists():
        for p in runtime.iterdir():
            require(p.name.casefold() not in MODULES or p.name in MODULES,
                    f'已存在仅大小写不同的目录 {p.name}')
        collisions(runtime, stage)
    legacy = runtime.parent/'mods'
    normal_dir(legacy)
    if legacy.is_dir(): collisions(legacy,stage,legacy=True)
    changes = {}
    for mod in HUNTERS:
        target = runtime/mod
        normal_dir(target)
        before = fingerprint(target)
        after = fingerprint(stage/mod)
        if before == after: continue
        require(before is None or before in KNOWN[mod],
                f'{mod} 含本地修改或未知版本，请先将它移到加载目录外备份。')
        changes[Path(mod)] = (before,after)
    menu = runtime/MENU
    normal_dir(menu)
    if menu.exists():
        for name in ('mod.ini','collections.dll','libcollections.so'):
            require(fingerprint(menu/name)==fingerprint(stage/MENU/name),
                    f'已装酒馆的 {name} 与标准 1.3.0 不同，保留原目录。')
        require(not linked(runtime/TABLE), '酒馆表是链接')
        raw = (runtime/TABLE).read_bytes()
        merged = merge(raw)
        if merged != raw:
            (stage/TABLE).write_bytes(merged)
            changes[TABLE] = (sha256(raw).hexdigest(),sha256(merged).hexdigest())
    else:
        changes[Path(MENU)] = (None,fingerprint(stage/MENU))
    return changes


def commit(runtime, stage, changes):
    backup = None
    moved, added = [], []
    new_dir = not runtime.exists()
    runtime.mkdir(exist_ok=True)
    try:
        for key, (before,after) in changes.items():
            dst = runtime/key
            normal_dir(dst.parent)
            require(fingerprint(dst)==before, f'检查后目标已变化 {dst}')
            if before is not None:
                if backup is None:
                    backup = Path(tempfile.mkdtemp(prefix='FZ-Monters-backup-',dir=runtime.parent))
                old = backup/key
                old.parent.mkdir(parents=True,exist_ok=True)
                dst.rename(old)
                moved.append(key)
            (stage/key).rename(dst)
            added.append(key)
            require(fingerprint(dst)==after, f'安装后复核失败 {dst}')
    except BaseException:
        for key in reversed(added):
            (runtime/key).rename(stage/key)
        for key in reversed(moved):
            (backup/key).rename(runtime/key)
        if new_dir and not any(runtime.iterdir()):
            runtime.rmdir()
        raise
    return backup


def install(root, package, apply=False):
    normal_dir(root)
    runtime = root/'runtime_mods'
    require(root.is_dir() and (runtime.is_dir() or (root/'mhguxx-relink.exe').is_file()),
            '请指定包含 runtime_mods 或 mhguxx-relink.exe 的游戏数据根目录。')
    require(not package.resolve().is_relative_to(runtime.resolve()),'请将安装包放在 runtime_mods 外。')
    with tempfile.TemporaryDirectory(prefix='FZ-stage-',dir=root if apply else None) as tmp:
        stage = Path(tmp)
        variant = unpack(package,stage)
        print('凍王龍 0.2.0 需要支持 reaction_tracks 的 Relink。此工具只处理模组，宿主需单独准备。')
        changes = plan(runtime, stage)
        if not changes:
            print(f'{variant} 已安装，酒馆登记齐全。')
            return None
        print(f'{variant} 将更新', '、'.join(p.as_posix() for p in changes))
        if not apply:
            print('预览完成，未写入游戏目录。确认后请退出游戏，加 --apply 执行。')
            return None
        backup = commit(runtime, stage, changes)
        if backup: print('原文件已保存到',backup)
        print('安装完成。请启用四个模组并重启，进入集会酒馆的「旧时代怪物」。')
        return backup


if __name__=='__main__':
    parser = argparse.ArgumentParser(description='安装一个 FZ Monters 整合包，保留自定义酒馆登记。默认只预览。')
    parser.add_argument('--root',type=Path,required=True,help='Relink 数据根目录')
    parser.add_argument('--package',type=Path,required=True,help='完整整合包 ZIP 路径')
    parser.add_argument('--apply',action='store_true',help='退出游戏后执行写入')
    args=parser.parse_args()
    try:
        install(args.root,args.package,args.apply)
    except Exception as exc:
        sys.exit(f'安装未完成。{exc}')
