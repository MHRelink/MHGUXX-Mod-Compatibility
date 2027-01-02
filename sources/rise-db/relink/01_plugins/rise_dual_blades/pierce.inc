/* The wire and both damage requests follow a BDD shape. Each contact
 * queues a separate, short-lived work item in GU's collision pass. */
enum { BALLS=16, HIT_SHAPES=64, REMOTE_SPHERE=23, BIND_WARN=2500, BIND_RANGE=3000 };
static struct Bind {
    struct Anchor mark,surface;
    unsigned count,pending,area;
    float time,echo;
    bool far;
} pins[BIND_LIMIT];
static void pin_view(struct BindView *view){
    for(unsigned i=0;i<BIND_LIMIT;i++){
        const struct Bind *p=pins+i;
        view[i]=(struct BindView){p->mark.target?p->time/BIND_TIME:0.f,p->count,p->far};
    }
}
static struct Anchor staged_pin,staged_surface;
struct SilkBall {
    _Alignas(16) Word work[WORK_BYTES/4];
    struct Anchor anchor,surface;
    unsigned active,final,slot;
    float radius;
};
static struct SilkBall balls[BALLS];
static unsigned live_balls;
static Word (*native_collision)(Word);
static void forget_wires(void){
    staged_pin.target=0;
    for(unsigned i=0;i<BIND_LIMIT;i++)pins[i].mark.target=0;
    for(unsigned i=0;i<BALLS;i++)balls[i].active=0;
    live_balls=0;
}
static void pierce_contact(Word a,Word target,Word work,unsigned index){
    /* The initiating request (0) is excluded by callbackAttackPlayer.
       A missed second cast must not detach either active kunai. */
    if((node==4256||node==4260)&&strikes[index].id==0){
        if(staged_pin.target)return;
        if(anchor_at(&staged_pin,a,target,work)){
            staged_surface=staged_pin;
            if(!seat_pin(&staged_surface,target,U(work,0xac),work+0x20,a))
                staged_surface=staged_pin;
            TRACE("[db] pin staged target=%x joint=%u shape=%x",target,staged_pin.joint,U(work,0xac));
        }
        return;
    }
    for(unsigned i=0;i<BIND_LIMIT;i++){
        struct Bind *p=pins+i;
        if(target==p->mark.target&&p->time>0&&p->area==B(a,0x1054)){
            p->pending++;p->count++;
        }
    }
}
static bool add_ball(Word a,const struct Bind *p,bool final){
    unsigned i=0;
    while(i<BALLS&&balls[i].active)i++;
    if(i==BALLS)return false;
    struct SilkBall *b=balls+i;
    Word h=(Word)(uintptr_t)b->work;
    /* GU allocates global attack ids and equipment modifiers in
       2b7240. Borrow one channel between updates and restore the entire
       state before GU can read either of the real hands. */
    Word temp=a+0x3020;
    Word saved[WORK_BYTES/4];
    for(unsigned j=0;j<ARRAY_SIZE(saved);j++)saved[j]=U(temp,j*4);
    call(0x2b7240,a,0,1,0);
    for(unsigned j=0;j<ARRAY_SIZE(saved);j++){
        b->work[j]=U(temp,j*4);
        U(temp,j*4)=saved[j];
    }
    U(h,0x2c)=0;
    U(h,0x30)&=~(8u|0x200u);
    U(h,0x30)|=NO_SHARP_COST;
    H(h,0x38)=final?BIND_MV+p->count*BIND_ADD:BIND_EXTRA;
    B(h,0x56)=B(h,0x57)=B(h,0x59)=B(h,0x6c)=0;
    F(h,0x94)=F(h,0x5c)=0;
    db_no_ailment(h);
    F(h,0x60)=(final?BIND_FINISH_DURATION:BIND_EXTRA_DURATION)+delta(a);
    U(h,0x88)=REMOTE_SPHERE;
    U(h,0xac)=U(h,0xb0)=B(h,0xb4)=0;
    B(h,5)=1;
    b->anchor=p->mark;b->surface=p->surface;
    b->radius=final?100.f:10.f;
    b->active=1;b->final=final;b->slot=(unsigned)(p-pins);
    live_balls++;
    TRACE("[db] pin request final=%u id=%u mv=%u count=%u slot=%u",final,H(h,0x34),H(h,0x38),p->count,(unsigned)(p-pins));
    return true;
}
static void pin_entry(Word a,unsigned id){
    if(id==4256||id==4260)staged_pin.target=0;
    if((id!=4257&&id!=4259)||!staged_pin.target||!live_enemy(a,staged_pin.target))return;
    struct Bind *p=pins;
    for(unsigned i=0;i<BIND_LIMIT;i++){
        if(!pins[i].mark.target){p=pins+i;break;}
        if(pins[i].time<p->time)p=pins+i;
    }
    if(p->mark.target){
        TRACE("[db] pin replace slot=%u count=%u ticks_left=%d",(unsigned)(p-pins),p->count,(int)p->time);
        if(!add_ball(a,p,true))return;
    }
    p->mark=staged_pin;p->surface=staged_surface;
    p->area=B(a,0x1054);p->time=BIND_TIME;p->echo=0;p->count=p->pending=0;p->far=false;
    staged_pin.target=0;
    silk_note(a,SND_bite);
    TRACE("[db] pin start joint=%u time=%u slot=%u",p->mark.joint,BIND_TIME,(unsigned)(p-pins));
}
static void pin_step(Word a,float dt){
    if(dt<=0)return;
    for(unsigned i=0;i<BIND_LIMIT;i++){
        struct Bind *p=pins+i;
        if(!p->mark.target)continue;
        float pos[3];
        if(p->area!=B(a,0x1054)||!locate(a,&p->mark,pos)){
            TRACE("[db] pin release target unavailable slot=%u",i);
            p->mark.target=0;continue;
        }
        float d=wire_length(pos[0]-F(a,0x40),pos[1]-F(a,0x44),pos[2]-F(a,0x48));
        p->far=d>=BIND_WARN;
        if(p->echo>0)p->echo-=dt;
        while(p->pending&&add_ball(a,p,false))p->pending--;
        p->time-=dt;
        if(!p->pending&&(p->time<=0.f||d>=BIND_RANGE)){
            TRACE("[db] pin finish count=%u gap=%d ticks_left=%d slot=%u",p->count,(int)d,(int)p->time,i);
            if(add_ball(a,p,true))p->mark.target=0;
        }
    }
}
static void drop_ball(struct SilkBall *b){
    if(b->active){b->active=0;live_balls--;}
}
static bool insert_overlap(Word manager,Word a){
    struct Contact *c=contacts+2;
    if(!c->live)return false;
    Word h=overlap();
    if(!bound(a)||U(h,0xc)!=a||U(h,0x84)!=U(a,0x319c)||!U(h,0x84)||B(h,7)!=B(a,0x1054)){
        c->live=false;return false;
    }
    call(0x16919c,h,0,0,0);
    if(!B(h,5)){c->live=false;return false;}
    unsigned n=U(manager,0x2830);
    if(n>=HIT_SHAPES)return false;
    call(0x1696fc,h,0,0,0);
    if(U(manager,0x2830)!=n+1||U(h,0x1c)!=n)return false;
    call(0x16b8bc,manager,h,0,0);
    return U(manager,0x2020)==h;
}
#include "redirection.inc"
static Word sphere_pass(Word manager){
    bool check=wirefall_start||swap_pending||redirection.align;
#ifdef DB_TRACE
    check|=recovering(node)||redirection.automatic;
#endif
    bool observe=db_v.challenge&&db_v.actor==owner;
    if(!owner||(!check&&!observe&&!live_balls&&!contacts[2].live)||!manager||manager!=U(base,0x1857830))return native_collision(manager);
    Word roster=U(base,0x1885b58),a=roster?call(0x2772c4,roster,0,0,0):0;
    if(!a||a!=owner||U(a,0)!=base+VT)return native_collision(manager);
    if(!check&&!live_balls&&!contacts[2].live)return contact_pass(manager,a);
    /* The recovery input runs after GU collision. Its first collision
       can see the native timer already decremented. Align once only. */
    if(check){
        /* Like Wirefall this move binds after collision. The next pass
           is the first at F0. Align the native timer only on that pass. */
        if(redirection.align){
            if(redirection.automatic&&bound(a)&&F(a,0x500)<1.f&&F(a,0x2b40)<PIONEER_INV)
                F(a,0x2b40)=PIONEER_INV;
            redirection.align=false;
        }
#ifdef DB_TRACE
        if(redirection.automatic&&bound(a)&&(F(a,0x500)<2.f||(F(a,0x500)>=26.f&&F(a,0x500)<30.f)))
            TRACE("[db] recoil contact node=%u f100=%u inv100=%u",node,
                (unsigned)(F(a,0x500)*100+.5f),(unsigned)(F(a,0x2b40)*100+.5f));
#endif
        if(recovering(node)&&bound(a)){
            if(wirefall_start&&F(a,0x500)<=1.001f&&F(a,0x2b40)<special[node].inv)
                F(a,0x2b40)=special[node].inv;
            TRACE("[db] recovery contact node=%u f100=%u inv100=%u",node,
                  (unsigned)(F(a,0x500)*100+.5f),(unsigned)(F(a,0x2b40)*100+.5f));
        }
        wirefall_start=false;
        if(!live_balls&&!contacts[2].live)return contact_pass(manager,a);
    }
    Word head=U(manager,0x2020),size=U(manager,0x2830);
    bool extra=insert_overlap(manager,a);
    unsigned added=0;
    for(unsigned i=0;i<BALLS;i++){
        struct SilkBall *b=balls+i;
        if(!b->active)continue;
        Word h=(Word)(uintptr_t)b->work;
        float pos[3];
        if(U(h,0xc)!=a||U(h,0x84)!=U(a,0x319c)||!U(h,0x84)||B(h,7)!=B(a,0x1054)||!locate(a,&b->anchor,pos)){
            drop_ball(b);continue;
        }
        call(0x16919c,h,0,0,0);
        if(!B(h,5)){drop_ball(b);continue;}
        unsigned n=U(manager,0x2830);
        if(n>=HIT_SHAPES)continue;
        call(0x1696fc,h,0,0,0);
        Word shape=manager+0x2030+n*32;
        if(U(manager,0x2830)!=n+1||U(h,0x1c)!=n||B(shape,0)!=1)continue;
        F(shape,4)=b->radius;
        for(unsigned k=0;k<3;k++)F(shape,8+k*4)=pos[k];
        call(0x16b8bc,manager,h,0,0);
        if(U(manager,0x2020)==h)added|=1u<<i;
    }
    Word top=U(manager,0x2020),limit=U(manager,0x2830);
    Word result=contact_pass(manager,a);
    if(U(manager,0x2020)==top)U(manager,0x2020)=head;
    else if(added||extra){
        Word p=manager+0x2020;
        for(unsigned j=0;U(p,0)&&j<4096;j++){
            Word h=U(p,0);
            unsigned i=(h-(Word)(uintptr_t)balls)/sizeof *balls;
            if((extra&&h==overlap())||(i<BALLS&&(added&(1u<<i))&&h==(Word)(uintptr_t)balls[i].work))
                U(p,0)=U(h,0x2c);
            else p=h+0x2c;
        }
    }
    if(extra)U(overlap(),0x2c)=0;
    if(U(manager,0x2830)==limit&&limit<=HIT_SHAPES){
        for(unsigned j=size;j<limit;j++)B(manager,0x2030+j*32)=0;
        U(manager,0x2830)=size;
    }
    for(unsigned i=0;i<BALLS;i++)if(added&(1u<<i)){
        struct SilkBall *b=balls+i;
        Word h=(Word)(uintptr_t)b->work;
        U(h,0x2c)=0;
        if(B(h,0xb4)==1&&U(h,0xac)&&U(h,0xb0)){
            TRACE("[db] pin hit final=%u id=%u mv=%u target=%x expected=%x attr=%x high=%x base=%u eligible=%u",
                  b->final,H(h,0x34),H(h,0x38),U(h,0xb0),b->anchor.target,U(h,0x48),U(h,0x4c),H(h,0x50),B(h,0x6d));
            if(U(h,0xb0)==b->anchor.target){
                struct Bind *p=pins+b->slot;
                if(!b->final&&p->mark.target==b->anchor.target&&p->mark.joint==b->anchor.joint)
                    p->echo=12.f;
                fx_finish_pin(a,&b->surface,b->slot,b->final);
                silk_note(a,b->final?SND_snap:SND_pluck);
            }
            if(b->final&&U(h,0xb0)==b->anchor.target){
                static const struct Strike end={.pad=BIND_PAD,.cam=BIND_CAMERA};
                contact_feedback(a,&end);
            }
            drop_ball(b);
        }
    }
    return result;
}
