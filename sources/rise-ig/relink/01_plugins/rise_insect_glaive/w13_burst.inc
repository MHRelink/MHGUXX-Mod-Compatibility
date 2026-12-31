/* Switch insect shell 002. The original impact stays on the live kinsect.
   Its delayed attacks have their own GU attack IDs and world-space shapes.
   GU owns hit tests, target filtering, hitzone, ailment and part damage. */
struct KinPulse {
    Word work[0xb8/4];
    Word actor,gear,kin,table;
    unsigned area,species,req,id,ordinal;
    float center[3],age,end;
    Word descriptor;
};
static struct KinPulse pulse[8];
static unsigned pulse_live,pulse_linked;
/* The manager may disappear after native insertion. Reserve the linked
   records until that exact manager is available for safe detachment. */
static unsigned pulse_held;
static Word pulse_lists[ARRAY_SIZE(pulse)];
static bool pulse_owner(const struct KinPulse *p,Word a){
    return p->actor==a&&hit_actor(a,p->gear)&&p->area==B(a,0x1054)&&
        ig_species(a)==p->species&&kin_owner_is(a,p->kin,p->descriptor)&&
        p->table&&p->table==U(a,0x319c);
}
static bool pulse_position(Word a,float *pos){
    float d=0.f;
    for(unsigned i=0;i<3;i++){
        float x=pos[i]-F(a,0x40+4*i);
        d+=x*x;
    }
    return d>=0.f&&d<=2000.f*2000.f;
}
static struct KinPulse *pulse_alloc(Word a,Word k,unsigned req,float *pos){
    if(!hit_actor(a,U(a,0x13c4))||!throw_owner(a,k)||!U(a,0x319c)||
       !pulse_position(a,pos)||req>=ARRAY_SIZE(kin_shells))return 0;
    for(unsigned i=0;i<ARRAY_SIZE(pulse);i++){
        if((pulse_live|pulse_linked|pulse_held)&(1u<<i))continue;
        struct KinPulse *p=pulse+i;
        p->actor=a;p->gear=U(a,0x13c4);p->kin=k;p->species=ig_species(a);
        p->descriptor=U(k,0x136c);
        p->table=U(a,0x319c);p->area=B(a,0x1054);
        p->req=req;p->ordinal=0;p->id=0;p->age=0.f;
        for(unsigned j=0;j<3;j++)p->center[j]=pos[j];
        pulse_live|=1u<<i;
        return p;
    }
    return 0;
}
static void pulse_base(struct KinPulse *p,Word source){
    Word h=(Word)p->work;
    for(unsigned j=0;j<sizeof p->work;j+=4)U(h,j)=source?U(source,j):0;
    B(h,5)=1;B(h,6)=255;B(h,7)=p->area;B(h,8)=2;
    U(h,0xc)=p->actor;B(h,0x10)=0;U(h,0x2c)=0;
    U(h,0x30)=0x08010400;U(h,0x4c)&=~0xe00u;
    B(h,0x57)=0;F(h,0x5c)=F(h,0x64)=F(h,0x68)=0;
    B(h,0x6c)=0;B(h,0x6d)=1;B(h,0x6e)=0;U(h,0x70)=p->actor;
    /* GU W13 HTS 7 is one sphere. Only its primitive count is read by
       +16c0c0. The sphere in +2030 is built separately in world space. */
    U(h,0x84)=p->table;U(h,0x88)=7;U(h,0x8c)=0;F(h,0x98)=1.f;
    B(h,0xb4)=0;U(h,0xac)=U(h,0xb0)=0;
}
static void burst_begin(Word a,Word k,unsigned mode,unsigned power){
    static const unsigned char first[]={5,8,10};
    Word h=k+0x13a8;
    if(mode>=ARRAY_SIZE(first)||!power||power>=4096||!throw_work(k,h)||
       kin_bonus[ig_species(a)]!=KQ_MULTI||B(h,0xb4)!=1||!U(h,0xb0)||!U(h,0xac))return;
    unsigned req=first[mode]+((U(h,0x40)&3)==1);
    float pos[]={F(h,0x20),F(h,0x24),F(h,0x28)};
    struct KinPulse *p=pulse_alloc(a,k,req,pos);
    if(!p)return;
    pulse_base(p,h);
    Word w=(Word)p->work;
    const struct KinShell *spec=kin_shells+req;
    unsigned mv=(power*spec->mv+GU_KIN_BASE/2)/GU_KIN_BASE;
    H(w,0x38)=mv?mv:1;
    B(w,0x56)=spec->ko;B(w,0x59)=spec->drain;
    if(!mode)F(w,0x94)=quick.element;
    if(mode==1&&kin_hits[48].element)F(w,0x94)*=100.f/kin_hits[48].element;
    unsigned finish=spec->begin;
    for(unsigned j=0;j<ARRAY_SIZE(burst_wait);j++)finish+=burst_wait[j];
    p->end=burst_life[mode];
    if(spec->end&&finish+spec->end<p->end)p->end=finish+spec->end;
    TRACE("[ig] burst begin req=%u from=%u mv=%u point=%d,%d,%d end=%u",req,H(h,0x34),
          H(w,0x38),(int)pos[0],(int)pos[1],(int)pos[2],(unsigned)p->end);
}
static void pulse_tick(Word a,float dt){
    if(!pulse_live)return;
    for(unsigned i=0;i<ARRAY_SIZE(pulse);i++)if(pulse_live&(1u<<i)){
        struct KinPulse *p=pulse+i;
        p->age+=dt;
        if(!pulse_owner(p,a)||!(p->age>=0.f&&p->age<p->end))pulse_live&=~(1u<<i);
    }
}
static unsigned pulse_step(const struct KinPulse *p){
    unsigned start=kin_shells[p->req].begin;
    if(p->age<start)return 0;
    if(p->req<5||p->req>11||p->req==7)return 1;
    for(unsigned j=0;j<ARRAY_SIZE(burst_wait);j++){
        start+=burst_wait[j];
        if(p->age<start)return j+1;
    }
    return 1+ARRAY_SIZE(burst_wait);
}
/* +1784d8 puts the exact attack in r9 before calling the two-argument
   hunter method +748. Suppress just that copy's extract, never a genuine
   kinsect in the very same collision pass. GU returns the actor itself. */
__attribute__((used,noinline,noclone))
static Word pulse_color(Word a,Word code,Word h,Word site){
    if(site==base+0x1785c4&&pulse_linked&&a==owner){
        for(unsigned i=0;i<ARRAY_SIZE(pulse);i++)if(pulse_linked&(1u<<i)){
            const struct KinPulse *p=pulse+i;
            if(h!=(Word)p->work)continue;
            if(H(h,0x34)==p->id&&U(h,0xc)==a&&U(h,0x70)==a&&U(h,0x84)==p->table&&
               U(h,0x88)==7&&B(h,7)==p->area&&B(h,0x6d)==1&&B(h,0xb4)==1&&
               U(h,0xb0)&&U(h,0xac)&&pulse_owner(p,a)){
                TRACE("[ig] burst hit req=%u n=%u id=%u target=%x part=%u carry=%u",
                      p->req,p->ordinal,p->id,U(h,0xb0),B(U(h,0xac),8),B(a,0x3350));
                return a;
            }
        }
    }
    return call(0x11d3304,a,code,0,0);
}
__attribute__((noinline,noclone,naked))
static Word deliver_color(Word a,Word code){
    __asm__("mov r2,r9\nmov r3,lr\nb pulse_color");
}
