/* Hammer owns the resources only for the validated Guild actor. */
#include "../rise_shared_wire/wire_rules.h"
enum { SPIN, DASH, SWAY, CRATER, BURST, FALL, HIGH, LOW, AIM };
static unsigned fall_mask,wire_buffer,wire_level;
static bool buff_armed,continued_charge,wirefall_start;
static float launch_guard;
static struct RiseWireRequest recovery;
static unsigned charge_key(void){
    Word opts=U(base,0x1897f78);
    return split_keys||(opts&&B(opts,0x446e))?ZR:R;
}
static void reset_wires(void){
    wire_buffer=fall_mask=wire_level=0;
    buff_armed=continued_charge=wirefall_start=false;
    burst_left=launch_guard=recovery.remaining=0.f;
    for(unsigned i=0;i<3;i++)bug_left[i]=bug_max[i]=0.f;
}
static float countdown(float left,float dt){return left>dt?left-dt:0.f;}
static bool owned_mode(Word a);
static void resource_step(Word a,float dt){
    if(!(dt>0.f&&dt<=30.f))return;
    bool ground=!B(a,0x2505)&&!(U(a,0x2514)&0x400);
    /* W02 HunterWireNotRecover belongs to both suspended motions.
       OnUpdate runs before stale bindings are cleared, so a reaction
       or landing must be able to resume recovery on this very tick. */
    bool suspended=(node==714||node==715)&&B(a,0x2505)==2&&bound(a)&&owned_mode(a);
    for(unsigned i=0;!suspended&&i<3;i++){
        if(bug_left[i]<=0.f)continue;
        bug_left[i]=countdown(bug_left[i],dt*rise_wire_speed(ground,fall_mask&(1u<<i)));
        if(!bug_left[i])forge_log(1,"[hammer] bug ready=%u ground=%u",i,ground);
    }
    if(burst_left>0.f){
        burst_left=countdown(burst_left,dt);
        if(!burst_left)forge_log(1,"[hammer] burst expired");
    }
    launch_guard=countdown(launch_guard,dt);
}
static bool enough(unsigned skill){
    unsigned ready=0;
    for(unsigned i=0;i<3;i++)ready+=bug_left[i]<=0.f;
    return ready>=wire_cost[skill].count;
}
static void spend(unsigned skill){
    const struct WireCost *cost=wire_cost+skill;
    unsigned paid=0;
    for(unsigned i=0;i<3&&paid<cost->count;i++){
        if(bug_left[i]>0.f)continue;
        fall_mask=(fall_mask&~(1u<<i))|((skill==FALL)<<i);
        bug_max[i]=cost->frames;
        bug_left[i]=bug_max[i]*++paid;
        forge_log(1,"[hammer] silk=%u bug=%u recast=%u left=%u",skill,i,cost->frames,(unsigned)bug_left[i]);
    }
}
static bool dash_hit(unsigned id){return id==4461||id==4464||id==4465;}
static bool crater_air(unsigned id){return id==4231||id==4236||id==4243;}
static bool wire_air(unsigned id){return id==4337||id==4339;}
static bool travelling(unsigned id){return is_travel[index_of[id]]!=0;}
static struct {
    bool flying;
    uint8_t jump;
    float gravity,applied,age;
} air;
static Call native_floor;
static bool ground_contact(Word a){return F(a,0x44)<=F(a,0x10f0)+1.f&&F(a,0x1014)<=0.f;}
static void ground_reset(Word a,bool land){
    if(!air.flying)return;
    air.flying=false;
    if(F(a,0x1024)==air.applied)F(a,0x1024)=air.gravity;
    if(land||B(a,0x2505)==2){
        B(a,0x2ed3)=air.jump;
        if(land){
            B(a,0x2505)=0;
            F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        }
    }
}
static void impulse(Word a,uint16_t heading,float up,float forward,float gravity){
    if(!air.flying){
        air.gravity=F(a,0x1024);
        air.jump=B(a,0x2505)?0:B(a,0x2ed3);
    }
    air.flying=true;air.age=0;
    B(a,0x2505)=2;B(a,0x2ed3)=1;
    F(a,0x1010)=hm_hud_sine(heading)*forward;
    F(a,0x1014)=up;
    F(a,0x1018)=hm_hud_sine(heading+16384u)*forward;
    air.applied=F(a,0x1024)=gravity;
    forge_log(1,"[hammer] impulse=%u frame=%u y=%d vy100=%d forward100=%d",node,(unsigned)F(a,0x500),(int)F(a,0x44),(int)(up*100),(int)(forward*100));
}
static struct GroundCheck {
    Word actor;
    uint8_t had_request,had_fall,kept;
} ground_check;
/* An area number alone is not an identity across a scene or
   equipment change, even within a delegated floor request. */
struct FloorSite { Word stage,world,gear,resource; };
static struct FloorSite floor_site(Word a,Word world){
    return (struct FloorSite){U(base,0x188ca48),world,U(a,0x13c4),U(a,0xf18)};
}
static bool same_floor_site(Word a,unsigned area,const struct FloorSite *s){
    return a&&a==owner&&s->stage&&s->stage==U(base,0x188ca48)&&
           s->world==U(base,0x21270e0)&&local_hammer(a)&&area==B(a,0x1054)&&
           s->gear==U(a,0x13c4)&&s->resource==U(a,0xf18);
}
static bool floor_owner(Word a,unsigned area,const struct FloorSite *s){
    /* Reject a new world before calling a stage service and a new
       record before reading the equipment behind it. */
    return s->stage==U(base,0x188ca48)&&s->world==U(base,0x21270e0)&&
           roster_player()==a&&same_floor_site(a,area,s)&&!local_action_locked(a);
}
static bool ground_ready(Word a,unsigned area,const struct FloorSite *s,unsigned weapon_out){
    return floor_owner(a,area,s)&&(B(a,0x2749)&1)==weapon_out&&!B(a,0x2505)&&!B(a,0x1062)&&!B(a,0x31e0);
}
static bool step_ready(Word a,unsigned area,const struct FloorSite *s){
    return ground_ready(a,area,s,1);
}
/* Both the step probe and the slide ray can run through a chained GU
   callback. A clear ray belongs to the same pose as a blocked one. */
enum { GROUND_LOST=-1 };
struct StepRay {
    Word actor,area;
    struct FloorSite site;
    float x,y,z,dx,dz;
    uint16_t group,action,slot;
    uint8_t weapon_out;
    bool lost;
};
static struct StepRay ground_ray(Word a,Word area,Word world,uint16_t yaw){
    return (struct StepRay){a,area,floor_site(a,world),
        F(a,0x40),F(a,0x44),F(a,0x48),hm_hud_sine(yaw),hm_hud_sine(yaw+16384u),
        H(a,0x2506),H(a,0x250a),H(a,0x4b4),B(a,0x2749)&1,false};
}
static bool same_step_ray(const struct StepRay *r){
    Word a=r->actor;
    return ground_ready(a,r->area,&r->site,r->weapon_out)&&H(a,0x2506)==r->group&&
           H(a,0x250a)==r->action&&H(a,0x4b4)==r->slot&&
           F(a,0x40)==r->x&&F(a,0x44)==r->y&&F(a,0x48)==r->z;
}
static struct {
    Word actor;
    unsigned area,index;
    float origin,height,offset,last;
    struct FloorSite site;
} climb;
static void climb_restore(Word a){
    if(climb.actor==a&&climb.offset>0.f&&same_floor_site(a,climb.area,&climb.site)&&
       !B(a,0x2505)&&F(a,0x44)==climb.last)F(a,0x44)-=climb.offset;
    climb.offset=0.f;
}
/* XZ and the real floor always come from GU. Shape the visible ascent
   from the authored root height, scaled by StepClimbMove and settled
   back onto the GU floor by StandStart. Do not carry height onto a hit,
   a blocked move, a new floor request or the next attack. */
static void climb_pose(Word a){
    if(climb.actor!=a)return;
    /* The next floor handler may have detached this hunter. Never
       apply or revive the temporary height after such a handoff. */
    if(!step_ready(a,climb.area,&climb.site)||!bound(a)){climb.actor=0;return;}
    unsigned i=climb.index;
    const struct StepTime *st=&step_time[i];
    float f=F(a,0x500);
    const unsigned short *q=step_pose[i];
    /* Both high steps splice out of MOT 73 into the next clip at F18.
       Continue the height curve from its last sample. MOT 122 still
       approaches the upper floor through its own F34..49. Its F50
       landing and the release/hold gates use that clip's local frame. */
    float pose=f;
    if(node==817||node==4317)pose+=q[0]-18.f;
    if(node==817)f=pose;
    if(f>=st->stand){climb.actor=0;return;}
    float floor=F(a,0x10f0);
    if(!(f>st->start&&floor>=climb.origin-8.f))return;
    unsigned j=pose<q[0]?(unsigned)pose:q[0];
    float ratio=q[1+j];
    if(j<q[0])ratio+=(pose-j)*(q[2+j]-ratio);
    float h=climb.height+10.f;
    if(f>st->end)h=climb.height+10.f*(st->stand-f)/(st->stand-st->end);
    float dy=climb.origin+h*.0001f*ratio-F(a,0x44);
    /* The same world-space target can be farther from the lower
       apron. Only GU's measured dip counts, never a change in actor Y. */
    float dip=floor<climb.origin?climb.origin-floor:0.f;
    if(!(dy>0.f&&dy<=climb.height+11.f+dip))return;
    climb.offset=dy;
    climb.last=F(a,0x44)+dy;
    F(a,0x44)=climb.last;
}
static Word hammer_floor(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||!active||action_locked(a)||!bound(a))return native_floor(a,b,c,d);
    /* 0x2e846c queries the new face, then requests 4:1 through +0x2f8.
       Keep the scope even if a second style chains 0x2831e0. */
    bool jump=air.flying&&B(a,0x2505)==2;
    uint8_t old=B(a,0x2ed3);
    unsigned area=B(a,0x1054),source=node;
    struct FloorSite site=floor_site(a,U(base,0x21270e0));
    if(jump)B(a,0x2ed3)=0;
    if(climb.actor==a)climb_restore(a);
    /* A chained handler may query the same hunter again. Its own
       4:1 decision must not clear (or create) the outer decision. */
    struct GroundCheck outer=ground_check;
    ground_check.actor=a;ground_check.had_request=U(a,0x2500)&1;
    ground_check.had_fall=(U(a,0x2510)>>27)&1;ground_check.kept=0;
    Word result=native_floor(a,b,c,d);
    bool dropped=ground_check.kept&&!ground_check.had_fall;
    ground_check=outer;
    /* Only the last return is visible to the renderer. While GU is
       still integrating movement its caller needs the true foot Y. */
    if(outer.actor!=a&&climb.actor==a)climb_pose(a);
    /* 0x2e88d4 sets the drop notification after +0x2f8 returns.
       Undo only the notification for our own small step. The jump
       byte is borrowed as zero, so a new nonzero value wins. */
    if((jump||dropped)&&source==node&&floor_owner(a,area,&site)&&bound(a)){
        if(dropped)U(a,0x2510)&=~0x08000000u;
        if(jump&&air.flying&&B(a,0x2505)==2&&!B(a,0x2ed3))B(a,0x2ed3)=old;
    }
    return result;
}
static bool owned_pose(Word a){
    return (!B(a,0x2505)||(air.flying&&B(a,0x2505)==2))&&
           ((B(a,0x2749)&1)||(bound(a)&&travelling(node)));
}
static bool owned_mode(Word a){
    return !action_locked(a)&&owned_pose(a);
}
/* The native action can hand back a different, still valid W02. Check
   the world and roster before touching the outgoing actor again. */
static bool drawn_return(Word a,unsigned area,const struct FloorSite *s){
    return floor_owner(a,area,s)&&(B(a,0x2749)&1)&&owned_pose(a);
}
static struct SlideState {float speed,outside,stuck,x,z,dx;} slide;
static void reset_slide(void){
    /* A cancelled slide leaves its node number available to diagnostics.
       Only an uninterrupted slide or jump may carry its speed forward. */
    slide=(struct SlideState){0};
}
static float rate_for(unsigned id){
    if(id==4339)return spin_start_rate*spin_rate[wire_level];
    if(id==4337)return spin_rate[wire_level];
    /* 37b84b0 applies the minimum on entry only. The decaying
       motion multiplier can fall below it before a jump or exit. */
    if(id==4414)return slide.speed>=1.f?slide.speed:slopeStartSpeed;
    unsigned index=index_of[id];
    return terrain_node[index]?terrain_rate[index]:1.f;
}
static bool adjusted_rate(unsigned id){
    return wire_air(id)||id==4414||id==4409||id==4418||id==4420;
}
