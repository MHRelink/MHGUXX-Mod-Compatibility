/* Private attacks borrow W12's initialized weapon parameters. Embedded
 * slot zero stays with the moving weapon. Every independent pressure
 * wave has its own GU attack ID, local work and fixed world position. */
enum { HIT_BYTES=0xb8, SUBJECTS=12, WAVES=18, WAITING=32, MAX_SHAPES=64 };
static Word (*native_collision)(Word);
struct Contact {
    Word target[SUBJECTS];
    unsigned count,id,index;
};
static struct Contact impact;
static bool swinging;
static struct {Word hts;uint8_t area,source,kind;} strike_origin;
static struct Recoil {
    Word actor,target;
    unsigned move,request,area;
} recoil;
static unsigned next_hit;
static struct Wave {
    _Alignas(16) Word work[HIT_BYTES/4];
    struct Contact contact;
    float pos[3];
    unsigned radius;
    Word manager;
} waves[WAVES];
static uint32_t live_waves,dispatch_slots,held_slots;
/* A manager that left the global slot may still point into waves[].
   Keep this ownership separate from the hunter and the hunt. */
static Word held_manager[WAVES];
static struct Request {
    float pos[3],delay,life;
    unsigned index,area,radius;
} waiting[WAITING];
static unsigned pending_waves;
#include "anchor.inc"
static void position(Word a,const float offset[3],float p[3]){
    unsigned yaw=H(a,0xfec);
    float s=hm_hud_sine(yaw),c=hm_hud_sine(yaw+16384);
    p[0]=F(a,0x40)+s*offset[2]+c*offset[0];
    p[1]=F(a,0x44)+offset[1];
    p[2]=F(a,0x48)+c*offset[2]-s*offset[0];
}
static float dist2(Word a,const float p[3]){
    float x=F(a,0x40)-p[0],y=F(a,0x44)-p[1],z=F(a,0x48)-p[2];
    return x*x+y*y+z*z;
}
static void configure(Word hit,const struct Strike *s,unsigned shape,float duration){
    H(hit,0x38)=s->power;
    if(!s->wear)U(hit,0x30)|=0x08000000u;
    if(!(s->attr&4)){
        U(hit,0x30)&=~0x20000u;
        H(hit,0x90)=0;B(hit,0x54)=0;
    }
    if(s->sharp==2)B(hit,0x40)=(B(hit,0x40)&~3u)|2u;
    B(hit,0x56)=s->ko;
    B(hit,0x59)=s->exhaust;
    F(hit,0x94)*=.01f*(U(hit,0x48)&0x2f0u?s->element:s->status);
    /* GU clamps a pending nonzero ailment to at least one even if
     * multiplied by zero. Clear only this work's ailment requests. */
    if(!s->status){U(hit,0x48)&=~0x3000fu;U(hit,0x4c)&=~8u;}
    if(!s->element)U(hit,0x48)&=~0x2f0u;
    F(hit,0x98)*=.01f*s->part;
    B(hit,0x6c)=s->stop;
    F(hit,0x5c)=0.f;
    F(hit,0x60)=duration;
    U(hit,0x88)=shape;
    B(hit,5)=1;
}
static void start_hit(Word a,unsigned index){
    impact.count=0;impact.index=index;impact.id=H(a,0x3054);
    strike_origin.hts=U(a,0x30a4);
    strike_origin.area=B(a,0x3027);
    strike_origin.source=B(a,0x3030);
    strike_origin.kind=B(a,0x308d);
    swinging=true;
}
/* GU +168978/+168980 stamps both source and current owner from r2.
 * One can be handed off while the request number and the other survive. */
static bool same_owner(Word a,Word work){
    return a&&U(work,0xc)==a&&U(work,0x70)==a;
}
static bool owns_hit(Word a){
    return a&&a==owner&&swinging&&B(a,0x3025)&&H(a,0x3054)==impact.id&&
           same_owner(a,a+0x3020)&&strike_origin.hts&&U(a,0x30a4)==strike_origin.hts&&
           U(a,0x319c)==strike_origin.hts&&B(a,0x3027)==strike_origin.area&&
           B(a,0x3030)==strike_origin.source&&B(a,0x308d)==strike_origin.kind;
}
static void stop_hit(Word a){
    recoil.actor=0;
    if(owns_hit(a))B(a,0x3025)=0;
    swinging=false;
}
static bool carries_jump(Word a,unsigned from,unsigned to){
    if(impact.index!=16||!owns_hit(a))return false;
    return (from==4070&&(to==4071||to==4072))||(from==4072&&to==4071)||
           (from==4034&&(to==4033||to==4037))||(from==4037&&to==4033);
}
/* +16919c rejects a live contact after a motion change. Only update
 * the primary binding written by +1696c4. Keep the work ID, flags,
 * visited targets and hit timer. The landing closes it at frame 80. */
static void carry_jump(Word a,unsigned from,float f){
    if(!bound(a)||!carries_jump(a,from,node))return;
    if(U(a,0x3050)&0x100u)U(a,0x3094)=call(0x53a058,a,0,0,0);
    if(node==4033||node==4071)F(a,0x3080)=f<80?80.f-f+delta(a):0;
    TRACE("[hh] carry row=16 req=%u from=%u node=%u seen=%u flags=%x",impact.id,from,node,impact.count,U(a,0x3050));
}
static unsigned shape_for(const struct Move *m,unsigned index,float f){
    if(motid[m->clip]>=1000||f<0.f)return 0;
    unsigned pos=f>=lengths[m->clip]?lengths[m->clip]-1:(unsigned)f;
    Word pair=shapeIds[shapeBase[m->clip]+pos];
    return index==7||index==25?pair>>16:pair&65535;
}
/* +2b7240 mode zero expands to 7 with draw 0x10. A timing check at
 * +2b7440 can otherwise reject the GU row (48+18) before +2b76cc on
 * later hits. Bit 0x4000 tells GU this work already has its own clock.
 * Preserve the original callback and its mode, including draw. */
static bool timed_impact(Word a,unsigned work){
    typedef void (*Register)(Word,Word,Word,Word,Word,Word,Word,Word);
    typedef void (*Notify)(Word,Word,Word,Word,Word);
    Word h=a+0x3020+work*HIT_BYTES;
    Word table=U(a,0);
    Word mode=U(base,0x162891c)|(call(0x2a263c,a,0,0,0)?0x10u:0u);
    ((Register)(uintptr_t)(base+0x2b72d4))(a,a,a,0,h,1,1,mode|0x4000u);
    if(a!=owner||!table||U(a,0)!=table)return false;
    unsigned id=H(h,0x34);
    ((Notify)(uintptr_t)U(table,0x7c8))(a,h,1,1,mode);
    return a==owner&&H(h,0x34)==id;
}
/* W12 uses 0x08 separately from the drawn bit. Only a physical draw
 * builds an eligible work. Subsequent attacks can reuse group 16/0. */
enum Registration { HUNTER_LOST, WORK_SKIPPED, WORK_REGISTERED };
static enum Registration register_hit(Word a,unsigned work,unsigned row){
    bool before=(B(a,0x2749)&8)!=0;
    bool eligible=!work&&draw_attack;
    if(!work)draw_attack=false;
    /* +168960 passes the manager directly to +16b920, which always
       accesses its request counter. Do not enter GU without it. */
    Word manager=U(base,0x1857830);
    if(a!=owner||action_locked(a))return HUNTER_LOST;
    if(!manager)return WORK_SKIPPED;
    Word gear=U(a,0x13c4),hts=U(a,0x319c),table=U(a,0);
    if(!table||!gear||!hts||U(a,0x13c8)||(int16_t)H(a,0x13d6)<=0)return HUNTER_LOST;
    struct MotionStamp stamp=motion_stamp(a);
    unsigned previous=H(manager,0x202c),source=node;
    Word h=a+0x3020+work*HIT_BYTES;
    bool retained=true;
    if(before!=eligible)call(0x2a264c,a,eligible,0,0);
    if(row==1)retained=timed_impact(a,work);
    else call(0x2b7240,a,work,row,0);
    if(a!=owner||U(a,0)!=table||U(a,0x13c8)||gear!=U(a,0x13c4)||
       hts!=U(a,0x319c)||stamp.area!=B(a,0x1054)||action_locked(a))return HUNTER_LOST;
    bool same=source==node&&same_motion(a,stamp);
    if(same&&before!=eligible&&((B(a,0x2749)&8)!=0)==eligible)call(0x2a264c,a,before,0,0);
    if((!work&&(!same||!bound(a)))||(int16_t)H(a,0x13d6)<=0)return HUNTER_LOST;
    if(!retained||U(base,0x1857830)!=manager||
       B(h,7)!=stamp.area||B(h,0x10)||B(h,0x6d)!=1)return WORK_SKIPPED;
    /* The first request from this call wraps 59999 -> 0. A subsequent
       allocation in a notification must not donate its ID to our hit. */
    if(H(manager,0x202c)!=previous&&H(h,0x34)!=(previous<59999?previous+1:0))return WORK_SKIPPED;
#ifdef HH_TRACE
    TRACE("[hh] template node=%u work=%u hdp=%u req=%u tag=%u type=%u power=%u mount=%u",
          node,work,row,H(h,0x34),B(h,0x3a),B(h,0x40),H(h,0x38),B(h,0xa4));
    TRACE("[hh] traits node=%u work=%u hdp=%u req=%u frame100=%d base100=%d now100=%d on=%u life100=%d attrs=%x/%x crit=%d rng=%u element=%d/%d raw=%d",
          node,work,row,H(h,0x34),(int)(F(a,0x500)*100),(int)(F(a,0x4f4)*100),(int)(F(a,0x4fc)*100),
          B(h,5),(int)(F(h,0x60)*100),U(h,0x48),U(h,0x4c),(int)(int16_t)H(h,0x90),H(h,0x92),
          (int)(int16_t)H(U(a,0x13c4),0x324),(int)(int16_t)H(U(a,0x13c4),0x328),
          (int)(int16_t)H(U(a,0x13c4),0x320));
#endif
    return WORK_REGISTERED;
}
static bool registered_work(Word a,Word h){
    /* GU can reject a row before filling the work. Previous ownership,
       HTS and request numbers can survive in that inactive slot. */
    return B(h,5)&&same_owner(a,h)&&U(h,0x84)&&U(h,0x84)==U(a,0x319c);
}
/* +168960 stamps owner, area and HTS on registration. A work can
 * survive with the same ID after GU has detached it. Check the live
 * record before handling the callback, not just when queuing a wave. */
static bool current_work(Word a,Word h){
    if(!a||a!=owner||!h||action_locked(a)||U(a,0)!=base+VT||U(a,0x13c8)||
       (int16_t)H(a,0x13d6)<=0||B(a,0x1054)==0xff||B(h,7)!=B(a,0x1054)||
       B(h,0x10)||B(h,0x6d)!=1)return false;
    if(h==a+0x3020?!owns_hit(a):!registered_work(a,h))return false;
    if(h!=a+0x3020){
        unsigned i=(h-(Word)(uintptr_t)waves)/sizeof *waves;
        /* GU can dispatch a hit after the shape callback. A replaced
           shape is no longer the sphere that this request published. */
        if(i>=WAVES||h!=(Word)(uintptr_t)waves[i].work||U(h,0x88)!=2||
           waves[i].manager!=U(base,0x1857830))return false;
    }
    Word eq=U(a,0x13c4);
    return eq&&B(eq,0x4d4)==12&&!B(eq,0x4d9);
}
static bool physical(Word a,const struct Move *m,float f){
    if(swinging&&!owns_hit(a))swinging=false;
    if(swinging){
        const struct Strike *s=&weapon_hits[impact.index];
        bool end_jump=(m->id==4033||m->id==4071)&&impact.index==16&&f>=80;
        if(end_jump||f>=s->start+s->length||!B(a,0x3025))stop_hit(a);
        else{
            Word shape=shape_for(m,impact.index,f);
            if(shape)U(a,0x30a8)=shape;
        }
    }
    for(;next_hit<4&&m->hits[next_hit];next_hit++){
        unsigned i=m->hits[next_hit]-1;
        const struct Strike *s=&weapon_hits[i];
        if(f<s->start)return true;
        if(f>=s->start+s->length)continue;
        unsigned shape=shape_for(m,i,f);
        if(!shape)continue;
        stop_hit(a);
        if(B(a,0x3025))continue;
        /* The guild jump registers W12 HDP 19 (tag 36). Row 11 is a
           grounded tag 3. Keep the native flying/mounting consumers,
           including their body-part tests and Flight skill modifier.
           carry_jump retains this one work across the landing. */
        enum Registration result=register_hit(a,0,i==16?19:1);
        if(result==HUNTER_LOST)return false;
        if(result==WORK_SKIPPED)continue;
        if(!registered_work(a,a+0x3020))continue;
        float span=(s->start+s->length-f);
        float step=delta(a);
        if(U(a,0x3050)&0x200u)step*=m->rate;
        else span/=m->rate;
        configure(a+0x3020,s,shape,span+step);
        start_hit(a,i);
        TRACE("[hh] hit node=%u row=%u req=%u shape=%u f100=%u mv=%u ko=%u",node,i,impact.id,shape,
              (unsigned)(f*100),H(a,0x3058),B(a,0x3076));
    }
    return true;
}
static bool enqueue(Word a,unsigned index,const float p[3],float delay,float life,unsigned radius){
    if(pending_waves>=WAITING||index>=ARRAY_SIZE(wave_hits))return false;
    struct Request *q=&waiting[pending_waves++];
    q->index=index;q->delay=delay;q->life=life;q->area=B(a,0x1054);
    q->radius=radius?radius:wave_hits[index].radius;
    for(unsigned j=0;j<3;j++)q->pos[j]=p[j];
    return true;
}
static void detached_wave(Word a,Word h,const struct Strike *s,float life){
    U(h,0x2c)=0;
    /* The emitter is already in world space. Clear the source's hit
     * stop, motion binding and action rate dependencies. GU subtracts
     * the first tick before dispatch, expiring only on the next tick. */
    U(h,0x30)&=~(8u|0x100u|0x200u);
    B(h,7)=B(a,0x1054);
    configure(h,s,2,life);
}
static bool start_wave(Word a,const struct Request *q){
    unsigned i=0;
    while(i<WAVES&&((live_waves|dispatch_slots|held_slots)&(1u<<i)))i++;
    Word source=a+0x3020+HIT_BYTES;
    Word manager=U(base,0x1857830);
    if(i==WAVES||!manager||B(source,5))return false;
    const struct Strike *s=wave_hits+q->index;
    if(register_hit(a,1,q->index==0||q->index==10?1:10)!=WORK_REGISTERED)return false;
    /* +16b920 issues an ID from this manager's own counter. A full
       shape array can leave a live request outside the linked list. */
    if(manager!=U(base,0x1857830)||!registered_work(a,source))return false;
    struct Wave *wave=waves+i;
    wave->manager=manager;
    for(unsigned j=0;j<HIT_BYTES/4;j++)wave->work[j]=U(source,j*4);
    B(source,5)=0;
    Word h=(Word)(uintptr_t)wave->work;
    /* A busy GU work slot or full W12 pool delays admission. Its
       scheduled expiry is unchanged. advance_waves excludes expired
       requests and passes only a nonpositive delay here. */
    detached_wave(a,h,s,q->life+q->delay);
    wave->contact.count=0;
    wave->contact.id=H(h,0x34);wave->contact.index=q->index;
    for(unsigned j=0;j<3;j++)wave->pos[j]=q->pos[j];
    wave->radius=q->radius;
    live_waves|=1u<<i;
    wave_light(a,q->index,q->pos);
    TRACE("[hh] wave row=%u req=%u mv=%u radius=%u pos=%d,%d,%d attrs=%x/%x crit=%d ko=%u",q->index,wave->contact.id,
          H(h,0x38),wave->radius,(int)q->pos[0],(int)q->pos[1],(int)q->pos[2],
          U(h,0x48),U(h,0x4c),(int)(int16_t)H(h,0x90),B(h,0x56));
    return true;
}
static void advance_waves(Word a,float step){
    unsigned out=0;
    for(unsigned j=0;j<pending_waves;j++){
        struct Request *q=waiting+j;
        if(q->area!=B(a,0x1054))continue;
        q->delay-=step;
        if(q->delay<=0.f&&(q->delay<=-q->life||start_wave(a,q)))continue;
        if(out!=j)waiting[out]=*q;
        ++out;
    }
    pending_waves=out;
}
static bool mark_contact(struct Contact *c,Word target){
    for(unsigned j=0;j<c->count;j++)if(c->target[j]==target)return false;
    if(c->count>=SUBJECTS)return false;
    c->target[c->count++]=target;
    return true;
}
static Word struck(Word a,Word work,Word target,Word type){
    if(a&&a==owner&&work&&type==1&&target&&B(work,0xb4)==1&&U(work,0xac)&&U(work,0xb0)==target){
        bool normal=work==a+0x3020&&swinging&&bound(a);
        struct Contact *hit=normal?&impact:0;
        if(!normal&&live_waves){
            unsigned i=(work-(Word)(uintptr_t)waves)/sizeof *waves;
            if(i<WAVES&&(live_waves&(1u<<i))&&work==(Word)(uintptr_t)waves[i].work)hit=&waves[i].contact;
        }
        bool same=hit&&hit->id==H(work,0x34);
        if(same&&normal&&haptic.remaining)pad_feedback(a,hit->index,F(a,0x500));
        if(same&&current_work(a,work)&&mark_contact(hit,target)){
            if(normal&&can_recoil[lookup[node]])
                recoil=(struct Recoil){a,target,node,hit->id,B(a,0x1054)};
            const struct Strike *s=(normal?weapon_hits:wave_hits)+hit->index;
            charge(&score,s->gain,infernal>0.f);
            float p[3];
            for(unsigned j=0;j<3;j++)p[j]=F(work,0x20+4*j);
            if(normal&&hit->index==25&&!anchor.target)tie(a,target,U(work,0xac),p);
            if(shock_time>0.f&&(normal||hit->index==0||hit->index==10))
                enqueue(a,12,p,PULLS_WAIT,PULLS_ACTIVE,0);
            TRACE("[hh] contact wave=%u row=%u req=%u target=%x point=%d,%d,%d gauge=%u",!normal,
                  hit->index,hit->id,target,(int)p[0],(int)p[1],(int)p[2],score.gauge);
#ifdef HH_TRACE
            /* Known isolated training targets only. A post-frame zero
               is ambiguous once GU consumes the pending amount. */
            Word vt=U(target,0),record=U(a,0x13c4);
            if(record&&(H(record,0x324)||H(record,0x328))&&
               (vt==base+0x17fe578||vt==base+0x17acaf4)&&U(vt,0x40c)==base+0x9d8b4){
                Word mgr=U(target,0x1428);
                if(mgr)TRACE("[hh] buildup wave=%u row=%u req=%u target=%x attrs=%x amount=%u scale100=%u poison=%u para=%u blast=%u seq=%u index=%u",
                    !normal,hit->index,hit->id,target,U(work,0x48),H(work,0x50),
                    (unsigned)(100*F(work,0x94)+.5f),H(mgr,0x4ca),H(mgr,0x4cc),H(mgr,0x4d0),
                    H(a,0x2522),B(a,0x2524));
            }
#endif
        }
        /* GU's Horn handler marks the latest note as a direct hit. Its
           predicate is specific to the player's own weapon attack. */
        if(hit&&!normal)return 0;
    }
    return call(0x11cac78,a,work,target,type);
}
/* The collision walker is still iterating when struck() is called.
   Let GU finish writing the contact result. Ask the W12 selector on
   the next action tick, only for the notified primary work. */
static bool recoil_due(Word a){
    if(!recoil.actor)return false;
    struct Recoil hit=recoil;
    recoil.actor=0;
    if(!a||a!=owner||hit.actor!=a||node!=hit.move||!can_recoil[lookup[node]]||
       !owns_hit(a)||impact.id!=hit.request||!bound(a)||!drawn(a)||action_locked(a)||
       U(a,0)!=base+VT||B(a,0x1054)!=hit.area||hit.area==0xff||B(a,0x2505)||
       (int16_t)H(a,0x13d6)<=0||B(a,0x3026)==255||!U(a,0x30cc)||
       U(a,0x30d0)!=hit.target||B(a,0x30d4)!=1||U(a,0x13c8))return false;
    Word eq=U(a,0x13c4);
    if(!eq||B(eq,0x4d4)!=12||B(eq,0x4d9)||U(U(a,0),0x26c)!=base+0x2a87a8)return false;
    Word result=call(0x2a87a8,a,0,0,0);
    TRACE("[hh] recoil src=%u request=%u raw=%u result=%u self=%u flags=%x",
          node,hit.request,B(a,0x3026),result,B(a,0x29dc),U(a,0x3050));
    return result==0||result==1||result==5;
}
/* +16b8bc prepends a work via +2c. A downstream consumer may also
   insert after that work or replace a sphere without changing the count.
   Retire only our links and unchanged cells, in reverse allocation order. */
struct WaveCell {
    Word work,actor,hts,shape[8];
    uint16_t request;
    uint8_t slot,area;
};
static void hold_links(Word mgr,unsigned mask){
    for(unsigned i=0;i<WAVES;i++)if(mask&(1u<<i))held_manager[i]=mgr;
    held_slots|=mask;
    live_waves&=~mask;
}
/* Only follow the currently installed manager. A complete walk also
   proves a peer has already removed any entries that were not found. */
static unsigned unlink_waves(Word mgr,unsigned added,Word *reserved){
    Word p=mgr+0x2020;
    for(unsigned j=0;j<4096;j++){
        Word h=U(p,0);
        if(!h)return 0;
        if(h<0x200000||h>=0xff000000||(h&3))break;
        unsigned i=(h-(Word)(uintptr_t)waves)/sizeof *waves;
        if(i<WAVES&&(added&(1u<<i))&&h==(Word)(uintptr_t)waves[i].work){
            if(U(h,0x2c)==h)break;
            U(p,0)=U(h,0x2c);
            U(h,0x2c)=0;
            added&=~(1u<<i);
            if(!added&&!reserved)return 0;
        }else{
            /* A peer can reference an unmodified sphere from anywhere
               in the list, even after the last link we inserted. */
            if(reserved&&B(h,5)&&U(h,0x84)){
                Word slot=U(h,0x1c);
                if(slot<MAX_SHAPES)reserved[slot>>5]|=1u<<(slot&31);
            }
            p=h+0x2c;
        }
    }
    if(reserved)reserved[0]=reserved[1]=~0u;
    return added;
}
static bool release_links(Word mgr){
    unsigned mask=0;
    for(unsigned i=0;i<WAVES;i++)if((held_slots&(1u<<i))&&held_manager[i]==mgr)mask|=1u<<i;
    if(!mask)return true;
    /* A later pass may have rebuilt the shape array. Only unlink the
       private work pointers. Never restore old shapes or an old count. */
    unsigned left=unlink_waves(mgr,mask,0);
    held_slots&=~(mask&~left);
    return !left;
}
static void retire_cells(Word mgr,const struct WaveCell *cells,unsigned count,unsigned added){
    if(!count&&!added)return;
    if(U(base,0x1857830)!=mgr){hold_links(mgr,added);return;}
    Word reserved[2]={0,0};
    unsigned left=unlink_waves(mgr,added,reserved);
    if(left){hold_links(mgr,left);return;}
    Word end=U(mgr,0x2830);
    if(end>MAX_SHAPES)return;
    while(count){
        const struct WaveCell *cell=cells+--count;
        unsigned n=cell->slot;
        Word h=cell->work;
        if(n>=end||(reserved[n>>5]&(1u<<(n&31)))||U(h,0x1c)!=n||
           H(h,0x34)!=cell->request||!same_owner(cell->actor,h)||B(h,7)!=cell->area||
           U(h,0x84)!=cell->hts||U(h,0x88)!=2||B(h,0x10)||B(h,0x6d)!=1)continue;
        Word shape=mgr+0x2030+n*32;
        unsigned k=0;
        while(k<8&&cell->shape[k]==U(shape,4*k))k++;
        if(k!=8)continue;
        B(shape,0)=0;
        if(n+1==end)U(mgr,0x2830)=--end;
    }
}
/* GU's time update and shape lookup are separate calls. A wave may
   outlive the motion that emitted it, but not its registered work. */
static bool ready_wave(Word a,unsigned i,Word h){
    return (live_waves&(1u<<i))&&H(h,0x34)==waves[i].contact.id&&current_work(a,h);
}
static Word dispatch_waves(Word mgr){
    Word roster=U(base,0x1885b58);
    Word a=roster?call(0x2772c4,roster,0,0,0):0;
    if(!a||a!=owner||mgr!=U(base,0x1857830)||U(a,0)!=base+VT||action_locked(a))
        return native_collision(mgr);
    if(!live_waves)return contact_pass(mgr,a);
    struct WaveCell cells[WAVES];
    unsigned count=0,added=0;
    for(unsigned i=0;i<WAVES;i++){
        unsigned bit=1u<<i;
        if(!(live_waves&bit))continue;
        if(mgr!=U(base,0x1857830)||a!=owner)break;
        struct Wave *wave=waves+i;
        Word h=(Word)(uintptr_t)wave->work;
        if(!ready_wave(a,i,h)){
            live_waves&=~bit;
            continue;
        }
        dispatch_slots|=bit;
        call(0x16919c,h,0,0,0);
        if(mgr!=U(base,0x1857830)||a!=owner)break;
        if(!ready_wave(a,i,h)){live_waves&=~bit;continue;}
        unsigned n=U(mgr,0x2830);
        if(n>=MAX_SHAPES)continue;
        call(0x1696fc,h,0,0,0);
        if(mgr!=U(base,0x1857830)||a!=owner)break;
        if(!ready_wave(a,i,h)){live_waves&=~bit;continue;}
        Word shape=mgr+0x2030+n*32;
        if(U(mgr,0x2830)!=n+1||U(h,0x1c)!=n||B(shape,0)!=1)continue;
        F(shape,4)=wave->radius;
        for(unsigned j=0;j<3;j++)F(shape,8+4*j)=wave->pos[j];
        struct WaveCell *cell=cells+count++;
        cell->work=h;cell->slot=n;cell->request=H(h,0x34);
        cell->actor=a;cell->hts=U(h,0x84);cell->area=B(h,7);
        for(unsigned j=0;j<8;j++)cell->shape[j]=U(shape,4*j);
        /* A peer can prepend its own work before insertion returns. */
        added|=bit;
        call(0x16b8bc,mgr,h,0,0);
    }
    Word result=(mgr==U(base,0x1857830)&&a==owner)?contact_pass(mgr,a):native_collision(mgr);
    retire_cells(mgr,cells,count,added);
    dispatch_slots=0;
    return result;
}
static Word process_collision(Word mgr){
    /* Same-manager reentry must not prepend the live list to itself.
       +2772c4 reads stage->local, which may already be unavailable. */
    static bool dispatching;
    if(dispatching||!mgr||mgr!=U(base,0x1857830))return native_collision(mgr);
    if(held_slots&&!release_links(mgr))return native_collision(mgr);
    if(!owner||(!live_waves&&!swap_pending)||context_changed())return native_collision(mgr);
    dispatching=true;
    Word result=dispatch_waves(mgr);
    dispatching=false;
    return result;
}
#ifdef HH_TRACE
/* Compare +177db8 input and the completed batch. GU clears +4dc shortly
   afterwards. Never add mount buildup here or touch the part flags. */
static struct {Word actor,target,state;unsigned req;} mount_probe;
static void inspect_jump(Word a,Word h,Word target,Word part){
    if(!part||h!=a+0x3020||impact.index!=16||!enemy_here(a,target))return;
    Word state=U(target,0x1428);
    if(!state||U(h,0xac)!=part)return;
    mount_probe.actor=a;mount_probe.target=target;mount_probe.state=state;mount_probe.req=H(h,0x34);
    unsigned mode=B(target,0x7583),flags=mode==0?0x200:mode==1?0x400:0x600;
    unsigned deny=(call(0x81558,target,0,0,0)!=0)|((call(0x813e0,target,0,0,0)!=0)<<1)|
                  ((call(0x80ef8,target,0,0,0)!=0)<<2);
    TRACE("[hh] mount-check req=%u tag=%u type=%x group=%u flags=%x need=%x deny=%u state=%x before=%u",
          mount_probe.req,B(h,0x3a),U(h,0x40),H(part,8),H(part,10),flags,deny,
          H(target,0x73e0),H(state,0x4dc));
}
static Word collision(Word mgr){
    mount_probe.actor=0;
    Word result=process_collision(mgr);
    Word a=mount_probe.actor,target=mount_probe.target;
    if(a&&owner==a&&enemy_here(a,target)&&U(target,0x1428)==mount_probe.state){
        TRACE("[hh] mount-final req=%u after=%u",mount_probe.req,H(mount_probe.state,0x4dc));
    }
    mount_probe.actor=0;
    return result;
}
#else
static Word collision(Word mgr){return process_collision(mgr);}
#endif
