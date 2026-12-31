/* W12 uses GU 5001 and 5004 for idle and drawn locomotion. The
   Horn graph chooses 137,139,138 and 8 at the self-up switch. Keep
   GU's own state, heading, terrain and command processing throughout. */
static bool self_up(Word a){return F(a,0x29fc)>0.f;}
static unsigned idle_mid(Word a){return self_up(a)?137:1;}
static unsigned run_mid(Word a){return self_up(a)?138:4;}
/* Valid only during the synchronous +2e5810 call in finish(). */
static struct {Word actor;const struct RunGate *gate;} run_from;
static bool body_cell(Word a,unsigned mid){
    unsigned clip=clip_for[mid];
    return H(a,0x4b4)==0x500+slots[clip]&&clip_ready(a,clip);
}
static const struct RunStart *starting_gait(Word a){
    for(unsigned i=0;i<ARRAY_SIZE(run_start);i++){
        if(body_cell(a,run_start[i].mid))return run_start+i;
    }
    return 0;
}
static bool drawn_gait(Word a){
    return body_cell(a,4)||body_cell(a,138)||body_cell(a,16)||starting_gait(a);
}
/* GU applies terrain on top of +14B0 after PlayMotion. The initial
   speed passed to PlayMotion is otherwise lost after the first tick.
   Own the base rate only while the exact local improved gait runs. */
static Word gait_rate_owner;
static struct MotionStamp gait_stamp;
static void update_gait_rate(Word a,bool live){
    if(!a||a!=owner)return;
    bool enhanced=live&&!active&&!action_locked(a)&&drawn(a)&&!B(a,0x2505)&&
        !H(a,0x250a)&&self_up(a)&&
        ((H(a,0x2506)==1&&body_cell(a,8))||(H(a,0x2506)==2&&
        (body_cell(a,138)||body_cell(a,139)||body_cell(a,140)||body_cell(a,141))));
    if(gait_rate_owner==a&&(!enhanced||F(a,0x14b0)!=1.2f)){
        if(F(a,0x14b0)==1.2f)F(a,0x14b0)=1.f;
        gait_rate_owner=0;
    }
    if(enhanced&&F(a,0x14b0)==1.f){
        F(a,0x14b0)=1.2f;
        gait_rate_owner=a;
    }
    if(gait_rate_owner==a)gait_stamp=motion_stamp(a);
}
/* Native +11ca6e0 adds 4 units per step directly to world position.
   The imported self-up clips already include the increased stride.
   Leave GU's native effect and timers intact for everything else. */
static Word gait_bonus(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&!active&&!action_locked(a)&&drawn(a)&&!B(a,0x2505)&&
       H(a,0x2506)==2&&!H(a,0x250a)&&self_up(a)&&
       (body_cell(a,138)||body_cell(a,139)||body_cell(a,140)||body_cell(a,141)||body_cell(a,16)))return 0;
    return call(0x11ca6e0,a,b,c,d);
}
static unsigned passive_mid(Word a,unsigned g,unsigned n,unsigned mot){
    /* GU calls 5001 twice on release, first from 2/0, then 1/0 in the
       same frame. Only the first request can see the departing run. */
    if((g==1||g==2)&&!n&&mot==5001&&drawn(a)&&H(a,0x1410)<50&&
       (drawn_gait(a)||(body_cell(a,8)&&F(a,0x500)<2.f)))return 8;
    if(g==1&&drawn(a)&&n<=1&&mot==5001){
        return idle_mid(a);
    }
    if(g==1&&n==1&&mot==5002)return 2;
    if(g==1&&n==2&&mot==5003)return H(a,0x1410)>=50?9:3;
    /* GU's moving sheath (1/3) can request the same 5003 as 1/2.
       The state has already selected a moving sheath even if the
       stick is released before PlayMotion. Leave GU's speed intact. */
    if(g==1&&n==3&&(mot==5003||mot==5009))return 9;
    if(g==2&&!n&&drawn(a)&&mot==5004){
        if(run_from.actor==a&&run_from.gate)
            return run_from.gate->target==782?run_mid(a):self_up(a)?139:5;
        if(body_cell(a,1)||body_cell(a,137)||body_cell(a,8))return self_up(a)?139:5;
        return run_mid(a);
    }
    return 0;
}
static unsigned passive_next(Word a,float dt){
    if(active||B(a,0x2505)||H(a,0x250a)||!drawn(a))return 0;
    unsigned g=H(a,0x2506),mid=0;
    const struct RunStart *r=0;
    if(g==1){
        if(body_cell(a,8))mid=8;
        else if(!self_up(a)&&body_cell(a,137))return 1;
        else if(self_up(a)&&body_cell(a,1))return 137;
    }
    if(g==2){
        r=starting_gait(a);
        if(r)mid=r->mid;
        else if(body_cell(a,16))mid=16;
        else if(!self_up(a)&&body_cell(a,138))return 4;
        else if(self_up(a)&&body_cell(a,4))return 138;
    }
    if(!mid)return 0;
    float f=F(a,0x500);
    float delta_f=F(a,0x50c)*dt;
    unsigned stop=r?r->last:lengths[clip_for[mid]]-1;
    if(f+delta_f<stop)return 0;
    return g==2?run_mid(a):idle_mid(a);
}
static void continue_passive(Word a,float dt){
    update_gait_rate(a,true);
    unsigned mid=passive_next(a,dt);
    if(!mid||blocked()||!clip_ready(a,clip_for[mid]))return;
    float start=0.f,blend=8.f;
    const struct RunStart *r=starting_gait(a);
    if(r){
        start=r->entry;blend=r->blend>2?r->blend-2.f:0;
    }
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+slots[clip_for[mid]],blend?0x81:0,blend,start,mid==138?1.2f:1.f);
    update_gait_rate(a,true);
    if(mid==4||mid==138)loop_grip(a,mid,start);
    TRACE("[hh] gait next=%u enhanced=%u entry=%u",mid,self_up(a),(unsigned)start);
}
static void reverse_run(Word a,uint16_t previous){
    if(!free_ground(a)||H(a,0x2506)!=2||!drawn(a)||H(a,0x1410)<50||
       (!body_cell(a,4)&&!body_cell(a,138)))return;
    uint16_t dst=H(a,0x14a0);
    int angle=(int16_t)(dst-previous);
    if(!reverse_gait(angle)||blocked()||!clip_ready(a,clip_for[16]))return;
    face(a,dst);
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+slots[clip_for[16]],0x81,4.f,0.f,1.f);
    update_gait_rate(a,false);
    TRACE("[hh] gait next=16 enhanced=%u angle=%d",self_up(a),angle);
}
