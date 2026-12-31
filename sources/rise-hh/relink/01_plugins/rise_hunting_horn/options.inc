/* Independent per-hunter scrolls. No edits to GU equipment or system saves.
 * Save files alternate; a menu draft is not an active scroll. */
extern bool igCollapsingHeader_TreeNodeFlags(const char *,int);
extern bool igCheckbox(const char *,bool *);
extern void igTextUnformatted(const char *,const char *);
extern int hh_choice(const char *,const char *,int);
#ifndef HH_VEC2
#define HH_VEC2
typedef struct {float x,y;} Vec2;
#endif
extern bool igButton(const char *,Vec2);
enum {
    HH_MAGIC=0x48480101, HH_HIDE_HINTS=2, HH_HIDE_ICON=4,
    HH_OFF=1, HH_SLAM=2, HH_CHAIN=4, HH_MELODY=8, HH_SILK_A=0x30, HH_SILK_X=0x40,
    HH_DEFAULT=HH_OFF, HH_BLUE=HH_SLAM|HH_CHAIN|HH_MELODY|HH_SILK_X|0x20
};
struct Prefs {
    Word magic,serial;
    uint8_t flags[3],marker;
    uint8_t blue[3],split[3],end1,end2;
};
_Static_assert(sizeof(struct Prefs)==20,"Hunting Horn scroll settings");
static const char *const saves[]={"savedata:/rise_hh_a.bin","savedata:/rise_hh_b.bin"};
#define HH_DEFAULTS { .magic=HH_MAGIC, .flags={HH_DEFAULT,HH_DEFAULT,HH_DEFAULT}, .marker=0x48, \
    .blue={HH_BLUE,HH_BLUE,HH_BLUE}, .end1=0x48, .end2=0x31 }
static struct Prefs prefs=HH_DEFAULTS;
static bool loaded,readonly,failed;
static unsigned selected=3,page,silk_x,silk_a;
/* GU constructs its native Art strip at departure. Rebinding slots in
 * the field alone does not recreate that strip. Hold the chosen style
 * until leaving the quest, including zone changes and camp recovery. */
static unsigned quest_slot=3;
static bool quest_rise;
static bool use_quest_style(bool hunt,bool enabled){
    if(!hunt){
        quest_slot=3;
        return false;
    }
    /* Losing the profile for one update is not a new departure.
       Never borrow a different hunter's preference in this hunt. */
    if(!loaded||selected>=3)return false;
    if(quest_slot>=3){
        quest_slot=selected;
        quest_rise=enabled;
        forge_log(1,"[hh] quest style slot=%u rise=%u",quest_slot,quest_rise);
    }
    return quest_slot==selected&&quest_rise;
}
static bool melodic_slap,double_swing,echo,split_keys;
static struct {
    uint8_t book[2];
    bool split,hints,icon,opened,commit;
    unsigned tab;
} draft;


static bool menu_open(void){
    Word p=U(base,0x1838bd8);
    Word ui=p?U(p,0):0;
    Word menu=ui?U(ui,0x154):0;
    return menu&&U(menu,0)==base+0x177aeb8&&U(menu,0x48)!=(Word)-1;
}
static __attribute__((noinline)) void apply_page(unsigned next){
    if(selected>=3||next>1)return;
    page=next;
    unsigned flags=page?prefs.blue[selected]:prefs.flags[selected];
    melodic_slap=(flags&HH_SLAM)!=0;
    double_swing=(flags&HH_CHAIN)!=0;
    echo=(flags&HH_MELODY)!=0;
    silk_a=(flags&HH_SILK_A)>>4;
    silk_x=(flags&HH_SILK_X)>>6;
    split_keys=(prefs.split[selected]&1)!=0;
}
static bool valid_book(unsigned f){
    return !(f&128)&&(f&HH_SILK_A)!=HH_SILK_A;
}
static void load_choices(void){
    if(!forge_fs_mountSaveData())return;
    prefs=(struct Prefs)HH_DEFAULTS;
    readonly=false;
    for(unsigned i=0;i<2;i++){
        void *file=fopen(saves[i],"rb");
        if(!file)continue;
        struct Prefs p=HH_DEFAULTS;
        unsigned n=fread(&p,1,sizeof p,file);
        uint8_t extra;
        bool longer=fread(&extra,1,1,file)!=0;
        TRACE("[hh] prefs file=%u count=%u extra=%u",i,n,longer);
        if(fclose(file)!=0||longer){readonly=true;continue;}
        if(n<4)continue;
        if(p.magic==HH_MAGIC){
            /* An interrupted alternating write is recoverable. Do not
             * overwrite a full record with an unfamiliar layout or slot. */
            if(n!=sizeof p)continue;
            if(p.marker!=0x48||p.end1!=0x48||p.end2!=0x31||(p.serial&1)!=i){
                readonly=true;
                continue;
            }
            bool valid=true;
            for(unsigned j=0;j<3;j++){
                if(!valid_book(p.flags[j])||!valid_book(p.blue[j])||
                    (p.blue[j]&HH_OFF)||p.split[j]>7)valid=false;
            }
            if(!valid){readonly=true;continue;}
            p.magic=HH_MAGIC;
        }else{readonly=true;continue;}
        if(p.serial>prefs.serial)prefs=p;
    }
    forge_fs_unmountSaveData();
    if(prefs.serial==UINT32_MAX)readonly=true;
    TRACE("[hh] prefs serial=%u readonly=%u",prefs.serial,readonly);
    loaded=true;
}
static void reset_preview(void){
    draft.book[0]=prefs.flags[selected];
    draft.book[1]=prefs.blue[selected];
    draft.split=(prefs.split[selected]&1)!=0;
    draft.hints=!(prefs.split[selected]&HH_HIDE_HINTS);
    draft.icon=!(prefs.split[selected]&HH_HIDE_ICON);
    draft.tab=page;
}
static unsigned preview_controls(void){
    return draft.split|(!draft.hints?HH_HIDE_HINTS:0u)|(!draft.icon?HH_HIDE_ICON:0u);
}
static bool changed(void){
    return draft.book[0]!=prefs.flags[selected]||draft.book[1]!=prefs.blue[selected]||
           preview_controls()!=prefs.split[selected];
}
static bool locked(void){
    return owner&&(drawn(owner)||B(owner,0x2505));
}
static bool store_choice(void){
    if(readonly||!loaded||selected>=3||active||prefs.serial==UINT32_MAX)return false;
    if(!changed())return true;
    /* Recheck gameplay at commit time in case a draw started after preview. */
    if(((draft.book[0]^prefs.flags[selected])&HH_OFF)&&locked())return false;
    if(!forge_fs_mountSaveData())return false;
    struct Prefs p=prefs;
    p.flags[selected]=draft.book[0];
    p.blue[selected]=draft.book[1];
    p.split[selected]=preview_controls();
    p.serial++;
    void *file=fopen(saves[p.serial&1],"wb");
    bool ok=false;
    if(file){
        unsigned n=fwrite(&p,1,sizeof p,file);
        ok=fclose(file)==0&&n==sizeof p;
    }
    forge_fs_unmountSaveData();
    if(ok){

        prefs=p;
        apply_page(page);

        forge_log(1,"[hh] settings saved slot=%u red=%u blue=%u controls=%u",
                  selected,p.flags[selected],p.blue[selected],p.split[selected]);
    }
    return ok;
}
static bool choices(void){
    Word s=U(base,0x188c76c);
    unsigned slot=s?U(s,64):3;
    if(slot>=3){
        selected=3;draft.opened=draft.commit=false;
        return false;
    }
    if(!loaded)load_choices();
    if(!loaded)return false;
    if(selected!=slot){
        selected=slot;
        draft.opened=draft.commit=failed=false;

        apply_page(0);
        forge_log(1,"[hh] options slot=%u flags=%u red=%u blue=%u split=%u display=%u",
                  slot,prefs.flags[slot]&15,prefs.flags[slot],prefs.blue[slot],prefs.split[slot]&1,prefs.split[slot]>>1);
    }
    if(draft.commit){
        draft.commit=false;
        failed=!store_choice();
        if(!failed)draft.opened=false;
    }
    if(draft.opened&&!forge_graphics_isMenuOpen())draft.opened=false;
    return !(prefs.flags[slot]&HH_OFF);
}
/* The bridge draws a single cycle button for each scroll or skill. */
static void book_pick(uint8_t *f,unsigned i,bool zh){
    static const char *const titles[][2]={
        {"##hh0","##hh0"},{"##hh1","##hh1"},{"前推 X+A##hh2","Forward X+A##hh2"},
        {"ZL+X##hh3","ZL+X##hh3"},{"ZL+A##hh4","ZL+A##hh4"}
    };
    static const unsigned mask[]={HH_MELODY,HH_CHAIN,HH_SLAM,HH_SILK_X,HH_SILK_A};
    static const unsigned shift[]={3,2,1,6,4};
    char choices[128];
    unsigned count=i==4?3:2,pos=0;
    for(unsigned j=0;j<count;j++){
        const char *text=labels[i][j][!zh];
        if(j){
            if(pos>=sizeof choices-1)return;
            choices[pos++]='|';
        }
        while(*text){
            if(pos>=sizeof choices-1||*text=='|')return;
            choices[pos++]=*text++;
        }
    }
    choices[pos]=0;
    unsigned selected=hh_choice(titles[i][!zh],choices,(*f&mask[i])>>shift[i]);
    if(selected<count)*f=(*f&~mask[i])|(selected<<shift[i]);
}
EXPORT void forge_onImGuiRender(void){
    if(!base)return;
    Word p=U(base,0x1838eb8),ui=p?U(p,0):0;
    unsigned lang=ui?U(ui,0x24):7;
    bool zh=lang==7||lang==8;
    if(!igCollapsingHeader_TreeNodeFlags(zh?"狩猎笛（Sunbreak）":"Sunbreak Hunting Horn",0)){
        if(!draft.commit)draft.opened=false;
        return;
    }
    /* Localized title inside the standard Relink editor. */
    igTextUnformatted(zh?"曙光狩猎笛　每位猎人只开一种笛风格":"Hunting Horn   One style per hunter",0);
    if(selected>=3||!loaded){
        igTextUnformatted(zh?"请先选择角色。":"Select a hunter first.",0);
        return;
    }
    if(readonly){
        igTextUnformatted(zh?"设置版本不兼容，已保护现有文件。":"Unsupported settings. Files are protected.",0);
        return;
    }
    if(active){
        igTextUnformatted(zh?"动作结束后可编辑替换技。":"Finish the current action to edit skills.",0);
        return;
    }
    if(draft.commit)return;
    if(!draft.opened){
        draft.opened=true;
        reset_preview();
    }
    if(failed)igTextUnformatted(zh?"未能保存，原设置仍生效。":"Could not save. Previous settings are still active.",0);
    if(locked()){
        igTextUnformatted(zh?"收武后可设置下次任务的风格。":"Sheathe to set the style for the next quest.",0);
    }else{
        bool enabled=!(draft.book[0]&HH_OFF);
        if(igCheckbox(zh?"启用 曙光风格（公会栏，下次任务生效）##hhOn":"Sunbreak Style in Guild slot (next quest)##hhOn",&enabled))
            draft.book[0]^=HH_OFF;
    }
    igCheckbox(zh?"分离肩键（两书共用）##hhSplit":"Separate sprint and perform (both scrolls)##hhSplit",&draft.split);
    igCheckbox(zh?"显示按键提示##hhHints":"Show button hints##hhHints",&draft.hints);
    igCheckbox(zh?"显示疾替之书##hhIcon":"Show scroll icon##hhIcon",&draft.icon);
    igTextUnformatted(zh?"点击轮换选项，不切换实战书页。":"Click to cycle. Active scroll stays put.",0);
    unsigned tab=hh_choice(zh?"编辑##hhPage":"Editing##hhPage",zh?"红书|蓝书":"Red Scroll|Blue Scroll",draft.tab);
    if(tab<2)draft.tab=tab;
    uint8_t *f=&draft.book[draft.tab];
    for(unsigned i=0;i<5;i++)book_pick(f,i,zh);
    if(changed()){
        igTextUnformatted(zh?"尚未保存，关闭菜单将取消预览。":"Closing discards unsaved edits.",0);
        if(igButton(zh?"应用并保存##hhApply":"Apply and save##hhApply",(Vec2){0,0}))draft.commit=true;
        if(igButton(zh?"取消##hhCancel":"Cancel##hhCancel",(Vec2){0,0}))
            draft.opened=draft.commit=failed=false;
    }
}
