"""Stage only W12 and book-menu overrides, plus the two private banks."""
import csv,os,re,shutil,subprocess,sys,tempfile
from pathlib import Path
from source import ROOT
from arc_tool import read_entries

MOD=Path('mods/RiseHuntingHorn')
ROM=Path('romfs/nativeNX')
GAME=ROOT/'04_assets/MHGU_romfs/romfs'
LANGUAGES='chS chT eng fre ger ita spa'.split()
CHANGED={'arc/player/quest/w12.arc':[
    (r'player\hit\pl_we12_hitsize',0x5653c1b0),
    (r'player\mot\w12\w12',0x76820d81),
    (r'sound\call\pl\pl_wp12',0x10ebe843)]}
CHANGED.update({f'{lang}/arc/village/common_{lang}.arc':[
    (('eng' if lang in ('chS','chT') else lang)+r'\GUI\04_lobby\home\item_box\menu_style',
     0x22948394)] for lang in LANGUAGES})
PRIVATE=['arc/forge/rise_hh_fx.arc','arc/forge/rise_hh_se.arc']
MODULE=Path('runtime_mods/rise-hh')
NATIVE=['mod.ini','horn.dll','librise_hh.so']

def paths(stage):
    return [stage/MODULE/name for name in NATIVE]+[stage/MOD/ROM/name for name in [*CHANGED,*PRIVATE]]

def stage_path(run,name):
    if not re.fullmatch(r'data|mix[0-9]{2,3}',name):raise ValueError(name)
    p=run/name
    if p.resolve()!=p:raise ValueError(p)
    return p

def table(arc):
    _,version,entries=read_entries(arc)
    if version!=17:raise ValueError(('ARC version',arc,version))
    return [(e['name'],e['hash'],e['flags'],e['dsize']) for e in entries]

def require_delta(stage):
    # Packaging accepts only exact override sets. Never fall back to the full build.
    for p in paths(stage):
        if p.resolve()!=p or not p.is_file() or not p.stat().st_size:raise ValueError(p)
    for rel,expected in CHANGED.items():
        entries=table(stage/MOD/ROM/rel)
        if [e[:2] for e in entries]!=expected or any(not e[3] for e in entries):
            raise ValueError(('expected W12 or menu delta',rel,len(entries),expected))

def trim(run,name,source='data'):
    src=stage_path(run,source)
    dst=stage_path(run,name)
    if name=='data' or dst.exists():raise FileExistsError(dst)
    for p in paths(src):
        if p.resolve()!=p or not p.is_file() or not p.stat().st_size:raise ValueError(p)
    tool=os.environ.get('MHGU_ARCBARBER') or ROOT/'.tools/arcBarber-1.3/arctool.py'
    with tempfile.TemporaryDirectory(dir=run,prefix='hh_delta_') as tmp:
        tmp=Path(tmp)
        full=tmp/'full'
        candidate=tmp/'candidate'
        diff=candidate/MOD
        merged=tmp/'regrown'
        for rel in CHANGED:
            target=full/ROM/rel
            table0=table(GAME/'nativeNX'/rel)
            table1=table(src/MOD/ROM/rel)
            if [e[:3] for e in table0]!=[e[:3] for e in table1]:
                raise ValueError(('unexpected ARC table change',rel))
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src/MOD/ROM/rel,target)
        cmd=[sys.executable,'-B',tool,'trim',GAME,full,'--out',diff,'--flat','--jobs','2']
        subprocess.run([*cmd,'--dry-run'],check=True)
        subprocess.run(cmd,check=True)
        for target in [candidate/MODULE/f for f in NATIVE]+[diff/ROM/f for f in PRIVATE]:
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src/target.relative_to(candidate),target)
        require_delta(candidate)
        subprocess.run([sys.executable,'-B',tool,'merge',GAME,diff,'--out',merged,'--jobs','2'],check=True)
        rows=[]
        for rel,expected in CHANGED.items():
            old=full/ROM/rel
            new=diff/ROM/rel
            before=table(old)
            if before!=table(merged/ROM/rel):raise ValueError(('regrown ARC table mismatch',rel))
            if [e for e in before if e[:2] in expected]!=table(new):raise ValueError(('delta metadata',rel))
            rows.append([rel,len(before),len(expected),len(before)-len(expected),old.stat().st_size,
                         new.stat().st_size,'|'.join(e[0] for e in expected),'matched'])
        for rel in PRIVATE:
            p=diff/ROM/rel
            count=len(table(p))
            rows.append([rel,count,count,0,(src/MOD/ROM/rel).stat().st_size,p.stat().st_size,'*','private'])
        report=run/(name+'-delta.csv')
        with report.open('x',encoding='utf-8-sig',newline='') as out:
            w=csv.writer(out)
            w.writerow(['arc','full','kept','removed','before_bytes','after_bytes','members','regrown_table'])
            w.writerows(rows)
        candidate.rename(dst)
        print(dst,'ARC bytes',sum(r[4] for r in rows),'->',sum(r[5] for r in rows),report)
