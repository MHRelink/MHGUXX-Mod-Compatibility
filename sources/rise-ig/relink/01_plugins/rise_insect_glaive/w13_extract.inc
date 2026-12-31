/* +482924 calls +11d3350 only at the actual end of the homeward
   flight. A button edge, a changed timer or an empty wrist is not a
   delivery. Keep GU's part result and its normal skill processing. */
enum { KB_HEAL=0,KB_PAIR_DEF=1,KB_ECONOMY=2,KB_EXTEND=3,KB_PAIR_ATK=4,
       KB_PAIR_SPD=5,KB_AUTO=6,KB_RECOVER=7,KB_CLOUD=11,KB_VORTEX=12 };
static bool triple_timers(Word a){
    return F(a,0x3328)>0.f&&F(a,0x332c)>0.f&&F(a,0x3330)>0.f;
}
static bool docked_link(Word a,const struct KinLink *l,unsigned species){
    if(!hit_actor(a,l->gear)||!same_kin_link(a,l)||ig_species(a)!=species)return false;
    Word k=l->insect;
    return !H(k,0x15bc)&&(H(k,0x15be)==3||H(k,0x15be)==8);
}
static Word stock_delivery(Word k){
    Word a=owner;
    if(!a||!k||U(a,0x3338)!=k||H(k,0x15bc)||H(k,0x15be)!=2||
       !hit_actor(a,U(a,0x13c4))||!throw_owner(a,k))return stock_insect_step(k);
    unsigned code=B(a,0x3350),species=ig_species(a);
    const struct KinLink link=kin_link(a,k);
    bool triple=triple_timers(a);
    Word value=stock_insect_step(k);
    if(code<1||code>4||!species||!docked_link(a,&link,species)||B(a,0x3350))return value;
    unsigned skill=kin_bonus[species],extra=0;
    if(skill==KB_HEAL){
        call(0x2a451c,a,KIN_HEAL,0,0);
        TRACE("[ig] harvest heal i=%u code=%u hp=%u",species,code,H(a,0x13d6));
    }
    if(code>3||triple)return value;
    if(skill==KB_EXTEND&&triple_timers(a)){
        for(unsigned i=0;i<3;i++)F(a,0x3328+4*i)*=1.1f;
        TRACE("[ig] harvest extend i=%u ticks=%u",species,(unsigned)F(a,0x3328));
    }
    if(skill==KB_PAIR_ATK)extra=code==1?3:1;
    if(skill==KB_PAIR_SPD)extra=code==3?1:3;
    if(skill==KB_PAIR_DEF)extra=code==2?3:2;
    if(extra&&!triple_timers(a)&&morph_weapon_entry(0x11d3350,0xe92d4bf0,0xed2d8b04)){
        /* Each color still goes through GU's own transfer routine. It
           owns timer multipliers, sharing skills and the triple join. */
        call(0x11d3304,a,extra,0,0);
        if(!docked_link(a,&link,species)||B(a,0x3350)!=extra)return value;
        call(0x11d3350,a,0,0,0);
        if(!docked_link(a,&link,species))return value;
        TRACE("[ig] harvest pair i=%u first=%u extra=%u timers=%u/%u/%u",species,code,extra,
              (unsigned)F(a,0x3328),(unsigned)F(a,0x332c),(unsigned)F(a,0x3330));
    }
    return value;
}

struct ExtractCloud {
    float pos[3],life,delay,glow;
    unsigned left;
};
static struct ExtractStock {
    Word actor,gear,kin;
    unsigned species,area,points;
    struct ExtractCloud spots[3];
    Word descriptor;
} extract_stock;
static unsigned extract_epoch;
static void clear_extract(bool reset){
    extract_epoch++;
    if(reset){
        extract_stock.actor=0;extract_stock.points=0;
    }
    for(unsigned i=0;i<ARRAY_SIZE(extract_stock.spots);i++)extract_stock.spots[i].left=0;
}
static void clear_kin_effects(bool reset){
    pulse_live=0;
    dust_clear();
    clear_extract(reset);
}
static bool aligned_clouds(Word a){
    return a&&extract_stock.actor==a&&B(a,0x1054)==extract_stock.area&&
           hit_actor(a,extract_stock.gear)&&kin_owner_is(a,extract_stock.kin,extract_stock.descriptor)&&
           ig_species(a)==extract_stock.species;
}
static void extract_fx(Word a,const float *at,bool take);
static void extract_progress(Word a,Word h,unsigned mot){
    if(!a||extracts(a)!=7||!triple_timers(a)||!aligned_clouds(a)||blocked()||
       !U(h,0xac)||!U(h,0xb0)||B(h,0xb4)!=1||mot>=186)return;
    Word k=extract_stock.kin;
    bool marked=kin_mark(a,k)&&U(k,0x1610)==U(h,0xb0)&&B(k,0x1634)==B(U(h,0xac),8);
    float at[3],sq=0.f;
    for(unsigned j=0;j<3;j++){
        float v=F(h,0x20+4*j),d=v-F(a,0x40+4*j);
        at[j]=v;sq+=d*d;
    }
    if(!(sq<=4000000.f))return;
    extract_stock.points+=marked?KIN_SHELL_HIT:KIN_SHELL_MISS;
    TRACE("[ig] assist mot=%u id=%u source=%u part=%u mark=%u points=%u",
          mot,H(h,0x34),B(h,16),B(U(h,0xac),8),marked,extract_stock.points);
    if(extract_stock.points<KIN_SHELL_TRIGGER)return;
    extract_stock.points-=KIN_SHELL_TRIGGER;
    extract_epoch++;
    /* Use a free slot before evicting the oldest active one. */
    struct ExtractCloud *c=0;
    for(unsigned i=0;i<ARRAY_SIZE(extract_stock.spots);i++){
        struct ExtractCloud *p=extract_stock.spots+i;
        if(!c||!p->left||p->life<c->life)c=p;
        if(!p->left)break;
    }
    for(unsigned j=0;j<3;j++)c->pos[j]=at[j];
    c->life=CLOUD_LIFE;c->delay=CLOUD_DELAY;c->left=CLOUD_USES;c->glow=0.f;
    TRACE("[ig] extract create pos=%d,%d,%d uses=%u",(int)at[0],(int)at[1],(int)at[2],c->left);
}
/* A native lookup may return to a different zone, table, or hunter.
   A nested update may even have consumed or replaced this same spot. */
static bool still_collecting(Word a,Word source,unsigned epoch){
    return epoch==extract_epoch&&aligned_clouds(a)&&U(a,0x263c)==source&&
           !B(a,0x31e0)&&H(a,0x2506)!=64&&!blocked();
}
static bool collect_extract(Word a,unsigned epoch){
    /* Read the same duration row as +11d394c and apply GU's kinsect
       skill 14. Do not touch the in-flight extract, stat bits or HUD. */
    Word source=U(a,0x263c);
    if(!source||!still_collecting(a,source,epoch)||
       !morph_weapon_entry(0x282870,0xe302263c,0xe7900002)||
       !morph_weapon_entry(0xdf814,0xe3a0202c,0xe0200291)||
       !morph_weapon_entry(0xdd4c4,0xe92d48f0,0xe1a04001))return false;
    typedef float (__attribute__((pcs("aapcs-vfp"))) *TimeGetter)(Word,Word);
    float duration=((TimeGetter)(uintptr_t)(base+0x282870))(a,3);
    if(!(duration>0&&duration<=18000.f)||!still_collecting(a,source,epoch))return false;
    Word skills=call(0xdf814,extract_stock.gear+4,0,0,0);
    if(!skills||!still_collecting(a,source,epoch))return false;
    if(call(0xdd4c4,skills,14,0,0)==1)duration*=1.5f;
    if(!still_collecting(a,source,epoch))return false;
    bool increase=triple_timers(a);
    for(unsigned i=0;i<3;i++){
        float *slot=&F(a,0x3328+4*i);
        if(!increase)*slot=duration;
        else if(*slot<duration+CLOUD_ADD_TIME)
            *slot=clampf(*slot+CLOUD_ADD_TIME,0.f,duration+CLOUD_ADD_TIME);
    }
    TRACE("[ig] extract take extend=%u base=%u ticks=%u/%u/%u carry=%u",increase,(unsigned)duration,
          (unsigned)F(a,0x3328),(unsigned)F(a,0x332c),(unsigned)F(a,0x3330),B(a,0x3350));
    return true;
}
static void extract_tick(Word a,float dt){
    if(!aligned_clouds(a)){
        unsigned species=ig_species(a);
        if(!extract_stock.actor&&kin_bonus[species]!=KB_CLOUD)return;
        Word k=U(a,0x3338),gear=U(a,0x13c4);
        bool same=a==extract_stock.actor&&gear==extract_stock.gear&&species==extract_stock.species;
        clear_extract(!same);
        if(!hit_actor(a,gear)||kin_bonus[species]!=KB_CLOUD||!throw_owner(a,k))return;
        extract_stock.actor=a;extract_stock.kin=k;extract_stock.gear=gear;
        extract_stock.descriptor=U(k,0x136c);
        extract_stock.species=species;extract_stock.area=B(a,0x1054);
    }
    if(!(dt>0.f&&dt<=6.f))return;
    unsigned epoch=++extract_epoch;
    for(unsigned i=0;i<ARRAY_SIZE(extract_stock.spots);i++){
        struct ExtractCloud *p=extract_stock.spots+i;
        if(!p->left)continue;
        p->life-=dt;p->delay-=dt;p->glow-=dt;
        if(p->life<=0){p->left=0;continue;}
        if(p->glow<=0.f){
            p->glow+=24.f;extract_fx(a,p->pos,false);
            if(epoch!=extract_epoch||!aligned_clouds(a))return;
        }
        if(p->delay>0.f||B(a,0x31e0)||H(a,0x2506)==64)continue;
        float dx=p->pos[0]-F(a,0x40),dy=p->pos[1]-F(a,0x44)-90.f,dz=p->pos[2]-F(a,0x48);
        if(dx*dx+dy*dy+dz*dz<=CLOUD_RADIUS*CLOUD_RADIUS){
            if(!collect_extract(a,epoch)){
                if(epoch!=extract_epoch||!aligned_clouds(a))return;
                continue;
            }
            p->delay=CLOUD_INTERVAL;p->left--;
            extract_fx(a,p->pos,true);
            if(epoch!=extract_epoch||!aligned_clouds(a))return;
        }
    }
}
