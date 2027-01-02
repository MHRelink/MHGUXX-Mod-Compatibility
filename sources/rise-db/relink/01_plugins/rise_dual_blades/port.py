"""Build the Relink-only DB module. Borrow the series HUD, equipment box and ABI bridge at source level."""
from pathlib import Path
import argparse, json, os, re, shutil, subprocess, sys
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
HAM=HERE.parent/'rise_hammer'
ABI=HERE.parent/'rise_switch_axe/runtime'
sys.path.append(str(HAM))
from native_style import emit,part,replace
import hammer_hud
import db_talent_menu

SKILLS=[
 [('鬼人突进连斩','Demon Flurry Rush','向前旋转突进，攻击经过的部位。','Spin forward, repeatedly striking foes.'),
  ('鬼人空舞','Demon Flight','首击命中后起跳。X 接空中攻击，\\nA 接回旋乱舞。','Vault on contact. Follow with X or A\\nto attack in the air.')],
 [('鬼人化','Demon Mode','提高移动速度、属性与积槽效率。','Move faster and build gauge quickly.'),
  ('鬼人化【兽】','Feral Demon Mode','提升攻击力，发动和回避时进行斩击。','Boost attack and slash when entering\\nor evading.')],
 [('回旋斩连段','Roundslash Combo','在原地回旋，改变攻击方向。','Turn while attacking in place.'),
  ('滑步斩连段','Slide Slash Combo','向侧方滑步，同时挥出双刃。','Slip to the side while attacking.')],
 [('铁虫斩丝','Piercing Bind','插入苦无后持续命中，追加斩击并终结。','Lodge a blade, then land hits\\nfor extra cuts and a finisher.'),
  ('虫云纵','Tower Vault','用翔虫向上跳跃。空中也能发动。','Vault upward, even in midair.'),
  ('螺旋斩','Spiral Slash','旋转突进，命中柔软部位时连续钻击。','Drill into a soft hitzone from\\nthe ground or air.')],
 [('胧翔','Shrouded Vault','移动中迎击来袭，成功时反击。','Evade an incoming hit and counter.'),
  ('铁虫砥丝','Ironshine Silk','恢复斩味，持续期间成功回避可再回复。','Sharpen your blades. Dodge through\\nattacks to restore more sharpness.')]]
def code(src):return src.read_text(encoding='utf8')
def write(run,name,s):
    (run/name).write_text(s,encoding='utf8',newline='\n')
GUEST_CALLS={'mem_getMainTextAddr': 'db_game_base',
             'hook_create': 'db_add_hook',
             'log': 'db_log',
             'graphics_isMenuOpen': 'db_menu_open',
             'patch_create': 'db_make_patch',
             'patch_enable': 'db_enable_patch',
             'patch_disable': 'db_disable_patch',
             'onImGuiRender': 'db_editor',
             'onImGuiFreeRender': 'db_draw'}

def names(s):
    # Normalize only generated shared menu/HUD code into our RM guest callbacks.
    for old,new in GUEST_CALLS.items():s=s.replace('forge_'+old,new)
    s=s.replace('HammerPanelFocus','DbPanelFocus')
    for a,b in [('rise_hammer_','rise_db_'),('Hammer','Dual Blades'),('大锤','双刀'),('[hammer]','[db]'),
                ('HM_SELECT_WATER','DB_FLIGHT'),('HM_COURAGE','DB_FERAL'),('HM_ALT','DB_SLIDE'),
                ('##hm','##db'),('hm_settings','db_settings')]:s=s.replace(a,b)
    return s.replace('红书','朱书').replace('蓝书','苍书').replace('崛起风格','曙光风格').replace('Rise 风格','曙光风格').replace('Rise Style','Sunbreak Style')
def settings(run):
    emit(run)
    for n in ('hm_menu_start.h','hm_menu_end.h','hm_menu_draw.h','hm_native_arts.h'):
        t=code(run/n)
        if n=='hm_menu_end.h':
            t=replace(t,'!= 2 || !hammer_menu_user()', '!= 11 || !hammer_menu_user()')
            t=replace(t,'FIELD(Word, menu, 100) == 2)', 'FIELD(Word, menu, 100) == 11)')
        if n=='hm_native_arts.h':
            t=replace(t,'WEAPON_KIND)==2','WEAPON_KIND)==11')
            # Let the remaining Relink handlers observe each ordinary
            # query. Mask only the return for this hunter. GU still
            # receives its gain callback, with no available art points.
            for field in ('id','sp'):
                t=replace(t,f'return hidden_art(query,slot)?0:stock_art_{field}(query,slot);',
                          f'Word result=stock_art_{field}(query,slot);return hidden_art(query,slot)?0:result;')
            t=replace(t,'if(!hammer_art_owner(a))stock_art_gain(a,points);','stock_art_gain(a,hammer_art_owner(a)?0:points);')
        write(run,n,names(t))
    s=code(HAM/'options.inc')
    # RM owns the save mount. There is no mount/unmount callback.
    s=replace(s,'    if(!forge_fs_mountSaveData())return;','')
    s=replace(s,'    if(!forge_fs_mountSaveData())return false;','')
    s=s.replace('    forge_fs_unmountSaveData();','')
    s=s[:s.index('    HM_LEGACY=')]+'''    HM_MAGIC=0x44420101, HM_HIDE_HINTS=2, HM_HIDE_ICON=4,
    HM_OFF=1, DB_SLIDE=2, DB_FERAL=4, DB_FLIGHT=8, HM_SILK_X=0x30, HM_SILK_A=0x40,
    HM_DEFAULT=HM_OFF|DB_FLIGHT|0x20, HM_BLUE=DB_FERAL|DB_SLIDE|HM_SILK_A
};
'''+s[s.index('struct Prefs {'):]
    # Only change the file marker. Substituting every 0x48 also rewrites
    # the task-menu field and lets a buffered attack fire while browsing.
    s=replace(s,'.marker=0x48,','.marker=0x44,')
    s=replace(s,'.end1=0x48, .end2=0x35','.end1=0x42, .end2=0x31')
    if 'U(menu,0x48)!=(Word)-1' not in s:raise ValueError('Review the quest menu gate')
    s=s[:s.index('        if(p.magic==HM_LEGACY')]+'''        if(p.magic==HM_MAGIC){
            if(n!=sizeof p||p.marker!=0x44||p.end1!=0x42||p.end2!=0x31)continue;
'''+s[s.index('            bool valid=true;'):]
    s=s.replace('(p.magic==HM_SCROLLS?1:7)','7').replace('static bool brave(void){return strength&&courage;}','')
    s=s.replace('        bool before=courage;','').replace('        if(courage!=before)strength=false;','').replace('        strength=false;','')
    s=s.replace('alt_spin','slide').replace('courage','feral').replace('water','flight')
    s=s.replace('sprint and charge','sprint and Demon Mode')
    s=s[:s.index('/* A real swap')]+s[s.index('static __attribute__((noinline)) void apply_page'):]
    labels=[]
    for j,(skills,mask,shift) in enumerate(zip(SKILLS,['DB_FLIGHT','DB_FERAL','DB_SLIDE','HM_SILK_X','HM_SILK_A'],[3,2,1,4,6])):
        pre=['','','','ZL+X ','ZL+A '][j]
        for i,(cn,en,_,__) in enumerate(skills):
            # Relink's settings widget accepts only plain text. The in-game
            # HUD and equipment box can use the actual GU font below.
            panel='铁虫磨刀 / Ironshine Silk' if cn=='铁虫砥丝' else cn
            labels.append(f'    book_pick(f,{mask},{i<<shift},zh?"{pre}{panel}##db{j}{i}":"{pre}{en}##db{j}{i}");')
    s=s[:s.index('    book_pick(f,')]+ '\n'.join(labels)+'\n'+s[s.index('    if(changed()){'):]
    write(run,'db_options.h',names(s))
    s=code(HAM/'style.inc').replace('w02','w11').replace('WEAPON_KIND)==2','WEAPON_KIND)==11').replace('WEAPON_KIND)!=2','WEAPON_KIND)!=11')
    s=s.replace('蓄力变化","Charge Switch','鬼人化","Demon Mode').replace('回旋攻击","Spinning Attack','转向连段","Turn Combo')
    s=s.replace('冲刺与蓄力键","Dash / Charge','冲刺与鬼人化","Dash / Demon')
    def table(off):
        return ',\n'.join('        {'+','.join('{"'+x[off]+'","'+x[off+1]+'"}' for x in skills)+'}' for skills in SKILLS)
    s=s[:s.index('        {{"横挥')]+table(0)+'\n'+s[s.index('    };\n    if(option==BOOK_SETTINGS)'):]
    s=s[:s.index('    if(compact&&option')]+'''    if(compact&&english()&&option==BOOK_CHANGE)return choice?"Feral":"Demon";
    return names[option][choice][english()];
}
static const char *book_help(unsigned option,unsigned choice){
    static const char *const help[5][3][2]={
'''+table(2)+'''
    };
    if(option<5)return help[option][choice][english()];
    switch(option){
'''+s[s.index('    case BOOK_SETTINGS:return RISE_TEXT'):]
    s=s.replace('R 冲刺，ZR 蓄力或拔锤蓄力。','R 冲刺和收刀，ZR 鬼人化。').replace(r'R to sprint. ZR to charge or draw\ninto a charge.','R to sprint. ZR for Demon Mode.')
    write(run,'db_style.h',names(s))
    db_talent_menu.emit(run)
def whet_glyph(run):
    """Append the missing 砥 to the existing HUD atlas. Keep indices 0..10."""
    import struct,zlib
    sys.path[:0]=[str(ROOT/'06_tools'),str(ROOT/'06_tools/appearance_studio/vendor'),str(HERE.parent)]
    from arc_pack import parse
    from texwrite import parse_tex,decode_tex
    from rise_shared_wire.scroll_tiles import write_tiles
    native=ROOT/'Windows-MHGUXX-Relink/data/romfs/nativeNX'
    data=(native/'chS/GUI/02_common/font/font_festa.gfd').read_bytes()
    if struct.unpack_from('<4sI',data)!=(b'GFD\0',69382):raise ValueError('GU font')
    count=struct.unpack_from('<I',data,28)[0]
    (indexes,size),=[(index,dim) for char,index,dim,_,_ in struct.iter_unpack('<5I',data[-20*count:]) if char==ord('砥')]
    x,y,page=indexes>>8&4095,indexes>>20,indexes&255
    w,h=size&4095,size>>12&4095
    if (w,h)!=(22,20):raise ValueError('unexpected whetstone glyph')
    _,entries=parse(native/'loc/arc/resident.arc')
    entry,=[e for e in entries if e['name'].endswith(f'font_festa_{page:02d}_HQ')]
    atlas=decode_tex(parse_tex(zlib.decompress(entry['blob'])))
    alpha=atlas.getchannel('A').crop((x,y,x+w,y+h))
    if alpha.getextrema()!=(0,255):raise ValueError('empty GU glyph')
    key='static const unsigned char scroll_pixels[] = {'
    pre,pixels=code(run/'hm_scroll_source.h').split(key)
    literal,end=pixels.split('};')
    raw=bytearray(map(int,literal.strip().rstrip(',').split(',')))
    if len(raw)!=560*384*4 or end.strip() or pre.split('scroll_uv[][4] = {')[1].split('};')[0].count('{')!=11:
        raise ValueError('changed HUD layout')
    x,y=500,2
    for row in range(h):
        offset=4*((y+row)*560+x)
        if any(raw[offset:offset+w*4]):raise ValueError('HUD glyph overlaps another tile')
        for col in range(w):
            q=offset+4*col
            raw[q:q+4]=bytes((255,255,255,alpha.getpixel((col,row))))
    uv='{'+','.join(f'{f:.9f}f' for f in (x/560,(y-1)/384,(x+w)/560,(y+h+1)/384))+'},'
    p=pre.index('};',pre.index('scroll_uv[][4]'))
    pre='/* DB glyph 0x7825 */\n'+pre[:p]+'    '+uv+'\n'+pre[p:]
    write_tiles(pre+key+','.join(map(str,raw))+'};',run/'hm_scroll_tiles.h')

def hud(run):
    if not (run/'hm_scroll_tiles.h').exists():hammer_hud.generate(run)
    with (run/'hm_scroll_tiles.h').open() as source:
        custom='DB glyph' in source.readline()
    if not custom:whet_glyph(run)
    s=code(HAM/'hammer_hud.inc')
    s=s.replace('!water','!flight').replace('=courage','=feral').replace('=alt_spin','=slide')
    s=s.replace('3600.f','2700.f').replace('冲击爆裂','铁虫砥丝').replace('Impact Burst','Ironshine Silk')
    s=s[:s.index('static void hm_commands')]+s[s.index('EXPORT void forge_onImGuiFreeRender'):]
    s=replace(s,'*hm_charge_chord,*hm_spin_chord;','*hm_charge_chord,*hm_spin_chord,*hm_main_chord;')
    s=replace(s,'unsigned book,x,a,guide;','unsigned book,x,a,guide,state,mode,allowed,buffered;\n    struct BindView pins[BIND_LIMIT];')
    s=replace(s,'hm_burst_meter(draw,font,view,v->burst);','hm_burst_meter(draw,font,view,v->burst);\n    if(v->show_hints)pin_meter(draw,font,view,v);')
    s=replace(s,'static struct HmGauge hm_views[2];','#include "guide.inc"\nstatic struct HmGauge hm_views[2];')
    s=replace(s,'    static bool last_mod;','    static bool last_mod,was_out;')
    # Reset idle time while the player is attacking. A long dance followed
    # by another cut must still show its actual follow-ups without tapping ZL.
    s=replace(s,'    else if(mod||last_mod)hints=300.f;', '''    else if(!was_out||active||mod||last_mod||age<2.f)hints=300.f;''')
    s=replace(s,'    last_mod=mod;','    last_mod=mod;was_out=out;')
    s=s[:s.index('    v->guide=')]+'''    v->state=node;v->mode=B(owner,0x3370)&3;
    v->allowed=guide_flags(owner,&v->buffered);
    pin_view(v->pins);
    v->guide=(v->allowed&TIP_STUN)?GUIDE_WEAPON:mod?(out?GUIDE_SILKBIND:GUIDE_FIELD):
        (hints>0.f||(v->allowed&(TIP_WIRE|TIP_PAGE))||(!v->ground&&out))?GUIDE_WEAPON:GUIDE_HIDDEN;
'''+s[s.index('    for(unsigned i=0;i<HM_HUD_WIRES;i++){'):]
    s=replace(s,'HM_HUD_WIRES=3','HM_HUD_WIRES=4')
    s=replace(s,'float left=bug_left[i],total=bug_max[i];','if(i>=db_wire_count()){v->fill[i]=-1.f;continue;}float left=bug_left[i],total=bug_max[i];')
    g=hammer_hud.gauge_source()
    g=replace(g,'== HM_HUD_WIRES','+ 1 == HM_HUD_WIRES')
    g=replace(g,'float fill = hm_hud_fill[i];','float fill = hm_hud_fill[i];if(fill<0)continue;')
    g=replace(g,'wire_centres[i]','(wire_centres[0]+(wire_centres[1]-wire_centres[0])*i-(hm_hud_fill[3]>=0?30.f:0.f))')
    g=replace(g,'{"A",hm_charge_chord,hm_spin_chord}','{hm_main_chord,hm_charge_chord,hm_spin_chord}')
    g=replace(g,'        Word color = alpha | (guide_ready[i]', '        if(!guide_names[i])continue;\n        Word color = alpha | (guide_ready[i]')
    g=replace(g,'static bool guide_ready[3];','static bool guide_ready[3],guide_buffered[3];')
    g=replace(g,'guide_ready[i] ? 0xffffff : 0xb0b0b0','!guide_ready[i] ? 0xb0b0b0 : guide_buffered[i] ? 0x65ceff : 0xffffff')
    g=replace(g,'while (*glyph && !((','''while (*glyph && !((unsigned char)glyph[0]==0xe7 && (unsigned char)glyph[1]==0xa0 &&
                       (unsigned char)glyph[2]==0xa5) && !((''')
    g=replace(g,'const float *uv=scroll_uv[10];','const float *uv=scroll_uv[(unsigned char)metrics.fly[1]==0xa0?11:10];')
    write(run,'hm_gauge.inc',g)
    write(run,'db_hud.h',names(s))

def runtime(run):
    s=code(HAM/'runtime/runtime.c')
    platform=code(ABI/'platform.h')
    platform=replace(platform,'sizeof(RmHostApi) == 992 && RM_NATIVE_API_VERSION == 17',
                     'offsetof(RmHostApi,last_error) + sizeof(((RmHostApi *)0)->last_error) == 992')
    write(run,'db_platform.h','#include <stddef.h>\n'+platform)
    s=replace(s,'../../rise_switch_axe/runtime/platform.h','db_platform.h')
    for old,new in GUEST_CALLS.items():s=s.replace('svc_cb_'+old,'svc_'+new)
    s=replace(s,'case svc_db_game_base: ret=0x200000;','case svc_db_game_base: ret=api->game_base(api);')
    # Hammer's pace hooks are not DB hooks. Generate a W11-specific allowlist
    # from the reviewed DB sites. Preserve all unrelated guest arguments.
    def section(first,last,new=''):
        nonlocal s
        s=replace(s,part(s,first,last),new)
    s=replace(s,'#include "../pace_rules.h"','')
    section('    case svc_cb_fs_mountSaveData:', '    case svc_db_menu_open:')
    section('static RmCallOriginFn call_origin;', 'static uint32_t bind_guest(')
    section('/* Two integer argument edits', 'typedef struct {uint32_t target,entry,next;', '''enum { UNKNOWN_HOOK=-2, KEEP_ARGS=-1, HOOK_COUNT=23 };
static int edited_register(uint32_t off){
    switch(off){
    case 0x6394b8: return 2; /* own box description */
    case 0x2a2720: return 1; /* own Hunter Art gain */
    case 0x021a90: case 0x022350: case 0x0e79c8: case 0x0e7a6c:
    case 0x169548: case 0x16b15c: case 0x17cf40: case 0x2878a0:
    case 0x2ee508: case 0x2f147c: case 0x2f4ee0: case 0x3078b8: case 0x548b7c:
    case 0x5490fc: case 0x62fb78: case 0x633450: case 0x645868:
    case 0x954a68: case 0x955c84: case 0x956aa0: case 0xab1bec:
        return KEEP_ARGS;
    default: return UNKNOWN_HOOK;
    }
}
''')
    section('    uint32_t site,actor;', '} Chain;')
    section('static int pace_origin(', 'static void around_arm(')
    section('    if((frame.b->edit==PACE_FEE', '    active=&frame;')
    section('    if((edit==PACE_FEE', '        uint32_t value;', '    if(edit>=0){\n')
    section('    call_origin=(RmCallOriginFn)', '    RmHudAddFn add=')
    s=replace(s,'||!call_origin||!float_arg||!set_float_arg','')
    s=replace(s,'VTABLE_COUNT=8','VTABLE_COUNT=13')
    # Berserk has one optional HUD hook and HP patch. All other sites must
    # initialize. db_berserk_install checks both resources on the guest.
    s=replace(s,'used!=HOOK_COUNT||npatch!=VTABLE_COUNT','used<HOOK_COUNT-1||npatch<VTABLE_COUNT-1')
    s=replace(s,'0x194ac20+0x2f8','0x194f2b4+0x2f8')
    s=replace(s,'signature!=0x13765e0','signature!=0x13bace8')
    decl='static uint32_t ui_service(unsigned op,Cpu *c);'
    # Share the two display languages with the optional status page. These
    # strings come from the same rows as our standalone switch skill picker.
    rows=['#include "sunbreak_api.h"', 'static const SbAction db_actions[SB_ACTIONS][SB_OPTIONS]={']
    for options in SKILLS:
        entries=[]
        for zh,en,zh_help,en_help in options:
            labels=[zh,en,zh_help.replace('\\n',''),en_help.replace('\\n',' ')]
            assert all(len(s.encode('utf8'))<limit for s,limit in zip(labels,(48,48,168,168)))
            texts=[json.dumps(label,ensure_ascii=False) for label in labels]
            entries.append('{{'+','.join(texts[:2])+'},{'+','.join(texts[2:])+'}}')
        rows.append('    {'+','.join(entries)+'},')
    rows.append('};')
    s=replace(s,decl,'#include "native_effects.inc"\n'+'\n'.join(rows)+'\n#include "sunbreak_client.h"\n'+decl)
    s=replace(s,'    switch(op){','''    switch(op){
    case svc_db_fx_frame:ret=db_fx_render(a,b);break;
    case svc_db_rules:ret=db_query_rules(api,a,b,d,e);break;''')
    s=replace(s,'    if(filedata)host->asset_free(filedata);\n    for(unsigned i=1;',
              '    db_fx_shutdown();\n    if(filedata)host->asset_free(filedata);\n    for(unsigned i=1;')
    write(run,'db_runtime.c',names(db_talent_menu.runtime(s)))
    panel=names(code(HAM/'runtime/hud.inc'))
    panel=panel.replace('if(transfer(a,buf,n,0))n=0;buf[n]=0;', 'if(transfer(a,buf,n,0)){n=0;}buf[n]=0;')
    write(run,'hud.inc',panel)
def asset_headers(run):
    import silk_data,motions
    bm=motions.bm
    # Keep the authored field pivots in the runtime. The shared ARC also
    # serves the light-walk fallback, whose flattened track stays intact.
    field=bm.MotionList((run/'field.motlist.528').read_bytes())
    tracks=[]
    for key,count in ((16,45),(41,55)):
        clip=bm.convert(field,key,fps=60)
        values=next(t['values'] for t in clip['tracks'] if t['usage']==4)
        assert len(values)==count
        points=','.join('{%.6ff,%.6ff}'%(x,z) for x,_,z,_ in bm.relative_root(values))
        tracks.append('static const struct DbStep pivot%d[]={%s};'%(key,points))
    write(run,'db_pivots.h','\n'.join(tracks)+'\n')
    wire=bm.MotionList((run/'wire.motlist.528').read_bytes())
    silk_data.field_helpers(run,HERE.parent/'rise_charge_blade',bm.wire_wait_lines(wire))
    # Same camera, wall normals and damage-state whitelist as the other Relink weapons.
    data=code(HAM/'field.inc')
    def between(x,y):return data[data.index(x):data.index(y,data.index(x))]
    s=between('static bool valid_reaction','static void try_recovery').replace('ground_contact(a)','touched(a)')
    s+=between('static void pull_physics','static bool valid_reaction').replace('air.applied','air.used')
    s+='static bool aim_cast(Word a,unsigned kind,bool air_cast,uint16_t *direction){\n'
    s+=between('    const struct WireTrajectory *v=&wire_trajectories[air_cast]','    if(!field_stage(a,id,0,10,true))')
    write(run,'db_aim.h',s+'    *direction=heading;return true;\n}\n')
    data=code(HERE.parent/'rise_charge_blade/pin.inc')
    anchor='''struct Anchor {
    Word target;
    uint16_t joint,joint_b;
    float local[3],local_b[3],blend,radius;
};
'''
    anchor+=between('static Word pin_joint_matrix','static float pin_distance_squared')
    # Use the exact same capsule, blend and joint transforms for the
    # visible wire, but leave the combat anchor at its original inset.
    anchor=replace(anchor,'static bool bind_pin(struct FiringPin *pin, Word target, Word shape, Word contact)',
        'static bool seat_pin(struct FiringPin *pin, Word target, Word shape, Word contact, Word caster)')
    anchor=replace(anchor,'float first[3], second[3];',
        '''if (caster) factor = expose_pin(caster, contact, point, d2, pin->radius);
    float first[3], second[3];''')
    anchor+='''
static bool bind_pin(struct FiringPin *pin, Word target, Word shape, Word contact)
{
    return seat_pin(pin, target, shape, contact, 0);
}
'''
    write(run,'db_anchor.h',anchor.replace('struct FiringPin','struct Anchor'))
def build(run,src,android=False,trace=False,*,prepared=False):
    settings(run);hud(run);runtime(run)
    if not prepared:asset_headers(run)
    if not (src/'runtime/mod_native.h').is_file():raise ValueError(src)
    cc=shutil.which('arm-none-eabi-gcc') or next((ROOT/'.tools/arm-embedded-gcc').glob('*/bin/arm-none-eabi-gcc.exe'))
    elf=run/'db.elf'
    flags='-mcpu=cortex-a15 -marm -mfloat-abi=softfp -mfpu=vfpv3-d16 -O2 -fPIC -ffreestanding -fno-builtin -fno-common -fvisibility=hidden -fdata-sections -ffunction-sections -nostdlib -shared -Wl,-Bsymbolic,--gc-sections,--build-id=none -Wall -Werror=implicit-function-declaration'.split()
    if trace:flags.append('-DDB_TRACE=1')
    subprocess.run([cc,*flags,'-I',run,'-I',HERE.parent/'rise_common','-I',HERE,
                    HERE/'dual.c','-o',elf],check=True)
    image(elf,run)
    opts=['-DCB_RUNTIME_ONLY','-shared','-O2','-Wall','-Werror','-I',src/'runtime','-I',run,'-I',HAM/'runtime',run/'db_runtime.c']
    opts+=['-I',HERE,'-I',ROOT/'06_tools']
    if trace:opts.append('-DDB_TRACE=1')
    if sys.platform.startswith('linux'):
        from build_relink import compile_native
        return compile_native(run,opts,android)
    out=run/'Windows/runtime_mods/rise-db'
    out.mkdir(parents=True,exist_ok=True)
    subprocess.run([os.environ.get('MHGU_WINDOWS_CC') or shutil.which('clang') or 'clang',*opts,'-o',out/'dual.dll'],check=True)
    shutil.copyfile(HERE/'mod.ini',out/'mod.ini')
    shutil.copyfile(run/'db_effects.rgba',out/'effects.rgba')
    if android:
        clang=ROOT/'.tools/android-ndk-r27c/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe'
        subprocess.run([clang,*opts,'--target=aarch64-linux-android29','-fPIC','-fvisibility=hidden',
            '-Wl,-z,defs,-z,relro,-z,now,-z,max-page-size=16384,-soname,librise_db.so','-ldl','-lm','-o',out/'librise_db.so'],check=True)
    print(out)
def image(elf,run):
    from elftools.elf.elffile import ELFFile
    with elf.open('rb') as file:
        e=ELFFile(file)
        assert e['e_machine']=='EM_ARM' and e['e_type']=='ET_DYN'
        segments=[s for s in e.iter_segments() if s['p_type']=='PT_LOAD']
        blob=bytearray(max(s['p_vaddr']+s['p_memsz'] for s in segments))
        for s in segments:
            start=s['p_vaddr']
            blob[start:start+s['p_filesz']]=s.data()
        syms=e.get_section_by_name('.dynsym')
        symbols={s.name:s['st_value'] for s in syms.iter_symbols()}
        rel=[];imports=[]
        for sec in e.iter_sections():
            if sec['sh_type']!='SHT_REL':continue
            for item in sec.iter_relocations():
                typ,off=item['r_info_type'],item['r_offset']
                if off+4>len(blob) or off%4:raise ValueError(off)
                if typ==23:rel.append(off)
                elif typ==22:
                    name=syms.get_symbol(item['r_info_sym']).name
                    if not name.isidentifier() or name.startswith('forge_'):raise ValueError(name)
                    imports.append((name,off))
                else:raise ValueError(typ)
    services=code(run/'db_runtime.c')+code(run/'hud.inc')
    missing={n for n,_ in imports if 'case svc_'+n+':' not in services}
    if missing:raise RuntimeError(missing)
    print('ARM',len(blob),'relocations',len(rel),'services',len(imports))
    with (run/'logic.h').open('w') as header:
        for name in ['init','render','hm_editor','hm_update']:
            print('#define ENTRY_'+name,symbols[name],file=header)
        print('static unsigned char image[%d] = '%len(blob),file=header)
        raw=blob.rstrip(b'\0')
        for i in range(0,len(raw),128):print('"'+''.join('\\x%02x'%x for x in raw[i:i+128])+'"',file=header)
        print(';\nstatic const uint32_t reloc[]={'+','.join(map(str,rel))+'};',file=header)
        print('enum { '+','.join('svc_'+n for n,_ in imports)+', svc_count };',file=header)
        print('static const uint32_t imports[]={'+','.join(str(i) for _,i in imports)+'};',file=header)

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('run',type=Path)
    p.add_argument('sdk',type=Path)
    for flag in ['assets','source','trace','android','tables','feedback','effects']:
        p.add_argument('--'+flag,action='store_true')
    opt=p.parse_args()
    run=opt.run.resolve()
    if run.parent!=ROOT/'02_build/latest/runs' or not (run/'.mhgu-task').is_file():raise ValueError(run)
    if opt.source:
        import source
        source.unpack(run);source.emit(run)
    if opt.assets or opt.tables:
        import motions
        motions.generate(run,opt.assets)
    if opt.assets or opt.feedback:
        import signals
        signals.build(run)
    if opt.assets or opt.effects:
        import effects
        effects.prepare(run)
        import silk_fx
        silk_fx.build(run)
    build(run,opt.sdk,opt.android,opt.trace)
