/* Equipment box for w12. Reuse the shared list/cursor/confirmation code.
 * Native selection and the Relink panel use two rotating preference files. */
#define ARRAY_SIZE(x) (sizeof(x)/sizeof((x)[0]))
enum {
    PAD_A=A, PAD_B=ROLL, PAD_X=X, PAD_R=R, PAD_L=0x100,
    EQUIP_RECORD=0x13c4, WEAPON_KIND=1236, NATIVE_STYLE=1241,
    BOOK_SIDE=0, BOOK_CHANGE, BOOK_SPIN, BOOK_ZLX, BOOK_ZLA, BOOK_SETTINGS,
    BOOK_SPLIT, BOOK_HINTS, BOOK_ICON, BOOK_END
};
#include "hm_menu_start.h"
#include "hm_native_arts.h"
static unsigned pick_row,style_hunter=3;
static bool profile_current(void){
    Word s=U(base,0x188c76c);
    return loaded&&selected<3&&s&&U(s,64)==selected;
}
static bool hammer_menu_user(void){
    if(!profile_current()||readonly||owner)return false;
    Word m=U(base,0x1885b58),p=m?call(0x275a30,m,0,0,0):0;
    return p&&B(p,WEAPON_KIND)==12;
}
static bool selected_style(void){
    return profile_current()&&style_hunter==selected&&!(prefs.flags[selected]&HH_OFF);
}
static bool begin_box_change(void){
    if(!profile_current()||selected!=style_hunter||readonly||active||owner||draft.commit||
       forge_graphics_isMenuOpen())return false;
    draft.opened=failed=false;
    reset_preview();
    return true;
}
static bool select_style(bool enabled){
    if(!begin_box_change())return false;
    if(enabled)draft.book[0]&=~HH_OFF;
    else draft.book[0]|=HH_OFF;
    bool ok=store_choice();
    forge_log(1,"[hh] style slot=%u rise=%u saved=%u",selected,enabled,ok);
    return ok;
}
static unsigned book_count(enum BookMenuView view){
    if(view==BOOK_PICKER)return pick_row==BOOK_ZLA?3:2;
    if(view==BOOK_SETUP)return BOOK_END-BOOK_SPLIT;
    return BOOK_ROW_COUNT;
}
static unsigned book_option(enum BookMenuView view,unsigned row){
    if(view==BOOK_PICKER)return pick_row;
    return view==BOOK_SETUP?BOOK_SPLIT+row:row;
}
static const uint8_t book_masks[]={HH_MELODY,HH_CHAIN,HH_SLAM,HH_SILK_X,HH_SILK_A};
static const uint8_t book_shifts[]={3,2,1,6,4};
_Static_assert(BOOK_SETTINGS==ARRAY_SIZE(book_masks)&&BOOK_SPLIT==(unsigned)BOOK_ROW_COUNT,"Hunting Horn skill rows");
static unsigned book_choice(unsigned option){
    if(!profile_current()||style_hunter!=selected)return 0;
    if(option==BOOK_SPLIT)return prefs.split[selected]&1;
    if(option==BOOK_HINTS)return !(prefs.split[selected]&HH_HIDE_HINTS);
    if(option==BOOK_ICON)return !(prefs.split[selected]&HH_HIDE_ICON);
    if(option>=BOOK_SETTINGS)return 0;
    unsigned flags=edit_book?prefs.blue[selected]:prefs.flags[selected];
    return (flags&book_masks[option])>>book_shifts[option];
}
static bool book_set(unsigned option,unsigned choice){
    if(option>=BOOK_END||option==BOOK_SETTINGS||choice>=(option==BOOK_ZLA?3u:2u)||
       !selected_style()||!begin_box_change())return false;
    if(option==BOOK_SPLIT)draft.split=choice;
    else if(option==BOOK_HINTS)draft.hints=choice;
    else if(option==BOOK_ICON)draft.icon=choice;
    else draft.book[edit_book]=(draft.book[edit_book]&~book_masks[option])|(choice<<book_shifts[option]);
    return store_choice();
}

static const char *book_label(unsigned option){
    static const char *const names[BOOK_END][2]={
        {"旋律模式","Melody Mode"},{"连段","Combo"},{"击打","Slam"},
        {"铁虫丝技 ZL+X","Silkbind ZL+X"},{"铁虫丝技 ZL+A","Silkbind ZL+A"},
        {"狩猎笛设置","Hunting Horn Setup"},{"冲刺与演奏键","Dash / Perform"},
        {"显示按键提示","Button Hints"},{"显示疾替之书","Scroll Icon"}
    };
    return names[option][english()];
}
static const char *book_text(unsigned option,unsigned choice,bool compact){
    if(option<5)return labels[option][choice][english()];
    if(option==BOOK_SETTINGS)return 0;
    if(option==BOOK_SPLIT)return choice?RISE_TEXT("分离模式","Split"):RISE_TEXT("原生模式","Native");
    return choice?RISE_TEXT("开启","On"):RISE_TEXT("关闭","Off");
}
static const char *book_help(unsigned option,unsigned choice){
    if(option<5)return descriptions[option][choice][english()];
    switch(option){
    case BOOK_SETTINGS:return RISE_TEXT("两书共用的肩键和显示设置。","Controls and display options apply\nto both scrolls.");
    case BOOK_SPLIT:return choice?RISE_TEXT("R 冲刺或收刀，ZR 演奏。","R to sprint or sheathe. ZR to perform."):
        RISE_TEXT("沿用 GU 肩键互换设置。","Follow GU's shoulder-button settings.");
    case BOOK_HINTS:return RISE_TEXT("显示按键和替换技提示。关闭不影响操作。","Show button and Switch Skill hints.\nControls stay active when hidden.");
    default:return RISE_TEXT("显示当前书页。关闭后仍可正常疾替。","Show the active scroll. Swap still\nworks while the icon is hidden.");
    }
}
static bool book_editable(unsigned option){return option<BOOK_END&&option!=BOOK_SETTINGS;}
#include "hm_menu_draw.h"
#include "hm_menu_end.h"

/* Same two local status views as Rise Charge Blade. Keep GU's six
 * style IDs, the original SP selection and remote player cards intact. */
static Call native_status_large,native_status_small;
static bool shows_hammer_style(Word record){
    if(!record||!profile_current())return false;
    Word m=U(base,0x1885b58);
    if(!m||record!=call(0x275a30,m,0,0,0)||B(record,WEAPON_KIND)!=12||
       B(record,NATIVE_STYLE))return false;
    if(quest_slot<3)return quest_slot==selected&&quest_rise&&owner&&art_record==record;
    return !(prefs.flags[selected]&HH_OFF);
}
static Word status_large(Word ui,Word record,Word detail,Word d){
    Word result=native_status_large(ui,record,detail,d);
    if(ui&&shows_hammer_style(record)){
        set_text(ui,0x5c,1,style_name);
        Word cursor=U(ui,80);
        if(detail&&cursor&&!B(cursor,13)){
            set_text(ui,0x14,1,style_name);
            set_text(ui,0x14,2,RISE_TEXT("狩猎笛专用。任务中停用狩技。\n可在道具箱切回公会风格。",
                "Hunter Arts are off on quests.\nSelect Guild to use them again."));
        }
    }
    return result;
}
static Word status_small(Word ui,Word b,Word c,Word d){
    Word result=native_status_small(ui,b,c,d);
    if(ui&&shows_hammer_style(U(ui,76)))set_text(ui,0x69,2,style_name);
    return result;
}
static bool install_status(void){
    /* Both screens count towards the required Relink hook total. Check
     * the entire pair before binding either screen in a shared chain. */
    const struct {Word address,second;Call draw,*original;} hooks[]={
        {0x62fb78,0xe24dd004,status_large,&native_status_large},
        {0x633450,0xe24dd014,status_small,&native_status_small}
    };
    for(unsigned i=0;i<ARRAY_SIZE(hooks);i++){
        if(!morph_weapon_entry(hooks[i].address,0xe92d4ff0,hooks[i].second)){
            forge_log(3,"[hh] status +%x incompatible, rolling back",hooks[i].address);
            return false;
        }
    }
    for(unsigned i=0;i<ARRAY_SIZE(hooks);i++){
        forge_hook_create((void*)(base+hooks[i].address),(void*)hooks[i].draw,(void**)hooks[i].original);
        if(!*hooks[i].original){
            forge_log(3,"[hh] status +%x registration failed, rolling back",hooks[i].address);
            return false;
        }
    }
    return true;
}
