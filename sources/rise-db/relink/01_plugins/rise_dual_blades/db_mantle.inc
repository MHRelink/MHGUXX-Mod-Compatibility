#include "sunbreak_effects.h"
/* Sunbreak patch 014 rows 161,177 and skills 227,230,231.
 * Only a validated departure enables simulation. The registry, saves and
 * the original three wire timers never contain transient progress. */
static bool db_mantle_knockback(Word a);
static struct DbMantle {
    Word actor;
    unsigned hits,dust,target,part,book,area;
    float charge,latent,time,decay,near,wire,sheathed,contact,stamina,relief;
    bool heaven,shield,knocked,engaged;
} db_m;
static unsigned db_wire_count(void){return db_m.wire>0?4:3;}
static bool db_mantle_local(Word a){
    return ((db_mantles&0x1c003f)||db_dragon)&&db_berserk_local(a)&&db_external()&&!db_skills_inactive()&&db_m.actor==a;
}
static void db_mantle_reset(void){
    db_dragon_reset();
    volatile unsigned char *p=(volatile unsigned char *)&db_m;
    for(unsigned i=0;i<sizeof db_m;i++)p[i]=0;
    bug_left[3]=bug_max[3]=0;
}
static unsigned db_heaven(Word a){
    return db_m.heaven&&db_mantle_local(a)?(db_mantles>>2)&3:0;
}
static unsigned db_latent(Word a){
    return db_m.latent>0&&db_mantle_local(a)?db_mantles>>18:0;
}
static float db_heaven_rate(Word a){
    unsigned level=db_heaven(a);
    if(db_d.free>0&&page&&db_mantle_local(a))return 0.f;
    unsigned power=db_latent(a);
    return sb_stamina_rate(level,power);
}
static unsigned db_mantle_damage(Word a,unsigned damage){
    if(!damage||!db_mantle_local(a))return damage;
    if((db_dragon&12)&&!page&&db_m.engaged&&db_d.anger<6000.f)
        db_d.anger+=60.f; /* one second of credit per confirmed monster damage */
    db_m.contact=45;
    if(!db_m.shield)return damage;
    db_m.shield=false;
    TRACE("[db] heaven shield=%u to=%u",damage,(damage+1)/2);
    return (damage+1)/2;
}
static void db_wire_grant(Word a){
    unsigned lv=(db_mantles>>4)&3;
    if(!lv||!db_mantle_local(a))return;
    db_m.wire=1800.f*lv;
    db_m.sheathed=0;
    bug_left[3]=bug_max[3]=0;
    TRACE("[db] extra wire lv=%u ticks=%u slots=%u",lv,(unsigned)db_m.wire,db_wire_count());
}
static Word db_near_enemy(Word a,unsigned id,float limit){
    Word list=U(base,0x1851fe0);
    if(!list)return 0;
    for(unsigned i=0;i<10;i++){
        Word t=U(list,0x1c+4*i);
        if(!t||B(t,0x1054)!=B(a,0x1054)||(int32_t)U(t,0x17b0)<=0)continue;
        Word st=U(t,0x1428);
        if(!st||H(st,0x1b6)>=10000||H(st,0x1b6)!=id)continue;
        float x=F(t,0x40)-F(a,0x40),y=F(t,0x44)-F(a,0x44),z=F(t,0x48)-F(a,0x48);
        if(x*x+y*y+z*z<=limit*limit)return t;
    }
    return 0;
}
static void db_powder_burst(Word a,bool blue){
    Word t=db_near_enemy(a,db_m.target,blue?3000.f:500.f);
    db_m.dust=db_m.hits=0;db_m.time=0;
    if(!t||db_m.part>=8)return;
    unsigned power=(((db_mantles>>6)&4095)*(blue?125u:30u)+50u)/100u;
    /* Common damage accumulation, never assign enemy HP. This event has
     * no tracked weapon instance and must not produce another skill hit. */
    Word st=U(t,0x1428);
    if(!st||!B(st,416)||B(st,1452))return;
    B(st,1092)=1;
    call(0x9d6f8,t,db_m.part,power,1);
    TRACE("[db] powder burst blue=%u power=%u part=%u",blue,power,db_m.part);
}
static void db_mantle_step(Word a,float dt){
    if(!((db_mantles&0x1c003f)||db_dragon)||!a||a!=owner||quest_ended||(int16_t)H(a,0x13d6)<=0||
       H(a,0x2506)==256||!db_external()||db_skills_inactive()){
        db_mantle_reset();return;
    }
    if(!db_berserk_local(a)||!(dt>0.f&&dt<=6.f))return;
    if(db_m.actor!=a||db_m.area!=B(a,0x1054)){
        db_mantle_reset();
        db_m.actor=a;db_m.area=B(a,0x1054);db_m.book=page;
    }
    unsigned powder=db_mantles&3,heaven=(db_mantles>>2)&3;
    unsigned power=db_mantles>>18;
    Word packet=(powder||heaven||power||db_dragon)?db_rules(selected,9,db_m.heaven,0):0;
    unsigned hits=packet&255;
    if(hits){
        db_m.engaged=true;
        db_m.target=packet>>16;db_m.part=(packet>>8)&7;
    }
    bool near=db_m.engaged&&db_near_enemy(a,db_m.target,3000.f);
    if(db_dragon)db_dragon_step(a,near,hits,dt);
    /* Approximate enrage attention with the last confirmed live large
       target. One attack credit per update, never per blade or pellet. */
    if(power){
        if(db_m.latent>0){
            db_m.latent-=dt;
            if(db_m.latent<=0)TRACE("[db] latent ended");
        }else if(near){
            db_m.charge+=dt;
            if(hits&&!(B(a,0x3370)&1))db_m.charge+=15.f;
            if(db_m.charge>=9900.f){
                db_m.charge=0;db_m.latent=7200.f;
                TRACE("[db] latent start lv=%u affinity=%u cost100=%u",power,10*power,power<3?70:50);
            }
        }
    }
    bool falling=db_m.contact>0&&db_mantle_knockback(a);
    bool impact=falling&&!db_m.knocked;
    db_m.knocked=falling;
    if(db_m.contact>0)db_m.contact-=dt;
    if(heaven){
        if(db_m.relief>0)db_m.relief-=dt;
        if(!near||impact){
            if(db_m.heaven)TRACE("[db] heaven end impact=%u",impact);
            db_m.near=db_m.stamina=0;
            db_m.heaven=db_m.shield=false;
        }else if(!db_m.heaven&&(db_m.near+=dt)>=(heaven==1?1800.f:900.f)){
            db_m.heaven=db_m.shield=true;
            TRACE("[db] heaven active lv=%u edge=%u stamina=%u",heaven,U(a,0x2774),(unsigned)F(a,0x13e0));
        }
        if(db_m.heaven&&heaven==3){
            float now=F(a,0x13e0),cap=F(a,0x13e4);
            if(now>=0&&cap>0&&db_m.stamina<=cap&&db_m.stamina>now)F(a,0x13e0)=db_m.stamina;
            db_m.stamina=F(a,0x13e0);
        }
        if(db_m.heaven&&db_m.book!=page){
            heal_edge(a,50);
            if(heaven==3&&db_m.relief<=0){
                unsigned left=db_v.blight?db_rules(selected,15,0,0):0;
                if(left||(U(a,0x2850)&0x3ffu)||(int16_t)H(a,0x28e0)>0||
                   (int16_t)H(a,0x288c)>0||(int8_t)B(a,0x29b8)>0)db_m.relief=600;
                if(left)TRACE("[db] heaven blight remaining=%u cooldown=600",left);
                /* Keep the core's observed falling edge as the only recovery
                   signal. Do not consume the separate Bloodlust hit pulse. */
                if(U(a,0x2850)&0x3ffu)U(a,0x2850)&=~0x3ffu;
                static const unsigned blight_offsets[]={0x28ec,0x28f4,0x28f8,0x28fc,0x2900};
                for(unsigned i=0;i<5;i++)
                    if(F(a,blight_offsets[i])>0)F(a,blight_offsets[i])=0;
                if((int16_t)H(a,0x28e0)>0){
                    H(a,0x28e0)=0; /* blast */
                    F(a,0x28e4)=0;
                    B(a,0x28e8)=0;
                }
                if((int16_t)H(a,0x288c)>0)H(a,0x288c)=0; /* poison */
                if((int8_t)B(a,0x29b8)>0)B(a,0x29b8)=0;  /* bleed */
            }
            TRACE("[db] heaven swap edge=%u",U(a,0x2774));
        }
    }
    db_m.book=page;
    if(db_m.wire>0){
        db_m.wire-=dt;
        db_m.sheathed=drawn(a)?0:db_m.sheathed+dt;
        if(db_m.wire<=0||db_m.sheathed>=(((db_mantles>>4)&3)==1?60.f:180.f)){
            db_m.wire=0;bug_left[3]=bug_max[3]=0;
            TRACE("[db] extra wire end slots=%u",db_wire_count());
        }
    }
    if(!powder)return;
    if(db_m.dust){
        if((db_m.time-=dt)<=0){
            db_m.dust=3-db_m.dust;
            db_m.time+=db_m.dust==2?600.f:1200.f;
            TRACE("[db] powder phase=%u",db_m.dust);
        }
        if(db_m.dust==2&&hits)db_powder_burst(a,true);
        else if(db_m.dust==1&&impact)db_powder_burst(a,false);
    }else if(hits){
        db_m.hits+=hits;db_m.decay=0;
        if(db_m.hits>=(unsigned[]){0,75,56,38}[powder]){
            db_m.time=1200;db_m.dust=1;
            TRACE("[db] powder armed hits=%u",db_m.hits);
        }
    }else if(db_m.hits&&(!drawn(a)||!near)&&(db_m.decay+=dt)>=180){
        db_m.decay-=180;db_m.hits--;
    }
}
