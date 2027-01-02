/* MHGU 1.4.0, local Guild-slot Dual Blades. ARM gameplay reached through the Relink native ABI. */
#include <stdint.h>
#include <stdbool.h>
typedef uint32_t Word;
#include "db_guest.h"
#define U(a,o) FIELD(Word,a,o)
#define H(a,o) FIELD(uint16_t,a,o)
#define B(a,o) FIELD(uint8_t,a,o)
#define F(a,o) FIELD(float,a,o)
enum {VT=0x174f2b4,R=0x200,ZL=0x400,ZR=0x800,X=0x1000,A=0x2000,ROLL=0x4000,Y=0x8000};
struct Gate {uint16_t to,cmd,begin,end,pre,kbegin,kend,kpre,entry,blend,cond,turn,limit;};
struct Strike {int16_t start,len,mv,element,abnormal,part,stop,gain,shape,id,sharp,work,pad,cam,carry;};
struct Move {uint16_t mid,first,n,hit,count,cost,stamina,cut,exit,entry,blend;float speed;};
#include "motion.h"
#include "moves.h"
#include "grips.h"
#include "../rise_shared_wire/wire_rules.h"
#ifdef DB_TRACE
#define TRACE(...) db_log(1,__VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif
static Word base,owner,bank;
static unsigned active,node,clip,group,action;
static float bug_left[4],bug_max[4],burst_left;
static bool hud_visible,quest_ended,area_paused;
static Word call(Word off,Word a,Word b,Word c,Word d){
    return ((Call)(uintptr_t)(base+off))(a,b,c,d);
}
static Word pad(void){
    Word p=U(base,0x2126888);
    return p&&U(p,0x6b60)<9?p+U(p,0x6b60)*0xb50:0;
}
static bool drawn(Word a){return (B(a,0x2749)&1)!=0;}
static bool demon(Word a){return (B(a,0x3370)&1)!=0;}
static bool arch(Word a){return (B(a,0x3370)&2)!=0;}
static bool bound(Word a){
    if(!active||H(a,0x2506)!=group||H(a,0x250a)!=action||H(a,0x4b4)!=0x500+active)return false;
    return active<6||active>8||(bank&&clip<CLIP_COUNT&&U(bank,8+4*active)==U(bank,8+4*slot[clip]));
}
#include "db_options.h"
#include "db_style.h"
enum { BIND_LIMIT=2 };
struct BindView {float portion;unsigned count;bool far;};
static void pin_view(struct BindView *view);
static unsigned db_wire_count(void);
#include "db_hud.h"
static unsigned weapon_key(void){
    Word opts=U(base,0x1897f78);
    return split_keys||(opts&&B(opts,0x446e))?ZR:R;
}
static bool blocked(void){return quest_ended||area_paused||db_menu_open()||menu_open();}
static float delta(Word a){
    float dt=F(a,0x1c);
    return dt>0.f&&dt<=6.f?dt:0.f;
}
static bool db_internal_heal(void);
static bool db_blight_contact(Word a);
static void db_blight_keep(Word a,unsigned hp);
static unsigned db_vital_up(Word a);
static unsigned db_vital_scale(Word a,unsigned amount,bool blue,Word mode);
static unsigned db_mantle_damage(Word a,unsigned damage);
static void db_wire_grant(Word a);
#include "db_berserk.inc"
#include "db_vital.inc"
#include "db_scroll.inc"
#include "db_perks.inc"
#include "db_mantle.inc"
static bool db_berserk_available(void){return db_berserk_ready;}
static bool db_can_spend(Word a,float cost){
    return F(a,0x13e0)>=cost*db_frenzy_cost(a)*db_heaven_rate(a)||db_strife_unlimited(a);
}
static bool db_has_stamina(Word a){
    return F(a,0x13e0)>0.f||db_strife_unlimited(a);
}
static void face(Word a,unsigned yaw){H(a,0xfec)=H(a,0x14a0)=yaw;}
static uint16_t intent(Word a,bool relative){
    if(H(a,0x1410)<50)return H(a,0xfec);
    if(relative&&U(a,0x2540)==1)return H(a,0xfec)+H(a,0x140c)-0x4000;
    Word old=U(a,0x14a0);
    call(0x27f678,a,0,0,0);
    uint16_t dst=H(a,0x14a0);
    U(a,0x14a0)=old;
    return dst;
}
static int side(Word a){
    if(H(a,0x1410)<50)return 0;
    int angle=(int16_t)(intent(a,true)-H(a,0xfec));
    /* GU yaws grow toward the hunter's left. In the skill tables +1
       means a right command, regardless of the current camera yaw. */
    return angle>24576||angle< -24576?2:angle>8192?-1:angle< -8192?1:0;
}
static void stamina(Word a,float x){
    if(x>0.f&&db_strife_unlimited(a))return;
    ((void (__attribute__((pcs("aapcs-vfp"))) *)(Word,float))(uintptr_t)(base+0x2a5ce4))(a,-x);
}
/* GU rolls (2bfef4 / 2dfd88) and w11 steps (11c1880) take 2df6fc.
   That selector is zero. The fixed helper skips the frame multiplier. */
static void db_fixed_cost(Word a,unsigned cost,bool automatic){
    if(automatic||!cost||!delta(a)||db_strife_unlimited(a))return;
    typedef void (__attribute__((pcs("aapcs-vfp"))) *FixedCost)(Word,Word,float);
    ((FixedCost)(uintptr_t)(base+0x2a5ebc))(a,0,-.2f*cost*db_frenzy_cost(a)*db_heaven_rate(a));
}
static Word select_action(Word a,Word g,Word n,Word p){return call(0x11bace8,a,g,n,p);}
static void toggle(Word a,bool open){
    if(open!=demon(a))call(open?0x11c16a4:0x11c1774,a,1,0,0);
}
static void gauge(Word a,int amount){
    if(amount)call(0x11c1454,a,amount,(Word)-1,0);
}
static float drain_clock;
/* GU's DB resource tick charges stamina through the native skill path,
 * drops 2 gauge points in a lump every 120 frames (including immediately
 * after activation), then advances a separate timer at +3358. Only the
 * first two operations change here. 750 source stamina = 150 GU units. */
static Word resources(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||quest_ended)return call(0x11c11d0,a,b,c,d);
    if(call(0x27bcd0,a,0,0,0)!=1)return 0;
    float dt=delta(a);
    if(!dt)return 0;
    if(demon(a)){
        stamina(a,KIJIN_DRAIN*db_frenzy_cost(a)*db_heaven_rate(a));
        unsigned g=H(a,0x2506),n=H(a,0x250a);
        if(!db_has_stamina(a)&&g!=16&&!(g==1&&(!n||(n>=198&&n<=200)))&&!(g==2&&!n))
            toggle(a,false);
    }else if(U(a,0x2780)){
        drain_clock+=dt;
        float period=arch(a)?db_gauge_period():60.f;
        if(drain_clock>=period){
            drain_clock-=period;gauge(a,-1);
            TRACE("[db] natural drain period=%u arch=%u gauge=%u",(unsigned)period,arch(a),U(a,0x2780));
        }
    }else drain_clock=0.f;
    typedef Word (__attribute__((pcs("aapcs-vfp"))) *Timer)(Word,Word,float);
    return ((Timer)(uintptr_t)(base+0x53aa84))(a,a+0x3358,1.f);
}
static Word proxy[3],cursor;
static bool compatible(Word a,Word b){
    if(!a||!b||H(b,6)!=BANK_COUNT)return false;
    Word res=U(a,0x319c),obj=res?U(res,0x64):0;
    if(!obj||U(res,0x54)!=HTS_LEN||U(obj,0)!=0x535448||U(obj,8)!=24||U(obj,16+12*8)!=1||
       U(obj,20+12*8)!=1216+96||U(obj,20+23*8)!=HTS_LEN-48||H(obj,HTS_LEN-48)!=255)return false;
    for(unsigned i=0;i<CLIP_COUNT;i++){
        Word off=U(b,8+4*slot[i]);
        if(!off||U(off,8)!=length[i])return false;
    }
    /* Relink may retain the bank through a cart or a zone load. A nonempty
       alias can only be reused if it still points to a verified overflow clip.
       A foreign owner of one of these three slots disables the takeover. */
    for(unsigned i=0;i<3;i++){
        Word off=U(b,8+4*(6+i));
        if(!off)continue;
        bool valid=false;
        for(unsigned j=0;j<CLIP_COUNT;j++)if(slot[j]>=256&&U(b,8+4*slot[j])==off){valid=true;break;}
        if(!valid)return false;
    }
    return true;
}
/* The stock animation identifier is one byte. Use only verified empty
   cells and keep the last two poses intact while blending. */
static unsigned bind_slot(unsigned n){
    if(n<256)return n;
    for(unsigned t=0;t<3;t++){
        unsigned index=cursor;cursor=(cursor+1)%3;
        unsigned alias=6+index;
        Word prev=U(bank,8+4*alias);
        if(prev&&prev!=proxy[index])continue;
        U(bank,8+4*alias)=proxy[index]=U(bank,8+4*n);
        return alias;
    }
    return 0;
}
#include "equipment.inc"
static void play(Word a,unsigned id,float entry,unsigned blend);
static void transition(Word a,unsigned id,float entry,unsigned blend,bool cmd);
static void finish(Word a,unsigned g,unsigned n);
static unsigned ready_bugs(void);
static void on_foot(Word a,unsigned mid,unsigned entry,unsigned blend);
static bool sprint_held(Word a);
static void clear(Word a);
static void attack_event(Word a,Word target,Word work,unsigned hit);
static bool thrust(unsigned id);
static bool drilling(unsigned id);
static void steer(Word a,uint16_t target,unsigned limit);
static void request_run_link(Word a,unsigned dest,unsigned entry,unsigned blend);
static void finish_walk(Word a,unsigned carrier);
static void follow_run_lever(Word a,float dt);
static bool has_turn(unsigned mid);
static void hone_light(void);
static void contact_feedback(Word a,const struct Strike *s);
static void rumble(Word a,unsigned type,unsigned priority);
#include "dbfx.h"
struct Anchor;
static void fx_finish_pin(Word a,struct Anchor *mark,unsigned slot,bool final);
static void fx_pulse(Word a);
static void fx_camera(Word view);
static void fx_at(Word a,unsigned kind,const float *pos,float scale);
#include "sound.inc"
#include "combat.inc"
#include "controls.inc"
#include "travel.inc"
#include "ground.inc"
#include "hint_state.inc"
#include "feedback.inc"
#include "movement.inc"
#include "slope.inc"
#include "silk.inc"
#include "fx.inc"
#include "update.inc"
EXPORT unsigned init(void){
    base=db_game_base();
    if(!base||!install_hud())return 0;
    Word vt=base+VT;
    if(!camera_site(base+0x2a645c,0xe92d4830,0xed2d8b02)||
       !camera_site(base+0x2a6844,0xe92d48f0,0xe1a04000)||
       !camera_site(base+0x17cf40,0xe92d4ff0,0xe28db01c))return 0;
    static const Word offsets[]={0x320,0x2f8,0x318,0xc4,0x31c,0x94,0x33c,0x368,0x578,0xb0,0x4e8,0x5b0};
    static const Word originals[]={0x2b8178,0x11bace8,0x2cbfcc,0x2a1d8c,0x2e5810,0x11ba9c8,0x2c8110,0x2e846c,0x11ba93c,0x2a680c,0x11c11d0,0x2697c8};
    static const void *const callbacks[]={tick,allow,evade,bind,walk,struck,ledge,floor_check,hitzone,evade_check,resources,wet_roll};
    if(U(base,0x16b3d4)!=0xe12fff31||U(base,0x16b570)!=0xe12fff31)return 0;
    static Patch table[ARRAY_SIZE(offsets)];
    if(U(vt,0x734)!=base+0x11c16a4||U(vt,0x738)!=base+0x11c1774||U(vt,0x474)!=base+0x11c1454)return 0;
    for(unsigned i=0;i<ARRAY_SIZE(offsets);i++)if(U(vt,offsets[i])!=base+originals[i])return 0;
    for(unsigned i=0;i<ARRAY_SIZE(offsets);i++){
        table[i]=db_make_patch((void*)(vt+offsets[i]),&callbacks[i],4,0);
        if(table[i].address)db_enable_patch(&table[i]);
        if(U(vt,offsets[i])!=(Word)callbacks[i]){
            for(unsigned j=0;j<=i;j++)if(table[j].address)db_disable_patch(&table[j]);
            return 0;
        }
    }
    Word site=base+0x3078b8;
    if(!((U(site,0)==0xe92d4bf0&&U(site,4)==0xe28db018)||
         (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))return 0;
    db_add_hook((void*)site,(void*)place,(void**)&original_place);
    if(!original_place)return 0;
    site=base+0x2f4ee0;
    if(!camera_site(site,0xe92d4070,0xe1a04000))return 0;
    db_add_hook((void*)site,(void*)light_check,(void**)&native_flinch);
    if(!native_flinch)return 0;
    site=base+0x2f147c;
    if(!camera_site(site,0xe92d4070,0xe1a06001))return 0;
    db_add_hook((void*)site,(void*)db_redirect_armor,(void**)&db_native_armor);
    if(!db_native_armor)return 0;
    site=base+0x2ee508;
    if(!((U(site,0)==0xe92d4ff0&&U(site,4)==0xe28db01c)||
         (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))return 0;
    db_add_hook((void*)site,(void*)damage,(void**)&native_damage);
    if(!native_damage)return 0;
    site=base+0x16b15c;
    if(!((U(site,0)==0xe92d4ff0&&U(site,4)==0xe24dd00c)||
         (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))return 0;
    db_add_hook((void*)site,(void*)db_offense_collision,(void**)&native_collision);
    if(!native_collision)return 0;
    site=base+0x169548;
    if(!camera_site(site,0xe92d4830,0xe1a04000))return 0;
    db_add_hook((void*)site,(void*)db_physical,(void**)&physical_original);
    if(!physical_original)return 0;
    site=base+0x17cf40;
    db_add_hook((void*)site,(void*)db_body_push,(void**)&native_body_push);
    if(!native_body_push)return 0;
    db_berserk_install();
    install_roll_root();
    install_db_slope();
    install_lens();
    install_silk();
    install_quest_arts();
    if(!arts_ready)return 0;
    install_menu();
    install_status();
    db_log(1,"[db] v3.7 initialized");
    return installed;
}
EXPORT void hm_update(void){world_update();}
EXPORT void render(void){db_draw();}
EXPORT void hm_editor(void){db_editor();}
