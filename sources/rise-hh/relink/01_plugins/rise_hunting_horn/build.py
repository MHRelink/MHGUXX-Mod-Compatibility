"""Relink native build. No standalone guest plugin. Only the given work.ps1 run is written."""
from pathlib import Path
import os,sys,subprocess,shutil,argparse
from elftools.elf.elffile import ELFFile
from source import HERE,ROOT,task

tools=HERE.parent/'rise_hammer'
ABI=HERE.parent/'rise_switch_axe/runtime'
SDK=ROOT/'.tools/relink-runtime-sdk/1.0-preview-abi17-992/runtime'

def menu_failure_text(s):
    # W12 requires every registered entry. The legacy settings screen cannot
    # recover a failed Relink startup.
    target='forge_log(3,"[hh] style menu +%x incompatible, rolling back",menu_hooks[i].address);'
    for legacy in ('Forge settings','the mod settings panel'):
        s=s.replace(f'forge_log(2,"[hh] style menu incompatible, use {legacy}");',target)
    if s.count(target)!=1:raise ValueError('W12 menu signature diagnostic drift')
    return s

def prepare(d):
    import songs
    songs.build(d)
    sys.path.append(str(tools))
    from native_style import emit,replace
    from hammer_hud import generate
    from build_book_menu import build as menu
    emit(d)
    for name in ('hm_menu_start.h','hm_menu_draw.h','hm_menu_end.h','hm_native_arts.h'):
        p=d/name; s=p.read_text(encoding='utf8')
        if name=='hm_menu_end.h':
            s=replace(s,'!= 2 || !hammer_menu_user()', '!= 12 || !hammer_menu_user()')
            s=replace(s,'FIELD(Word, menu, 100) == 2)', 'FIELD(Word, menu, 100) == 12)')
        if name=='hm_native_arts.h':
            s=replace(s,'WEAPON_KIND)==2','WEAPON_KIND)==12')
            for what in ('id','sp'):
                s=replace(s,f'return hidden_art(query,slot)?0:stock_art_{what}(query,slot);',
                    f'Word result=stock_art_{what}(query,slot);return hidden_art(query,slot)?0:result;')
            s=replace(s,'if(!hammer_art_owner(a))stock_art_gain(a,points);',
                'stock_art_gain(a,hammer_art_owner(a)?0:points);')
        for old,new in (('[hammer]','[hh]'),('Hammer','Hunting Horn'),('大锤','狩猎笛'),('崛起风格','曙光风格'),
                        ('Rise Style','Sunbreak Style'),('BOOK_ZLX?3','BOOK_ZLA?3')):
            s=s.replace(old,new)
        if name=='hm_menu_end.h':
            s=menu_failure_text(s)
        p.write_text(s,encoding='utf8',newline='\n')
    generate(d)
    p=d/'hm_gauge.inc'
    s=p.read_text(encoding='utf8').replace('HM_HUD_WIRES','HH_HUD_WIRES')
    s=replace(s,'{"A",hm_charge_chord,hm_spin_chord}','{"X + A",hm_charge_chord,hm_spin_chord}')
    p.write_text(s,encoding='utf8',newline='\n')
    # Same owner and contents as the CB/DB equipment box layout.
    menu(d/'data/mods/RiseHuntingHorn/romfs/nativeNX')

def embed(d):
    with (d/'hh.elf').open('rb') as file:
        elf=ELFFile(file)
        assert elf['e_machine']=='EM_ARM' and elf['e_type']=='ET_DYN'
        segments=[p for p in elf.iter_segments() if p['p_type']=='PT_LOAD']
        blob=bytearray(max(p['p_vaddr']+p['p_memsz'] for p in segments))
        for p in segments:
            start=p['p_vaddr'];blob[start:start+p['p_filesz']]=p.data()
        syms=elf.get_section_by_name('.dynsym')
        symbols={s.name:s['st_value'] for s in syms.iter_symbols()}
        # Escape advance tail-calls into +28015c. Only the return into
        # the local movement dispatch is a valid LR for that branch.
        callsite,=elf.get_section_by_name('.symtab').get_symbol_by_name('hh_walk_back')
        wing,=elf.get_section_by_name('.symtab').get_symbol_by_name('insect')
        wing_offset=wing['st_value']
        assert wing['st_size']==64 and wing_offset+64<=len(blob)
        walk_lr=callsite['st_value']
        reloc=[];imports=[]
        for section in elf.iter_sections():
            if section['sh_type']!='SHT_REL':continue
            for item in section.iter_relocations():
                typ,off=item['r_info_type'],item['r_offset']
                if off+4>len(blob) or off%4:raise ValueError(off)
                if typ==23:reloc.append(off)
                elif typ==22:
                    name=syms.get_symbol(item['r_info_sym']).name
                    if not name.isidentifier() or name.startswith('forge_'):raise ValueError(name)
                    imports.append((name,off))
                else:raise ValueError(typ)
    native='\n'.join((HERE/file).read_text(encoding='utf8') for file in ('native.c','native_hud.inc'))
    missing=[n for n,_ in imports if 'case svc_'+n+':' not in native]
    if missing:raise ValueError(missing)
    with (d/'logic.h').open('w',encoding='ascii') as f:
        for n in ('init','render','hh_editor','hh_update'):
            print('#define ENTRY_'+n,symbols[n],file=f)
        print('#define ENTRY_insect',wing_offset,file=f)
        print('#define ENTRY_hh_walk_back',walk_lr,file=f)
        print('static unsigned char image[%d] = '%len(blob),file=f)
        raw=blob.rstrip(b'\0')
        for i in range(0,len(raw),128):print('"'+''.join('\\x%02x'%x for x in raw[i:i+128])+'"',file=f)
        print(';\nstatic const uint32_t reloc[]={'+','.join(map(str,reloc))+'};',file=f)
        print('enum { '+','.join('svc_'+n for n,_ in imports)+', svc_count };',file=f)
        print('static const uint32_t imports[]={'+','.join(str(i) for _,i in imports)+'};',file=f)
    print('ARM gameplay',len(blob),'bytes',len(imports),'Runtime services',len(reloc),'relative relocations')

def compile_guest(d,trace=False,replay=False):
    import pad_tracks,gate_frames
    if not (d/'bug_motion.h').exists() or not (d/'bug_data.h').exists():
        import wire_model
        wire_model.bake(d)
    pad_tracks.emit(d)
    gate_frames.emit(d)
    cc=shutil.which('arm-none-eabi-gcc') or next((ROOT/'.tools/arm-embedded-gcc').glob('*/bin/arm-none-eabi-gcc.exe'))
    guest='-std=c11 -mcpu=cortex-a15 -marm -mfloat-abi=softfp -mfpu=vfpv3-d16 -O2 -fPIC -ffreestanding -fno-builtin -fno-common -fvisibility=hidden -fdata-sections -ffunction-sections -nostdlib -shared -Wl,-Bsymbolic,--gc-sections,--build-id=none -Wall -Werror'.split()
    if trace:guest.append('-DHH_TRACE=1')
    out=d/('hh_replay.elf' if replay else 'hh.elf')
    subprocess.run([cc,*guest,'-include',ABI/'names.h','-I',d,'-I',HERE.parent/'rise_common','-I',HERE,
                    HERE/('replay.c' if replay else 'horn.c'),'-o',out],check=True)
    return out

def build(d,trace=False,android=False):
    compile_guest(d,trace)
    embed(d)
    common=['-DCB_RUNTIME_ONLY','-shared','-O2','-Wall','-Werror','-I',SDK,'-I',ROOT/'06_tools','-I',d,'-I',HERE,HERE/'native.c']
    if trace:common.append('-DHH_TRACE=1')
    dest=d/('trace' if trace else 'data')/'runtime_mods/rise-hh'
    dest.mkdir(exist_ok=True,parents=True)
    win=['clang'] if os.name=='nt' else [os.environ['MHGU_WINDOWS_CC'],'-static']
    subprocess.run([*win,*common,'-o',dest/'horn.dll'],check=True)
    shutil.copyfile(HERE/'mod.ini',dest/'mod.ini')
    if android:
        clang=os.environ.get('MHGU_ANDROID_CLANG') or ROOT/'.tools/android-ndk-r27c/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
        subprocess.run([clang,*common,'--target=aarch64-linux-android29','-fPIC','-fvisibility=hidden',
              '-Wl,-z,defs,-z,relro,-z,now,-z,max-page-size=16384,-soname,librise_hh.so',
              '-ldl','-lm','-o',dest/'librise_hh.so'],check=True)
    print(dest,'Windows x64 + Android ARM64' if android else 'Windows x64')

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('run',type=task)
    parser.add_argument('--trim',metavar='MIX',help='stage a new dual-platform ARC delta')
    parser.add_argument('--from-stage',metavar='MIX',help='trim an existing full release without rebuilding')
    for k in ['assets','lights','audio','prepare','trace','android','tables','only-data']:parser.add_argument('--'+k,action='store_true')
    args=parser.parse_args()
    if args.from_stage:
        if not args.trim or any(v for k,v in vars(args).items() if k not in ('run','from_stage','trim')):
            parser.error('--from-stage requires --trim and no build flags')
        from delta import trim
        trim(args.run,args.trim,args.from_stage)
        sys.exit(0)
    if args.trim and (args.trace or not args.android or args.only_data):
        parser.error('--trim requires --android and a regular build')
    if args.assets:
        import motions
        motions.create(args.run)
    elif args.tables:
        import routes
        routes.build(args.run)
    if args.assets or args.prepare:prepare(args.run)
    if args.assets or args.lights:
        import wire_model
        wire_model.bake(args.run)
        import lights
        lights.build(args.run,args.run/'data/mods/RiseHuntingHorn/romfs/nativeNX/arc/forge')
    if args.assets or args.audio:
        import sound_bank
        sound_bank.build(args.run,args.run/'data/mods/RiseHuntingHorn/romfs/nativeNX/arc/forge')
    if not args.only_data:build(args.run,args.trace,args.android)
    if args.trim:
        from delta import trim
        trim(args.run,args.trim)
