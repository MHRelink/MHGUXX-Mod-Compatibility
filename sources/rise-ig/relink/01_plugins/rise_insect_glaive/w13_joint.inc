/* A paired attack has its own actor, trajectory and hit work. Scope the
 * movement override to the one local W13 shell while GU state 1/12 is
 * reserved for it. That native multi-hit state ignores automatic extract
 * writes at +11d3304. Thus a co-attack cannot overwrite a carried light.
 * The ordinary shell update still handles marks, collision and wing pose. */
typedef Word (*InsectTick)(Word);
static InsectTick stock_insect_step;
#include "w13_extract.inc"
#include "w13_dust.inc"
struct KinPair {
    const struct KinAct *row;
    Word kin,gear;
    unsigned species,area,id,request,code,actual;
    bool active,open,contact,joined,charged;
    float frame,ox,oy,oz;
    struct KinRegistration registration;
    unsigned power;
    Word descriptor;
};
static struct KinPair pair;
static const struct KinAct *kin_action(unsigned id){
    for(unsigned i=0;i<ARRAY_SIZE(kin_acts);i++)if(kin_acts[i].node==id)return kin_acts+i;
    return 0;
}
static bool kin_reserved(Word a){
    Word k=pair.kin;
    return a&&a==owner&&k&&B(a,0x1054)==pair.area&&kin_owner_is(a,k,pair.descriptor)&&
           H(k,0x15bc)==1&&H(k,0x15be)==12&&!B(k,5)&&H(k,0x13dc)==pair.id&&
           (!B(k,0x13ad)||(pair.open&&throw_work(k,k+0x13a8)&&same_kin_row(k+0x13a8,pair.registration)));
}
static bool kin_current(Word a){
    return kin_reserved(a)&&pair.active&&pair.row&&pair.row->node==node&&bound(a)&&
           U(a,0x13c4)==pair.gear&&ig_species(a)==pair.species&&
           !B(a,0x31e0)&&!blocked()&&(int16_t)H(a,0x13d6)>0;
}
static bool kin_our_hit(Word a){
    Word h=pair.kin+0x13a8;
    return pair.open&&kin_reserved(a)&&throw_work(pair.kin,h)&&same_kin_row(h,pair.registration);
}
static void kin_close(Word a){
    if(kin_our_hit(a)&&B(pair.kin,0x13ad))call(0x4a24b8,pair.kin,0,0,0);
    pair.open=false;
}
/* GU can change the carry byte while closing a hit or switching the
   shell to 0/2. Never replace a delivery already accepted by GU. */
static bool kin_can_carry(Word a){
    return a&&a==owner&&H(a,0x2506)<512&&pair.gear==U(a,0x13c4)&&
           pair.species==ig_species(a)&&!(extracts(a)&1)&&!B(a,0x3350)&&
           (int16_t)H(a,0x13d6)>0;
}
static void kin_finish(Word a){
    if(pair.active&&pair.row&&kin_reserved(a)){
        Word k=pair.kin;
        unsigned code=pair.code;
        bool extra=code&&kin_can_carry(a);
        kin_close(a);
        /* GU returns to the wrist, then +11d3350 transfers the carried
           code at the real 0/2 -> 0/3 transition. */
        if(kin_reserved(a))call(0x480af4,k,0,2,0);
        if(extra&&pair.code==code&&pair.kin==k&&kin_can_carry(a)&&hit_actor(a,pair.gear)&&
           kin_owner_is(a,k,pair.descriptor)&&B(a,0x1054)==pair.area&&H(k,0x13dc)==pair.id&&
           !B(k,0x13ad)&&H(k,0x15bc)==0&&H(k,0x15be)==2)
            call(0x11d3304,a,code,0,0);
        TRACE("[ig] joint return mot=%u req=%u f1000=%u n=%u carry=%u",pair.row->mot,pair.request,
              (unsigned)(1000.f*pair.frame),node,B(a,0x3350));
    }
    pair.row=0;pair.kin=0;pair.gear=0;
    pair.active=pair.open=pair.contact=pair.joined=pair.charged=false;
    pair.id=pair.request=pair.code=0;
}
static void kin_harvest(Word a,Word target,Word part){
    if(!pair.row||pair.row->mot<187||!kin_current(a)||pair.code||!part||!target||
       (extracts(a)&1)||B(a,0x3350))return;
    Word data=U(target,0x75ec);
    if(!data||!U(data,0x68))return;
    unsigned id=pair.id,part_no=B(part,8);
    unsigned code=call(0x71214,target,part_no,0,0);
    if(pair.code||pair.id!=id||!kin_current(a)||!kin_can_carry(a))return;
    if(code>=1&&code<=4)pair.code=code;
    TRACE("[ig] joint harvest mot=%u target=%x part=%u code=%u",pair.row->mot,target,part_no,pair.code);
}
static void kin_contact(Word a){
    if(pair.contact||!kin_current(a)||!kin_our_hit(a))return;
    Word h=pair.kin+0x13a8;
    if(B(h,0xb4)!=1||!U(h,0xac)||!U(h,0xb0))return;
    pair.contact=true;
    extract_progress(a,h,pair.row->mot);
    if(pair.charged&&(pair.actual==48||pair.actual==49)&&kin_bonus[pair.species]==KQ_MULTI)
        burst_begin(a,pair.kin,1,pair.power);
    kin_harvest(a,U(h,0xb0),U(h,0xac));
    TRACE("[ig] joint hit n=%u mot=%u req=%u id=%u target=%x part=%u hp=%d",
          node,pair.row->mot,pair.actual,pair.id,U(h,0xb0),B(U(h,0xac),8),(int)U(U(h,0xb0),0x17b0));
}
static bool kin_open(Word a,unsigned request){
    Word k=pair.kin,h=k+0x13a8;
    if(request==46&&pair.charged)request=48;
    if(pair.request==request)return true;
    kin_close(a);
    pair.request=request;pair.actual=0;pair.contact=false;
    if(!request)return true;
    if(!kin_current(a)||B(h,5))return false;
    call(0x4816c0,k,0,0,0);
    if(!kin_owner_is(a,k,pair.descriptor)||!B(h,5)||!throw_work(k,h)||H(h,0x34)==pair.id)return false;
    pair.id=H(h,0x34);
    pair.registration=kin_row(h);
    pair.open=true;
    unsigned power=H(h,0x38);
    if(!power||power>=4096)return false;
    pair.power=power;
    unsigned actual=request+((U(h,0x40)&3)==1);
    pair.actual=actual;
    const struct KinHit *spec=kin_hits+actual;
    unsigned points=(power*spec->mv+GU_KIN_BASE/2)/GU_KIN_BASE;
    H(h,0x38)=points?points:1;
    B(h,0x56)=spec->ko;
    B(h,0x59)=spec->drain;
    if(request==48)F(h,0x94)*=.01f*spec->element;
    F(h,0x98)*=spec->part*.01f;
    TRACE("[ig] joint open n=%u mot=%u f=%u req=%u id=%u power=%u mv=%u",
          node,pair.row->mot,(unsigned)pair.frame,actual,pair.id,power,H(h,0x38));
    return true;
}
static unsigned kin_window(const struct KinAct *row,float t){
    for(unsigned i=0;i<row->n;i++){
        unsigned request=row->req+2*i;
        const struct KinHit *s=kin_hits+request;
        if(t>=s->start&&(!s->len||t<s->start+s->len))return request;
    }
    return 0;
}
static void kin_follow(Word a){
    const struct KinAct *r=pair.row;
    Word k=pair.kin;
    float t=clampf(pair.frame-r->start,0.f,r->end);
    unsigned i=(unsigned)t;
    const int16_t *p=ig_path[r->base+i],*q=i<r->end?ig_path[r->base+i+1]:p;
    float u=t-i;
    float x=(r->x+p[0]+u*(q[0]-p[0]))/16.f;
    float y=(r->y+p[1]+u*(q[1]-p[1]))/16.f;
    float z=(r->z+p[2]+u*(q[2]-p[2]))/16.f;
    unsigned yaw=H(a,0xfec);
    float s=hm_hud_sine(yaw),c=hm_hud_sine(yaw+16384);
    float wx=F(a,0x40)+c*x+s*z,wy=F(a,0x44)+y,wz=F(a,0x48)+c*z-s*x;
    float dx=wx-F(k,0x1000),dy=wy-F(k,0x1004),dz=wz-F(k,0x1008);
    float plane=wire_length(dx,0,dz);
    if(!(plane>=0&&plane<1500&&dy>-1500&&dy<1500)){kin_finish(a);return;}
    if(plane>.1f||dy>.1f||dy<-.1f){
        U(k,0xfe8)=wire_aim_heading(-dy,plane,0);
        U(k,0xfec)=wire_aim_heading(dx,dz,yaw);
        U(k,0xff0)=0;
    }
    F(k,0x40)=wx;F(k,0x44)=wy;F(k,0x48)=wz;F(k,0x4c)=0;
    if(call(0x481a78,k,0,0,0)||!kin_current(a)||!kin_open(a,kin_window(r,t)))kin_finish(a);
}
/* The wrist is off the optical axis. Steer the initial departure toward
   the ray, then let GU finish at the unchanged far endpoint. Preserve
   native contact, speed, interception and changes of destination. */
static Word sight_step(Word k){
    sight_apply(k);
    if(!k||sight.link.insect!=k||!sight.launched)return stock_delivery(k);
    float dx=sight.x-F(k,0x40),dy=sight.y-F(k,0x44),dz=sight.z-F(k,0x48);
    float ahead=dx*sight.dx+dy*sight.dy+dz*sight.dz;
    float depth=SIGHT_RANGE-ahead;
    if(!(depth<SIGHT_RELEASE&&depth> -110.f)||F(k,0x15c0)!=sight.x||
       F(k,0x15c4)!=sight.y||F(k,0x15c8)!=sight.z){
        sight.link.insect=0;return stock_delivery(k);
    }
    if(B(k,5)!=2)return stock_delivery(k);
    Word yaw=U(k,0xfec);
    /* Keep the steering point ahead as the shell crosses the axis. */
    float lead=clampf(10.f*F(k,0x1c),10.f,60.f);
    float back=clampf(ahead-lead,0.f,SIGHT_RANGE-SIGHT_JOIN);
    dx-=back*sight.dx;dy-=back*sight.dy;dz-=back*sight.dz;
    Word up=wire_aim_heading(-dy,wire_length(dx,0,dz),0);
    Word side=wire_aim_heading(dx,dz,yaw);
    U(k,0xfe8)=up;U(k,0xfec)=side;
    Word result=stock_delivery(k);
    if(same_kin_link(owner,&sight.link)&&H(k,0x15bc)==1&&H(k,0x15be)<=1&&B(k,5)==2){
        /* GU updates yaw during travel but keeps the initial pitch. Leave a
           safe course even if the player cancels before the next tick. */
        if(U(k,0xfe8)==up&&F(k,0x15c0)==sight.x&&F(k,0x15c4)==sight.y&&F(k,0x15c8)==sight.z){
            dx=sight.x-F(k,0x40);dy=sight.y-F(k,0x44);dz=sight.z-F(k,0x48);
            U(k,0xfe8)=wire_aim_heading(-dy,wire_length(dx,0,dz),0);
        }
        if(U(k,0xfec)==side)U(k,0xfec)=yaw;
    }
    return result;
}
static Word kin_motion(Word k){
    if(!pair.active||!k||pair.kin!=k){
        if(quick_hold(k)||dust_hold(k))return k;
        Word result=sight_step(k);
        if(quick.mode&&quick.kin==k&&owner)quick_prepare(owner);
        return result;
    }
    Word a=owner;
    if(!kin_current(a)){
        kin_finish(a);
        return stock_insect_step(k);
    }
    kin_follow(a);
    return k;
}
static bool kin_detach(Word a){
    Word k=U(a,0x3338);
    const struct KinAct *r=pair.row;
    if(!bound(a)||blocked()||B(a,0x31e0)||!throw_owner(a,k)||!at_arm(a)||
       B(a,0x3350)||B(k,0x13ad)||B(a,0x1054)==255||U(U(k,0),0x48)!=base+0x45884)return false;
    unsigned type=ig_species(a);
    if(r->mot<186&&(extracts(a)!=7||insect_family[type]!=3||(int16_t)H(a,0x3340)<=0))return false;
    /* The same bone as the GU launch at 1/0. The wrist translation
       in k+0x40 is local, so it cannot be used as the first sweep. */
    Word map=U(k,0x498),bones=U(k,0x494);
    if(!map||!bones||B(map,1)==255)return false;
    Word socket=bones+160*B(map,1)+64;
    float x=F(socket,0),y=F(socket,4),z=F(socket,8);
    float reach=wire_length(x-F(a,0x40),y-F(a,0x44),z-F(a,0x48));
    if(!(reach>=0&&reach<700))return false;
    /* Enter GU's local multi-hit shell state, detach exactly as at
       +482924, and retain its normal wing loop. We supply motion, fees
       and requests only during this paired action. */
    pair.descriptor=U(k,0x136c);
    call(0x480af4,k,1,12,0);
    if(!kin_owner_is(a,k,pair.descriptor)||H(k,0x15bc)!=1||H(k,0x15be)!=12||B(k,5))return false;
    pair.kin=k;pair.area=B(a,0x1054);pair.species=type;pair.gear=U(a,0x13c4);
    pair.id=H(k,0x13dc);pair.active=true;
    if(r->mot==186)pair.charged=quick_slash(a,k);
    call(0x45884,k,0,(Word)-1,0);
    if(!kin_reserved(a))return false;
    call(0x47f7b4,k,0,0,0);
    if(!kin_reserved(a))return false;
    call(0x480390,k,2,0,0);
    if(!kin_reserved(a))return false;
    F(k,0x40)=F(k,0x1000)=x;
    F(k,0x44)=F(k,0x1004)=y;
    F(k,0x48)=F(k,0x1008)=z;
    F(k,0x4c)=F(k,0x100c)=0;
    if(r->cost)call(0x11d2698,a,-(int)r->cost,0,0);
    TRACE("[ig] joint enter n=%u mot=%u f=%u species=%u cost=%u stam=%u",
          node,r->mot,(unsigned)pair.frame,type,r->cost,H(a,0x3340));
    return true;
}
static void kin_progress(Word a,float f){
    const struct KinAct *r=pair.row;
    if(!r)return;
    pair.frame=f;
    if(!pair.active){
        if(f<r->start)return;
        if(f>r->start+r->end||!kin_detach(a)){kin_finish(a);return;}
    }
    /* advance() samples f+dt before playing the successor. On the last
       tick even a tiny overshoot must preserve the same request. */
    bool continues=r->mot==173||r->mot==174||r->mot==175||r->mot==177||r->mot==186||r->mot==187;
    if(!kin_current(a)||(!continues&&f>r->start+r->end))kin_finish(a);
}
static bool kin_waiting(Word a){
    return pair.joined&&pair.area==B(a,0x1054)&&kin_owner_is(a,pair.kin,pair.descriptor)&&
           U(a,0x13c4)==pair.gear&&ig_species(a)==pair.species&&
           !B(a,0x31e0)&&!blocked()&&bound(a);
}
static void kin_reel(Word a,float dt){
    if(!kin_waiting(a)||(node!=4106&&node!=4108)){kin_finish(a);return;}
    if(dt>0&&dt<=6)supplement_reel(pair.kin,dt,SLASH_RETURN_SPEED,&pair.ox,&pair.oy,&pair.oz);
}
static void kin_transition(Word a,unsigned prev,unsigned id,float f){
    const struct KinAct *r=kin_action(id);
    bool seal=r&&id==4154&&prev==4045;
    if(r&&pair.active&&pair.row&&pair.row->node==prev&&kin_reserved(a)&&
       (seal||pair.row->mot==r->p0||pair.row->mot==r->p1)){
        pair.row=r;
        kin_progress(a,f);
        return;
    }
    bool joined=kin_waiting(a);
    kin_finish(a);
    if(!r)return;
    /* A nearby native Kinsect may return on the prestart. It must be
       back before the lunge, including any previous extract delivery. */
    int arm=r->mot==186?arm_status(a):1;
    if(arm<0)return;
    if(!arm){
        Word k=U(a,0x3338);
        if(!throw_owner(a,k)||blocked())return;
        float d=wire_length(F(k,0x40)-F(a,0x40),F(k,0x44)-F(a,0x44),F(k,0x48)-F(a,0x48));
        if(d<=SLASH_REACH_BACK){
            pair.descriptor=U(k,0x136c);
            if((H(k,0x15bc)||H(k,0x15be)!=2)&&!order(a,0))return;
            if(!kin_owner_is(a,k,pair.descriptor))return;
            if(H(k,0x15bc)==0&&H(k,0x15be)==2){
                pair.kin=k;pair.area=B(a,0x1054);pair.joined=true;
                pair.gear=U(a,0x13c4);pair.species=ig_species(a);
                pair.ox=F(k,0x40);pair.oy=F(k,0x44);pair.oz=F(k,0x48);
            }
        }
        return;
    }
    if(r->p0&&!(r->mot==187&&joined&&(prev==4106||prev==4108)&&at_arm(a)))return;
    pair.row=r;kin_progress(a,f);
}
