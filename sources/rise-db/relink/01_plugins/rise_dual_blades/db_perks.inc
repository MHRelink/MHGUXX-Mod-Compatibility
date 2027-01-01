/* Sunbreak player skill tables 030 / 216 / 226, Dual Blades rows.
 * Keep the random stream for Bladescale separate from audio variations. */
static void db_offense_evade(Word a);
static void heal_edge(Word a,unsigned amount);
static struct {
    Word actor;
    float idle;
    unsigned hits;
    bool wind,dodged;
} db_perks;
static uint32_t db_hone_seed;
static float db_gauge_period(void){
    static const float ticks[]={60.f,78.f,96.f,120.f};
    return ticks[db_level(DB_PROLONG)];
}
static void db_perks_reset(void){
    db_perks.actor=0;
    db_perks.wind=db_perks.dodged=false;
    db_perks.hits=0;
    db_perks.idle=0.f;
}
static bool db_perks_live(Word a){
    return a&&a==owner&&!quest_ended&&!area_paused&&(int16_t)H(a,0x13d6)>0;
}
/* Trigger once per paid Silkbind. Wiredash, Wirefall, Swap Evade and
 * the later free nodes in a Silkbind must never open the buff. */
static void db_wind_start(Word a){
    if(!db_level(DB_WIND)||!db_perks_live(a)||!drawn(a))return;
    if(db_perks.actor!=a)db_perks_reset();
    db_perks.actor=a;
    db_perks.wind=true;
    db_perks.idle=0.f;
    TRACE("[db] wind start lv=%u hits=%u",db_level(DB_WIND),db_perks.hits);
}
static void db_wind_hit(Word a){
    if(!db_perks.wind||db_perks.actor!=a||!db_perks_live(a)||!drawn(a))return;
    db_perks.idle=0.f;
    if(db_perks.hits<40){
        ++db_perks.hits;
        if(db_perks.hits==20||db_perks.hits==40)TRACE("[db] wind tier hits=%u",db_perks.hits);
    }
}
static void db_perks_step(Word a,float dt){
    if(!db_perks_live(a)){db_perks_reset();return;}
    if(!db_perks.wind)return;
    if(db_perks.actor!=a||!drawn(a)||!db_level(DB_WIND)){
        TRACE("[db] wind end hits=%u",db_perks.hits);
        db_perks_reset();
    }else if(db_perks.hits&&dt>0.f&&(db_perks.idle+=dt)>=900.f){
        db_perks.hits=0;
        TRACE("[db] wind idle");
    }
}
static float db_wire_speed(Word a,bool wirefall){
    static const float speed[][3]={
        {1.f,1.f,1.f},{1.05f,1.10f,1.20f},{1.07f,1.15f,1.30f},{1.10f,1.20f,1.40f}
    };
    unsigned whisper=db_whisper();
    float base_speed=rise_wire_speed(whisper>=3&&!B(a,0x2505),whisper>=2&&wirefall);
    if(!db_perks.wind||db_perks.actor!=a||!drawn(a))return base_speed;
    return base_speed*speed[db_level(DB_WIND)][(db_perks.hits>=20)+(db_perks.hits>=40)];
}
/* Called only from a real, accepted evade contact (including a queued
 * contact). One roll pays once across both checks, even on a failed draw. */
static void db_timed_dodge(Word a){
    if(db_perks.dodged||!db_perks_live(a)||!drawn(a))return;
    db_perks.dodged=true;
    db_offense_evade(a);
    unsigned level=db_level(DB_BLADESCALE);
    if(!level)return;
    if(!db_hone_seed)db_hone_seed=a^H(a,0x14a0)^((uint32_t)H(a,0x13d6)<<8);
    db_hone_seed=1664525u*db_hone_seed+1013904223u;
    unsigned draw=db_hone_seed>>30;
    TRACE("[db] bladescale lv=%u draw=%u proc=%u",level,draw,draw<=level);
    if(draw<=level)heal_edge(a,20);
}
