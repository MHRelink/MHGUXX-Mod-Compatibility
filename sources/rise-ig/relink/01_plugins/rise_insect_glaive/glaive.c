/* Local W13, Guild slot, MHGU 1.4.0. This is the ARM gameplay half of
   a Relink native mod. All offsets below are guest main-text relative. */
#include <stdint.h>
#include <stdbool.h>
typedef uint32_t Word;
#include "forge.h"
#define U(a,o) FIELD(Word,a,o)
#define H(a,o) FIELD(uint16_t,a,o)
#define B(a,o) FIELD(uint8_t,a,o)
#define F(a,o) FIELD(float,a,o)
enum {VT=0x1750450,R=0x200,ZL=0x400,ZR=0x800,X=0x1000,A=0x2000,ROLL=0x4000,Y=0x8000};
/* Branch timing is range-checked by routes_ig.py. Keep destinations and
   synthetic commands wide, including airborne Cmd 256 and release 257. */
struct Gate {uint16_t to,cmd;uint8_t begin,end,pre,entry,blend,angle,replace,cond;};
struct Strike {uint16_t req,start,len,mv,ko,exhaust,stop,element,status,part,sharp,work,carry,shape;};
struct Cost {unsigned count,frames;};
struct Move {
    uint16_t mid,first,n,hit,count,cost,cut,exit,entry,blend,land,land0,flight,start;
    float inv,accel[6];
};
#include "motion.h"
#include "grips.h"
#include "shapes.h"
#include "routes.h"
#include "../rise_shared_wire/wire_rules.h"
#ifdef IG_TRACE
#define TRACE(...) forge_log(1,__VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif
static Word base,owner,bank;
static unsigned active,node,clip,group,action,dances;
static unsigned aerial_count,slashes;
static bool aimed,air_evaded;
static float bug_left[3],bug_max[3];
#include "wrist_frame.h"
static struct IgWristFrame ig_wrist __attribute__((used));
static unsigned wrist_ready,wrist_manual;
static float wrist_tail;
static bool ig_sound_play(Word a,unsigned num,unsigned count);
static void wrist_recharged(unsigned i);
static bool hud_visible,quest_ended,result_pending,area_paused;
static bool ending(Word a){
    return a&&H(a,0x2506)==512&&(H(a,0x250a)==2||H(a,0x250a)==5);
}
static bool changing_area(Word a){
    if(!a||B(a,0x1054)==0xff)return true;
    if(H(a,0x2506)==1&&(H(a,0x250a)==112||H(a,0x250a)==113))return true;
    Word stage=U(base,0x188ca48);
    return !stage||(!(U(a,0xc)&0x800u)&&B(stage,0x4a)!=0xff);
}
static bool hit_table(Word a){
    Word table=U(a,0x319c);
    if(!table||U(table,0x54)!=HTS_LEN)return false;
    Word obj=U(table,0x64);
    return obj&&U(obj,0)==0x535448&&U(obj,8)==HTS_COUNT&&
           U(obj,20+8*(HTS_COUNT-1))==HTS_LAST;
}
static bool mounted_actor(Word a);
static bool ready_actor(Word a){
    if(!a||a!=owner||U(a,0)!=base+VT||U(a,0x13c8)||!bank||
       (int16_t)H(a,0x13d6)<=0)return false;
    Word gear=U(a,0x13c4),motion_set=U(a,0xf18);
    if(!gear||B(gear,0x4d4)!=13||B(gear,0x4d9)||!motion_set||
       U(motion_set,0x64)!=bank||H(bank,6)!=BANK_COUNT)return false;
    return mounted_actor(a);
}
static void discard_local_input(void);
static bool profile_current(void);
static Word call(Word,Word,Word,Word,Word);
/* +2772c4 indexes roster+1c directly using +3f8398 (stage+30).
   +2773cc counts exactly four hunters. Never read the following lists. */
static Word local_hunter(bool mode_checked){
    Word stage=U(base,0x188ca48),roster=U(base,0x1885b58);
    if(!stage||!roster||U(stage,0x30)>=4u)return 0;
    /* +3f8634 is GU's short stage-mode predicate. The roster can still
       contain the old hunter before the next host.frame in town. */
    if(!mode_checked&&call(0x3f8634,stage,0,0,0)!=1)return 0;
    return call(0x2772c4,roster,0,0,0);
}
/* Between host.frame and a GU callback the departing hunter can still
   report the old quest, room and weapon. Read the live transfer state. */
static bool ig_locked(Word a){
    if(!a||a!=owner)return true;
    if(local_hunter(false)!=a){discard_local_input();return true;}
    if(!quest_ended&&!result_pending&&ending(a)){
        /* A stock selector may leave the result motion before the next
           host.frame. Record the observation but never clear in a hook. */
        if(U(a,0)==base+VT&&!U(a,0x13c8))result_pending=true;
    }
    if(!quest_ended&&!result_pending&&!area_paused&&profile_current()&&
       !changing_area(a)&&ready_actor(a))return false;
    discard_local_input();
    return true;
}
static Word call(Word off,Word a,Word b,Word c,Word d){
    return ((Call)(uintptr_t)(base+off))(a,b,c,d);
}
static Word pad(void){
    Word p=U(base,0x2126888);
    return p&&U(p,0x6b60)<9?p+U(p,0x6b60)*0xb50:0;
}
static bool drawn(Word a){return B(a,0x2749)&1;}
static unsigned extracts(Word a){return (U(a,0x2860)>>18)&7;}
/* Keep the rows accepted at mount. Reading a selected cell is O(1).
   A removed or foreign row must not reach native playback, including
   via one of the three low aliases used by high-numbered motions. */
static Word mounted[CLIP_COUNT];
static Word clip_row(unsigned idx){
    if(!bank||idx>=CLIP_COUNT||H(bank,6)!=BANK_COUNT)return 0;
    Word p=U(bank,8+4*slot[idx]);
    return p&&p==mounted[idx]&&U(p,8)==length[idx]?p:0;
}
static bool carrier(Word a){
    return active&&a&&a==owner&&H(a,0x2506)==group&&H(a,0x250a)==action&&
           H(a,0x4b4)==0x500+active;
}
static bool bound(Word a){
    if(!carrier(a))return false;
    Word source=U(a,0xf18);
    if(!source||U(source,0x64)!=bank)return false;
    Word p=clip_row(clip);
    if(!p)return false;
    if(slot[clip]<256)return active==slot[clip];
    return active>=6&&active<=8&&U(bank,8+4*active)==p;
}
#include "ig_options.h"
#include "ig_style.h"
static Word local_kinsect(Word a);
static bool can_fly(Word a);
static bool at_arm(Word a);
static bool mark_ready(Word a);
static bool glide_available(Word a);
static unsigned insect_hint(Word a);
static float insect_meter(Word a);
#include "ig_hud.h"
static unsigned weapon_key(void){
    Word opts=U(base,0x1897f78);
    return split_keys||(opts&&B(opts,0x446e))?ZR:R;
}
static bool blocked(void){return ig_locked(owner)||forge_graphics_isMenuOpen()||menu_open();}
static float delta(Word a){
    float dt=F(a,0x1c);
    return dt>0.f&&dt<=6.f?dt:0.f;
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
static int direction(Word a){
    if(H(a,0x1410)<50)return 0;
    int d=(int16_t)(intent(a,true)-H(a,0xfec));
    return d>24576||d< -24576?2:d>8192?-1:d< -8192?1:0;
}
static void steer(Word a,uint16_t heading,unsigned degrees){
    int d=(int16_t)(heading-H(a,0xfec));
    int limit=degrees*32768/180;
    face(a,H(a,0xfec)+(d>limit?limit:d< -limit?-limit:d));
}
static void fixed_cost(Word a,unsigned cost){
    if(!cost||!delta(a))return;
    typedef void (__attribute__((pcs("aapcs-vfp"))) *FixedCost)(Word,Word,float);
    ((FixedCost)(uintptr_t)(base+0x2a5ebc))(a,0,-(float)cost);
}
static Word select_action(Word a,Word g,Word n,Word p){return call(0x2ab670,a,g,n,p);}
static const struct Move escape_dives[]={
    {.mid=2123},{.mid=2126},{.mid=2124,.flight=1,.accel={0,4,10,0,-.22f,0}},
    {.mid=2125},{.mid=2124,.flight=1,.accel={0,4,13,0,-.22f,0}}
};
static bool dive_id(unsigned n){return n==2417||n==2418||(n>=2423&&n<=2425);}
static const struct Move *move(unsigned n){
    if(n==2417||n==2418)return &escape_dives[n-2417];
    if(n>=2423&&n<=2425)return &escape_dives[n-2423+2];
    return moves+(n<ARRAY_SIZE(move_index)?move_index[n]:0);
}
static unsigned clip_id(unsigned mid){return mid<ARRAY_SIZE(clip_for)?clip_for[mid]:0;}
static Word proxy[3],cursor;
static bool compatible(Word a,Word b){
    if(!a||!b||H(b,6)!=BANK_COUNT||!hit_table(a))return false;
    for(unsigned i=0;i<CLIP_COUNT;i++){
        Word ptr=U(b,8+4*slot[i]);
        if(!ptr||U(ptr,8)!=length[i])return false;
        mounted[i]=ptr;
    }
    for(unsigned i=0;i<3;i++){
        Word prev=U(b,8+4*(6+i));
        if(!prev)continue;
        bool valid=false;
        for(unsigned j=0;j<CLIP_COUNT;j++)if(slot[j]>=256&&U(b,8+4*slot[j])==prev){valid=true;break;}
        if(!valid)return false;
    }
    return true;
}
static unsigned bind_slot(unsigned n){
    if(n<256)return n;
    for(unsigned t=0;t<3;t++){
        unsigned index=cursor;cursor=(cursor+1)%3;
        unsigned alias=6+index;
        if(owner&&H(owner,0x4b4)==0x500+alias)continue;
        Word prev=U(bank,8+4*alias);
        if(prev&&prev!=proxy[index])continue;
        U(bank,8+4*alias)=proxy[index]=U(bank,8+4*n);
        return alias;
    }
    return 0;
}
static unsigned climb_pose(Word a);
static unsigned hit_grip(Word a);
static bool kick_id(unsigned id);
static unsigned resting(Word a){
    if(!a||a!=owner||active||!bank)return 0;
    if(H(a,0x2506)==64)return hit_grip(a);
    unsigned id=H(a,0x4b4);
    for(unsigned i=0;i<16;i++)if(id==0x500+slot[i])return clip_row(i)?i+1:0;
    return climb_pose(a);
}
#include "grip.inc"
static unsigned ready_bugs(void){
    return (bug_left[0]<=0.f)+(bug_left[1]<=0.f)+(bug_left[2]<=0.f);
}
static unsigned wirefall_slots;
static void pay_wire(unsigned frames,bool recovery){
    for(unsigned i=0;i<3;i++)if(bug_left[i]<=0.f){
        ig_wrist.inbound[i]=0;
        bug_left[i]=bug_max[i]=frames;
        wirefall_slots=(wirefall_slots&~(1u<<i))|(recovery?(1u<<i):0u);
        TRACE("[ig] silk n=%u slot=%u frames=%u ready=%u",node,i,frames,ready_bugs());
        return;
    }
}
static void tick_bugs(bool grounded,float step){
    if(!(step>0))return;
    for(int i=0;i<3;i++)if(bug_left[i]>0.f){
        float old=bug_left[i],rate=rise_wire_speed(grounded,wirefall_slots&(1u<<i));
        bug_left[i]=old-step*rate;
        if(bug_left[i]<=0.f){
            bug_left[i]=0.f;
            wirefall_slots&=~(1u<<i);
            wrist_recharged(i);
        }else if(ig_wrist.inbound[i]>0.f){
            /* Stay on the current path across a change of recovery speed. */
            ig_wrist.inbound[i]*=bug_left[i]/old;
        }else if(bug_left[i]<=60.f*rate){
            ig_wrist.inbound[i]=bug_left[i]/rate;
            TRACE("[ig] wrist start slot=%d ticks100=%u",i,(unsigned)(100.f*ig_wrist.inbound[i]));
        }
    }
}
static bool roll_id(unsigned id){return id==5||(id>=233&&id<=235)||id==238||(id>=2945&&id<=2948);}
static float elapsed,previous;
static bool kin_target(Word a,float *x,float *y,float *z);
static bool throw_aim(Word a,float *x,float *y,float *z);
static bool camera_ray(Word a,float reach,bool airborne,uint16_t *heading,float *x,float *y,float *z);
static bool play(Word a,unsigned id,unsigned entry,unsigned blend,bool command);
static void finish(Word a,unsigned g,unsigned n);
static void clear(Word a);
static bool passive(Word a);
static void advance(Word a,float dt);
#include "kin_data.h"
static void stair_restore(Word a);
static bool stair_context(Word a);
static void stair_lift(Word a);
#include "flight.inc"
static void ig_pad_throw(Word a,unsigned req);
#include "kinsect.inc"
static void glaive_contact_view(Word a,unsigned req);
#include "w13_sound.inc"
#include "wrist.inc"
#include "w13_pad.inc"
#include "combat.inc"
#include "w13_guard.inc"
#include "w13_recoil.inc"
#include "mark.inc"
#include "controls.inc"
static bool stride_join(Word a,float f,float end);
static unsigned stride_mid(Word a);
static bool slide_floor_move(unsigned id);
static bool downhill_enter(Word a,unsigned src,float frame,float previous_speed);
static bool downhill_priority(Word a,float frame,unsigned key);
static bool downhill_jump(Word a);
static void downhill_step(Word a,float frame,float end,float dt);
#include "field.inc"
#include "w13_dive.inc"
#include "w13_lights.inc"
/* Use W13's motion keys and the shared GU camera solve. */
static const float *hm_hang_point(Word a){
    return igv_hang(a);
}
#define HM_VIEW_TAG "[ig]"
#define HM_VIEW_LOCKED(a) ig_locked(a)
#define travelling field_id
#include "../rise_hammer/hammer_view.inc"
#undef travelling
#undef HM_VIEW_LOCKED
#undef HM_VIEW_TAG
#include "ig_contact_lens.h"
#include "../rise_common/contact_lens.h"
static unsigned contact_sent[2];
static void glaive_contact_view(Word a,unsigned req){
    if(!area_paused&&req<ARRAY_SIZE(ig_feedback)&&ig_feedback[req])
        rise_contact_lens(a,req,contact_sent,ig_pulses+ig_feedback[req]-1);
}
#include "w13_step.inc"
#include "actions.inc"
#include "w13_stride.inc"
#include "w13_slope.inc"
#include "w13_climb.inc"
#include "w13_hints.inc"
#include "w13_hit_exit.inc"
#include "update.inc"

EXPORT unsigned init(void){
    base=forge_mem_getMainTextAddr();
    if(!base||!install_hud())return 0;
    Word vt=base+VT;
    static const Word offsets[]={0x320,0x2f8,0x318,0xc4,0x31c,0x33c,0x368,0x5b0,0x94,0x748,0x22c};
    static const Word originals[]={0x2b8178,0x2ab670,0x2cbfcc,0x2a1d8c,0x2e5810,0x2c8110,0x2e846c,0x2697c8,0x6bbd8,0x11d3304,0x11cbd88};
    static const void *const callbacks[]={tick,allow,evade,bind,walk,ledge,floor_check,wet_roll,struck,deliver_color,ig_input};
    static Patch table[ARRAY_SIZE(offsets)];
    if(U(vt,0x324)!=base+0x11cca24||U(vt,0x4e8)!=base+0x11d2dfc||
       U(vt,0x744)!=base+0x11d2bec||U(vt,0x748)!=base+0x11d3304||U(vt,0x750)!=base+0x11d3340||
       !morph_weapon_entry(0x2864c4,0xe30123c4,0xe7900002)||
       !morph_weapon_entry(0x2d1dbc,0xe92d47f0,0xed2d8b0a)||
       !morph_weapon_entry(0x3078b8,0xe92d4bf0,0xe28db018)||
       U(base,0x29bd80)!=0xeb016ce7||
       !morph_weapon_entry(0x2f7124,0xe92d41f0,0xe1a05000)||
       !morph_weapon_entry(0x17cf40,0xe92d4ff0,0xe28db01c)||
       !morph_weapon_entry(0x16b15c,0xe92d4ff0,0xe24dd00c)||
       !morph_weapon_entry(0x482924,0xe30115bc,0xe19010b1)||
       U(base,0x48292c)!=0xe3510001||U(base,0x482930)!=0x0a000002||
       U(base,0x17623f8+0x48)!=base+0x45884)return 0;
    for(unsigned i=0;i<ARRAY_SIZE(offsets);i++)if(U(vt,offsets[i])!=base+originals[i])return 0;
    for(unsigned i=0;i<ARRAY_SIZE(offsets);i++){
        table[i]=forge_patch_create((void*)(vt+offsets[i]),&callbacks[i],4,0);
        if(table[i].address)forge_patch_enable(&table[i]);
        if(U(vt,offsets[i])!=(Word)callbacks[i]){
            for(unsigned j=0;j<=i;j++)if(table[j].address)forge_patch_disable(&table[j]);
            return 0;
        }
    }
    forge_hook_create((void*)(base+0x3078b8),(void*)place,(void**)&original_place);
    if(!original_place)return 0;
    forge_hook_create((void*)(base+0x482924),(void*)kin_motion,(void**)&stock_insect_step);
    if(!stock_insect_step)return 0;
    forge_hook_create((void*)(base+0x16b15c),(void*)collision,(void**)&native_collision);
    forge_hook_create((void*)(base+0x17cf40),(void*)glaive_body,(void**)&next_body);
    forge_hook_create((void*)(base+0x2f7124),(void*)dance_mount,(void**)&next_mount);
    if(!next_mount||!next_body||!native_collision||!install_hammer_view()||!igv_install()||!stride_install()||!install_ig_guard())return 0;
    install_quest_arts();
    if(!arts_ready)return 0;
    install_menu();install_status();
    forge_log(1,"[ig] Sunbreak Insect Glaive initialized");
    return installed;
}
EXPORT void hm_update(void){silk_frame.actor=insect.actor=0;world_update();if(!owner||!hud_visible)silk_owner=wing.actor=0;}
EXPORT void render(void){forge_onImGuiFreeRender();}
EXPORT void hm_editor(Word opening){
    // The subpanel may reopen while Relink's main menu stays open.
    if(opening&&!draft.commit)draft.opened=failed=false;
    forge_onImGuiRender();
}
