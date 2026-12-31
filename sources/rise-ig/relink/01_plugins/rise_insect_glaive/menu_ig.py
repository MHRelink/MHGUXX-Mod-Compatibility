"""IG private profile and menu. Generate only inside the current work.ps1 run."""
import sys
from ig_source import HERE
HAM=HERE.parent/'rise_hammer'
sys.path.append(str(HAM))
import native_style, hammer_hud
from native_style import replace
def read(p):return p.read_text(encoding='utf-8-sig')
def write(p,text):p.write_text(text,encoding='utf8',newline='\n')
SKILLS=[
 [('飞身跃入斩','Leaping Slash','移动拔刀或推杆按 A。跳入并斩击。','Draw on the move or press forward + A\\nto leap in and slash.'),
  ('突进回旋斩','Advancing Roundslash','向前回旋。迎击成功时跃起。','Spin forward. Meet an attack during\\nthe rotation to vault. ')],
 [('飞圆斩','Tornado Slash','红灯时以两刀向前冲出。','With red extract, advance and finish\\nwith two large sweeps.'),
  ('四连印斩','Tetraseal Slash','红灯时连续四击，中途用棍尾标记。','With red extract, hit four times and\\nmark a part with the shaft.')],
 [('跳跃突进斩','Jumping Advancing Slash','空中按 A 向前。末击命中可再次跃起。','Press A in the air. The final hit can\\nlaunch another vault.'),
  ('操虫斩','Kinsect Slash','空中按 A 突进并采色。红灯命中后\\n按 X 接强化操虫穿刺。','Press A in the air to harvest extract.\\nWith red, follow a hit with X.')],
 [('铁虫丝跳跃','Silkbind Vault','向前腾空，强化空中攻击。\\n也可在空中发动。','Vault forward and raise aerial damage.\\nAlso usable in midair.'),
  ('猎虫滑翔','Kinsect Glide','朝猎虫冲刺。可接空中攻击或回避。','Move toward the Kinsect. Follow with\\na midair attack or evade.')],
 [('猎虫回归','Recall Kinsect','召回猎虫并向后或左右回避。','Recall the Kinsect and leap away.\\nUse the stick to change direction.'),
  ('降龙','Diving Wyvern','直落穿刺。可在空中使用，\\n威力随舞踏次数提升。','Dive straight down. The more aerial\\nvaults, the stronger the strike.'),
  ('觉虫击','Awakened Kinsect Attack','消耗已有精华放出猎虫。命中后追击。','Spend stored extracts on a Kinsect\\nthrow and follow it in.')]]
def names(s):
    for a,b in [('rise_hammer_','rise_ig_'),('Hammer','Insect Glaive'),('大锤','操虫棍'),('[hammer]','[ig]'),
                ('hammer_menu_user','ig_menu_user'),('hammer_art_owner','ig_art_owner'),('shows_hammer_style','shows_ig_style'),
                ('HM_SELECT_WATER','IG_ROUND'),('HM_COURAGE','IG_SEAL'),('HM_ALT','IG_SLASH'),
                ('##hm','##ig'),('hm_settings','ig_settings'),('红书','朱书'),('蓝书','苍书'),
                ('崛起风格','曙光风格'),('Rise 风格','曙光风格'),('Rise Style','Sunbreak Style')]:
        s=s.replace(a,b)
    return s
def settings(run):
    native_style.emit(run)
    for file in ('hm_menu_start.h','hm_menu_end.h','hm_menu_draw.h','hm_native_arts.h'):
        s=read(run/file)
        if file=='hm_menu_end.h':
            s=replace(s,'!= 2 || !hammer_menu_user()', '!= 13 || !hammer_menu_user()')
            s=replace(s,'FIELD(Word, menu, 100) == 2)', 'FIELD(Word, menu, 100) == 13)')
        if file=='hm_native_arts.h':
            s=replace(s,'WEAPON_KIND)==2','WEAPON_KIND)==13')
            # Other modules must see the real query exactly once, even
            # when our local response hides a native guild art.
            for key in ('id','sp'):
                s=replace(s,f'return hidden_art(query,slot)?0:stock_art_{key}(query,slot);',
                       f'Word result=stock_art_{key}(query,slot);return hidden_art(query,slot)?0:result;')
            s=replace(s,'if(!hammer_art_owner(a))stock_art_gain(a,points);','stock_art_gain(a,hammer_art_owner(a)?0:points);')
        write(run/file,names(s))
    s=read(HAM/'options.inc')
    s=s[:s.index('    HM_LEGACY=')]+'''    HM_MAGIC=0x49470101, HM_HIDE_HINTS=2, HM_HIDE_ICON=4,
    HM_OFF=1, IG_SLASH=2, IG_SEAL=4, IG_ROUND=8, HM_SILK_X=0x10, HM_SILK_A=0x60,
    HM_DEFAULT=HM_OFF|0x20, HM_BLUE=IG_SLASH|IG_SEAL|IG_ROUND|HM_SILK_X|0x40
};
'''+s[s.index('struct Prefs {'):]
    s=replace(s,'.marker=0x48,','.marker=0x49,')
    s=replace(s,'.end1=0x48, .end2=0x35','.end1=0x47, .end2=0x31')
    s=s[:s.index('        if(p.magic==HM_LEGACY')]+'''        if(p.magic==HM_MAGIC){
            /* Ignore a torn alternating write. A complete unrecognised record
             * pins both slots read-only, even if the other slot can be read. */
            if(n!=sizeof p)continue;
            if(p.marker!=0x49||p.end1!=0x47||p.end2!=0x31||(p.serial&1)!=i){
                readonly=true;
                continue;
            }
'''+s[s.index('            bool valid=true;'):]
    s=s.replace('(p.magic==HM_SCROLLS?1:7)','7').replace('static bool brave(void){return strength&&courage;}','')
    s=s.replace('        bool before=courage;','').replace('        if(courage!=before)strength=false;','').replace('        strength=false;','')
    s=s.replace('alt_spin','kin_slash').replace('courage','tetraseal').replace('water','roundslash')
    s=replace(s,'(flags&HM_SILK_A)>>6','(flags&HM_SILK_A)>>5')
    s=replace(s,'(f&HM_SILK_X)!=HM_SILK_X','(f&HM_SILK_A)!=HM_SILK_A')
    s=s.replace('sprint and charge','sprint and Kinsect controls')
    s=s[:s.index('/* A real swap')]+s[s.index('static __attribute__((noinline)) void apply_page'):]
    labels=[]
    for j,(skills,mask,shift) in enumerate(zip(SKILLS,['IG_ROUND','IG_SEAL','IG_SLASH','HM_SILK_X','HM_SILK_A'],[3,2,1,4,5])):
        pre=['','','','ZL+X ','ZL+A '][j]
        for i,(cn,en,_,__) in enumerate(skills):
            labels.append(f'    book_pick(f,{mask},{i<<shift},zh?"{pre}{cn}##ig{j}{i}":"{pre}{en}##ig{j}{i}");')
    s=s[:s.index('    book_pick(f,')]+'\n'.join(labels)+'\n'+s[s.index('    if(changed()){'):]
    assert 'U(menu,0x48)!=(Word)-1' in s
    write(run/'ig_options.h',names(s))
    s=read(HAM/'style.inc').replace('w02','w13').replace('WEAPON_KIND)==2','WEAPON_KIND)==13').replace('WEAPON_KIND)!=2','WEAPON_KIND)!=13')
    s=s.replace('蓄力变化","Charge Switch','红灯终结","Red Finisher').replace('回旋攻击","Spinning Attack','空中 A","Aerial A')
    s=s.replace('A 起手","A Attack','前推 A","Forward A').replace('冲刺与蓄力键","Dash / Charge','冲刺与操虫","Dash / Kinsect')
    s=replace(s,'book_shifts[]={3,2,1,4,6}','book_shifts[]={3,2,1,4,5}')
    s=replace(s,'pick_row==BOOK_ZLX?3:2','pick_row==BOOK_ZLA?3:2')
    s=replace(s,'option==BOOK_ZLX?3u:2u','option==BOOK_ZLA?3u:2u')
    def table(off):
        return ',\n'.join('        {'+','.join('{"'+x[off]+'","'+x[off+1]+'"}' for x in skills)+'}' for skills in SKILLS)
    s=s[:s.index('        {{"横挥')]+table(0)+'\n'+s[s.index('    };\n    if(option==BOOK_SETTINGS)'):]
    s=s[:s.index('    if(compact&&option')]+'''    if(compact&&english()){
        if(option==BOOK_SIDE&&choice)return "Roundslash";
        if(option==BOOK_SPIN&&!choice)return "Jump Advance";
        if(option==BOOK_ZLA&&choice==2)return "Awakened";
    }
    return names[option][choice][english()];
}
static const char *book_help(unsigned option,unsigned choice){
    static const char *const help[5][3][2]={
'''+table(2)+'''
    };
    if(option<5)return help[option][choice][english()];
    switch(option){
'''+s[s.index('    case BOOK_SETTINGS:return RISE_TEXT'):]
    s=s.replace('R 冲刺，ZR 蓄力或拔锤蓄力。','R 冲刺和收刀，ZR 操虫或起跳。').replace(r'R to sprint. ZR to charge or draw\ninto a charge.','R to dash or sheathe. ZR for Kinsect.')
    assert '蓄力' not in s and 'WEAPON_KIND)==2' not in s
    write(run/'ig_style.h',names(s))

def hud(run):
    if not (run/'hm_scroll_tiles.h').exists():hammer_hud.generate(run)
    g=hammer_hud.gauge_source()
    g=replace(g,'{"A",hm_charge_chord,hm_spin_chord}','{hm_main_chord,hm_charge_chord,hm_spin_chord}')
    g=replace(g,'        Word color = alpha | (guide_ready[i]', '        if(!guide_names[i])continue;\n        Word color = alpha | (guide_ready[i]')
    write(run/'hm_gauge.inc',g)
    s=read(HAM/'hammer_hud.inc')
    s=replace(s,'*hm_charge_chord,*hm_spin_chord;','*hm_charge_chord,*hm_spin_chord,*hm_main_chord;')
    s=replace(s,'unsigned book,x,a,guide;','unsigned book,x,a,guide,state,colors,stage,uses,evaded,skill;')
    s=replace(s,'side,brave,spin,show_hints,show_icon;', 'side,brave,spin,show_hints,show_icon,aim,send,recall,mark,glide;\n    uint16_t follow[2];\n    uint8_t lit,layout;')
    s=replace(s,'static struct HmGauge hm_views[2];',
              'static void ig_guide_snapshot(struct HmGauge *,Word,Word);\nstatic struct HmGauge hm_views[2];')
    s=replace(s,'    else if(mod||last_mod)hints=300.f;', '    else if(mod||active||last_mod||age<2.f)hints=240.f;')
    s=s[:s.index('    v->side=')]+'''    v->side=roundslash;v->brave=tetraseal;v->spin=kin_slash;
    v->state=node;v->colors=extracts(owner);v->stage=dances;
    v->uses=aerial_count;v->evaded=air_evaded;
    v->aim=out&&(!mod||v->x)&&p&&(U(p,0x1d0)&(v->zr?ZR:R))&&!(U(p,0x1d0)&0x100);
    v->glide=!v->x||(out&&mod&&glide_available(owner));
    v->send=v->aim&&can_fly(owner);
    v->recall=v->aim&&local_kinsect(owner)&&!at_arm(owner);
    v->mark=v->aim&&mark_ready(owner);
    v->skill=v->aim&&v->ground?insect_hint(owner):0;
    v->guide=mod?(out?GUIDE_SILKBIND:GUIDE_FIELD):
             out&&(v->aim||hints>0.f||!v->ground)?GUIDE_WEAPON:GUIDE_HIDDEN;
    ig_guide_snapshot(v,owner,p);
'''+s[s.index('    for(unsigned i=0;i<HM_HUD_WIRES;i++){'):]
    s=replace(s,'v->burst=burst_left;','v->burst=out?insect_meter(owner):0;')
    s=s[:s.index('static void hm_burst_meter')]+'''#include "guide_ig.inc"
'''+s[s.index('EXPORT void forge_onImGuiFreeRender'):]
    s=s.replace('v->ground&&v->show_hints','v->show_hints')
    s=replace(s,'v->show_hints?v->guide:GUIDE_HIDDEN;',
              'v->show_hints?((v->layout==IG_CLIFF||v->layout==IG_AIR_WIRE)?GUIDE_WEAPON:v->guide):GUIDE_HIDDEN;')
    s=replace(s,'    hm_burst_meter(draw,font,view,v->burst);','    ig_draw_stages(draw,view,v);')
    write(run/'ig_hud.h',names(s))
