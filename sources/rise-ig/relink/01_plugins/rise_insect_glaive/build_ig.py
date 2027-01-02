"""Build a Relink runtime mod only. No legacy plugin files or live installation."""
import os, sys, shutil, subprocess, argparse, re, struct
from pathlib import Path
from elftools.elf.elffile import ELFFile
from ig_source import HERE, ROOT, checked
from menu_ig import settings,hud
SDK=ROOT/'.tools/relink-runtime-sdk/1.0-preview-abi17-992/runtime'
ABI=HERE.parent/'rise_switch_axe/runtime'
def image(elf,run):
    with elf.open('rb') as file:
        e=ELFFile(file)
        assert e['e_machine']=='EM_ARM' and e['e_type']=='ET_DYN'
        segments=[s for s in e.iter_segments() if s['p_type']=='PT_LOAD']
        blob=bytearray(max(s['p_vaddr']+s['p_memsz'] for s in segments))
        for seg in segments:
            start=seg['p_vaddr']
            blob[start:start+seg['p_filesz']]=seg.data()
        sym=e.get_section_by_name('.dynsym')
        symbols={s.name:s['st_value'] for s in sym.iter_symbols()}
        table=e.get_section_by_name('.symtab')
        walk,=table.get_symbol_by_name('w13_walk_back')
        stride=walk['st_value']
        wrist,=table.get_symbol_by_name('ig_wrist')
        insect,=table.get_symbol_by_name('insect')
        wing=insect['st_value']
        silk,=table.get_symbol_by_name('silk_frame')
        fx=silk['st_value']
        if silk['st_size']!=332 or fx%4 or not any(
              seg['p_flags']&2 and seg['p_vaddr']<=fx and fx+332<=seg['p_vaddr']+seg['p_memsz']
              for seg in segments):raise ValueError('invalid W13 silk sample area')
        if insect['st_size']!=64 or wing%4 or not any(
              seg['p_flags']&2 and seg['p_vaddr']<=wing and wing+64<=seg['p_vaddr']+seg['p_memsz']
              for seg in segments):
            raise ValueError('invalid W13 wirebug sample area')
        packet=wrist['st_value']
        if wrist['st_size']!=60 or packet%4 or not any(
              seg['p_flags']&2 and seg['p_vaddr']<=packet and packet+60<=seg['p_vaddr']+seg['p_memsz']
              for seg in segments):
            raise ValueError('invalid W13 wrist sample area')
        if not stride or stride%4 or not any(
              seg['p_flags']&1 and seg['p_vaddr']<=stride<seg['p_vaddr']+seg['p_filesz'] for seg in segments):
            raise ValueError('invalid W13 pace return address')
        rel=[];imports=[]
        for sec in e.iter_sections():
            if sec['sh_type']!='SHT_REL':continue
            for item in sec.iter_relocations():
                typ,off=item['r_info_type'],item['r_offset']
                if off+4>len(blob) or off%4:raise ValueError(off)
                if typ==23:rel.append(off)
                elif typ==22:
                    name=sym.get_symbol(item['r_info_sym']).name
                    if not name.isidentifier() or name.startswith('forge_'):raise ValueError(name)
                    imports.append((name,off))
                else:raise ValueError(typ)
    services='\n'.join((HERE/n).read_text(encoding='utf8') for n in ('runtime.c','hud.inc'))
    missing={n for n,_ in imports if 'case svc_'+n+':' not in services}
    if missing:raise RuntimeError(('unresolved service',missing))
    with (run/'stride_entry.h').open('w',encoding='ascii') as header:
        print(f'#define ENTRY_w13_walk_back {stride}u',file=header)
        print(f'#define ENTRY_insect {wing}u',file=header)
        print(f'#define ENTRY_silk_frame {fx}u',file=header)
        print(f'#define ENTRY_ig_wrist {packet}u',file=header)
    with (run/'logic.h').open('w') as header:
        for name in ['init','render','hm_editor','hm_update']:
            print('#define ENTRY_'+name,symbols[name],file=header)
        print('static unsigned char image[%d] = '%len(blob),file=header)
        raw=blob.rstrip(b'\0')
        for i in range(0,len(raw),128):print('"'+''.join('\\x%02x'%x for x in raw[i:i+128])+'"',file=header)
        print(';\nstatic const uint32_t reloc[]={'+','.join(map(str,rel))+'};',file=header)
        print('enum { '+','.join('svc_'+n for n,_ in imports)+', svc_count };',file=header)
        print('static const uint32_t imports[]={'+','.join(str(i) for _,i in imports)+'};',file=header)
    print('guest bytes',len(blob),'relocations',len(rel),'services',len(imports))

def media(run):
    """Run the extractors in separate interpreters to isolate their import paths."""
    fx=run/'stage/mods/RiseInsectGlaive/romfs/nativeNX/arc/forge'
    se=fx/'rise_ig_se.arc'
    # Each generator is append-only in a fresh work.ps1 output.
    for script,args,products in [
        ('w13_pad.py',[run],[run/'ig_pad.h',run/'ig_pad.csv']),
        ('w13_lens_keys.py',[run,run,'--contacts','--gu-framing'],[run/'hm_lens.h',run/'ig_contact_lens.h']),
        ('w13_vfx.py',[run,run/'source_events.csv'],[fx/'rise_ig_fx.arc',run/'ig_vfx.h',run/'ig_cells.h']),
        ('w13_sfx.py',[run,run],[run/'sound/arc/forge/rise_ig_se.arc',run/'ig_se.h'])]:
        if any(p.resolve()!=p for p in products):raise ValueError(script)
        if not any(p.exists() for p in products):
            subprocess.run([sys.executable,'-B',HERE/script,*args],check=True)
        if not all(p.is_file() for p in products):raise RuntimeError(('incomplete W13 resource set',products))
    if not se.exists():shutil.copyfile(run/'sound/arc/forge/rise_ig_se.arc',se)

def build(run,trace=False,android=True,aim_trace=False):
    trace=trace or aim_trace
    if not re.search(r'(?m)^#define RM_NATIVE_API_VERSION\s+17\s*$',
            (SDK/'mod_native.h').read_text('utf-8-sig')):raise ValueError('Relink API 17 required')
    settings(run);hud(run)
    # Same GU hurt-volume transforms as the charge blade and dual blades.
    pin=(HERE.parent/'rise_charge_blade/pin.inc').read_text(encoding='utf-8-sig')
    pin=pin[pin.index('static Word pin_joint_matrix'):pin.index('static float pin_distance_squared')]
    anchor=run/'ig_part.h'
    if anchor.resolve()!=anchor:raise ValueError('redirected part header')
    anchor.write_text(pin.replace('struct FiringPin','struct IgPart'),encoding='utf-8')
    swarm=run/'swarm_data.h'
    if swarm.resolve()!=swarm:raise ValueError('redirected W13 swarm asset')
    if not swarm.is_file():subprocess.run([sys.executable,'-B',HERE/'swarm_ig.py',run],check=True)
    pair=[run/name for name in ('bug_motion.h','bug_data.h')]
    if not any(p.exists() for p in pair):
        subprocess.run([sys.executable,'-B',HERE.parent/'rise_hunting_horn/wire_model.py',run],check=True)
    if not all(p.is_file() and p.resolve()==p for p in pair):
        raise ValueError('invalid W13 wirebug assets')
    wrist=run/'ig_wrist_assets.h'
    if wrist.resolve()!=wrist:raise ValueError('redirected W13 effect header')
    if not wrist.is_file():
        subprocess.run([sys.executable,'-B',HERE/'wrist_ig.py',run],check=True)
    cc=shutil.which('arm-none-eabi-gcc') or next((ROOT/'.tools/arm-embedded-gcc').glob('*/bin/arm-none-eabi-gcc.exe'))
    elf=run/'glaive.elf'
    flags='-mcpu=cortex-a15 -marm -mfloat-abi=softfp -mfpu=vfpv3-d16 -O2 -fPIC -ffreestanding -fno-builtin -fno-common -fvisibility=hidden -fdata-sections -ffunction-sections -nostdlib -shared -Wl,-Bsymbolic,--gc-sections,--build-id=none -Wall -Werror=implicit-function-declaration'.split()
    if aim_trace:flags+=['-DIG_AIM_TRACE=1']
    if trace:flags+=['-DIG_TRACE=1','-DIG_SE_TRACE=1','-DIG_FX_TRACE=1']
    subprocess.run([cc,*flags,'-include',ABI/'names.h','-I',run,'-I',HERE.parent/'rise_common','-I',HERE,HERE/'glaive.c','-o',elf],check=True)
    image(elf,run)
    opts=['-DCB_RUNTIME_ONLY','-shared','-O2','-Wall','-Werror','-I',SDK,'-I',run,
          '-I',HERE,'-I',ROOT/'06_tools',HERE/'runtime.c']
    if trace:opts+=['-DIG_TRACE=1']
    out=run/('trace' if trace else 'stage')/'runtime_mods/rise-ig'
    out.mkdir(parents=True,exist_ok=True)
    if out.resolve()!=out:raise ValueError(out)
    win_cc=os.environ.get('MHGU_WINDOWS_CC') or shutil.which('clang') or 'clang'
    # Keep MinGW runtime dependencies inside the DLL.
    win_link=['-static'] if 'gcc' in Path(win_cc).name else []
    subprocess.run([win_cc,*opts,*win_link,'-o',out/'glaive.dll'],check=True)
    if android:
        clang=os.environ.get('MHGU_ANDROID_CLANG') or ROOT/'.tools/android-ndk-r27c/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
        subprocess.run([clang,*opts,'--target=aarch64-linux-android29','-fPIC','-fvisibility=hidden',
            '-Wl,-z,defs,-z,relro,-z,now,-z,max-page-size=16384,-soname,librise_ig.so','-ldl','-lm','-o',out/'librise_ig.so'],check=True)
    shutil.copyfile(HERE/'mod.ini',out/'mod.ini')
    # The isolated test adapter may still be sampling the prior candidate.
    # Keep this expectation with its own build, outside the deliverable.
    contract=run/('trace_contract.txt' if trace else 'stage_contract.txt')
    if contract.resolve()!=contract:raise ValueError(contract)
    contract.write_text('hooks=26 patches=11',encoding='ascii')
    print('Relink ABI 17',out)
def trim(run,key):
    from arc_tool import read_entries
    if not re.fullmatch(r'[a-zA-Z0-9_-]+',key):raise ValueError(key)
    tool=os.environ.get('MHGU_ARCBARBER') or ROOT/'.tools/arcBarber-1.3/arctool.py'
    game=ROOT/'04_assets/MHGU_romfs/romfs'
    full=run/'RiseInsectGlaive'
    diff=run/key/'mods/RiseInsectGlaive'
    merged=run/(key+'-merged')
    if diff.exists() or merged.exists():raise FileExistsError(diff)
    cmd=[sys.executable,'-B',tool,'trim',game,full,'--out',diff,'--flat','--jobs','2']
    subprocess.run([*cmd,'--dry-run'],check=True)
    subprocess.run(cmd,check=True)
    subprocess.run([sys.executable,'-B',tool,'merge',game,diff,'--out',merged,'--jobs','2'],check=True)
    def meta(p):
        _,v,entries=read_entries(p)
        return v,[(e['name'],e['hash'],e['flags'],e['dsize']) for e in entries]
    for rel in ['arc/player/quest/w13.arc']+[f'{lang}/arc/village/common_{lang}.arc' for lang in 'chS chT eng fre ger ita spa'.split()]:
        path=Path('romfs/nativeNX')/rel
        if meta(full/path)!=meta(merged/path):raise ValueError(('merged ARC',rel))
        print('matched',rel,'bytes', (full/path).stat().st_size,'->',(diff/path).stat().st_size)
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('run',type=Path)
    for flag in ('assets','menu','routes','media','trace','aim-trace','no-native','win-only'):
        p.add_argument('--'+flag,action='store_true')
    p.add_argument('--trim',metavar='NEW_STAGE')
    args=p.parse_args()
    r=checked(args.run)
    if args.assets:
        import motions_ig
        motions_ig.assets(r)
    if args.menu or args.assets:
        from build_book_menu import build as layout
        layout(r/'RiseInsectGlaive/romfs/nativeNX')
    if args.routes or args.assets:
        from routes_ig import emit
        emit(r)
    if args.trim:trim(r,args.trim)
    if args.media:media(r)
    if not args.no_native:build(r,args.trace,not args.win_only,args.aim_trace)
