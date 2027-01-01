/* Short labels for the stock GU six-row list. The selected skill page is
 * independent of edit_book. GU retains our pointers until the next draw. */
enum { DB_SKILLS_PER_PAGE=4 };
_Static_assert(DB_TALENTS==2*DB_SKILLS_PER_PAGE&&DB_SKILLS_PER_PAGE<=6,"DB skill pages");
static unsigned db_talent_page;
static bool db_berserk_available(void);
static const char *db_skill_block(unsigned option,unsigned level){
    if(option<BOOK_END)return 0;
    if(!db_external()&&db_skills_readonly)return RISE_TEXT("技能文件版本不兼容，已保护原文件。",
        "Unknown skill file version.\nThe original files are protected.");
    if(option==BOOK_END+DB_BERSERK&&level&&!db_berserk_available())
        return RISE_TEXT("体力接口不可用，狂化已暂停。\n可以关闭狂化以空出名额。",
            "Berserk is unavailable. Check the log.\nSelect Off to free the slot.");
    return 0;
}
/* Some GU layouts have no fourth widget. Put the level on the name
 * line there, leaving space at the right for the native equipped mark. */
static const char *db_skill_row(unsigned id,unsigned level){
#define DB_LEVELS(c,e) {{c,e},{c "  Lv1",e " Lv1"},{c "  Lv2",e " Lv2"},{c "  Lv3",e " Lv3"}}
    static const char *const labels[DB_TALENTS][4][2]={
        {{"鬼人激化","Hellion Mode"},{"鬼人激化","Hellion Mode"}},
        DB_LEVELS("强化持续","Power Prolonger"),DB_LEVELS("连击","Burst"),
        DB_LEVELS("巧击","Adrenaline Rush"),DB_LEVELS("刃鳞打磨","Bladescale Hone"),
        DB_LEVELS("风绕","Wind Mantle"),DB_LEVELS("狂化","Berserk"),DB_LEVELS("奋斗","Strife")
    };
#undef DB_LEVELS
    return id<DB_TALENTS&&level<=db_max_level(id)?labels[id][level][english()]:"";
}
static const char *db_skill_name(unsigned id){return db_skill_row(id,0);}
static const char *db_skill_count(void){
    if(db_external())return RISE_TEXT("联动","Linked");
    static const char *const values[]={"0/3","1/3","2/3","3/3"};
    return values[db_talent_count(db_talent_bits())];
}
static const char *db_linked_help(void){
#define DB_LINK_HELP(n) {{"系统提供技能，合气关闭。\n翔虫使 Lv" #n,"System skills. Redirection off.\nWirebug Whisperer Lv" #n}, \
    {"系统提供技能，合气 Lv2。\n翔虫使 Lv" #n,"System skills. Redirection Lv2.\nWirebug Whisperer Lv" #n}}
    static const char *const help[4][2][2]={
        DB_LINK_HELP(0),DB_LINK_HELP(1),DB_LINK_HELP(2),DB_LINK_HELP(3)
    };
#undef DB_LINK_HELP
    return help[db_whisper()][db_redirect()==2][english()];
}
static const char *db_skill_title(void){
    if(db_external())return db_talent_page?
        RISE_TEXT("联动技能 2/2","Linked skills 2/2"):RISE_TEXT("联动技能 1/2","Linked skills 1/2");
    static const char *const titles[2][4][2]={
        {{"双刀技能 1/2  0/3","Skills 1/2  0/3"},{"双刀技能 1/2  1/3","Skills 1/2  1/3"},
         {"双刀技能 1/2  2/3","Skills 1/2  2/3"},{"双刀技能 1/2  3/3","Skills 1/2  3/3"}},
        {{"双刀技能 2/2  0/3","Skills 2/2  0/3"},{"双刀技能 2/2  1/3","Skills 2/2  1/3"},
         {"双刀技能 2/2  2/3","Skills 2/2  2/3"},{"双刀技能 2/2  3/3","Skills 2/2  3/3"}}
    };
    return titles[db_talent_page][db_talent_count(db_talent_bits())][english()];
}
static const char *db_skill_value(unsigned id,unsigned level){
    static const char *const levels[]={"","Lv1","Lv2","Lv3"};
    if(!level||level>db_max_level(id))return RISE_TEXT("关闭","Off");
    return id==DB_HELLION?RISE_TEXT("开启","On"):levels[level];
}
static const char *db_skill_help(unsigned id,unsigned level){
    static const char *const descriptions[DB_TALENTS][4][2]={
        {
            {"鬼人化时提高会心率，代价是\n更快消耗斩味。","Gain affinity in Demon Mode at the\ncost of extra sharpness."},
            {"鬼人化时会心率增加 20%，\n斩味消耗变为 2 倍。","Demon Mode grants +20% affinity\nand doubles sharpness consumption."}
        },{
            {"减缓鬼人强化状态下鬼人槽的\n自然消耗。","Slow natural Demon Gauge loss\nin Archdemon Mode."},
            {"鬼人强化的自然维持时间为 1.3 倍。","Natural gauge duration x1.3."},
            {"鬼人强化的自然维持时间为 1.6 倍。","Natural gauge duration x1.6."},
            {"鬼人强化的自然维持时间为 2 倍。","Natural gauge duration x2."}
        },{
            {"攻击连续命中，分阶段提升攻击力\n和属性值。","Consecutive hits boost attack and\nelement in stages."},
            {"连续命中时，攻击力最多增加 10，\n属性值最多增加 6。","Up to +10 attack and +6 element\non successive hits."},
            {"连续命中时，攻击力最多增加 12，\n属性值最多增加 8。","Up to +12 attack and +8 element\non successive hits."},
            {"连续命中时，攻击力最多增加 15，\n属性值最多增加 12。","Up to +15 attack and +12 element\non successive hits."}
        },{
            {"用回避的无敌时间躲开来袭，\n短时间提高攻击力。","Dodge through an incoming attack\nto boost attack temporarily."},
            {"精准回避后 30 秒内攻击力增加 10。","A timed dodge grants +10 attack\nfor 30 seconds."},
            {"精准回避后 30 秒内攻击力增加 15。","A timed dodge grants +15 attack\nfor 30 seconds."},
            {"精准回避后 30 秒内攻击力增加 30。","A timed dodge grants +30 attack\nfor 30 seconds."}
        },{
            {"持刀时用回避躲开来袭，\n有机会回复斩味。","Dodge through an attack with your\nweapon drawn to regain sharpness."},
            {"精准回避时有 50% 概率回复斩味。","50% chance to regain sharpness\non a timed dodge."},
            {"精准回避时有 75% 概率回复斩味。","75% chance to regain sharpness\non a timed dodge."},
            {"精准回避时必定回复斩味。","Regain sharpness on every\ntimed dodge."}
        },{
            {"发动铁虫丝技后加快回虫。\n持续命中增强效果，收刀解除。","Silkbinds boost Wirebug recovery.\nBuild with hits. Ends on sheathe."},
            {"发动后回虫加快 5%、10%、20%。\n命中 20、40 次提升效果。","Recover 5/10/20% faster.\nBuild at 20 and 40 hits."},
            {"发动后回虫加快 7%、15%、30%。\n命中 20、40 次提升效果。","Recover 7/15/30% faster.\nBuild at 20 and 40 hits."},
            {"发动后回虫加快 10%、20%、40%。\n命中 20、40 次提升效果。","Recover 10/20/40% faster.\nBuild at 20 and 40 hits."}
        },{
            {"苍书将体力转为持续减少的红血。\n受击加速消耗，耗尽会力尽。","Blue Scroll turns health red.\nHits speed up the drain. Zero faints."},
            {"苍书持续消耗体力。受击加速。\n切回朱书解除，注意剩余体力。","Health drains on Blue. Hits speed\nit up. Swap to Red to end the drain."},
            {"苍书下基础消耗降低，受击加速。\n切回朱书解除，注意剩余体力。","Lower base drain on Blue. Hits\nspeed it up. Swap to Red to stop."}
        },{
            {"体力有红色部分时提升会心与属性。\n红色部分达到六成时效果增强。","Red health boosts affinity and\nelement. Stronger at 60% red."},
            {"会心率增加 5% 或 10%，\n属性值提高 5% 或 10%。","Affinity +5/10%.\nElement +5/10%."},
            {"会心率增加 10% 或 15%，\n属性值提高 10% 或 15%。","Affinity +10/15%.\nElement +10/15%."},
            {"会心率增加 10% 或 20%，属性值\n提高 15% 或 20%。高档不耗耐力。","Affinity +10/20%, element +15/20%.\nNo stamina cost at the higher tier."}
        }
    };
    if(id>=DB_TALENTS||level>db_max_level(id))return "";
    const char *blocked=db_skill_block(BOOK_END+id,level);
    if(blocked)return blocked;
    return descriptions[id][level][english()];
}
static bool db_skill_full(unsigned option){
    return !db_external()&&option>=BOOK_END&&option<BOOK_END+DB_TALENTS&&!db_level(option-BOOK_END)&&
           db_talent_count(db_talent_bits())>=DB_TALENT_LIMIT;
}
#define DB_SKILL_FULL RISE_TEXT("已启用三项，请先关闭一项。","Three active. Turn one off first.")
