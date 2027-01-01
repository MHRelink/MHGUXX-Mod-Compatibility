/* Patch 014 skills.user.2 rows 28-37, 44-45. Count actual nonlethal
 * debits, not wall time, damage taken or Berserk's separate clock. */
static struct DbScroll {
    Word actor;
    unsigned blue,lost;
    float ticks;
} db_scroll;
static void db_scroll_reset(void){db_scroll=(struct DbScroll){0};}
static unsigned db_qurio_stage(Word a){
    return a==db_scroll.actor&&page==db_scroll.blue?db_scroll.lost/50:0;
}
static unsigned db_qurio_element(unsigned rank,unsigned stage){
    static const uint8_t bonus[4][3]={{0},{5,8,12},{7,12,15},{10,15,20}};
    return bonus[rank][stage];
}
static void db_scroll_step(Word a,float dt){
    if(!db_scroll_level(DB_DERELICTION_SHIFT)||quest_ended||!a||a!=owner||
       (int16_t)H(a,0x13d6)<=0||H(a,0x2506)==256){db_scroll_reset();return;}
    if(!db_berserk_local(a))return;
    if(db_scroll.actor!=a)db_scroll=(struct DbScroll){.actor=a,.blue=page};
    if(page!=db_scroll.blue){
        unsigned heal=50*(db_scroll.lost/50);
        db_scroll=(struct DbScroll){.actor=a,.blue=page};
        Word survived=0;
        if(heal)call(0x2f0c9c,a,heal,(Word)(uintptr_t)&survived,4);
        TRACE("[db] scroll swap blue=%u heal=%u hp=%u",page,heal,H(a,0x13d6));
    }
    if(!(dt>0.f&&dt<=6.f))return;
    /* GU schedules passive red recovery at +0x279c. Keep the next
       tick just outside the current step while draining. No healing
       callback is blocked, and a longer cooldown is never shortened. */
    if(H(a,0x13da)>H(a,0x13d6)&&F(a,0x279c)>=0.f&&F(a,0x279c)<7.f)
        F(a,0x279c)=7.f;
    db_scroll.ticks+=dt;
    if(db_scroll.ticks<60.f)return;
    db_scroll.ticks-=60.f;
    unsigned hp=H(a,0x13d6);
    if(hp<=1)return;
    Word survived=0;
    call(0x2f0c9c,a,0u-1,(Word)(uintptr_t)&survived,4);
    if(H(a,0x13d6)+1u!=hp)return;
    if(db_scroll.lost<100)db_scroll.lost++;
    if(db_berserk_active(a))db_berserk_red(a);
    else if(H(a,0x13da)<hp)H(a,0x13da)=hp;
    TRACE("[db] qurio blue=%u hp=%u redEnd=%u lost=%u stage=%u strife=%u",
          page,H(a,0x13d6),H(a,0x13da),db_scroll.lost,db_qurio_stage(a)+1,db_strife_tier(a));
}
