/* The GU shell remains the actual weapon. Charging is local to its
   equipment, owner and room. The native HP, carry and docking operations
   are not synthesized from a full gauge or a selected target. */
enum { KQ_FULL=6000,KQ_QUICK=9,KQ_HOVER=10,KQ_MULTI=8 };
enum KinFlight { KQ_NONE,KQ_NORMAL,KQ_PIERCE,KQ_BACK,KQ_BURST };
static struct Quick {
    Word actor,kin,gear;
    unsigned area,species;
    float wrist,hover;
    bool accelerated;
    unsigned mode,prior,id,request,count;
    float age,delay;
    bool open;
    struct KinRegistration registration;
    uint16_t original,boost;
    uint8_t ko,drain;
    float element;
    Word descriptor;
} quick;
static bool quick_owns(Word a,Word k){
    return k&&quick.actor==a&&quick.kin==k&&hit_actor(a,quick.gear)&&
           B(a,0x1054)==quick.area&&kin_owner_is(a,k,quick.descriptor)&&ig_species(a)==quick.species;
}
static bool quick_row(Word k){
    Word h=k+0x13a8;
    return H(h,0x34)==quick.id&&same_kin_row(h,quick.registration)&&
           throw_work(k,h)&&H(h,0x38)==quick.boost;
}
static void quick_close(Word a,bool close){
    Word k=quick.kin,h=k+0x13a8;
    if(quick.open&&a&&quick.actor==a&&a==owner&&B(a,0x1054)==quick.area&&
       U(a,0x13c4)==quick.gear&&kin_owner_is(a,k,quick.descriptor)&&quick_row(k)){
        if(close&&B(h,5))call(0x4a24b8,k,0,0,0);
        if(kin_owner_is(a,k,quick.descriptor)&&quick_row(k)){
            H(h,0x38)=quick.original;
            B(h,0x56)=quick.ko;B(h,0x59)=quick.drain;
            F(h,0x94)=quick.element;
        }
    }
    quick.open=false;
}
static void quick_stop(Word a){
    if(quick.open)quick_close(a,quick.mode==KQ_BACK||quick.count>0);
    quick.mode=KQ_NONE;
    quick.count=0;quick.age=quick.delay=0;
}
static void quick_clear(Word a){
    quick_stop(a);
    quick.actor=quick.kin=quick.gear=0;quick.wrist=quick.hover=0;
    quick.species=0;quick.accelerated=false;
}
static bool dust_launching(Word k);
static bool quick_can_hover(Word k){
    if(H(k,0x15bc)==0)return H(k,0x15be)<=1;
    /* +482904 sets 1/0 phase 0 before the first Kinsect update. The
       hunter can receive the chord in that interval. Both attack slots
       must be idle because +480af4 clears both. Leave 1/2 to phase 1
       and the same confirmed hit check in dust_launching. */
    if(H(k,0x15bc)==1&&(B(k,5)==1||(!B(k,5)&&!H(k,0x15be)))&&
       !B(k,0x13ad)&&!B(k,0x1465)&&dust_launching(k))return true;
    return H(k,0x15bc)==1&&H(k,0x15be)<=1&&B(k,5)>=2;
}
static bool insect_skill_ready(Word a){
    Word k=U(a,0x3338);
    if(!hit_actor(a,U(a,0x13c4))||!throw_owner(a,k)||(int16_t)H(a,0x3340)<=0||B(a,0x31e0)||
       blocked()||!quick_can_hover(k)||recall.waiting||glide.insect||awake.thrown)return false;
    if(dust_ready(a,k))return true;
    return kin_bonus[ig_species(a)]==KQ_HOVER&&quick_owns(a,k)&&!quick.accelerated&&
           quick.hover<KQ_FULL;
}
static void insect_skill_start(Word a){
    if(!insect_skill_ready(a))return;
    Word k=U(a,0x3338);
    if(dust_ready(a,k)){dust_begin(a,k);return;}
    quick_stop(a);
    /* GU 0/0 keeps the detached shell and its mark. Its entry takes
       care of the wings. Hold just the idle subphase at the chosen spot. */
    if(U(k,0x15bc)!=0)call(0x480af4,k,0,0,0);
    if(!quick_owns(a,k)||U(k,0x15bc)!=0||B(k,0x13ad))return;
    quick.accelerated=true;
    TRACE("[ig] quick hover i=%u charge=%u carry=%u",quick.species,(unsigned)quick.hover,B(a,0x3350));
}
static bool quick_hold(Word k){
    if(!quick.accelerated||quick.kin!=k||!quick_owns(owner,k))return false;
    return !U(k,0x15bc)&&B(k,5)==1&&!B(k,0x13ad)&&(int16_t)H(owner,0x3340)>0&&
           !B(owner,0x31e0)&&H(owner,0x2506)!=64;
}
static bool quick_slash(Word a,Word k){
    if(!quick_owns(a,k))return false;
    bool charged=quick.wrist>=KQ_FULL;
    quick_stop(a);quick.wrist=quick.hover=0;quick.accelerated=false;
    return charged;
}
static void skill_order(Word a,Word k,unsigned request,unsigned prior,bool home){
    if(!quick_owns(a,k))return;
    bool full=quick.wrist>=KQ_FULL,hover=quick.hover>=KQ_FULL;
    unsigned bonus=kin_bonus[quick.species];
    if(request==1&&node==4215)awake.chain=home&&full&&bonus==KQ_MULTI;
    quick_stop(a);quick.accelerated=false;
    quick.wrist=0;
    if(!request&&hover&&bonus==KQ_HOVER&&node==4144&&H(k,0x15bc)==0&&H(k,0x15be)==2){
        quick.mode=KQ_BACK;
        quick.wrist=KIN_ARM_RESUME*60;
    }else if(request==1&&node==4146&&arm_status(a)==0){
        if(home&&full)quick.mode=bonus==KQ_MULTI?KQ_BURST:KQ_NORMAL;
        else if(!home&&hover&&bonus==KQ_HOVER)quick.mode=KQ_PIERCE;
    }
    quick.hover=0;quick.prior=prior;
    if(quick.mode)TRACE("[ig] quick order i=%u mode=%u n=%u before=%u home=%u",quick.species,
                        quick.mode,node,prior,home);
}
static bool quick_phase(Word k){
    if(quick.mode==KQ_BACK)return H(k,0x15bc)==0&&H(k,0x15be)==2&&B(k,5)==1;
    return H(k,0x15bc)==1&&H(k,0x15be)<=1&&B(k,5)==2;
}
static bool quick_apply(Word k,unsigned req){
    Word h=k+0x13a8;
    unsigned raw=H(h,0x38);
    if(!B(h,5)||!throw_work(k,h)||!raw||raw>=4096||H(h,0x34)==quick.prior||B(h,0xb4))return false;
    unsigned actual=req+((U(h,0x40)&3)==1);
    const struct KinHit *spec=kin_hits+actual;
    quick.id=H(h,0x34);quick.request=actual;
    quick.registration=kin_row(h);
    quick.original=raw;quick.ko=B(h,0x56);quick.drain=B(h,0x59);quick.element=F(h,0x94);
    unsigned mv=(raw*spec->mv+GU_KIN_BASE/2)/GU_KIN_BASE;
    H(h,0x38)=quick.boost=mv?mv:1;
    B(h,0x56)=spec->ko;B(h,0x59)=spec->drain;
    F(h,0x94)*=.01f*spec->element;
    quick.open=true;
    TRACE("[ig] quick open mode=%u req=%u id=%u base=%u mv=%u next=%u",quick.mode,actual,
          quick.id,raw,quick.boost,quick.count+1);
    return true;
}

/* Opening and reopening use +4816c0, so GU supplies a fresh attack
   number, equipment power and the correct cutting/blunt classification.
   Never reopen a work replaced or disabled by someone else. */
static bool quick_prepare(Word a){
    Word k=quick.kin,h=k+0x13a8;
    if(!quick.mode||!quick_owns(a,k)||!quick_phase(k)||quick.delay>0.f||
       blocked()||H(a,0x2506)>=512||B(a,0x31e0))return false;
    if(quick.open){
        if(!quick_row(k)||!B(h,5)){quick_stop(a);return false;}
        return true;
    }
    if(quick.mode==KQ_BACK||quick.count){
        if(B(h,5)||H(h,0x34)!=quick.prior){quick_stop(a);return false;}
        call(0x4816c0,k,0,0,0);
        if(!quick_owns(a,k)){quick_stop(a);return false;}
    }
    unsigned req=quick.mode==KQ_NORMAL?4:quick.mode==KQ_BURST?44:82;
    if(!quick_apply(k,req)){quick_stop(a);return false;}
    return true;
}
static void quick_contact(Word a,Word k){
    if(!quick.mode||!quick.open||!quick_owns(a,k)||!quick_phase(k)||!quick_row(k))return;
    bool repeat=quick.mode==KQ_PIERCE||quick.mode==KQ_BACK;
    quick.count++;
    if(quick.mode==KQ_BURST)burst_begin(a,k,0,quick.original);
    TRACE("[ig] quick hit mode=%u req=%u id=%u count=%u part=%u carry=%u",quick.mode,
          quick.request,quick.id,quick.count,B(U(k,0x1454),8),B(a,0x3350));
    quick_close(a,repeat);
    if(!repeat||quick.count>=KIN_HIT_CAP){quick_stop(a);return;}
    quick.prior=quick.id;quick.delay=KIN_HIT_PERIOD;
}
static void quick_tick(Word a,float dt){
    Word k=U(a,0x3338);
    if(!quick_owns(a,k)){
        quick_clear(a);
        if(!hit_actor(a,U(a,0x13c4))||!throw_owner(a,k)||insect_family[ig_species(a)]!=1)return;
        quick.actor=a;quick.gear=U(a,0x13c4);quick.kin=k;
        quick.descriptor=U(k,0x136c);
        quick.species=ig_species(a);quick.area=B(a,0x1054);
    }
    if(!(dt>0.f&&dt<=6.f))return;
    unsigned g=H(k,0x15bc),m=H(k,0x15be),bonus=kin_bonus[quick.species];
    bool returning=g==0&&m==2,home=g==0&&m==3;
    bool rest=g==0&&m<=1&&!B(k,0x13ad);
    if(quick.mode){
        quick.age+=dt;
        if(quick.delay>0)quick.delay-=dt;
        bool exit=quick.mode==KQ_BACK?!returning:!((g==0&&m==4)||(g==1&&m<=1&&B(k,5)<=2));
        if(exit||quick.age>300.f||B(a,0x31e0)||H(a,0x2506)==64)quick_stop(a);
    }
    if(quick.accelerated&&(!rest||B(a,0x31e0)||H(a,0x2506)==64))quick.accelerated=false;
    if(home||recall.waiting){
        quick.hover=0;
        float prev=quick.wrist;
        quick.wrist=clampf(prev+dt*(bonus==KQ_QUICK?KIN_ARM_RATE*1.25f:KIN_ARM_RATE),0,KQ_FULL);
        if(prev<KQ_FULL&&quick.wrist>=KQ_FULL)TRACE("[ig] quick full i=%u wrist=1",quick.species);
    }else{
        if(!returning)quick.wrist=0;
        if(rest&&bonus==KQ_HOVER&&(int16_t)H(a,0x3340)>0){
            float prev=quick.hover;
            quick.hover=clampf(prev+dt*(quick.accelerated?KIN_HOVER_RATE:KIN_AUTO_RATE),0,KQ_FULL);
            if(prev<KQ_FULL&&quick.hover>=KQ_FULL)TRACE("[ig] quick full i=%u wrist=0 manual=%u",quick.species,quick.accelerated);
        }else if(returning||m==12)quick.hover=0;
    }
}

static unsigned insect_hint(Word a){
    return insect_skill_ready(a)?kin_bonus[ig_species(a)]:0;
}
static float insect_meter(Word a){
    Word k=quick.kin;
    if(!quick_owns(a,k))return 0;
    if(H(k,0x15bc)==0&&H(k,0x15be)==3)return quick.wrist/KQ_FULL;
    if(quick_can_hover(k))return quick.hover/KQ_FULL;
    return 0;
}
