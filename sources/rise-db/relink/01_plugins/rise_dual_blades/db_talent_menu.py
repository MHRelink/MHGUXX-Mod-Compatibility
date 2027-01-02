"""Extend the DB-only equipment-box copy. Never change the Hammer/SA templates."""
from pathlib import Path

HERE = Path(__file__).resolve().parent


def emit(run):
    from native_style import part, replace

    def load(file):
        return (run/file).read_text('utf8')

    def store(file, data):
        (run/file).write_text(data, encoding='utf8', newline='\n')

    options = load('db_options.h')
    options = replace(options,part(options,'static bool use_quest_style(', 'static bool slide,'),'')
    options = replace(options,'static bool choices(void){',
                      '#include "db_talents.inc"\n#include "db_rules.inc"\nstatic bool choices(void){')
    options = replace(options,'    if(locked()){', '''    if(db_mode()!=DB_INDEPENDENT){
        igTextUnformatted(db_mode()==DB_GU?
            (zh?"系统已选择 GU 风格。":"System mode is GU."):
            (zh?"系统已选择曙光风格，需要装备公会双刀。":"System mode requires Guild Dual Blades."),0);
    }else if(locked()){''')
    options = replace(options, '    if(selected!=slot){',
                      '    db_load_talents();\n    if(selected!=slot){')
    # Change only the active row used by apply_page, never the saved choices.
    options = replace(options, 'static __attribute__((noinline)) void apply_page(',
                      'static Word db_link_books;\nstatic __attribute__((noinline)) void apply_page(')
    options = replace(options, 'unsigned flags=page?prefs.blue[selected]:prefs.flags[selected];',
                      'unsigned flags=db_link_books&&selected==quest_slot&&quest_rise?'
                      '(db_link_books>>(8*page))&126u:page?prefs.blue[selected]:prefs.flags[selected];')
    store('db_options.h', options)
    start = replace(load('hm_menu_start.h'), 'BOOK_SETUP,BOOK_PICKER',
                    'BOOK_SETUP,BOOK_SKILL_LIST,BOOK_PICKER')
    store('hm_menu_start.h', start)

    s = load('db_style.h')
    for src,dst in [
        ('if(!profile_current()||readonly||owner)return false;',
         'if(!profile_current()||readonly||owner||db_mode()==DB_GU)return false;'),
        ('style_hunter==selected&&!(prefs.flags[selected]&HM_OFF);',
         'style_hunter==selected&&db_wants_style(!(prefs.flags[selected]&HM_OFF));'),
        ('return !(prefs.flags[selected]&HM_OFF);',
         'return db_wants_style(!(prefs.flags[selected]&HM_OFF));'),
        ('static bool select_style(bool enabled){', '''static bool select_style(bool enabled){
    if(db_mode()!=DB_INDEPENDENT)return !enabled||db_mode()!=DB_GU;'''),
        ('set_text(ui,0x14,2,RISE_TEXT(',r'''set_text(ui,0x14,2,db_mode()!=DB_INDEPENDENT?
                RISE_TEXT("任务中停用狩技。可在系统设置中\n恢复 GU 风格。",
                    "Hunter Arts are off. Select GU in\nsystem settings to restore them."):RISE_TEXT('''),
        ('BOOK_ICON, BOOK_END','BOOK_ICON, BOOK_SKILLS, BOOK_END'),
        ('#include "hm_native_arts.h"','#include "hm_native_arts.h"\n#include "db_talent_menu.inc"'),
        ('    if(view==BOOK_PICKER)return pick_row==BOOK_ZLX?3:2;', '''    if(view==BOOK_SKILL_LIST)return DB_SKILLS_PER_PAGE;
    if(view==BOOK_PICKER&&pick_row>=BOOK_END)return db_max_level(pick_row-BOOK_END)+1;
    if(view==BOOK_PICKER)return pick_row==BOOK_ZLX?3:2;'''),
        ('    if(view==BOOK_PICKER)return pick_row;', '''    if(view==BOOK_PICKER)return pick_row;
    if(view==BOOK_SKILL_LIST)return BOOK_END+db_talent_page*DB_SKILLS_PER_PAGE+row;'''),
        ('    if(option==BOOK_SPLIT)return prefs.split[selected]&1;', '''    if(option>=BOOK_END)return db_level(option-BOOK_END);
    if(option==BOOK_SPLIT)return prefs.split[selected]&1;'''),
        ('    if(option>=BOOK_END||option==BOOK_SETTINGS||choice>=', '''    if(option>=BOOK_END)
        return !db_external()&&!db_skill_block(option,choice)&&selected_style()&&begin_box_change()&&db_save_talent(option-BOOK_END,choice);
    if(option>=BOOK_SKILLS||option==BOOK_SETTINGS||choice>='''),
        ('static const char *book_label(unsigned option){', '''static const char *book_label(unsigned option){
    if(option>=BOOK_END)return db_skill_name(option-BOOK_END);
    if(option==BOOK_SKILLS)return RISE_TEXT("双刀技能","Dual Blades Skills");'''),
        ('    if(option==BOOK_SETTINGS)return 0;', '''    if(option>=BOOK_END)return db_skill_value(option-BOOK_END,choice);
    if(option==BOOK_SKILLS)return db_skill_count();
    if(option==BOOK_SETTINGS)return 0;'''),
        ('    if(option<5)return help[option][choice][english()];', r'''    if(option>=BOOK_END)return db_skill_help(option-BOOK_END,choice);
    if(option==BOOK_SKILLS&&db_external())return db_linked_help();
    if(option==BOOK_SKILLS)return RISE_TEXT("常驻合气 Lv2、翔虫使 Lv3。\n两书共用，最多另选三项。",
        "Redirection 2 and Wirebug Whisperer 3.\nPick up to 3 more for both scrolls.");
    if(option<5)return help[option][choice][english()];'''),
        ('两书共用的肩键和显示设置。','两书共用的技能、肩键和显示设置。'),
        (r'Controls and display options apply\nto both scrolls.',r'Skills, controls and display options\napply to both scrolls.'),
        ('return option<BOOK_END&&option!=BOOK_SETTINGS;',
         'return (option<BOOK_SKILLS&&option!=BOOK_SETTINGS)||(!db_external()&&option>=BOOK_END&&option<BOOK_END+DB_TALENTS);')
    ]:
        s=replace(s,src,dst)
    store('db_style.h',s)

    # The standard Hammer equipment box omits the nested talent page. Reuse
    # the original four-view navigation and the existing native six widgets.
    menu=(HERE.parent/'rise_common/menu.inc').read_text('utf-8-sig')
    body=part(load('hm_menu_draw.h'),'static Word describe(', 'static void show_book_menu(')
    body+=part(menu,'static void show_book_menu(', 'static void close_book_menu(')
    body+=part(menu,'static void update_book_menu(', 'static Word open_menu(')
    for src,dst in [
        ('if(option>=BOOK_END)return result;', 'if(option>=BOOK_END+DB_TALENTS)return result;'),
        ('    book_view=view;', '''    book_view=view;
    db_log(1,"[db] style view=%u book=%u row=%u option=%u skills_page=%u",view,edit_book,row,pick_row,db_talent_page);'''),
        ('"蓝书替换技"', '"苍书替换技"'), ('"红书替换技"', '"朱书替换技"'),
        ('X 斩斧设置','X 双刀设置'),
        ('''        title=talent_title(settings(menu_weapon->kind));
        prompt=RISE_TEXT("A 选择  B 返回","A Select   B Back");''', '''        title=db_skill_title();
        prompt=db_external()?RISE_TEXT("L/R 翻页  B 返回","L/R Page   B Back"):
            RISE_TEXT("L/R 翻页  A 选择  B 返回","L/R Page   A Select   B Back");'''),
        ('option==BOOK_SKILLS?talent_title(settings(menu_weapon->kind)):book_label(option)',
         'book_label(option)'),
        ('            if(view==BOOK_SETUP||view==BOOK_SKILL_LIST)marked=current!=0;',
         '''            if(view==BOOK_SKILL_LIST)text=db_skill_row(option-BOOK_END,current);
            if(view==BOOK_SETUP||view==BOOK_SKILL_LIST)marked=current!=0;'''),
        ('if(pick_row>=BOOK_END)show_book_menu(box,BOOK_SKILL_LIST,pick_row-BOOK_END);',
         'if(pick_row>=BOOK_END)show_book_menu(box,BOOK_SKILL_LIST,(pick_row-BOOK_END)%DB_SKILLS_PER_PAGE);'),
        ('    }else if(book_view==BOOK_PAGE&&(pressed&(PAD_L|PAD_R))){', '''    }else if(book_view==BOOK_SKILL_LIST&&(pressed&(PAD_L|PAD_R))){
        db_talent_page^=1;
        show_book_menu(box,BOOK_SKILL_LIST,row%DB_SKILLS_PER_PAGE);
        call(0x54f260,0,0,0,0);
    }else if(book_view==BOOK_PAGE&&(pressed&(PAD_L|PAD_R))){'''),
        ('            if(option==BOOK_SKILLS){','''            if(option==BOOK_SKILLS){
                db_talent_page=0;'''),
        ('            bool ok=book_set(pick_row,row);', '''            const char *reason=db_skill_block(pick_row,row);
            if(reason){
                call(0x54f260,0,3,0,0);
                set_text(FIELD(Word,box,8),3,2,reason);
                return;
            }
            bool ok=book_set(pick_row,row);''')
    ]:
        body=replace(body,src,dst)
    body=body.replace('book_skill_full(', 'db_skill_full(').replace('SA_FULL', 'DB_SKILL_FULL')
    if any(k in body for k in ('menu_weapon','SA_', 'sa_', 'talent_title(')):
        raise ValueError('Review shared skill UI changes before building DB')
    body=replace(body, 'static void update_book_menu(Word box,Word pressed){',
                 '''static unsigned db_book_error;
static void update_book_menu(Word box,Word pressed){
    if(pressed)db_book_error=0;''')
    body=replace(body, 'bool ok=book_set(pick_row,row);',
                 'bool ok=book_set(pick_row,row); db_book_error=!ok;')
    store('hm_menu_draw.h',body)
    post = load('hm_menu_end.h')
    post = replace(post, '        if ((pressed & ACCEPT) && (row == rise_row || (row == 0 && selected))) {',
                   '''        if ((pressed & ACCEPT) && db_mode()!=DB_INDEPENDENT &&
            ((row==0&&selected)||(row==rise_row&&db_mode()==DB_GU))) {
            call(0x54f260,0,3,0,0);
            set_text(FIELD(Word,box,8),3,2,RISE_TEXT("请先在系统设置中切换风格。",
                "Change the style in system settings."));
            return 1;
        }
        if ((pressed & ACCEPT) && (row == rise_row || (row == 0 && selected))) {''')
    # Mirror only the five switch-skill rows and their picker. The same
    # controller, save transaction and failure path work without the core.
    post = replace(post, 'static Word tick_menu(', '''static void db_present_book(Word box){
    if(selected>=3)return;
    unsigned row=FIELD(uint8_t,box,25);
    Word view=0;
    if(book_view==BOOK_PAGE&&row<=BOOK_SETTINGS)view=1u|(row<<4);
    if(book_view==BOOK_PICKER&&pick_row<BOOK_SETTINGS)
        view=2u|(pick_row<<4)|(row<<8)|(db_book_error<<10);
    db_rules(selected,16,view|(edit_book<<2),db_equipment_status(0,true));
}
static Word tick_menu(''')
    post = replace(post, '            update_book_menu(box, pressed);',
                   '''            update_book_menu(box, pressed);
            db_present_book(box);''')
    post = post.replace('show_book_menu(box, BOOK_PAGE, 0);',
                        'show_book_menu(box, BOOK_PAGE, 0); db_present_book(box);')
    store('hm_menu_end.h',post)


def runtime(s):
    from native_style import replace
    s=replace(s, 'strcmp(file,"rise_hammer_b.bin"))return 0;',
        '''strcmp(file,"rise_hammer_b.bin") &&
       strcmp(file,"rise_db_skills_a.bin") && strcmp(file,"rise_db_skills_b.bin"))return 0;''')
    # An occupied health HUD site or w11 HP slot must not cancel the rest
    # of the weapon. All previously required registrations still fail closed.
    s=replace(s,'uint32_t next=bind_arm(b,d);if(!next)failed=1;',
              'uint32_t next=bind_arm(b,d);if(!next && b!=host->game_base(host)+0x645868u)failed=1;')
    return replace(s,'}else {failed=1;host->log(host,3,host->last_error(host));}',
        '''}else {
            if(LD32(a)!=host->game_base(host)+0x174f2b4u+0x4f0u)failed=1;
            host->log(host,3,host->last_error(host));
        }''')
