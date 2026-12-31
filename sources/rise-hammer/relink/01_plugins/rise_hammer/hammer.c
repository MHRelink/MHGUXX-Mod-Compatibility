#include <stdint.h>
#include <stdbool.h>
typedef uint32_t Word;
typedef struct { uint16_t major,minor,patch; char name[64]; } PluginInitParam;
#include "forge.h"
struct Hit {unsigned start,length,power,ko,exhaust,stop,element,status,part,stopType,attr,shape,work,carry;};
struct Gate {unsigned to,cmd,start,end,pre,entry,blend,raw,angle,when;};
struct Move {unsigned clip,end,entry,stop,blend,flags,turn,late;float inv;struct Hit hits[6];struct Gate edges[10];};
struct ShellData {unsigned start,length,power,ko,exhaust,element,status,part,radius;};
#include "clips.h"
enum { HM_IGNORE_KAN=4, HM_SUPER_ARMOR=8 };
#define U(a,o) FIELD(Word,a,o)
#define H(a,o) FIELD(uint16_t,a,o)
#define B(a,o) FIELD(uint8_t,a,o)
#define F(a,o) FIELD(float,a,o)
enum { VT=0x174ac20, R=0x200,ZL=0x400,X=0x1000,ZR=0x800,A=0x2000,ROLL=0x4000,Y=0x8000 };
static Word base,owner,bank;
static bool strength,connected,spinInput,own_hit,carry_hit;
static unsigned active,next,buffer,node,level,turn,contact,group,action,chain;
static int roundStart,roundCount;
static float charge,focus,previousSpin;
static uint16_t rollTarget,rollOrigin;
static bool aimed;
static struct { bool active; uint16_t target; } follow_turn;
static Word call(Word off,Word a,Word b,Word c,Word d){
    return ((Call)(uintptr_t)(base+off))(a,b,c,d);
}
static Word pad(void){
    Word p=U(base,0x2126888);
    return p&&U(p,0x6b60)<9?p+U(p,0x6b60)*0xb50:0;
}
/* Only the current owner may use this snapshot. A rejected mount has
   no owner. Every accepted mount repopulates all rows before use. */
static Word mounted[sizeof lengths/sizeof *lengths];
static bool matches(Word p){
    if(!p||H(p,6)!=BANK_COUNT)return false;
    for(unsigned i=0;i<sizeof lengths/sizeof *lengths;i++){
        Word ptr=U(p,8+slots[i]*4);
        if(!ptr||U(ptr,8)!=lengths[i])return false;
        mounted[i]=ptr;
    }
    return true;
}
static const struct Move *move(unsigned id){return &moves[index_of[id]];}
static bool has_shapes(Word a){
    Word res=U(a,0x319c),d=res?U(res,0x64):0;
    return d&&U(res,0x54)==HTS_LEN&&U(d,0)==0x535448&&U(d,8)==HTS_COUNT&&
           /* The unchanged native sphere in slot 14 backs only the
              secondary collision. Refuse a foreign shape. */
           U(d,128)==1&&U(d,132)==864+HTS_SHIFT&&U(d,864+HTS_SHIFT)==255&&!U(d,868+HTS_SHIFT)&&
           F(d,876+HTS_SHIFT)==100.f&&F(d,888+HTS_SHIFT)==50.f&&
           U(d,144)==1&&U(d,148)==960+HTS_SHIFT&&U(d,152)==1&&U(d,156)==1008+HTS_SHIFT&&
           U(d,16+(HTS_COUNT-1)*8)==1&&U(d,20+(HTS_COUNT-1)*8)==HTS_LEN-48;
}
/* The native motion identifier stores just eight bits. As on CB,
   recycle only empty slots and retain two preceding poses for blends. */
static Word proxy_bank,proxy_links[3],active_motion;
static const unsigned aliases[3]={8,10,5};
static unsigned alias_cursor;
/* matches() accepts the initial bank. A later splice can replace one
   member in place. Resolve only the requested clip through the live
   hunter and never read a previously retained header directly. */
static Word motion_source(Word a,unsigned clip){
    Word file=a&&a==owner?U(a,0xf18):0;
    if(!file||!bank||U(file,0x64)!=bank||H(bank,6)!=BANK_COUNT)return 0;
    Word p=U(bank,8+slots[clip]*4);
    return p&&p==mounted[clip]&&U(p,8)==lengths[clip]?p:0;
}
static bool same_motion(Word a,unsigned clip,unsigned cell,Word ptr){
    return ptr&&cell<256&&motion_source(a,clip)==ptr&&
           (slots[clip]==cell||(slots[clip]>=256&&U(bank,8+cell*4)==ptr));
}
static bool alias_available(unsigned idx){
    unsigned alias=aliases[idx];
    if(owner&&H(owner,0x4b4)==0x500+alias)return false;
    Word prev=U(bank,8+alias*4);
    return !prev||(proxy_bank==bank&&prev==proxy_links[idx]);
}
/* Check a sheathed request before changing GU's draw state, cancelling
   a jump or turning the hunter. Only bind_slot may reserve a proxy. */
static bool draw_available(Word a,unsigned id){
    unsigned clip=move(id)->clip;
    if(!motion_source(a,clip))return false;
    if(slots[clip]<256)return slots[clip]!=0;
    for(unsigned i=0;i<3;i++)if(alias_available(i))return true;
    return false;
}
static unsigned bind_slot(unsigned slot,Word p){
    if(!p)return 0;
    if(slot<256)return slot;
    if(proxy_bank!=bank){
        proxy_bank=bank;
        alias_cursor=0;
        for(unsigned n=0;n<3;n++)proxy_links[n]=0;
    }
    for(unsigned tries=0;tries<3;tries++){
        unsigned idx=alias_cursor;
        alias_cursor=(idx+1)%3;
        if(!alias_available(idx))continue;
        unsigned alias=aliases[idx];
        U(bank,8+alias*4)=proxy_links[idx]=p;
        return alias;
    }
    return 0;
}
static bool showing_move(Word a){
    return active&&a&&a==owner&&H(a,0x4b4)==0x500+active&&
           same_motion(a,move(node)->clip,active,active_motion);
}
static bool bound(Word a){
    return a&&active&&H(a,0x2506)==group&&H(a,0x250a)==action&&showing_move(a);
}

static unsigned resting(Word a){
    if(B(a,0x2505)||H(a,0x2506)!=1)return 0;
    unsigned id=H(a,0x250a);
    if(id>3)return 0;
    for(unsigned i=0;i<4;i++)if(H(a,0x4b4)==0x500+slots[i])return motion_source(a,i)?i+1:0;
    return 0;
}
static bool drawn(Word a);
#define HM_W02_STYLE_NOTICE 1
#include "options.inc"
#undef HM_W02_STYLE_NOTICE
#include "style.inc"
static float bug_left[3],bug_max[3],burst_left;
static bool hud_visible,quest_ended;
static bool local_hammer(Word a){
    return a&&U(a,0)==base+VT&&!U(a,0x13c8);
}
static bool hammer_kind(Word record){return record&&B(record,1236)==2;}
static bool alive(Word a){return (int16_t)H(a,0x13d6)>0;}
/* Results can be visible only to a callback before GU restores idle.
   Latch the local W02 signal here. Actor cleanup stays in OnUpdate.
   512:0 and 512:1 are recoverable returns to camp. */
static void remember_local_result(Word a){
    if(quest_ended||H(a,0x2506)!=512)return;
    unsigned n=H(a,0x250a);
    if(n==2||n==5)quest_ended=true;
}
/* During a GU transfer the outgoing hunter can still report the old
   area and an idle action. Match the stage guard in cb_recovery.inc.
   The stage byte alone is also set on live hunters. */
static bool transfer_locked(Word a){
    if(B(a,0x1054)==0xff)return true;
    if(U(a,0xc)&0x800u)return false;
    Word stage=U(base,0x188ca48);
    return stage&&B(stage,0x4a)!=0xff;
}
static bool hunt_stage(Word stage){
    /* GU's short mode predicate also covers the tick between a
       quest ending and OnUpdate detaching the previous local owner. */
    return stage&&call(0x3f8634,stage,0,0,0)==1;
}
/* GU 2772c4 reads stage+30 without a null or range check. The four
   hunter slots counted by 2773cc end at roster+28. The next word at
   +2c has its own accessor and must never be used as a hunter. */
static Word hunt_member(Word stage){
    Word roster=U(base,0x1885b58);
    if(!stage||!roster||U(stage,0x30)>=4u)return 0;
    return call(0x2772c4,roster,0,0,0);
}
static Word roster_player(void){
    Word stage=U(base,0x188ca48);
    return hunt_stage(stage)?hunt_member(stage):0;
}
static bool local_action_locked(Word a){
    remember_local_result(a);
    /* A vtable callback can precede the update that unmounts a dead
       actor or a replaced resource. Inspect the current references only. */
    Word record=U(a,0x13c4);
    if(quest_ended||!alive(a)||!hammer_kind(record)||B(record,1241)||
       !profile_current()||transfer_locked(a))return true;
    Word res=U(a,0xf18);
    return !res||!bank||U(res,0x64)!=bank||H(bank,6)!=BANK_COUNT;
}
static bool action_locked(Word a){
    /* GU can deliver a final callback for an outgoing hunter. Check
       the current slot before reading the retired actor or its result. */
    return !a||a!=owner||roster_player()!=a||!local_hammer(a)||local_action_locked(a);
}
#define HM_HAMMER_ICON 1
#include "hammer_hud.inc"
#undef HM_HAMMER_ICON
#include "wire.inc"
static bool drawn(Word a){return (B(a,0x2749)&1)&&owned_mode(a);}
static bool native_drawn_idle(Word a){
    return H(a,0x2506)==1&&!H(a,0x250a)&&H(a,0x4b4)==0x501&&drawn(a);
}
#include "grip.inc"
#include "hammer_resources.inc"
#include "sound.inc"
#include "hammer_fx.inc"
#include "draw_skill.inc"
#include "pad.inc"
#define HM_VIEW_LOCKED(a) action_locked(a)
#include "hammer_view.inc"
#undef HM_VIEW_LOCKED
#include "hammer_contact_view.inc"
#include "mechanics.inc"
static bool skill(Word a,Word id){return call(0x2864c4,a,id,0,0)==1;}
#include "airborne.inc"
#include "gu_costs.inc"
static void init_charge(Word a){
    charge=0;level=0;chain=0;
    /* Preserve the configured Rise Focus Lv3 reduction. W02 1175634
       checks all four positive sources before GU Distraction (153). */
    focus=(skill(a,0x98)||skill(a,0x10a)||skill(a,0x11c)||skill(a,0x125))?1.f/.85f:
        skill(a,0x99)?.83f:1.f;
}
static void set_level(unsigned lv){
    level=lv;
    charge=lv==2?(brave()?COURAGE_MAX:LEVEL3):lv==1?LEVEL2:0;
}
static void add_charge(Word a,float step,bool releasing){
    if(level==2)return;
    charge+=step*focus;
    /* Switch addChargeTime at 54c9758 changes 0 straight to 2 for
       charge type 2. A seed of exactly 120 still needs one update. */
    unsigned lv=brave()&&node!=4334&&node!=4338?(charge>COURAGE_MAX?2:0):charge>LEVEL3?2:charge>LEVEL2?1:0;
    if(lv>level){
        level=lv;
        fx_light(a,fx_tint()+1,false);
        /* Steam at 32800, 117 at 119.038 -> 108 full. There is only
           the release trigger e17 when both events share this tick. */
        if(!brave()||!releasing)charge_sound(a,level);
        forge_log(1,"[hammer] charge level=%u count100=%u focus1000=%u",lv+1,(unsigned)(charge*100+.5f),(unsigned)(focus*1000+.5f));
    }
}
static uint16_t intent(Word a,bool relative){
    uint16_t yaw=H(a,0xfec);
    if(H(a,0x1410)<50)return yaw;
    if(relative&&U(a,0x2540)==1)return yaw+H(a,0x140c)-0x4000;
    Word before=U(a,0x14a0);
    call(0x27f678,a,0,0,0);
    uint16_t dst=H(a,0x14a0);
    U(a,0x14a0)=before;
    return dst;
}
static bool back(int angle){return angle>=24576||angle<=-24576;}
static void face(Word a,uint16_t yaw){H(a,0xfec)=H(a,0x14a0)=yaw;}
static void steer(Word a,uint16_t dst,int limit){
    int diff=(int16_t)(dst-H(a,0xfec));
    face(a,H(a,0xfec)+(diff>limit?limit:diff< -limit?-limit:diff));
}
static bool gait(unsigned id){return id==843||id==1928||id==1931||id==1934||id==1935||id==1936;}
static unsigned first_step(Word a){
    int d=(int16_t)(intent(a,false)-H(a,0xfec));
    /* Stick 18 is the wrapped 320..40 degree sector. Stick 17 is 40..180. */
    if(d>=-7281&&d<=7281)return 1931;
    return d>0||d==-32768?1935:1934;
}
/* Free walking uses current camera-relative input, including during the
   split-root starts and U-turn. Never replay their absolute yaw over it. */
/* The active gait follows live input. Once a swing starts, finish only
   the angle selected by its command, even if the stick returns to centre. */
static int yaw_step(float dt,unsigned id){
    /* Spin makes contact at F9. Other moving swings start at F12 or later. */
    float speed=id==4080?3641.f:2731.f;
    return dt>0?(int)(speed*(dt>1.f?1.f:dt)+.5f):0;
}
static void walk_heading(Word a,float dt){
    if(dt>0&&H(a,0x1410)>=50)steer(a,intent(a,false),yaw_step(dt,0));
}
/* Split-root charge and roll exits must follow live input as well.
   Keep the attack turns, slide rates and actual roll direction separate. */
static bool mobile_charge(unsigned id){
    return id==4293||id==4290||id==4294||id==4300||id==4305||id==4308||
           id==4092||id==4093||id==4094||id==4447||id==4448||id==4449;
}
static bool roll_exit(unsigned id){return id==338||id==340;}
/* The GU root solver suppresses the first samples of evasion and gait.
   Release its hold only for a clip bound to the current Guild hammer.
   GU solves each stride in the heading chosen by the action handler. */
struct RootCursor {Word row;float time;Word key,reserved;};
struct RootValue {float v[4];};
typedef struct RootValue (__attribute__((pcs("aapcs-vfp"))) *SampleRoot)(struct RootCursor*,float);
static SampleRoot sample_root;
static Call native_root;
static struct {bool pending;float frame;const float *tail;} stride;
#include "roll_distance.inc"
static void restore_stride(Word a){
    stride.pending=false;
    Word row=U(a,0x590);
    if(!sample_root||!row||B(row,0)!=3||B(row,1)!=4||!U(row,0xc))return;
    float f=F(a,0x514);
    if(!(f>=stride.frame-.01f&&f<=stride.frame+.01f))return;
    struct RootCursor cursor={row,0.f,U(row,0xc),0};
    struct RootValue p=sample_root(&cursor,stride.tail?f:f-1.f);
    F(a,0x560)=p.v[0]-(stride.tail?stride.tail[0]:0.f);
    F(a,0x564)=p.v[1];
    F(a,0x568)=p.v[2]-(stride.tail?stride.tail[1]:0.f);
}
static unsigned pace_current(Word a);
static void pace_root(Word a);
static Word terrain_pose(Call next,unsigned side,Word a,Word b,Word c,Word d);
static Word root_step(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&!active)pace_root(a);
    if(!a||a!=owner||!active||!owned_mode(a)||!bound(a))return native_root(a,b,c,d);
    bool unlock=(stride.pending||F(a,0x500)<3.f)&&(U(a,0x4bc)&1);
    if(stride.pending)restore_stride(a);
    extend_roll(a);
    if(!unlock)return native_root(a,b,c,d);
    unsigned area=B(a,0x1054),source=node;
    struct FloorSite site=floor_site(a,U(base,0x21270e0));
    U(a,0x4bc)&=~1u;
    Word result=native_root(a,b,c,d);
    /* Restore just the bit borrowed from this motion. A downstream
       handler can switch the actor's gear or action during integration. */
    if(source==node&&floor_owner(a,area,&site)&&bound(a))U(a,0x4bc)|=1u;
    return result;
}
static void install_root(void){
    Word site=base+0x954a68;
    if(U(base,0x951a24)==0xeb000c0f&&
       ((U(site,0)==0xe92d4ff0&&U(site,4)==0xe24dd004)||
        (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))
        forge_hook_create((void*)site,(void*)root_step,(void**)&native_root);
    if(native_root&&U(base,0xafe6d4)==0xe92d47f0&&U(base,0xafe6d8)==0xed2d8b02)
        sample_root=(SampleRoot)(uintptr_t)(base+0xafe6d4);
    if(!sample_root)forge_log(2,"[hammer] stock stride on clip changes");
}
#include "ankle_pose.inc"
enum { LEAD_SOLO=1, LEAD_SWAP=2 };
struct FaceLead {unsigned key,source;float age;unsigned allowed,open,shoulder;};
static struct FaceLead face_lead;
static Word roll_store;
static void end_attack(Word a){
    roll_store=0;
    reset_redirect();
    release_view();
    face_lead.key=0;
    if(same_primary(a))B(a,0x3025)=0;
    own_hit=carry_hit=false;
    sweep.test_recoil=false;
    wire_buffer=0;
    end_extra();
    countered=false;
    next=0;buffer=0;connected=false;
}
/* PlayMotion's last argument alone is reset by the GU attack carrier.
   CB's Morphing Advance also sets the player's persistent multiplier.
   Release only the rate still owned by this spin, even on interruption. */
static void release_spin_rate(Word a){
    if(!active||!adjusted_rate(node))return;
    float rate=rate_for(node);
    if(F(a,0x50c)==rate)F(a,0x50c)=1.f;
    if(F(a,0x14b0)==rate)F(a,0x14b0)=1.f;
}
static Word dive_guard;
/* A just-retired charge still shows its old 16:7 carrier at F0/F1.
   Do not interpret that frame as a fresh GU draw-charge request. */
static unsigned retired_cell;
static bool retired_attack(Word a){
    if(!retired_cell)return false;
    if(H(a,0x2506)==16&&H(a,0x250a)==action&&H(a,0x4b4)==0x500+retired_cell)return true;
    retired_cell=0;
    return false;
}
static void end_dive(Word a){
    if(dive_guard&&dive_guard==a){
        if(a==owner&&bound(a)&&F(a,0x2b40)<=2.f)F(a,0x2b40)=0.f;
        dive_guard=0;
    }
}
static void clear(Word a){
    if(active&&a&&a==owner&&group==16&&H(a,0x2506)==16&&H(a,0x250a)==action&&
       H(a,0x4b4)==0x500+active&&!showing_move(a))retired_cell=active;
    end_dive(a);
    release_recovery(a);
    draw_actor=0;
    wirefall_start=false;
    if(climb.actor==a){climb_restore(a);climb.actor=0;}
    release_spin_rate(a);
    reset_slide();
    end_attack(a);
    ground_reset(a,false);
    stop_sound(a);
    stride.pending=false;
    follow_turn.active=false;
    active=0;charge=0;level=0;chain=0;
}
/* Both GU's carrier request and its final pose selector can dispatch
   callbacks. A surviving scene pointer or the same MOT bank alone
   does not entitle this request to the actor returned by the chain. */
struct MotionPass {
    struct FloorSite site;
    Word roster,sizes,area,serial;
};
static struct MotionPass motion_pass(Word a){
    return (struct MotionPass){floor_site(a,U(base,0x21270e0)),U(base,0x1885b58),
                               U(a,0x319c),B(a,0x1054),defense_source.serial};
}
static bool same_pass(Word a,const struct MotionPass *p){
    return p->serial==defense_source.serial&&p->roster==U(base,0x1885b58)&&
           floor_owner(a,p->area,&p->site)&&p->sizes==U(a,0x319c);
}
static bool motion_returned(Word a,const struct MotionPass *p){
    if(same_pass(a,p))return true;
    /* Only forget our own pending pose. clear() also writes the
       hunter, which is no longer ours. A nested successful bind wins. */
    if(a==owner&&p->serial==defense_source.serial){
        active=0;stride.pending=false;follow_turn.active=false;
        face_lead.key=wire_buffer=roll_store=buffer=0;
        charge=0;level=0;chain=0;
    }
    return false;
}
static void finish(Word a,unsigned g,unsigned n){
    struct MotionPass pass=motion_pass(a);
    clear(a);
    call(0x11765e0,a,g,n,0);
    /* Bind idle or sheathe on this tick. Waiting a tick keeps the old
       pose while GU has already moved the weapon onto the back. */
    if(g==1&&(n==0||n==2||n==3)&&same_pass(a,&pass)&&!B(a,5)&&H(a,0x2506)==1&&H(a,0x250a)==n)
        call(0x2cbfcc,a,0,0,0);
}
static unsigned rollId,rollBlend,rollSlot;
static uint16_t rollYaw;
static Word evade(Word,Word,Word,Word);
/* A command entering on this tick shows start+1. MotionEnd inherits the
   remainder of the old motion and shows start first (116 -> 117, 141 -> 142). */
static unsigned draw_charge_motion(Word a);
static void slide_entry(Word a,unsigned prev,unsigned id);
static void transition(Word a,unsigned id,float start,unsigned blend,bool command){
    float first=start+(command?(id==4339?spin_start_rate:terrain_node[index_of[id]]?rate_for(id):1.f):0.f);
    unsigned prev=node;
    Word held_store=prev==236&&roll_exit(id)&&bound(a)?roll_store:0;
    if(climb.actor==a&&!(prev==816&&id==817)&&!(prev==4316&&id==4317)){
        climb_restore(a);
        climb.actor=0;
    }
    bool prebound=rollId==id;
    bool airborne=air.flying&&B(a,0x2505)==2;
    float vx=F(a,0x1010),vy=F(a,0x1014),vz=F(a,0x1018);
    const struct Move *m=move(id);
    Word ptr=motion_source(a,m->clip);
    unsigned slot=prebound&&id==5?rollSlot:bind_slot(slots[m->clip],ptr);
    if(!slot||!ptr){clear(a);return;}
    struct MotionPass pass=motion_pass(a);
    release_recovery(a);
    release_spin_rate(a);
    /* 110 work 2 and 111 work 1 survive a motion cut. Rebinding the
       111 loop is not a state exit. Never re-arm or reset target history. */
    unsigned old_mid=motid[move(prev)->clip],mid=motid[m->clip];
    bool through=same_primary(a)&&B(a,0x3025)&&
        ((carry_hit&&((prev==4080&&id==4081)||(prev==4081&&id==4082)))||
         (prev==4081&&id==4081)||
         (carry_hit&&((old_mid==128&&id==4054)||((old_mid==129||old_mid==130)&&(mid==130||mid==131)))));
    if(through){
        wire_buffer=0;
        U(a,0x3050)&=~0x100u;
        buffer=0;connected=false;
    }else{
        if(!own_hit&&bound_work(a,a+0x3020,B(a,0x1054),U(a,0x319c)))B(a,0x3025)=0;
        end_attack(a);
    }
    /* Always use a hammer carrier when leaving a roll. Prevent GU from
       consuming the next follow-up as a second independent B or X. */
    if(gait(id)&&(H(a,0x2506)==1||H(a,0x2506)==16)){
        uint16_t yaw=H(a,0xfec);
        active=0;
        call(0x11765e0,a,2,0,0);
        if(!motion_returned(a,&pass))return;
        if(H(a,0x2506)!=2||H(a,0x250a)){clear(a);return;}
        if(!B(a,5)){
            call(0x2e5810,a,0,0,0);
            if(!motion_returned(a,&pass))return;
        }
        if(H(a,0x2506)!=2||H(a,0x250a)){clear(a);return;}
        face(a,yaw);
    }
    bool common_roll=id==5&&H(a,0x2506)==1&&(H(a,0x250a)==6||H(a,0x250a)==7);
    if(!common_roll&&((id>4000&&id!=4269)||(id>=2982&&id<=2992)||travelling(id)||terrain_node[index_of[id]])&&H(a,0x2506)!=16){
        active=0;
        call(0x11765e0,a,16,id==4027?1:id==4029?0:7,0);
        if(!motion_returned(a,&pass))return;
        if(H(a,0x2506)!=16){clear(a);return;}
    }
    if(H(a,0x2506)==16){
        unsigned n=H(a,0x250a);
        bool needs_charge=id==4059||id==4131||(m->flags&2)||id==4094||id==4093||id==4092||id==4100;
        if(needs_charge&&n!=7&&n!=17){
            call(0x11765e0,a,16,7,0);
            if(!motion_returned(a,&pass))return;
        }
        if(m->hits[0].power&&(n==7||n==17)){
            call(0x11765e0,a,16,9,0);
            if(!motion_returned(a,&pass))return;
        }
        if(H(a,0x2506)!=16){clear(a);return;}
    }
    /* A carrier change above can run other motion callbacks. Recheck
       both endpoints before submitting the final request to GU. */
    if(!same_motion(a,m->clip,slot,ptr)){clear(a);return;}
    if(!prebound){
        if(H(a,0x1410)>=50&&(id==4157||id==4142||id==4073||id==4154||id==4063))
            steer(a,intent(a,false),8192);
        if(H(a,0x1410)>=50&&(id==4136||id==4162||id==4175||id==4179||id==4180))
            face(a,intent(a,false));
        PlayMotion fn=(PlayMotion)(uintptr_t)U(U(a,0),0xc4);
        fn(a,0,5000+slot,blend?0x81:0,blend>2?blend-2.f:0.f,first,rate_for(id));
        if(!motion_returned(a,&pass))return;
    }
    group=H(a,0x2506);action=H(a,0x250a);
    face_lead.key=0;
    advance_draw(a,id);
    retired_cell=0;
    active=slot;active_motion=ptr;node=id;aimed=false;follow_turn.active=false;
    if(!bound(a)){clear(a);return;}
    bind_defense(a);
    roll_store=held_store;
    bind_recovery(a,id);
    pad_delivered=false;
    if(!through)camera_delivered=camera_row=0;
    if(id==4226)pad_feedback(a,0);
    begin_extension(a,id,command,start);
    if(pioneer(id)||id==497)call(0x2a645c,a,0,0,0);
    if(adjusted_rate(id))F(a,0x50c)=F(a,0x14b0)=rate_for(id);
    /* Starting 16:9 from a sheathed wire is a GU attack change. Preserve
       the aerial impulse through that change, as AccelPreviousSet requires. */
    if(airborne){
        if(B(a,0x2505)!=2||F(a,0x1014)!=vy||F(a,0x1024)!=air.applied)
            forge_log(1,"[hammer] retain flight node=%u mode=%u vy100=%d->%d g100=%d->%d",id,B(a,0x2505),
                (int)(F(a,0x1014)*100),(int)(vy*100),(int)(F(a,0x1024)*100),(int)(air.applied*100));
        B(a,0x2505)=2;B(a,0x2ed3)=1;
        F(a,0x1010)=vx;F(a,0x1014)=vy;F(a,0x1018)=vz;F(a,0x1024)=air.applied;
    }
    slide_entry(a,prev,id);
    if(id==4420)impulse(a,H(a,0xfec),jump4420[0],jump4420[1],jump4420[2]);
    wirefall_start=id==1118||id==1125;
    stride.frame=first;
    /* A command shows entry+1. For a timed blend before MotionEnd the
       next clip starts at its own first sample, with no tail to carry. */
    stride.tail=command?0:tail_stride[move(prev)->clip];
    stride.pending=sample_root&&(command||F(a,0x1c)>0.f)&&
        (command||!move(prev)->stop||move(prev)->stop==lengths[move(prev)->clip]-1);
    next=id==4081?turn:0;
    buff_armed=false;
    if(id==4333)launch_guard=0.f;
    if(crater_air(id))impulse(a,H(a,0xfec),crater_jump[1],crater_jump[2],crater_jump[3]);
    if(id==4307||id==4304){strength=true;chain=0;set_level(0);}
    if(id==4299){strength=false;chain=0;set_level(2);}
    if(id==4309||id==4310){
        chain=id-4308;
        charge=brave_start[chain];
        level=0;
    }
    if(id==4080){turn=0;spinInput=false;}
    if(id==4081||id==4082)previousSpin=-1;
    if(id==4475){roundStart=-1;roundCount=0;fx_stop_aura();}
    if(m->inv>0)hammer_evasion(a,id,prebound,m->inv);
    /* A landing starts at entry + speed. Play any sound keys at entry,
       even when the rendered first sample has advanced past frame 0. */
    float sound_start=touchdown[index_of[prev]].target&&
        (touchdown[index_of[prev]].target==id||(prev==4337&&id>=4213&&id<=4215)||(prev==4419&&id>=4468&&id<=4470))
        ?touchdown[index_of[prev]].entry:start;
    hfx.last=start-1.f;hfx.pending=0;
    begin_view(a,motid[m->clip],sound_start);
    begin_sound(a,motid[m->clip],sound_start);
    motion_sound(a,motid[m->clip],first);
    on_entry_sound(a,prev,id);
    fx_release(a,prev,id);
    forge_log(1,"[hammer] node=%u slot=%u start=%u charge_milli=%u strength=%u level=%u inv100=%u courage=%u chain=%u",id,slot,(unsigned)start,(unsigned)(charge*1000.f+.5f),strength,level+1,(unsigned)(100*F(a,0x2b40)+.5f),brave(),chain);
}
static __attribute__((noinline,used)) void play(Word a,unsigned id,float start,unsigned blend){
    transition(a,id,start,blend,true);
}
/* GU may change the actor or retire the target inside its selector.
   Do not draw before both the carrier and the actual pose are ours. */
static bool draw_bound(Word a,unsigned id){
    if(!bound(a)||node!=id)return false;
    if(!(B(a,0x2749)&1))call(0x2a2560,a,1,0,0);
    return bound(a)&&node==id;
}
static void redirect_to_backstep(Word a,Word source,unsigned request){
    unsigned origin=node,frame=(unsigned)(F(a,0x500)*100.f+.5f);
    float before[3]={bug_left[0],bug_left[1],bug_left[2]};
    /* Reuse the real backward Swap Evade. This is an automatic transition
       from collision F0, without advance()'s input gate or stamina debit. */
    transition(a,2984,0.f,10,false);
    if(!bound(a)||node!=2984)return;
    if(!(B(a,0x2749)&1))call(0x2a2560,a,1,0,0);
    redirect_grip(a);
    B(a,0x31e0)=0;
    hm_redirect.automatic=hm_redirect.confirm=hm_redirect.align=true;
    snd.swap_wait=0.f;
    unsigned slot=refund_redirection_bug(bug_left,bug_max,3);
    emit(a,HM_AIKI);
    emit(a,HM_REFUND+variant(HM_REFUND_COUNT));
    fx_redirect(a);
    forge_log(1,"[hammer] redirection from=%u f100=%u source=%x request=%u page=%u hp=%u slot=%u before100=%u max100=%u left100=%u",
        origin,frame,source,request,page,H(a,0x13d6),slot,
        slot<3?(unsigned)(before[slot]*100.f+.5f):0,slot<3?(unsigned)(bug_max[slot]*100.f+.5f):0,
        slot<3?(unsigned)(bug_left[slot]*100.f+.5f):0);
}
static void release(Word a,bool alt,unsigned raw,unsigned blend){
    bool moving=H(a,0x1410)>=50;
    bool early=raw==4301;
    unsigned lv=raw==293?0:level;
    /* Resolve the release sample before the locomotion cut. In particular
       a reversal on 4290 skips the pivot, so there is no later yaw update. */
    if(moving&&(mobile_charge(node)||node==4286||node==4291||node==4309||node==4310))
        face(a,intent(a,false));
    unsigned id=brave()?brave_route[lv==2][chain][moving]:lv==0?(strength?(moving?4154:4151):(moving?4063:4060)):
        lv==1?(strength?(moving?4142:4139):(moving?4073:4070)):
        strength?(moving?4157:4146):
        moving?(alt?4475:early?4084:4080):early?4079:4078;
    play(a,id,0,blend);
    /* Steam emits the slam cue for 325 and normal 110. Neither 326
       nor spinning charge 195 issued that gameplay event. */
    if(bound(a)&&node==id&&id!=4475&&id!=4084)stage_sound(a,strength,lv,true);
    set_level(0);chain=0;
}
static void hit(Word a,const struct Move *m,float f){
    if((next||carry_hit)&&connected_primary(a)){
        connected=true;
        queue_extra(a,f);
    }
    float timeline=f+(node==4081?32*turn:0);
    while(next<sizeof m->hits/sizeof *m->hits){
        const struct Hit *h=&m->hits[next];
        if(!h->power||timeline<h->start)break;
        next++;
        float left=h->start+h->length-timeline;
        if(left<=0)continue;
        if(!register_strike(a,0,h->power>=100?9:6,h->attr)){
            own_hit=carry_hit=sweep.test_recoil=false;
            continue;
        }
        contact=H(a,0x3054);
        own_hit=true;
        bind_contact_view(next);
        classify_jump(a);
        begin_sweep(a);
        fx_strike(a,h->power,f,left);
        carry_hit=h->carry;
        U(a,0x30a8)=h->shape;
        H(a,0x3058)=h->power;
        B(a,0x3076)=h->ko;
        B(a,0x3079)=h->exhaust;
        F(a,0x30b4)*=.01f*(U(a,0x3068)&0x2f0u?h->element:h->status);
        F(a,0x30b8)*=.01f*h->part;
        B(a,0x308c)=h->stop>1?h->stop:0;
        F(a,0x307c)=0;
        /* The GU work timer consumes one update at registration before
           the displayed sample. Keep the full RCOL duration, including
           Big Bang's last legal sample (70,71,72). */
        float tick=F(a,0x1c);
        /* GU 169220: a work with bit 0x200 ages in motion frames.
           Its registration update must use that same unit. */
        if(adjusted_rate(node)){
            float rate=rate_for(node);
            if(U(a,0x3050)&0x200)tick*=rate;
            else left/=rate;
        }
        F(a,0x3080)=left+(tick>0.f&&tick<=6.f?tick:0.f);
        B(a,0x3025)=1;
        forge_log(1,"[hammer] hit=%u mv=%u ko=%u id=%u frame100=%u left100=%u",next,h->power,h->ko,contact,(unsigned)(timeline*100+.5f),(unsigned)(left*100+.5f));
    }
    /* Moving L_Weapon_00 capsules projected onto GU's hand skeleton. */
    if(next&&same_primary(a)&&B(a,0x3025)&&m->hits[next-1].shape==SHAPE155){
        unsigned frame=f>0.f?(unsigned)f:0;
        if(node==4339&&frame>=28&&frame<=35)U(a,0x30a8)=SHAPE163+frame-28;
        else if(crater_air(node)&&frame>=2&&frame<=65)U(a,0x30a8)=SHAPE178+frame-2;
        else if(node==4420&&frame>=8&&frame<=19)U(a,0x30a8)=SHAPE190+frame-8;
        else if(node>=4468&&node<=4470&&frame>=6&&frame<=19)U(a,0x30a8)=SHAPE192+frame-6;
        else if(node>=4213&&node<=4215&&frame<=25)U(a,0x30a8)=SHAPE155+frame;
    }
}
#include "silk.inc"
/* SA's four-tick reverse chord. Record the face edge only at a valid
   source window. Ordinary inputs never wait for a possible modifier. */
static void remember_face(Word a,unsigned source,float f,Word held,Word pressed){
    unsigned face=pressed&(X|A);
    if(!face||(held&(X|A))!=face||B(a,0x2505)||
       (held&(0x100|ZL|Y|ROLL))||!drawn(a))return;
    /* During an established ground charge X has no ordinary action.
       Keep that edge only while the same charge button stays down.
       A has an immediate charge-switch action and is never replayed. */
    unsigned shoulder=held&(R|ZR);
    if(shoulder&&(shoulder!=charge_key()||(pressed&shoulder)||face!=X||
       !source||air.flying||!(move(source)->flags&3)||F(a,0x13e0)<=0.f))return;
    /* A later second face may complete a swap. Its own source gate and
       zero cost are independent of the selected X/A skill. */
    struct FaceLead lead={face,source,0.f,0,0,shoulder};
    for(unsigned kind=LEAD_SWAP;kind;kind>>=1){
        unsigned slot=0;
        if(kind==LEAD_SOLO){
            if(face==(X|A)||!enough(face==X?silk_x:silk_a?BURST:CRATER))continue;
            slot=face==X?(silk_x==SWAY?1:2):(silk_a?3:4);
        }
        const struct WireGate *g=&wires[index_of[source]][slot];
        if(!g->valid||f+g->pre<g->start||(g->end&&f>=g->end+1))continue;
        lead.allowed|=kind;
        if(f>=g->start)lead.open|=kind;
    }
    if(lead.allowed)face_lead=lead;
}
static __attribute__((noinline,noclone)) bool linked_wire(Word a,float f,Word held,Word pressed,float dt){
    if(face_lead.key){
        unsigned key=face_lead.key,source=face_lead.source;
        face_lead.age+=dt;
        unsigned face=held&(X|A);
        /* A second face must be a fresh edge. Preserve the first edge's
           clock and never degrade a dropped swap to a single skill. */
        if((face&key)!=key||((face^key)&~pressed)||(held&(0x100|Y|ROLL))||
           (held&(R|ZR))!=face_lead.shoulder||
           (face_lead.shoulder&&((pressed&face_lead.shoulder)||face_lead.shoulder!=charge_key()||
                                  air.flying||F(a,0x13e0)<=0.f))||
           (pressed&key)||face_lead.age>4.01f||B(a,0x2505)||
           (source?source!=node:next||own_hit||countered||B(a,0x3025)))face_lead.key=0;
        else{
            face_lead.key=face;
            if(held&ZL){
                face_lead.key=0;
                if((pressed&ZL)&&(face_lead.allowed&(face==(X|A)?LEAD_SWAP:LEAD_SOLO))){
                    if(wire_input(a,source,source?f:0,held,face)!=0)return true;
                    if(wire_buffer)buffer=0;
                    return false;
                }
            }
        }
    }
    remember_face(a,node,f,held,pressed);
    /* A rejected clip ends this input tick as well. Never run the old
       roll, release or charge gates again after a failed transition. */
    return wire_input(a,node,f,held,pressed)!=0;
}

#include "field.inc"
#include "ledge.inc"
#include "slope.inc"
#include "climb.inc"
static void begin_roll(Word a,const struct Gate *g){
    int diff=(int16_t)(rollTarget-rollOrigin);
    bool retain=g->raw==4269;
    unsigned savedChain=chain,savedLevel=level;
    float savedCharge=charge;
    rollId=retain?4269:g->raw==236?236:back(diff)?239:diff>=8192?234:diff<=-8192?235:236;
    rollYaw=retain||g->raw==236?rollTarget:H(a,0xfec);
    rollBlend=g->blend;
    struct MotionPass pass=motion_pass(a);
    finish(a,1,6);
    if(same_pass(a,&pass)&&H(a,0x2506)==1&&H(a,0x250a)==6&&!B(a,5)){
        if(retain){chain=savedChain;level=savedLevel;charge=savedCharge;}
        evade(a,0,0,0);
        if(retain&&(!bound(a)||node!=4269)){chain=0;set_level(0);}
    }else rollId=0;
}
static bool stick(Word a,unsigned cmd){
    bool moving=H(a,0x1410)>=50;
    if(cmd==3||cmd==6)return moving;
    if(cmd==4||cmd==49)return !moving;
    if(!moving)return false;
    int diff=(int16_t)(intent(a,false)-H(a,0xfec));
    return cmd==15?back(diff):!back(diff);
}
#include "follow.inc"
/* An early hold is distinct from the ten-tick tap buffer. It must
   survive to the actual exit, with no intervening command or menu.
   The only permitted handoff is MOT10 -> MOT14/15 on roll F35. */
static bool held_sheathe(Word a,const struct Move *m,float f,Word held,Word pressed,Word key){
    unsigned cut=node==236?50:roll_exit(node)?16:
        (node==234||node==235||node==239)?m->stop:0;
    if(!cut||((held|pressed)&(X|A|ROLL|key|ZL|0x100))){
        roll_store=0;
        return false;
    }
    Word physical=held&(Y|(split_keys?R:0));
    roll_store=(roll_store|pressed)&physical;
    return roll_store&&!buffer&&!wire_buffer&&F(a,0x500)<cut&&f>=cut;
}
static int gate(Word a,const struct Gate *g,unsigned j,float f,Word held,Word pressed,Word key){
    if(!follow_allowed(g))return false;
    /* Damage may be consumed after the action handler has shown its
       last legal frame. Accept that pending result on the next tick. */
    if(g->cmd==11){
        if(!countered||f<g->start)return false;
        play(a,g->to,g->entry,g->blend);
        return true;
    }
    /* The walking exit shows F1 on roll F35. Keep the F44 X/A
       deadline (exit F10), including taps before its own pre-window. */
    if(roll_exit(node)&&(g->cmd==1||g->cmd==2))f+=6;
    if(node==236&&g->to==340){
        /* A stick edge must not erase an accepted tap by entering the
           walking exit. Stay on the original clock until F44 / F45 /
           F50. On this roll only swap and X have a wire pre-window. */
        if((buffer&HM_GATES)||(wire_buffer&&(wire_buffer==1||enough(silk_x)))||
           (repeat_roll(f,50,held,pressed,key)&&F(a,0x13e0)>=150.f))return false;
    }
    if(f+follow_pre(g)<g->start||(g->end&&f>=g->end+1))return false;
    if(g->cmd==41){
        /* The armed walking drop also has a ZL+B escape. 570 permits
           ten ticks of buffering, 569 has none. Roll jumps lack this
           edge. 76 -> 78 retains forward when the lever is neutral. */
        if(!air.flying||!enough(FALL))return false;
        if(rise_recovery_edge(held,pressed,ZL|ROLL))buffer|=1u<<j;
        if(!(buffer&(1u<<j))||f<g->start)return false;
        uint16_t yaw=intent(a,false);
        if(!field_stage(a,g->to,g->entry,g->blend,true))return false;
        field.pulling=field.holding=false;field.airborne=true;
        recovery.remaining=0.f;
        face(a,yaw);node_impulse(a,g->to);stamina_cost(a);spend(FALL);
        forge_log(1,"[hammer] fall recovery f100=%u yaw=%u",(unsigned)(100*f+.5f),yaw);
        return true;
    }
    if(g->cmd==174){
        bool queued=(buffer&HM_CHARGE)&&(node<4000||g->to==4309||g->to==4310);
        float stamina=F(a,0x13e0);
        /* A released tap gets one attempt when the window opens.
           Holding the shoulder still requests charge on later ticks. */
        if(stamina<=0.f){
            if(queued&&f>=g->start)buffer&=~HM_CHARGE;
            return false;
        }
        if((node>=4000&&!air.flying&&(buffer&HM_GATES)&&stamina>=150)||
           (!(held&key)&&!queued))return false;
    }
    else if(g->cmd==12){
        int leave=leave_slope(a);
        if(leave<=0)return leave;
    }
    else if(g->cmd==8){if(!connected)return false;}
    else if(g->cmd==9){if((held&key)&&F(a,0x13e0)>0)return false;}
    else if(g->cmd==10){if(!stick(a,g->raw))return false;}
    else{
        unsigned mask=follow_mask(g->cmd);
        /* CommandFsm 143 is AtkNeutralX. Latch direction when the input
           enters its own pre-window, not on the later execution frame. */
        if((pressed&mask)&&!(g->cmd==143&&H(a,0x1410)>=50)){
            buffer|=1u<<j;
            if(mask==ROLL){
                rollOrigin=H(a,0xfec);
                rollTarget=intent(a,true);
            }
        }
        if(!(buffer&(1u<<j))||(g->cmd==5&&!(held&key)))return false;
    }
    if(f<g->start)return false;
    unsigned id=g->to;
    if(g->angle&&id!=1&&H(a,0x1410)>=50)
        steer(a,intent(a,false),(int)((g->angle*65536u+180u)/360u));
    if(g->cmd==12)play(a,H(a,0x1410)>=50?4416:4415,g->entry,g->blend);
    else if(id==2)finish(a,1,0);
    else if(armed_fall(node)&&(id==4322||id==4053))fall_attack(a,id==4322,g->blend);
    else if(id==1){
        if(g->raw==2981)return advance(a,rollTarget,g->blend);
        if(F(a,0x13e0)<150)return false;
        begin_roll(a,g);
    }else if(id==4)finish(a,1,g->raw==246?3:2);
    else if(id==5&&g->raw==4268)slide_attack(a,g->blend);
    else if(id==5&&(g->raw==4326||g->raw==4344))air_release(a,g->raw,g->blend);
    else if(id==5&&(node==4334||node==4338))release_wire(a,g->blend);
    else if(id==5)release(a,alt_spin,g->raw,g->blend);
    else{
        bool begin_charge=false;
        if(g->raw==506&&node==504){
            id=brave()?4133:strength?4151:4060;
            set_level(0);chain=0;
        }else if(g->raw==4107)id=strength?4108:4105;
        else if(g->raw==4116)id=H(a,0x1410)>=50?4115:4120;
        else if(g->raw==4127)id=strength?4128:4125;
        else if(id==4481||id==4478){
            int count=(f>=58)+(f>=98)+(f>=126);
            /* 0x423f484. The two-count case is different from the
               audiovisual stage change at 0x4dda9e0. */
            unsigned carried=count==3?(roundStart==0?2:roundStart==1):count==2&&roundStart!=2;
            strength=true;
            init_charge(a);
            if(roundStart>=0){
                if(id==4478){chain=carried;set_level(2);}
                else set_level(carried);
            }
        }else if(id==99){
            id=strength?4298:courage?4303:4306;
            init_charge(a);
        }else if(g->raw==4279){
            /* No charge gain during 10 -> 301 / 303 / 302. */
            if(H(a,0x1410)>=50)id=stick(a,15)?4447:4448;
        }else if(g->cmd==174){
            begin_charge=true;
            if(id==4094&&H(a,0x1410)>=50)id=stick(a,15)?4092:4093;
        }else if(id==340&&stick(a,15))id=338;
        else if(id==1931)id=first_step(a);
        int slope=(id==4093||id==4448||g->raw==344)?start_slope(a):0;
        if(slope<0)return GROUND_LOST;
        if(begin_charge){
            init_charge(a);
            if(id==4462||id==4463)set_level(2);
        }
        if(slope){
            play(a,g->raw==344?4409:4411,0,10);
        }else{
            bool combo=g->cmd==8&&(buffer&HM_NEXT_A);
            play(a,id,g->entry,g->blend);
            if(combo&&bound(a)&&node==id&&move(id)->edges[0].cmd==1)buffer=1;
        }
    }
    return true;
}
static void settle_heading(Word a,unsigned source,uint16_t origin,float dt){
    if(!bound(a)||air.flying||B(a,0x2505)||node==236||node==234||node==235||
       node==239||node==4269||travelling(node))return;
    uint16_t target=H(a,0xfec);
    int delta=(int16_t)(target-origin),limit=yaw_step(dt,node);
    if(delta>=-limit&&delta<=limit)return;
    /* One budget for the old motion's steering and the incoming gate.
       A walk or run reads the lever again instead of chasing a stale aim. */
    if(source!=node&&!gait(node)&&!roll_exit(node)&&!mobile_charge(node)){
        follow_turn.target=target;
        follow_turn.active=true;
    }
    face(a,origin+(delta<0?-limit:limit));
}
static void attack(Word a,float f,Word held,Word pressed,unsigned key,float dt,bool *lost){
    const struct Move *m=move(node);
    if(recoil_contact(a)){
        play(a,504,0,0);
        return;
    }
    /* Keep the authored late roll correction, spread over moving ticks. */
    if(m->late&&!aimed&&dt>0&&f>=(node==239?49:34)){
        int limit=(int)((m->late*65536u+180u)/360u);
        int diff=(int16_t)(intent(a,false)-H(a,0xfec));
        follow_turn.target=H(a,0xfec)+(diff>limit?limit:diff< -limit?-limit:diff);
        follow_turn.active=true;
        aimed=true;
    }
    bool turning=follow_turn.active;
    if(turning){
        steer(a,follow_turn.target,yaw_step(dt,node));
        if(H(a,0xfec)==follow_turn.target)follow_turn.active=false;
    }
    if(hm_redirect.confirm&&f>=1.f){
        hm_redirect.confirm=false;
        if(B(a,0x1054)==hm_redirect.area&&!menu_open()&&!forge_graphics_isMenuOpen())emit(a,HM_CONFIRM);
    }
    view_keys_until(f);
    fx_frame(a,f,dt);
    motion_sound(a,motid[m->clip],f);
    hit(a,m,f);
    tick_extra(a,dt);
    if((m->flags&2)&&dt>0)charge_cost(a);
    /* Steam 60 Hz adds 1.00000202656f to its float timer. Preserve the
       strict comparison and the distinct carry case (70 + 50 == 120). */
    if(m->flags&1)add_charge(a,dt>.999f&&dt<1.001f?1.00000202656f:dt,
            node!=4309&&node!=4310&&(!(held&key)||F(a,0x13e0)<=0));
    slide_step(a,f,dt);
    if(silk_step(a,f,held,key,dt))return;
    if(held_sheathe(a,m,f,held,pressed,key))pressed|=Y;
    if(replace_roll_wire(a,f,held,pressed,key))wire_buffer=0;
    if(linked_wire(a,f,held,pressed,dt))return;
    if(held&ZL)pressed&=~(A|X);
    reserve_follow(a,m,f,held,pressed,key);
    if(rejected_roll(a,m,f,pressed))pressed&=~ROLL;
    if(node==4475){
        int count=(f>=58)+(f>=98)+(f>=126);
        if(!(held&key))roundStart=-1;
        else if(roundStart<0)roundStart=count;
        /* 4dda9e0 starts an alternate aura on a count change only.
           4a0aad4 releases it with the charge button. These cues
           use the relative count, not the carried level at 423f484. */
        if(roundStart<0)fx_stop_aura();
        else if(count!=roundCount||hfx.aura){
            int gain=count-roundStart;
            unsigned tier=gain==3?2:gain==2?1:0;
            if(count!=roundCount)stage_sound(a,true,tier,false);
            if(hfx.palette)fx_charge_tick(a,true,tier,dt);
        }
        roundCount=count;
    }
    /* Select the backstep before steering changes the 135 degree test. */
    bool pivot=node==4290&&stick(a,15);
    if((mobile_charge(node)&&!pivot)||roll_exit(node)||
       (!turning&&m->end==4286&&!m->hits[0].power&&(held&key)&&
        (motid[m->clip]==305||motid[m->clip]==313||motid[m->clip]==116)))
        walk_heading(a,dt);
    else if(!turning&&H(a,0x1410)>=50&&m->turn&&!gait(node)&&!pivot&&dt>0){
        if(m->turn==1&&!stick(a,15))steer(a,intent(a,false),(int)(dt*938.7347f+.5f));
        /* AngleSpeed.SlowL = .025 radians per step on Hammer slides. */
        else if(m->turn==5)steer(a,intent(a,false),(int)(dt*260.75946f+.5f));
        else if(node==4080||node==4081)steer(a,intent(a,false),(int)(dt*91.0222f+.5f));
    }
#ifdef HM_TRACE_CLOCKS
    unsigned gate_source=node;
#endif
    for(unsigned j=0;j<sizeof m->edges/sizeof *m->edges&&m->edges[j].to;j++){
        if(m->edges[j].cmd==10&&(node==4093||node==4448)&&f>=40&&!(held&key))continue;
        /* Defer stop/restart until after buttons (including Y on 843). */
        if(gait(node)&&m->edges[j].cmd==10&&m->edges[j].to!=1936)continue;
        /* In the charge loop and brake, the stick gate precedes A.
           Don't discard a same-tick charge switch at that boundary. */
        if(m->edges[j].cmd==10&&((node>=4000&&!air.flying&&(buffer&HM_GATES))||
           ((node==4290||node==4291)&&(pressed&A))))continue;
        struct FaceLead lead=face_lead;
        const struct Gate *edge=&m->edges[j];
        int accepted=gate(a,edge,j,f,held,pressed,key);
        if(accepted<0){*lost=true;return;}
        if(!accepted)continue;
        /* Accept late ZL over the first few frames of an ordinary ground
           swing only if the original wire window was already open. Keep
           the initial input age. Never replace a hit or charge payment. */
        if(lead.key&&lead.source&&lead.open&&(edge->cmd==1||edge->cmd==2)&&
           (lead.key&follow_mask(edge->cmd))&&bound(a)&&!air.flying&&
           !edge->entry&&move(node)->hits[0].power&&!next&&!own_hit){
            lead.source=0;
            lead.allowed=lead.open;
            face_lead=lead;
        }
        if(bound(a)&&(node==1936||node==4293||node==4294||roll_exit(node)||
           node==4092||node==4093||node==4447||node==4448))walk_heading(a,dt);
#ifdef HM_TRACE_CLOCKS
        unsigned dest=bound(a)?node:(H(a,0x2506)==1&&(H(a,0x250a)==2||H(a,0x250a)==3)?4:0);
        forge_log(1,"[hammer] follow=%u raw=%u to=%u f100=%u book=%u gate=%u cmd=%u",
                  gate_source,edge->raw,dest,(unsigned)(f*100+.5f),page,j,edge->cmd);
#endif
        return;
    }
    /* A forward roll can stay in MOT10 or exit to MOT14/15 on F35.
       Queue one fresh B from F40, commit at F50 (exit F16). */
    bool directional=node==234||node==235||node==239;
    if(directional&&f+10>=m->stop){
        if((held&(key|ZL|0x100))||(pressed&ROLL))buffer=0;
        else if(pressed&Y)buffer=HM_STORE;
        else if(pressed&(X|A))buffer=pressed&A?HM_NEXT_A:HM_NEXT_X;
        if(f>=m->stop&&(buffer&HM_STORE)){
            finish(a,1,H(a,0x1410)>=50?3:2);return;
        }
        if(f>=m->stop&&(buffer&(HM_NEXT_X|HM_NEXT_A))){
            play(a,buffer&HM_NEXT_A?(water?4225:4029):4027,0,10);return;
        }
    }
    if(node==236||roll_exit(node)||directional){
        /* Side/back rolls return to idle at their own F44/F83 cut.
           Keep the last ten frames, never shorten that recovery. */
        float total=f+(roll_exit(node)?34.f:0.f);
        float commit=directional?m->stop:50.f;
        /* Attack and sheathe replace B on a new press. A continuing
           hold has no new command, unlike charge or a modifier. */
        if(repeat_roll(total,commit,held,pressed,key))buffer|=HM_REPEAT;
        else buffer&=~HM_REPEAT;
        if(total>=commit&&(buffer&HM_REPEAT)){
            buffer&=~HM_REPEAT;
            if(F(a,0x13e0)>=150){
                rollOrigin=H(a,0xfec);
                rollTarget=intent(a,true);
                begin_roll(a,&(struct Gate){.raw=236,.blend=10});
                return;
            }
        }
    }
    /* Keep the authored button gates ahead of early brake and restart. */
    if(gait(node)){
        if(dt<=0)return;
        if(H(a,0x1410)<50){
            /* Enter after the five long deceleration strides. */
            if(node!=1928){play(a,1928,5,6);return;}
        }else{
            if(node==1928){play(a,first_step(a),0,6);walk_heading(a,dt);return;}
            walk_heading(a,dt);
            /* MOT16 plants the feet at F9..23 even after facing is aligned. */
            if(node==1936&&f>=8){play(a,843,0,6);return;}
            if(node==843)return;
        }
    }else{
        int step=try_climb(a);
        if(step<0){*lost=true;return;}
        if(step)return;
    }
    /* Only the locomotion tail can be shortened. The roll-to-charge
       303 -> 302 cut, charge accumulation and release gates stay intact. */
    if((node==4293||node==4294)&&dt>0){
        if(H(a,0x1410)<50){play(a,4291,0,10);return;}
        /* MOT300 has a dedicated sound at F12. */
        if(node==4294&&f>=13){play(a,4290,0,6);return;}
    }
    if(node==4290||((node==4320||node==4331)&&f<=SLIDE_LAND_END)){
        int slope=start_slope(a);
        if(slope<0){*lost=true;return;}
        if(slope){play(a,node==4290?4412:4414,0,10);return;}
    }
    /* These two aerial commands precede IsGround in both ledge trees. */
    if(armed_fall(node)&&fall_land(a))return;
    if(node==4080&&f>=82&&(pressed&X))spinInput=true;
    if(node==4081||node==4082){
        if((pressed&X)&&(node==4081||f<=16))spinInput=true;
        /* The condition straddles F16. An X after it is for the
           next crossing, even while the current clip is still legal. */
        if(spinInput&&previousSpin<16&&f>=16){play(a,node==4081&&!turn?4088:4090,0,0);return;}
        previousSpin=f;
    }
    if(f<(m->stop?m->stop:lengths[m->clip]-1))return;
    if(node==4081){
        if(++turn>=2)play(a,4082,0,0);
        else transition(a,4081,0,0,false);
        return;
    }
    if(node==4286||node==4290||node==4414||node==4334||node==4338||node==4233||node==4235||node==4241)return; /* native looping LMT */
    if(air.flying&&(node==569||node==600||node==4330||node==4319||node==4341||motid[m->clip]==130||motid[m->clip]==128))return;
    if(node==4418||slide_fly(node)){
        /* Re-enter the 191 loop to give each revolution its own work. */
        float overflow=f-(lengths[m->clip]-1);
        float start=overflow/rate_for(node)*rate_for(m->end);
        transition(a,m->end,start,m->blend,false);
        if(bound(a)&&node==m->end)hit(a,move(node),start);
    }else if(node==4339||node==4337){
        /* 163 unlocks the aerial loop in its own 1.3x time base.
           Steam 50.70 + 1.235 -> 164 at (.935 / 1.3) = .72. */
        float overflow=f-(lengths[m->clip]-1);
        if(node==4339)overflow/=spin_start_rate;
        transition(a,4337,overflow,0,false);
        if(bound(a)&&node==4337)hit(a,move(4337),overflow);
    }else if(node==4115||node==4120){
        bool moving=node==4115;
        transition(a,strength?(moving?4142:4139):(moving?4073:4070),strength?14:moving?10:0,10,false);
    }else if(m->end){
        unsigned carry=m->end==4286?buffer&(HM_NEXT_A|HM_NEXT_B):0;
        transition(a,m->end,m->entry,m->blend,false);
        if(carry&&bound(a)&&node==4286){
            unsigned cmd=carry==HM_NEXT_B?24:5;
            for(unsigned j=0;j<10&&move(node)->edges[j].to;j++)
                if(move(node)->edges[j].cmd==cmd)buffer=1u<<j;
        }
    }
    else if(dt>0.f&&!air.flying&&drawn(a)&&H(a,0x1410)>=50&&
             !(pressed&(X|A|ROLL|Y|key))&&!(held&(ZL|0x100|key))&&
             (m->hits[0].power||directional||node==236||node==4043||node==4046||node==4051||
              node==4226||node==4054||motid[m->clip]==131)){
        /* Keep the outgoing pose through the walk bind, without an idle sample. */
        unsigned dest=first_step(a);
        clear(a);
        play(a,dest,0,10);
        if(!turning&&bound(a)&&node==dest)walk_heading(a,dt);
#ifdef HM_TRACE_CLOCKS
        /* Zero denotes a walk at the natural end, never an authored gate. */
        if(bound(a)&&node==dest)
            forge_log(1,"[hammer] follow=%u raw=0 to=%u f100=%u book=%u",gate_source,dest,(unsigned)(f*100+.5f),page);
#endif
    }else finish(a,1,0);
}
static bool keep_step(Word a,Word g,Word n,Word p){
#ifdef HM_TRACE_CLOCKS
    if(g==4&&n==1&&a==owner&&a)forge_log(1,"[hammer] check floor node=%u p=%u body=%u mode=%u bound=%u group=%u gap100=%d",node,p,ground_check.actor==a,B(a,0x2505),bound(a),H(a,0x2506),(int)((F(a,0x44)-F(a,0x10f0))*100.f));
 #endif
    if(g!=4||n!=1||p!=0||ground_check.actor!=a||a!=owner||!a||!bound(a)||
       B(a,0x2505)!=2||air.flying||H(a,0x2506)!=16)return false;
    /* Carry attacks and paid cast starts. A walk or charge run must
       still leave the ledge, as must a roll or a real high drop. */
    if((move(node)->flags&3)||node==4293||node==4294||node==4290||node==4324||
       (travelling(node)&&!field_cast(node)&&!field_landing(node)))return false;
    float floor=F(a,0x10f0),gap=F(a,0x44)-floor;
    if(!(gap>30.f&&gap<=120.f))return false;
    F(a,0x44)=floor;F(a,0x1014)=0.f;B(a,0x2505)=0;
    ground_check.kept=1;
    if(!ground_check.had_request)U(a,0x2500)&=~1u;
    forge_log(1,"[hammer] kept step node=%u gap100=%u f100=%u",node,
        (unsigned)(gap*100.f+.5f),(unsigned)(F(a,0x500)*100.f+.5f));
    return true;
}

static Word allow(Word a,Word g,Word n,Word p){
    if(a&&a==owner&&action_locked(a))return call(0x11765e0,a,g,n,p);
#ifdef HM_TRACE_CLOCKS
    if(a&&a==owner&&g==1&&(n==137||n==138))
        forge_log(1,"[hammer] GU step node=%u old=%u/%u want=%u p=%u live=%u ground=%u mode=%u seam=%u xyz=%d,%d,%d",
            node,H(a,0x2506),H(a,0x250a),n,p,bound(a),ground_check.actor==a,B(a,0x2505),B(a,0x2ed4),
            (int)F(a,0x40),(int)F(a,0x44),(int)F(a,0x48));
#endif
    /* GU may request 1:137/138 before +0x318 (roll) or +0x31c
       (walk) even executes. Use only a real climb request on a
       supported leaf and recheck the actual crest and height. */
    if(a&&a==owner&&g==1&&(n==137||n==138)&&p==12)
        return step_request(a)?0:call(0x11765e0,a,g,n,p);
    /* Reserve the chord before GU can draw during the native gait tick.
       The field carrier itself uses call() and does not recurse here. */
    if(a&&a==owner&&(g==16||g==32||(g==1&&n==1))&&field_owns_chord(a))return 0;
    if(a&&a==owner&&!active&&H(a,0x2506)==2&&pace_defers(a,g,n))return 0;
    if(keep_step(a,g,n,p))return 0;
    if(a&&a==owner&&g==4&&ledge_carrier(n))notice_fall(a,n);
    if(a==owner&&bound(a)&&owned_mode(a)&&(g==16||(g==1&&(n==2||n==3||n==6||n==13||n==14))))return 0;
    return call(0x11765e0,a,g,n,p);
}
static int update(Word a){
    if(a!=owner||!owned_mode(a))return false;
    Word p=pad();
    unsigned key=charge_key();
    Word held=p?U(p,0x1d0):0,pressed=p?U(p,0x1e0):0;
    if(split_keys&&(pressed&R)&&!(held&ZL))pressed|=Y;
    bool blocked=!p||(held&0x100)||forge_graphics_isMenuOpen()||menu_open();
    if(blocked){
        cancel_pending_input();
        pressed=0;
        if(!bound(a)||(!(move(node)->flags&3)&&node!=4269&&node!=4447&&node!=4448&&node!=4449))held=0;
        else held&=key;
    }
    float step=F(a,0x1c);
    if(step<0||step>6)step=0;
    if(step>.9f&&step<1.1f)step=1;
    if(bound(a)){
        /* GU advances the bound clip after this handler. Dispatch hit,
           sound and command keys for the sample about to be displayed. */
        if(travelling(node)){
            float f=F(a,0x500)+step;
#ifdef HM_TRACE_CLOCKS
            unsigned source=node;
            accepted_field_command=0;
#endif
            if(node==2980||node==2988||node==2986||node==2987)fx_frame(a,f,step);
            travel_step(a,f,held,pressed,key,step,blocked);
#ifdef HM_TRACE_CLOCKS
            if(accepted_field_command&&(!bound(a)||node!=source)){
                unsigned dest=bound(a)?node:(H(a,0x2506)==1?H(a,0x250a):0);
                forge_log(1,"[hammer] follow=%u raw=%u to=%u f100=%u book=%u",source,accepted_field_command,
                    dest,(unsigned)(f*100.f+.5f),page);
            }
#endif
        }else{
            unsigned source=node;
            uint16_t origin=H(a,0xfec);
            bool lost=false;
            attack(a,F(a,0x500)+step*rate_for(node),held,pressed,key,step,&lost);
            if(lost)return GROUND_LOST;
            settle_heading(a,source,origin,step);
        }
        return true;
    }
    if(active)clear(a);
    if(retired_attack(a)||H(a,0x2506)!=16||!p||F(a,0x500)>=2)return false;
    unsigned n=H(a,0x250a);
    if(!blocked&&(held&ZL)){
        int accepted=wire_input(a,0,0,held,pressed);
        if(accepted==WIRE_REJECTED)return false;
        if(!accepted)finish(a,1,0);
        return true;
    }
    if(n==1||n==6||n==0){
        play(a,n==6?4034:n==0?(water?4225:4029):4027,0,10);
        if(!bound(a))return false;
        if(n==6)begin_draw(a);
        else remember_face(a,0,0,held,pressed);
        return true;
    }
    if(n==7||n==17||n==28){
        if(split_keys&&!(held&ZR)){finish(a,1,2);return true;}
        unsigned id=draw_charge_motion(a);
        if(!id)return GROUND_LOST;
        init_charge(a);
        play(a,id,0,10);
        if(!bound(a))return false;
        if(n==28)begin_draw(a);
        return true;
    }
    return false;
}
static Word tick(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&action_locked(a))return call(0x2b8178,a,b,c,d);
    if(a&&a==owner&&retired_attack(a))return call(0x2b8178,a,b,c,d);
    /* The GU crouch and the running draw can route X+A+R to 16:28
       before the onUpdate check of the sheathed chord. */
    if(a==owner&&!active&&!B(a,0x2505)&&H(a,0x2506)==16&&H(a,0x250a)==28&&(!B(a,5)||F(a,0x500)<2.f)){
        Word p=pad(),held=p?U(p,0x1d0):0;
        if(!(held&(ZL|0x100))&&(held&charge_key())&&!forge_graphics_isMenuOpen()&&!menu_open()){
            unsigned id=draw_charge_motion(a);
            if(!id||!draw_available(a,id))return call(0x2b8178,a,b,c,d);
            init_charge(a);
            play(a,id,0,10);
            if(draw_bound(a,id)){begin_draw(a);return 0;}
            return call(0x2b8178,a,b,c,d);
        }
    }
    if(a==owner&&H(a,0x2506)==16){
        int handled=update(a);
        if(handled<0)return call(0x2b8178,a,b,c,d);
        if(handled)return 0;
    }
    Word result=call(0x2b8178,a,b,c,d);
    if(a==owner&&H(a,0x2506)==16&&!active&&F(a,0x500)<1.f)update(a);
    return result;
}
static bool stand_command(Word a){
    /* 232 tests Side Smash, overhead, then hold. GU may advance from
       idle to 2:0 before dispatching a same-tick stick + X/A/R. */
    Word p=pad();
    Word key=charge_key();
    if(!p||(U(p,0x1d0)&0x100)||forge_graphics_isMenuOpen()||menu_open())return false;
    Word keys=U(p,0x1e0);
    if(U(p,0x1d0)&ZL){
        int accepted=wire_input(a,0,0,U(p,0x1d0),keys);
        if(accepted)return accepted>0;
        return (keys&(X|A))!=0;
    }
    if(split_keys&&(keys&R)){finish(a,1,2);return true;}
    unsigned id=(keys&A)?(water?4225:4029):(keys&X)?4027:
        (U(p,0x1d0)&key)&&F(a,0x13e0)>0?4059:0;
    if(!id)return false;
    if(id==4059){
        int slope=H(a,0x2506)==2?start_slope(a):0;
        if(slope<0)return true; /* walk already called GU */
        init_charge(a);
        if(slope)id=4409;
    }
    play(a,id,0,10);
    if(!bound(a))return false;
    if(id!=4059)remember_face(a,0,0,U(p,0x1d0),keys);
    return true;
}
static void walk_rate(Word a){F(a,0x273c)=F(a,0x14b0)=F(a,0x50c)=1.f;}
static Word walk(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&action_locked(a))return call(0x2e5810,a,b,c,d);
    if(a&&a==owner&&pace_owner(a))return run_walk(a,b,c,d);
    if(a!=owner||!drawn(a)||H(a,0x250a))return call(0x2e5810,a,b,c,d);
    uint16_t yaw=H(a,0xfec);
    unsigned area=B(a,0x1054);
    struct FloorSite site=floor_site(a,U(base,0x21270e0));
    if(!bound(a)||!gait(node)){
        unsigned id=first_step(a);
        Word result=call(0x2e5810,a,b,c,d);
        if(!drawn_return(a,area,&site)||H(a,0x2506)!=2||H(a,0x250a)||H(a,0x4b4)!=0x504)return result;
        face(a,yaw);
        if(stand_command(a))return result;
        if(!drawn_return(a,area,&site)||H(a,0x2506)!=2||H(a,0x250a))return result;
        play(a,id,0,10);
        if(bound(a)){walk_rate(a);walk_heading(a,1.f);}
        return result;
    }
    bool walked=node!=1928&&H(a,0x1410)>=50;
    Word previous=0;
    if(walked){
        Word p=pad();
        if(p&&!(U(p,0x1d0)&(charge_key()|0x100|ZL))&&!(U(p,0x1e0)&(X|A|Y|ROLL))&&
           !menu_open()&&!forge_graphics_isMenuOpen()){
            int step=try_climb(a);
            if(step<0)return call(0x2e5810,a,b,c,d);
            if(step)return 0;
        }
        previous=call(0x2e5810,a,b,c,d);
        if(!drawn_return(a,area,&site)||!bound(a))return previous;
        face(a,yaw);
    }
    walk_rate(a);
    if(update(a)<0)return walked?previous:call(0x2e5810,a,b,c,d);
    return 0;
}
static bool binding_roll;
/* GU binds its roll inside the initializer. A different W02 can be
   live by then, even though the outer call has not returned yet. */
static struct RollRequest {
    Word actor;
    unsigned area;
    struct FloorSite site;
} roll_request;
static Word __attribute__((pcs("aapcs-vfp"))) bind(Word a,Word layer,Word motion,Word flags,float blend,float start,float rate){
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    if(!layer&&a&&a==owner&&action_locked(a))return native(a,layer,motion,flags,blend,start,rate);
    Word result;
    if(!layer&&a&&a==owner&&H(a,0x2506)==2&&run_bind(a,motion,flags,&result))return result;
    if(a==owner&&a&&!layer&&!B(a,0x2505)&&(H(a,0x2506)==1||(H(a,0x2506)==2&&motion==5001))){
        unsigned n=H(a,0x250a);
        if(binding_roll&&rollId&&(((motion==28||motion==5011)&&n==6)||
           (n==7&&motion==22&&rollId==5))){
            if(roll_request.actor!=a||!same_floor_site(a,roll_request.area,&roll_request.site)||
               (B(a,0x2749)&1)!=(rollId!=5))
                return native(a,layer,motion,flags,blend,start,rate);
            unsigned clip=move(rollId)->clip,cell=rollId==5?rollSlot:slots[clip];
            Word ptr=motion_source(a,clip);
            if(!ptr||cell>=256||U(bank,8+cell*4)!=ptr)
                return native(a,layer,motion,flags,blend,start,rate);
            binding_roll=false;
            face(a,rollYaw);
            motion=5000+cell;
            flags|=0x81;
            blend=rollBlend>2?rollBlend-2.f:0.f;
            start=1;rate=1;
        }else if(motion==5001&&n<=2&&(B(a,0x2749)&1)&&motion_source(a,0)){
#ifdef HM_TRACE_CLOCKS
            if(H(a,0x2508)==1&&H(a,0x250c)==137)
                forge_log(1,"[hammer] idle bind from GU climb mode=%u start100=%u",B(a,0x2505),(unsigned)(start*100.f));
#endif
            motion=5000+slots[0];flags|=0x81;
            if(blend<8.f)blend=8.f;
        }else if((motion==5002&&n==1)||(motion==5003&&n==2)||(motion==5009&&n==3)){
            unsigned clip=n==2&&H(a,0x1410)>=50?3:n;
            if(!motion_source(a,clip))return native(a,layer,motion,flags,blend,start,rate);
            motion=5000+slots[clip];flags|=0x81;
            if(start==0.f)start=1.f;
        }
    }
    return native(a,layer,motion,flags,blend,start,rate);
}
static void recover_idle(Word a){
    /* A get-up sometimes binds native 5001 before GU sets DRAWN. */
    if(!native_drawn_idle(a)||!motion_source(a,0))return;
    PlayMotion fn=(PlayMotion)(uintptr_t)U(U(a,0),0xc4);
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] idle late prev=%u/%u clock100=%u",H(a,0x2508),H(a,0x250c),(unsigned)(F(a,0x500)*100.f));
#endif
    fn(a,0,5001,0x81,8.f,0.f,1.f);
}
static Word evade(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||action_locked(a))return call(0x2cbfcc,a,b,c,d);
    /* GU may retire the outgoing hunter during its own initializer.
       Keep its payment and result, but adopt only the same live pose. */
    unsigned area=B(a,0x1054);
    struct FloorSite site=floor_site(a,U(base,0x21270e0));
    if(!drawn(a)){
        if(bound(a)&&node==5&&update(a))return 0;
        if(!active&&!B(a,5)&&H(a,0x2506)==1&&H(a,0x250a)==36&&!(B(a,0x2749)&1)){
            Word result=call(0x2cbfcc,a,b,c,d);
            if(floor_owner(a,area,&site))adopt_dive(a);
            return result;
        }
        /* Keep GU's 1:6 initializer, including skill-dependent cost,
           invulnerability and status changes. Substitute only MOT 28
           on a local, grounded sheathed roll, never an escape dive. */
        unsigned from=H(a,0x2508),prev=H(a,0x250c);
        unsigned n=H(a,0x250a);
        /* GU changes a crouch walk to 1:7. Its initializer pays at
           +2cfd90 and resets posture at +2cff40 before it requests
           MOT 22. Source 353/354 take Cmd24 directly to node 5. */
        bool crouch=n==7&&from==2&&(prev==6||prev==7||prev==8)&&B(a,0x2505)<=1;
        bool standing=n==6&&!B(a,0x2505)&&((from==1&&(!prev||prev==23))||
                      (from==2&&prev<=15)||(from==16&&prev==7));
        if(B(a,5)||(B(a,0x2749)&1)||H(a,0x2506)!=1||(!standing&&!crouch)||
           quest_ended||active||rollId)return call(0x2cbfcc,a,b,c,d);
        Word clip=motion_source(a,move(5)->clip);
        rollSlot=bind_slot(slots[move(5)->clip],clip);
        if(!rollSlot)return call(0x2cbfcc,a,b,c,d);
        roll_request=(struct RollRequest){a,area,site};
        rollId=5;rollBlend=10;rollYaw=intent(a,false);binding_roll=true;
        Word result=call(0x2cbfcc,a,b,c,d);
        if(!binding_roll&&floor_owner(a,area,&site)&&H(a,0x2506)==1&&
           H(a,0x250a)==n&&!(B(a,0x2749)&1)&&H(a,0x4b4)==0x500+rollSlot&&
           same_motion(a,move(5)->clip,rollSlot,clip)){
            field.holding=field.pulling=false;
            field_stage(a,5,0,rollBlend,true);
        }
        binding_roll=false;rollId=rollSlot=0;
        return result;
    }
    if(bound(a)){
        int handled=update(a);
        if(handled<0)return call(0x2cbfcc,a,b,c,d);
        if(handled)return 0;
    }
    if(!H(a,0x250a)&&resting(a)==1&&stand_command(a))return 0;
    if(!rollId){
        unsigned from=H(a,0x2508),prev=H(a,0x250c);
        if(B(a,5)||!((from==1&&!prev)||(from==2&&prev<=3)))return call(0x2cbfcc,a,b,c,d);
        rollId=236;rollBlend=10;rollYaw=intent(a,false);
    }
    roll_request=(struct RollRequest){a,area,site};
    binding_roll=true;
    Word result=call(0x2cbfcc,a,b,c,d);
    if(!binding_roll&&drawn_return(a,area,&site)&&H(a,0x2506)==1&&H(a,0x250a)==6&&H(a,0x4b4)==0x500+slots[move(rollId)->clip]){
        face(a,rollYaw);
        play(a,rollId,0,rollBlend);
    }
    binding_roll=false;rollId=0;
    return result;
}
/* GU owns draw and sheath. Keep a short tap only across the immediate
   return to grounded idle, never across another action or hunter. */
static struct {Word key;unsigned from;float ttl;} handoff;
static void draw_follow(Word a){
    Word p=pad();
    unsigned n=H(a,0x250a);
    if(!p||active||B(a,0x2505)||H(a,0x2506)!=1||n>3||
       (U(p,0x1d0)&(0x100|ZL))||menu_open()||forge_graphics_isMenuOpen()){
        handoff.key=0;return;
    }
    Word press=U(p,0x1e0);
    if(handoff.key&&(handoff.ttl-=F(a,0x1c))<0)handoff.key=0;
    if(n){
        if(n!=handoff.from)handoff.key=0;
        Word tap=press&(n==1?(X|A|ROLL|Y|(split_keys?R:0)):X);
        if(tap){
            handoff.key=tap;handoff.from=n;handoff.ttl=12;
        }else if(n==1){
            /* GU consumes a held charge after the draw. A newer shoulder
               press cancels the older tap without manufacturing a hold. */
            if((press&(R|ZR))&&(press&charge_key())&&F(a,0x13e0)>0.f)handoff.key=0;
        }else if(press&(A|ROLL|Y|R|ZR)){
            /* A newer sheathed action takes precedence over redrawing. */
            handoff.key=0;
        }
        return;
    }
    Word tap=handoff.key;
    handoff.key=0;
    if(!tap||(press&(X|A|Y|ROLL|R|ZR)))return;
    if(handoff.from!=1){
        if(!drawn(a)&&!(U(p,0x1d0)&(A|R|ZR)))finish(a,1,1);
    }else if(drawn(a)){
        if(tap&(Y|R))finish(a,1,H(a,0x1410)>=50?3:2);
        else if(tap&(X|A))play(a,tap&A?(water?4225:4029):4027,0,10);
        else if(F(a,0x13e0)>=150){
            rollOrigin=H(a,0xfec);rollTarget=intent(a,true);
            begin_roll(a,&(struct Gate){.raw=236,.blend=10});
        }
    }
}
#include "hammer_line.inc"
static const float *hm_hang_point(Word a){
    return thread_fx.family==2&&thread_owned(a)?thread_fx.anchor:0;
}
static void leave_area(Word a){
    cancel_pending_input();
    handoff.key=pace_press.key=0;
    landing_run.actor=0;landing_run.route=0;
    release_pace_hold(a);
    pace.actor=pace.mid=pace.paid=pace.start_angle=0;pace.dash=0.f;
    terrain.actor=0;ledge.actor=0;
    snd.swap_wait=0.f;
    if(active)clear(a);
    retired_cell=0;
    discard_impacts(a);
    field.pulling=field.holding=false;
    air.flying=false;
}
EXPORT void forge_onLoad(PluginInitParam *p){
    const char *s="Sunbreak Hammer";
    p->major=2;p->minor=p->patch=0;
    for(unsigned i=0;i<sizeof p->name;i++)if(!(p->name[i]=s[i]))break;
}
EXPORT void forge_onInit(void){base=forge_mem_getMainTextAddr();install_hud();install_hammer_line();}
EXPORT void forge_onUpdate(float dt){
    (void)dt;
    static int installed;
    if(!base||installed<0)return;
    if(!installed){
        Word vt=base+VT;
        const unsigned slots[]={0x320,0x2f8,0x318,0xc4,0x31c,0x94,0x33c,0x5b0},orig[]={0x2b8178,0x11765e0,0x2cbfcc,0x2a1d8c,0x2e5810,0x1176570,0x2c8110,0x2697c8};
        static const void *const repl[]={tick,allow,evade,bind,walk,struck,ledge_update,pioneer_water};
        enum { sites=sizeof slots/sizeof *slots };
        static Patch patches[sites];
        installed=-1;
        for(unsigned i=0;i<sites;i++)if(U(vt,slots[i])!=base+orig[i])return;
        for(unsigned i=0;i<sites;i++){
            patches[i]=forge_patch_create((void*)(vt+slots[i]),&repl[i],4,0);
            if(patches[i].address)forge_patch_enable(&patches[i]);
            if(U(vt,slots[i])!=(Word)repl[i]){
                for(unsigned j=0;j<=i;j++)if(patches[j].address)forge_patch_disable(&patches[j]);
                return;
            }
        }
        Word site=base+0x3078b8;
        if((U(site,0)==0xe92d4bf0&&U(site,4)==0xe28db018)||
           (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3)))
            forge_hook_create((void*)site,(void*)place,(void**)&original_place);
        if(!original_place||!install_mechanics()||!install_airborne()||!install_hammer_view()||!install_pace()){
            for(unsigned j=0;j<sites;j++)forge_patch_disable(&patches[j]);
            forge_log(2,"[hammer] incompatible equipment or combat hooks, GU retained");
            return;
        }
        install_root();
        if(!install_support())forge_log(2,"[hammer] stock slope pose");
        install_quest_arts();
        if(!arts_ready){
            for(unsigned j=0;j<sites;j++)forge_patch_disable(&patches[j]);
            forge_log(2,"[hammer] incompatible quest arts hooks, GU retained");
            return;
        }
        install_menu();
        install_status();
        installed=1;
        forge_log(1,"[hammer] v0.9-Relink registered");
    }
    bool options_ok=choices();
    Word stage=U(base,0x188ca48);
    bool in_quest=hunt_stage(stage);
    /* A missing stage or profile does not confirm departure. Preserve
       both the results lock and the style chosen at quest start. */
    if(stage&&!in_quest)quest_ended=false;
    options_ok=stage&&use_quest_style(in_quest,options_ok);
    Word a=in_quest?hunt_member(stage):0;
    Word live=local_hammer(a)?a:0;
    /* The equipment, health or MOT filter can fail on the result tick. */
    if(live)remember_local_result(live);
    Word equip=live?U(live,0x13c4):0;
    /* A native style on the same local weapon can restore its Art
       strip. A new weapon or a nonlocal record must bind its own. */
    Word carrier=hammer_kind(equip)?live:0;
    if(!carrier||B(equip,1241))a=0;
    Word local=a;
    Word res=a?U(a,0xf18):0,cur=res?U(res,0x64):0;
    if(live&&live==owner&&(!a||!options_ok||!alive(live)||cur!=bank)){
        /* The local W02 can lose its equipment before OnUpdate. Retire
           only our exact motion flag and hit records in that interval.
           Do not attempt a weapon reset on a detached record. */
        release_pace_hold(live);
        if(a)clear(a);
        else{
            release_recovery(live);
            if(same_primary(live))B(live,0x3025)=0;
        }
        discard_impacts(live);
    }
    if(!options_ok||(a&&!alive(a)))a=cur=0;
    if(cur!=bank||a!=owner){
        reset_slide();
        held_recovery=false;
        recovery_motion=0;
        draw_actor=0;
        reset_view();
        landing_run.actor=0;landing_run.route=0;dive_guard=retired_cell=0;
        pace.actor=pace.mid=pace.paid=pace.start_angle=0;pace.dash=0.f;
        pace_owns_hold=false;terrain.actor=0;
        pace_press.key=0;
        mount.actor=0;back_pose.actor=0;bank=cur;owner=matches(cur)&&has_shapes(a)?a:0;
        stride.pending=false;
        own_hit=carry_hit=false;
        handoff.key=roll_store=0;active=0;next=0;strength=false;charge=0;level=0;chain=0;rollId=0;reset_sound(local);
        countered=extra.live=extra.spent=extra.pending=extra.advanced=false;
        reset_wires();reset_redirect();air.flying=false;ledge.actor=0;climb.actor=0;
        field.requests=field_pair.key=0;field.pulling=field.holding=false;
        extra.last_primary=impact_count=overlap_mask=0;
        if(owner){apply_page(0);forge_log(1,"[hammer] ready %x",owner);}
    }
    if(art_owner&&(art_owner!=owner||art_record!=equip))release_quest_arts(carrier);
    /* A queued stop can outlive the move and a temporary bank reset. */
    retry_sound(local);
    hud_visible=false;
    if(owner){
        bool locked=action_locked(owner);
#ifdef HM_TRACE_CLOCKS
        static unsigned last_area_state;
        unsigned state=B(owner,0x1054)|(B(stage,0x4a)<<8)|((U(owner,0xc)&0x800u)<<5)|(locked<<17);
        if(state!=last_area_state){
            last_area_state=state;
            forge_log(1,"[hammer] transfer area=%u stage=%u loaded=%u ended=%u locked=%u",B(owner,0x1054),
                B(stage,0x4a),!!(U(owner,0xc)&0x800u),quest_ended,locked);
        }
#endif
        if(locked)leave_area(owner);
        else resume_run(owner);
        sync_quest_arts(owner);
        resource_step(owner,F(owner,0x1c));
        if(!locked)impact_step(owner,F(owner,0x1c));
        if(active&&(!bound(owner)||!owned_mode(owner)))clear(owner);
        if(ledge.actor&&H(owner,0x2506)!=4)ledge.actor=0;
        /* The supply and delivery prompts occupy the bottom HUD strip. */
        unsigned g=H(owner,0x2506),n=H(owner,0x250a);
        hud_visible=!locked&&g<512&&
                    !(g==1&&(n==112||n==113));
        if(!locked){
            fx_load();
            draw_follow(owner);
            field_command(owner);
            if(!active)recover_idle(owner);
        }
        if(!locked)update_sound(owner,resting(owner));
#ifdef HM_TRACE_CLOCKS
        trace_draw_model(owner,2);
#endif
    }
    hammer_line_step(owner&&!quest_ended&&bound(owner)?owner:0);
    view_advance(owner);
    update_hammer_hud(owner?F(owner,0x1c):0.f);
}
