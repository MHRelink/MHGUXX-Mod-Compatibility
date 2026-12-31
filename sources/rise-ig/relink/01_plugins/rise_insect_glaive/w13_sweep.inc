/* Native 1/4 idles in subphase 1 for longer than the entire 30-frame
   WireEscapeTeamAttack. Only that verified pre-flight state can borrow
   a fresh work from the same insect's normal flight registration. */
static uint16_t wire_aim_heading(float,float,uint16_t);
static float wire_length(float,float,float);
static struct {
    Word insect;
    unsigned original,allocated,power,stun,drain;
    bool requested,moved,wall;
    struct KinRegistration row;
} ig_sw;
#ifdef IG_FX_TRACE
#define IG_SWEEP_LOG(...) forge_log(1,__VA_ARGS__)
#else
#define IG_SWEEP_LOG(...) ((void)0)
#endif
static void ig_sweep_reset(void){
    ig_sw.insect=0;ig_sw.allocated=~0u;
    ig_sw.requested=ig_sw.moved=ig_sw.wall=false;
}
static bool ig_sweep_has(Word a,Word k){
    if(!a||owner!=a||!k||ig_sw.insect!=k||!same_kin_link(a,&recall.link))return false;
    Word h=k+0x13a8;
    return throw_work(k,h)&&same_kin_row(h,ig_sw.row)&&H(h,0x34)==ig_sw.allocated&&
           ig_sw.allocated!=ig_sw.original;
}
static void ig_sweep_finish(Word a,Word k){
    if(ig_sweep_has(a,k)){
        Word h=k+0x13a8;
        if(B(h,5))call(0x4a24b8,k,0,0,0);
        IG_SWEEP_LOG("[ig] sweep end id=%u age=%u wall=%u moved=%u",ig_sw.allocated,(unsigned)recall.age,ig_sw.wall,ig_sw.moved);
    }
    ig_sweep_reset();
}
static void ig_sweep_arm(Word a,Word k){
    /* Keep GU's natural registration for a flight which already has one,
       and never replace a returning/carrying insect or another attack. */
    Word h=k+0x13a8;
    if(ig_sw.requested||!bound(a)||!throw_owner(a,k)||B(a,0x3350)||
       H(k,0x15bc)!=1||H(k,0x15be)!=4||B(k,5)!=1||B(h,5)||
       H(h,0x34)!=recall.before||recall.area!=B(a,0x1054))return;
    if(node!=4005&&node!=4007&&node!=4009)return;
    ig_sw.requested=true;ig_sw.insect=k;ig_sw.original=recall.before;
    call(0x4816c0,k,0,0,0);
    if(!same_kin_link(a,&recall.link)||!throw_work(k,h)||!B(h,5)||H(h,0x34)==recall.before)return;
    ig_sw.allocated=H(h,0x34);
    ig_sw.row=kin_row(h);
    IG_SWEEP_LOG("[ig] sweep start id=%u n=%u age=%u base=%u",ig_sw.allocated,node,(unsigned)recall.age,H(h,0x38));
}
static void ig_sweep_flight(Word a,Word k,float dt){
    if(!ig_sweep_has(a,k)||ig_sw.wall||!B(k,0x13ad)||B(k,5)!=1||
       H(k,0x15bc)!=1||H(k,0x15be)!=4||!bound(a))return;
    float clock=F(k,0x1c);
    if(!(clock>0&&clock<=6&&dt>0&&dt<=6))return;
    float dx=F(k,0x15c0)-F(k,0x40),dy=F(k,0x15c4)-F(k,0x44),dz=F(k,0x15c8)-F(k,0x48);
    float dist=wire_length(dx,dy,dz);
    if(!(dist>.01f&&dist<=1250.f))return;
    float flat=wire_length(dx,0,dz);
    /* Native 48151c integrates pitch, yaw and the insect clock. Bound
       catch-up on launch, with GU doing its own swept terrain test. */
    U(k,0xfe8)=wire_aim_heading(-dy,flat,0);
    U(k,0xfec)=wire_aim_heading(dx,dz,H(k,0xfec));
    U(k,0xff0)=0;
    typedef void (__attribute__((pcs("aapcs-vfp"))) *Fly)(Word,float);
    float max_step=95.f*(clock<dt?clock:dt);
    ((Fly)(uintptr_t)(base+0x48151c))(k,(dist<max_step?dist:max_step)/clock);
    ig_sw.moved=true;
    if(call(0x481a78,k,0,0,0)){
        ig_sw.wall=true;
        IG_SWEEP_LOG("[ig] sweep terrain id=%u age=%u",ig_sw.allocated,(unsigned)recall.age);
    }
}
#undef IG_SWEEP_LOG
