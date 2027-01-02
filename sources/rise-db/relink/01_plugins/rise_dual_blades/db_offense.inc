#include "sunbreak_effects.h"
/* Sunbreak patch 014, skills.user.2: 208, 219 (DualBlades), Deco 263.
 * Only the two blades and their overlap slot enter these paths. The private
 * Piercing Bind echoes and the hunter's equipment stay untouched. */
static unsigned db_strife_affinity(Word a);
static float db_strife_element(Word a);
static Word sphere_pass(Word manager);
enum { DB_BURST_HITS=5 };
static struct DbOffenseWork {
    Word hit,id,target,edge;
    uint16_t affinity,adjusted;
    float element,scaled;
    bool double_edge;
} db_roll[ARRAY_SIZE(contacts)];
static struct {
    Word actor;
    unsigned hits;
    float burst,adrenaline,trigger;
} db_offense;

static unsigned db_offense_hit_count(void){return db_offense.hits;}
static void db_offense_reset(void){
    /* The old actor may have been freed. Never restore through a saved
       actor pointer after a quest change. */
    for(unsigned i=0;i<ARRAY_SIZE(db_roll);i++)db_roll[i].hit=0;
    db_offense.actor=0;
    db_offense.hits=0;
    db_offense.trigger=db_offense.burst=db_offense.adrenaline=0.f;
}
static bool db_offense_local(Word a){
    if(!a||a!=owner||quest_ended||area_paused||(int16_t)H(a,0x13d6)<=0)return false;
    if(db_offense.actor!=a){
        db_offense_reset();
        db_offense.actor=a;
    }
    return true;
}
static void db_offense_step(Word a,float dt){
    if(!db_offense_local(a)||dt<=0.f)return;
    if(db_offense.trigger>0.f&&(db_offense.trigger-=dt)<=0.f)db_offense.trigger=0.f;
    if(db_offense.burst>0.f&&(!db_level(DB_BURST)||(db_offense.burst-=dt)<=0.f)){
        db_offense.hits=0;
        db_offense.burst=0.f;
        TRACE("[db] burst expired");
    }
    if(db_offense.adrenaline>0.f&&(!db_level(DB_ADRENALINE)||(db_offense.adrenaline-=dt)<=0.f)){
        db_offense.adrenaline=0.f;
        TRACE("[db] adrenaline expired");
    }
}
static void db_offense_evade(Word a){
    if(!db_offense_local(a))return;
    if(db_external()&&!db_skills_inactive()){
        unsigned rank=(db_policy>>24)&3u;
        db_offense.trigger=(float)(unsigned[]){0,300,480,720}[rank];
        TRACE("[db] status trigger rank=%u",rank);
    }
    if(!db_level(DB_ADRENALINE))return;
    db_offense.adrenaline=30.f*60.f;
    TRACE("[db] adrenaline lv=%u frames=1800",db_level(DB_ADRENALINE));
}

/* GU 16c938 dispatches the hit, then 16c960 calls the hunter's +94
 * callback. Undo just our own two changes, even on interrupted passes.
 * Never overwrite a replacement work ID or a subsequent writer. */
static bool db_offense_restore(Word a,struct DbOffenseWork *p){
    Word h=p->hit;
    p->hit=0;
    if(!h||!a||a!=owner||a!=db_offense.actor||U(h,0xc)!=a||H(h,0x34)!=p->id)return false;
    if(p->adjusted!=p->affinity&&H(h,0x90)==p->adjusted)H(h,0x90)=p->affinity;
    if(p->scaled!=p->element&&F(h,0x94)==p->scaled)F(h,0x94)=p->element;
    return p->target==U(h,0xb0);
}
static Word db_offense_collision(Word manager){
    Word a=owner;
    bool equipped=db_gear_enter(manager);
    Word result=sphere_pass(manager);
    if(a&&a==owner)
        for(unsigned i=0;i<ARRAY_SIZE(db_roll);i++)
            if(db_roll[i].hit)db_offense_restore(a,db_roll+i);
    if(equipped)db_gear_leave();
    return result;
}

/* Keep the +0.1 cutoff exact for decimal stance and skill rates.
 * The weapon term and the two rates each use units of 1/10000.
 * VFP double keeps the bounded products exact without a 64-bit divide. */
static unsigned db_scaled_element(unsigned weapon,float mode,float skills){
    unsigned stance=(unsigned)(mode*10000.f+.5f);
    unsigned bonus=(unsigned)(skills*10000.f+.5f);
    return (unsigned)(((double)weapon*stance*bonus+1.0e11)/1.0e12);
}

/* 176da8 reads the native raw / 100, before 178030 takes the element
 * multiplier and sharpness and 17885c rolls affinity. GU has already
 * copied +50 by then. Adjust +94 on this hand only, not the cached value. */
static float db_offense_physical(Word a,Word hit,float rate){
    static const unsigned raw[]={0,10,12,15},elm[]={0,6,8,12},rush[]={0,10,15,30};
    if(!db_offense_local(a))return rate;
    const struct Contact *c=resolve_contact(a,hit);
    if(!c||!c->live||U(hit,0xc)!=a||H(hit,0x34)!=c->id||B(hit,0x10)||
       B(hit,0x6d)!=1||!(U(hit,0x30)&0x20u)||B(hit,0xb4)!=1||!U(hit,0xac)||
       !U(hit,0xb0)||c->count>=ARRAY_SIZE(c->seen))return rate;
    Word target=U(hit,0xb0);
    for(unsigned i=0;i<c->count;i++)if(c->seen[i]==target)return rate;
    struct DbOffenseWork *p=db_roll+(c-contacts);
    if(p->hit)db_offense_restore(a,p);
    unsigned level=db_level(DB_BURST),count=db_offense_hit_count();
    unsigned atk=db_offense.adrenaline>0.f?rush[db_level(DB_ADRENALINE)]:0,add=0;
    atk+=db_awake_bonus(a,false);
    if(level&&count){
        atk+=count>=DB_BURST_HITS?raw[level]:5;
        add=count>=DB_BURST_HITS?elm[level]:5;
    }
    unsigned mail=db_scroll_level(DB_MAIL_SHIFT),der=db_scroll_level(DB_DERELICTION_SHIFT);
    unsigned stage=db_qurio_stage(a);
    if(page&&der)atk+=sb_dereliction_raw(der,stage);
    if(!page&&mail)atk+=sb_mail_raw(mail);
    unsigned infection=db_infection(a);
    if(infection)atk+=sb_bloodlust_raw(infection);
    bool hellion=demon(a)&&db_level(DB_HELLION);
    unsigned affinity=10*db_latent(a)+db_cured_affinity(a)+db_strife_affinity(a)+(hellion?20:0);
    /* Hit-local, before the native affinity roll. Only the actual large
       monster receiving this blade counts, never the hunter's own ailment. */
    unsigned foray=db_external()&&!db_skills_inactive()?(db_policy>>22)&3u:0;
    if(foray&&U(target,0)&&U(U(target,0),0x40c)==base+0x9d8b4&&
       H(target,46576)<4096&&U(target,0x1428)&&(B(U(target,0x1428),24072)&6u)){
        atk+=sb_foray_raw(foray);
        affinity+=sb_foray_affinity(foray);
        TRACE("[db] foray id=%u level=%u atk=%u affinity=%u",c->id,foray,atk,affinity);
    }
    unsigned element=H(hit,0x50);
    bool elemental=element&&(U(hit,0x48)&0x2f0u)&&!(U(hit,0x48)&0x2000fu);
    float strife=elemental?db_strife_element(a):1.f;
    unsigned bonus=sb_bloodlust_element(infection);
    if(elemental){
        unsigned converted=db_dragon_element(a);
        add+=bonus+converted+db_awake_bonus(a,true);
        if(db_dragon)TRACE("[db] dragon blue=%u hits=%u converted=%u def=%u res=%d,%d,%d,%d,%d free=%u",
            page,db_d.hits,converted,H(U(a,0x13c4),0x34a),(int16_t)H(U(a,0x13c4),0x34c),
            (int16_t)H(U(a,0x13c4),0x34e),(int16_t)H(U(a,0x13c4),0x350),
            (int16_t)H(U(a,0x13c4),0x352),(int16_t)H(U(a,0x13c4),0x354),(unsigned)db_d.free);
    }
    if(elemental&&page&&mail)strife*=sb_mail_element(mail);
    if(elemental&&!page&&der)add+=db_qurio_element(der,stage);
    unsigned status=((!page&&der)||infection)&&element&&(U(hit,0x48)&0x20007u)&&!elemental;
    unsigned basis=0;
    if(elemental&&db_external()&&!db_skills_inactive()){
        unsigned flag=U(hit,0x48)&0x2f0u;
        unsigned type=flag==16?1:flag==32?2:flag==64?3:flag==512?4:flag==128?5:0;
        if(type)basis=db_base[type];
    }
    if(!level&&!atk&&!add&&!affinity&&strife==1.f&&!status&&!basis)return rate;
    p->hit=hit;p->id=c->id;p->target=target;
    p->edge=U(a,0x2774);
    p->double_edge=hellion&&!(U(hit,0x30)&NO_SHARP_COST);
    p->affinity=p->adjusted=H(hit,0x90);
    p->element=p->scaled=F(hit,0x94);
    if(affinity&&(U(hit,0x30)&0x20000u)){
        /* Keep GU's signed base, seed, Weakness Exploit and native
           positive/negative crit logic, including mixed affinity. */
        int value=(int16_t)p->affinity+(int)affinity;
        p->adjusted=(uint16_t)(value>INT16_MAX?INT16_MAX:value);
        H(hit,0x90)=p->adjusted;
    }
    if(elemental&&p->element>0.f&&(add||strife!=1.f||basis)){
        /* The registered +94 already includes this cut's Demon Mode.
           Burst is flat, after the stance and Strife multipliers. */
        float mode=c->element_mode;
        if(mode>0.f){
            unsigned base=basis&0xffffffu;
            unsigned sheet=(base+1000)/10000+(basis>>24);
            if(base&&element>=sheet&&element<=sheet+4){
                /* The hand already carries its motion and stance. Replace
                   the latter once. Preserve Coalescence as a flat delta. */
                unsigned value=db_scaled_element(base,mode,strife)
                    +(basis>>24)+(element-sheet)+add;
                p->scaled=p->element*((float)value/(element*mode));
            }else p->scaled=p->element*(strife+(float)add/(element*mode));
            F(hit,0x94)=p->scaled;
        }
    }
    if(status&&p->element>0.f){
        p->scaled=p->element*((!page&&der?1.f+.05f*(der+stage):1.f)+(float)bonus/element);
        F(hit,0x94)=p->scaled;
    }
    TRACE("[db] scroll contact id=%u blue=%u mail=%u der=%u stage=%u defense=%d fire=%d",c->id,page,mail,der,stage+1,(int16_t)H(U(a,0x13c4),0x34a),(int16_t)H(U(a,0x13c4),0x34c));
    TRACE("[db] offense id=%u hits=%u raw=%u attr=%x base=%u add=%u elem1000=%u->%u crit=%d->%d hellion=%u",
        c->id,count,atk,U(hit,0x48),element,elemental?add:0,(unsigned)(p->element*1000.f+.5f),
        (unsigned)(p->scaled*1000.f+.5f),(int16_t)p->affinity,(int16_t)p->adjusted,hellion);
    return rate+(float)atk/100.f;
}
static void db_offense_contact(Word a,Word hit){
    if(!a||a!=owner)return;
    const struct Contact *c=resolve_contact(a,hit);
    if(!c)return;
    struct DbOffenseWork *p=db_roll+(c-contacts);
    if(!db_offense_restore(a,p)||!db_offense_local(a))return;
    unsigned after=U(a,0x2774);
    if(p->double_edge&&p->edge>after&&after&&p->edge<=U(a,0x2778)&&p->edge<10000u){
        /* 17842c already applied native sharpness savings, including
           Razor Sharp's random draw. Flag 1 avoids rolling them twice.
           Use GU's normal colour update, never force the gauge itself. */
        unsigned spent=p->edge-after;
        if(spent>after)spent=after;
        call(0x2ad288,a,0u-spent,1,0);
    }
    if(db_level(DB_BURST)){
        if(db_offense.hits<DB_BURST_HITS)db_offense.hits++;
        db_offense.burst=3.f*60.f;
    }
    TRACE("[db] offense contact id=%u hits=%u crit=%u edge=%u->%u->%u",c->id,
        db_offense_hit_count(),B(hit,0x54),p->edge,after,U(a,0x2774));
}
