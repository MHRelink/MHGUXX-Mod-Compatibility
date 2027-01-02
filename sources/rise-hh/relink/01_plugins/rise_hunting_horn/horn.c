/* MHGU 1.4.0. Local Guild-slot W12. Guest routines live only inside
 * the Relink native module. All offsets below are relative to .text. */
#include <stdint.h>
#include <stdbool.h>
/* Freestanding ARM GCC may lower aggregate clears to memset. */
void *memset(void *dst,int value,__SIZE_TYPE__ n){
    volatile unsigned char *p=dst;
    while(n--)*p++=(unsigned char)value;
    return dst;
}
typedef uint32_t Word;
#include "forge.h"
#define U(a,o) FIELD(Word,a,o)
#define H(a,o) FIELD(uint16_t,a,o)
#define B(a,o) FIELD(uint8_t,a,o)
#define F(a,o) FIELD(float,a,o)
enum {VT=0x174fb80,R=0x200,ZL=0x400,ZR=0x800,X=0x1000,A=0x2000,ROLL=0x4000,Y=0x8000};
struct Strike {uint16_t start,length,power,ko,exhaust,gain,stop,element,status,part,group,radius,attr,wear,sharp;};
struct Emitter {unsigned index;float life,pos[3];};
struct Command {uint16_t to,key,begin,end,pre,entry,blend,skill,select,turn,limit,horn,common;};
struct Event {uint16_t frame,shell;};
struct RunGate {uint16_t src,target,first,last,entry,blend;};
struct RunStart {uint16_t mid,last,entry,blend;};
struct Move {
    uint16_t id,clip,note,first,count,target,end,entry,blend,buff,armor,bugs,cool,escape,wash,cost,half;
    float inv,rate;
    uint16_t hits[4];
    struct Event events[4];
};
#include "motion.h"
#include "moves.h"
#include "hh_gate_frames.h"
#include "score.h"
#include "songs.h"
#include "../rise_shared_wire/wire_rules.h"
#ifdef HH_TRACE
#define TRACE(...) forge_log(1,__VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif
static Word base,owner,bank;
/* Identity at compatible() time. Same-length W12 motions are not
   interchangeable, and GU may repoint one cell during a reload. */
static Word mounted[sizeof slots/sizeof *slots];
/* Populated by the same world pass that accepts compatible(). Keep the
   identity of the resources, not another reference to their contents. */
static struct {Word equipment,hts,model;} verified;
/* +2772c4 selects roster[stage->local] via +3f8398. Keep the row
   observed on the successful world pass. Hot input, rendering and
   contact callbacks must not resolve a stale manager or a new index. */
static struct {Word stage,mode,roster,index,row,profile,slot,area;} context;
static unsigned active,node,group,action,action_area;
static Word active_high,active_anim,active_serial;
static bool draw_attack;
static bool hud_visible,quest_ended,result_pending,area_paused;
static bool swap_pending;
static unsigned swap_area;
static struct Score score;
static unsigned tones[3],songs[3];
static float bug_left[3],bug_max[3],shock_time,infernal;
static Word call(Word off,Word a,Word b,Word c,Word d){
    return ((Call)(uintptr_t)(base+off))(a,b,c,d);
}
static Word pad(void){
    Word p=U(base,0x2126888);
    return p&&U(p,0x6b60)<9?p+U(p,0x6b60)*0xb50:0;
}
static const struct Move *move(unsigned id){
    return moves+(id<sizeof lookup/sizeof *lookup?lookup[id]:0);
}
static bool drawn(Word a){return (B(a,0x2749)&1)!=0;}
static bool result_motion(Word a){
    if(H(a,0x2506)!=512)return false;
    unsigned n=H(a,0x250a);
    return n==2||n==5;
}
static unsigned hunter_index(Word stage,Word roster){
    return stage&&roster?U(stage,0x30):4;
}
static bool current_hunter(Word a){
    /* +2772c4 calls +3f8398 and returns the indexed hunter. Read that
       row directly without a nested GU call during a motion callback. */
    Word roster=U(base,0x1885b58);
    unsigned index=hunter_index(U(base,0x188ca48),roster);
    return index<4&&U(roster,0x1c+4*index)==a;
}
/* GU +27c708 selectors 1b..1d read the three halfwords in the
   equipped W12 record. A reused record must not retain the old score. */
static bool matching_tones(Word eq){
    return eq&&H(eq,0x356)==tones[0]&&H(eq,0x358)==tones[1]&&H(eq,0x35a)==tones[2];
}
static bool binding_changed(Word a){
    if(!verified.equipment)return false;
    if(!a||a!=owner||U(a,0)!=base+VT||U(a,0x13c8)||(int16_t)H(a,0x13d6)<=0||
       U(a,0x13c4)!=verified.equipment||B(verified.equipment,0x4d4)!=12||
       B(verified.equipment,0x4d9)||!matching_tones(verified.equipment)||U(a,0x319c)!=verified.hts)return true;
    Word anim=U(a,0xf18);
    return !anim||U(anim,0x64)!=bank||H(bank,6)!=BANK_COUNT||
           U(verified.hts,0x64)!=verified.model||U(verified.hts,0x54)!=HTS_LEN;
}
static bool transferring(Word a){
    if(B(a,0x1054)==0xff)return true;
    if(H(a,0x2506)==1){
        unsigned n=H(a,0x250a);
        if(n==112||n==113)return true;
    }
    if(U(a,0xc)&0x800u)return false;
    Word stage=U(base,0x188ca48);
    return stage&&B(stage,0x4a)!=0xff;
}
static bool context_changed(void){
    if(!verified.equipment)return false;
    Word stage=U(base,0x188ca48),roster=U(base,0x1885b58),profile=U(base,0x188c76c);
    return !stage||stage!=context.stage||!roster||roster!=context.roster||
           !profile||profile!=context.profile||U(profile,64)!=context.slot||
           U(stage,0x1c)!=context.mode||U(stage,0x30)!=context.index||
           U(roster,0x1c+4*context.index)!=context.row||
           !owner||B(owner,0x1054)!=context.area;
}
/* An input, contact or model callback can precede world_update. Keep
   the cached pause until that update has retired the outgoing work. */
static bool action_locked(Word a){
    if(quest_ended||result_pending||!a)return true;
    /* raw_select may replace the terminal motion before world_update.
       A stale owner may already have left the local slot. A transient
       equipment loss on the current hunter still counts as the result. */
    if(result_motion(a)){
        if(a==owner&&current_hunter(a))result_pending=true;
        return true;
    }
    return area_paused||context_changed()||transferring(a)||binding_changed(a);
}
static bool clip_ready(Word a,unsigned clip){
    if(!a||a!=owner||clip>=sizeof slots/sizeof *slots)return false;
#ifdef HH_SYNTHETIC_ACTOR
    /* Isolated input replays have no mounted W12 resource. World
       fixtures and the actual Runtime always check the live table. */
    if(!verified.equipment)return true;
#endif
    Word live=U(a,0xf18);
    if(!live||!bank||U(live,0x64)!=bank||H(bank,6)!=BANK_COUNT)return false;
    Word row=U(bank,8+4*slots[clip]);
    return row&&row==mounted[clip]&&!(row&3u)&&U(row,8)==lengths[clip];
}
static bool owns_pose(Word a){
    return active&&H(a,0x2506)==group&&H(a,0x250a)==action&&H(a,0x4b4)==0x500+active;
}
/* A new animation player can reuse the exact bank, row and motion.
   It does not inherit an outgoing attack or its guard interval. */
static void bind_action(Word a,unsigned id,unsigned cell){
    active=cell;node=id;active_anim=U(a,0xf18);
    ++active_serial;
}
static bool bound(Word a){
    if(!owns_pose(a)||U(a,0xf18)!=active_anim)return false;
    const struct Move *m=move(node);
    if(!m->id||!clip_ready(a,m->clip))return false;
    unsigned slot=slots[m->clip];
    if(slot<256)return slot==active;
#ifdef HH_SYNTHETIC_ACTOR
    if(!verified.equipment)return slot==active;
#endif
    return active_high&&active>=252&&active<=254&&
           U(bank,8+slot*4)==active_high&&U(bank,8+active*4)==active_high;
}
/* A borrowed rate or recovery bit may belong to GU group 2 instead
   of a private 16/0. Save the exact binding when we write it. */
struct MotionStamp {uint16_t group,action,slot;uint8_t area;};
static struct MotionStamp motion_stamp(Word a){
    return (struct MotionStamp){H(a,0x2506),H(a,0x250a),H(a,0x4b4),B(a,0x1054)};
}
static bool same_motion(Word a,struct MotionStamp stamp){
    return stamp.area!=0xff&&B(a,0x1054)==stamp.area&&H(a,0x2506)==stamp.group&&
           H(a,0x250a)==stamp.action&&H(a,0x4b4)==stamp.slot;
}
/* During a short loss of the record, the previous record pointer is
   comparison-only. Never inspect it or infer ownership from a slot ID. */
static bool local_body(Word a){
    return a&&a==owner&&verified.equipment&&U(a,0)==base+VT&&
           !U(a,0x13c8)&&U(a,0x319c)==verified.hts;
}
static bool lost_equipment(Word a){
    return local_body(a)&&!U(a,0x13c4);
}
static float delta(Word a){
    float dt=F(a,0x1c);
    return dt>0.f&&dt<=6.f?dt:0.f;
}
#include "labels.inc"
#include "options.inc"
#include "style.inc"
#include "hud.inc"
static unsigned shoulder(void){
    Word opts=U(base,0x1897f78);
    return split_keys||(opts&&B(opts,0x446e))?ZR:R;
}
static bool blocked(void){
    return action_locked(owner)||forge_graphics_isMenuOpen()||menu_open();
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
static unsigned resting(Word a);
static bool free_ground(Word a);
static void loop_grip(Word a,unsigned mid,float frame);
static void clear(Word a);
static Word raw_select(Word a,unsigned g,unsigned n,unsigned p);
static bool wall_charging(Word a);
static void finish(Word a,unsigned g,unsigned n);
static void finish_to(Word a,unsigned g,unsigned n,const struct PaceRoute *route);
static Word contact_pass(Word mgr,Word a);
#include "gates.h"
#include "passive.inc"
#include "grip.inc"
#include "lights.inc"
#include "audio.inc"
#include "view.inc"
#include "pad.inc"
#include "combat.inc"
#include "damage.inc"
#include "infernal.inc"
#include "performance.inc"
static bool awaiting_shelf(Word a,const struct Move *m,float f);
#include "controls.inc"
#include "stamina.inc"
#include "pace.inc"
#include "extension.inc"
#include "escape.inc"
static void lower_step(Word a);
static void raise_step(Word a);
static bool try_step(Word a,unsigned src,float frame);
#include "air.inc"
#include "field.inc"
#include "wall.inc"
#include "field_step.inc"
#include "stairs.inc"
#include "thread.inc"
#include "play.inc"
#include "defense.inc"
#include "world.inc"

EXPORT unsigned init(void){
    base=forge_mem_getMainTextAddr();
    if(!base||!install_hud())return 0;
    static const Word off[]={0x320,0x2f8,0x318,0xc4,0x31c,0x94,0x368,0x33c,0x5b0,0x7c0};
    static const Word original[]={0x2b8178,0x2ab670,0x2cbfcc,0x2a1d8c,0x2e5810,0x11cac78,0x2e846c,0x2c8110,0x11cb08c,0x11ca6e0};
    static const void *const callbacks[]={tick,allow,evade,bind,walk,struck,floor_check,ledge,wet_roll,gait_bonus};
    _Static_assert(ARRAY_SIZE(off)==ARRAY_SIZE(original)&&ARRAY_SIZE(off)==ARRAY_SIZE(callbacks),"W12 table size");
    static Patch table[ARRAY_SIZE(off)];
    Word vt=base+VT;
    if(U(vt,0x324)!=base+0x11c307c||U(vt,0x15c)!=base+0x27c708)return 0;
    if(U(base,0x2e5b8c)!=0xe59017c0||U(base,0x2e5b94)!=0xe12fff31||
       !morph_weapon_entry(0x11ca6e0,0xe92d4010,0xe1a04000))return 0;
    for(unsigned i=0;i<ARRAY_SIZE(off);i++)if(U(vt,off[i])!=base+original[i])return 0;
    for(unsigned i=0;i<ARRAY_SIZE(off);i++){
        table[i]=forge_patch_create((void*)(vt+off[i]),&callbacks[i],4,0);
        if(table[i].address)forge_patch_enable(&table[i]);
        if(U(vt,off[i])!=(Word)callbacks[i]){
            for(unsigned j=0;j<=i;j++)if(table[j].address)forge_patch_disable(&table[j]);
            return 0;
        }
    }
    if(!morph_weapon_entry(0x3078b8,0xe92d4bf0,0xe28db018)||
       !morph_weapon_entry(0x16b15c,0xe92d4ff0,0xe24dd00c)||
       !morph_weapon_entry(0x178030,0xe92d4ff0,0xe24dd004)||
       !morph_weapon_entry(0x17885c,0xe92d41f0,0xed2d8b02)||
       !morph_weapon_entry(0x0e23c8,0xe92d4ff0,0xe24dd004))return 0;
    forge_hook_create((void*)(base+0x3078b8),(void*)place,(void**)&original_place);
    forge_hook_create((void*)(base+0x16b15c),(void*)collision,(void**)&native_collision);
    forge_hook_create((void*)(base+0x178030),(void*)melee,(void**)&native_melee);
    forge_hook_create((void*)(base+0x17885c),(void*)affinity,(void**)&native_affinity);
    forge_hook_create((void*)(base+0x0e23c8),(void*)calculate_raw,(void**)&normal_raw);
    if(!original_place||!native_collision||!native_melee||!native_affinity||!normal_raw||!install_damage()||
       !install_extension()||!install_thread()||!install_view()||!install_pace()||!install_terrain())return 0;
    install_quest_arts();
    if(!arts_ready)return 0;
    install_menu();
    if(!installed||!install_status())return 0;
    forge_log(1,"[hh] W12 initialized");
    return 1;
}
EXPORT void hh_update(void){insect.actor=0;world_update();}
EXPORT void render(void){forge_onImGuiFreeRender();}
EXPORT void hh_editor(Word opening){
    /* Closing only this panel can leave the main Relink UI open.
     * Discard uncommitted edits at a new panel, never an accepted save. */
    if(opening&&!draft.commit)draft.opened=failed=false;
    forge_onImGuiRender();
}
