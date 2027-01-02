/* Patch 014 rows 14/27 and 49-51. All balances belong to one hunter.
 * Timers use 60 Hz actor ticks. Fractional recovery never banks at cap. */
static struct DbVital {
    Word actor;
    unsigned failed,progress,clears,infected,rem,internal;
    bool red_phase;
    unsigned blood,stage; /* 40000 units per HP, separate from healing remainder */
    Word pending;
    unsigned request,tag,ring,blight,keep_hp,keep_end;
    bool challenge,silver,slip_red;
    float ttl,slip;
    float awake,blight_cd;
    float regen,drain,window,cooldown;
} db_v;
static bool db_internal_heal(void){return db_v.internal;}
static void db_vital_reset(void){
    /* Freestanding guest image has no libc memset. */
    volatile unsigned char *bytes=(volatile unsigned char *)&db_v;
    for(unsigned i=0;i<sizeof db_v;i++)bytes[i]=0;
}
static bool db_vital_local(Word a){
    return db_vitals&&db_external()&&!db_skills_inactive()&&quest_slot==selected&&
           selected<3&&db_berserk_local(a);
}
static unsigned db_vital_up(Word a){
    return !db_v.internal&&db_vital_local(a)?(db_vitals&3u)|(db_v.actor==a&&db_v.blight?4u:0u):0;
}
static unsigned db_infection(Word a){
    return db_v.actor==a&&db_v.infected&&db_vital_local(a)?((db_vitals>>9)&3u):0;
}
static float db_frenzy_cost(Word a){
    return 1.f-.1f*db_infection(a);
}
static unsigned db_cured_affinity(Word a){
    return db_v.actor==a&&db_v.window>0&&!db_v.failed&&!db_v.infected&&db_vital_local(a)?
           ((((db_vitals>>9)&3u))==1?20:25):0;
}
/* Keep one extra decimal place for Silver Slicers. Item, Kushala,
 * Frenzy and passive recovery never receive its 1.1x drain bonus. */
enum { DB_HP_UNIT=40000 };
static unsigned db_heal_units(unsigned cents,bool blue,bool drain){
    return cents*(10+(db_vitals&3u))*(blue?3:4)*(drain&&db_v.silver?11:10);
}
static unsigned db_awake_bonus(Word a,bool element){
    if(!db_v.stage||db_v.actor!=a||!db_vital_local(a))return 0;
    unsigned rank=(db_vitals>>11)&3u;
    if(db_v.stage==1)return (unsigned[]){0,5,5,15}[rank];
    return rank==3&&element?30:(unsigned[]){0,10,20,40}[rank];
}
/* Count Blood Rite and Bloodblight pulses, after healing modifiers but
 * before the HP cap. The second threshold replaces the first timer. */
static void db_blood_credit(Word a,unsigned cents){
    if(!(db_vitals&(3u<<11))||db_v.stage==2)return;
    db_v.blood+=db_heal_units(cents,db_berserk_active(a),true);
    unsigned stage=db_v.blood>=150*DB_HP_UNIT?2:db_v.blood>=50*DB_HP_UNIT?1:0;
    if(stage>db_v.stage){
        db_v.stage=stage;
        db_v.awake=1800;
        TRACE("[db] awakening stage=%u units=%u raw=%u element=%u",stage,db_v.blood,db_awake_bonus(a,false),db_awake_bonus(a,true));
    }
}
static unsigned db_vital_amount(Word a,unsigned cents,bool blue,bool drain){
    unsigned hp=H(a,0x13d6),cap=H(a,0x13d8);
    if(hp>=cap){db_v.rem=0;return 0;}
    if(cents>100000)cents=100000;
    unsigned sum=db_heal_units(cents,blue,drain)+db_v.rem;
    unsigned whole=sum/DB_HP_UNIT;
    db_v.rem=whole>=cap-hp?0:sum%DB_HP_UNIT;
    return whole>cap-hp?cap-hp:whole;
}
/* Only confirmed local medicine actions. A stale selected item must
 * never reduce a skill, companion heal or the internal HP service. */
static unsigned db_vital_scale(Word a,unsigned amount,bool blue,Word mode){
    if(amount>1000)return amount;
    unsigned cents=amount*100;
    if(!mode&&db_v.blight&&db_v.actor==a&&H(a,0x2506)==1&&H(a,0x250a)==87){
        unsigned id=H(a,0x2520);
        switch(id){
        case 28:case 29:case 1724:
            cents=amount*70*65/100;break;
        case 9:case 10:case 27:case 31:case 32:case 1716:case 1717:case 1725:case 1726:
            cents=amount*65;break;
        }
        TRACE("[db] blight item=%u amount=%u raw100=%u",id,amount,cents);
    }
    return db_vital_amount(a,cents,blue,false);
}
/* Called only inside the native contact scope after avoidance. A
 * rejected, stale or ambiguous collision never applies an ailment. */
static bool db_blight_contact(Word a){
    if(!db_v.pending||db_v.actor!=a)return false;
    Word enemy=db_v.pending;
    db_v.pending=0;
    if(!db_v.challenge||db_v.ttl<=0||!db_life_local(a)||db_v.ring>=20||
       (db_v.ring+1)%20!=B(a,0x31e8)||H(a,0x31ea+2*db_v.ring)!=db_v.request||
       H(a,0x3214)!=db_v.tag||db_rules(selected,14,enemy,0)!=1200)return false;
    TRACE("[db] blight contact req=%u tag=%u enemy=%x",db_v.request,db_v.tag,enemy);
    return true;
}
static void db_blight_keep(Word a,unsigned hp){
    if(a!=db_v.actor||!db_life_local(a))return;
    unsigned now=H(a,0x13d6);
    if(now>=hp||hp>H(a,0x13d8))return;
    /* GU writes its 50% red after +4f0 returns. Raise only that hit's
       floor on the next actor tick, never overwrite a larger end. */
    db_v.keep_hp=now;
    db_v.keep_end=now+(hp-now)*8/10;
    TRACE("[db] blight hp=%u->%u target=%u",hp,now,db_v.keep_end);
}
static void db_blight_step(Word a,float dt,unsigned ticks,bool red){
    if((!ticks)!=(!db_v.blight)){
        TRACE("[db] blight ticks=%u hp=%u red=%u blue=%u",ticks,H(a,0x13d6),H(a,0x13da),page);
        db_v.slip=0;
    }
    db_v.blight=ticks;
    if(!ticks)return;
    if(red!=db_v.slip_red){db_v.slip_red=red;db_v.slip=0;}
    unsigned interval=red?45:90;
    if((db_v.slip+=dt)<interval)return;
    db_v.slip-=interval;
    unsigned hp=H(a,0x13d6);
    if(red&&!db_berserk_active(a))H(a,0x13da)--;
    else if(hp>1){
        Word survived=0;
        call(0x2f0c9c,a,0u-1,(Word)(uintptr_t)&survived,4);
        if(H(a,0x13d6)<hp)H(a,0x13da)=H(a,0x13d6);
    }
    TRACE("[db] blight tick=%u rate=%u hp=%u red=%u",ticks,interval,H(a,0x13d6),H(a,0x13da));
}
static void db_grant(Word a,unsigned cents,unsigned source){
    unsigned gain=db_vital_amount(a,cents,db_berserk_active(a),source==112||source==13);
    if(gain){
        Word survived=0;
        db_v.internal=1;
        call(0x2f0c9c,a,gain,(Word)(uintptr_t)&survived,4);
        db_v.internal=0;
        if(db_berserk_active(a))db_berserk_red(a);
    }
    (void)source;
    TRACE("[db] recovery src=%u raw100=%u gain=%u hp=%u rem=%u blue=%u",source,cents,gain,H(a,0x13d6),db_v.rem,page);
}
static void db_vital_step(Word a,float dt){
    if(!db_vitals||quest_ended||!a||a!=owner||(int16_t)H(a,0x13d6)<=0||H(a,0x2506)==256){
        db_vital_reset();return;
    }
    if(!db_vital_local(a)||!(dt>0.f&&dt<=6.f))return;
    if(db_v.actor!=a){db_vital_reset();db_v.actor=a;}
    unsigned speed=(db_vitals>>2)&3,kush=(db_vitals>>4)&7;
    unsigned rite=(db_vitals>>7)&3,lust=((db_vitals>>9)&3u);
    Word pulse=(rite||lust)?db_rules(selected,DB_PULSE,0,0):0;
    unsigned mv=pulse>>16,loss=pulse&65535;
    if(db_v.stage&&(db_v.awake-=dt)<=0){
        db_v.stage=db_v.blood=0;
        db_v.awake=0;
        TRACE("[db] awakening expired");
    }
    /* Phase 13 is optional. Sample red health before either recovery.
     * Patch 014 MysteryDebuff[R]Vital, capped before Recovery Up. */
    Word packet=(db_vitals&0x8000u)?db_rules(selected,13,0,0):0;
    if((packet>>29)||((packet>>16)&2047u)>1200)packet=0;
    db_v.challenge=!!(packet&(1u<<28));
    db_v.silver=!!(packet&(1u<<27));
    if(db_v.pending&&(!db_v.challenge||(db_v.ttl-=dt)<=0))db_v.pending=0;
    if(db_v.keep_end){
        if(((packet>>16)&2047u)&&db_v.keep_hp==H(a,0x13d6)&&!db_berserk_active(a)&&
           db_v.keep_end<=H(a,0x13d8)&&H(a,0x13da)<db_v.keep_end)H(a,0x13da)=db_v.keep_end;
        db_v.keep_end=0;
    }
    bool recoverable=db_berserk_active(a)||(H(a,0x13da)>H(a,0x13d6)&&H(a,0x13da)<=H(a,0x13d8));
    db_blight_step(a,dt,(packet>>16)&2047u,recoverable);
    unsigned siphon=packet&65535u;
    if(db_v.blight_cd>0)db_v.blight_cd-=dt;
    if(siphon&&db_v.blight_cd<=0){
        unsigned cents=siphon*(recoverable?18:9),cap=recoverable?4000:1500;
        if(cents>cap)cents=cap;
        db_v.blight_cd=12;
        db_blood_credit(a,cents);
        db_grant(a,cents,13);
    }
    if(db_v.cooldown>0)db_v.cooldown-=dt;
    if(rite&&loss)TRACE("[db] rite loss=%u ready=%u",loss,(unsigned)(db_v.cooldown<=0));
    if(rite&&loss&&db_v.cooldown<=0){
        db_v.cooldown=12;
        unsigned cents=loss*(unsigned[]){0,3,6,10}[rite];
        db_blood_credit(a,cents);
        db_grant(a,cents,112);
    }
    if(db_v.window>0&&(db_v.window-=dt)<=0){
        db_v.failed=db_v.infected;
        db_v.infected=db_v.progress=0;
        db_v.drain=0;
        db_v.window=db_v.failed?5400.f:0.f;
        TRACE("[db] frenzy timeout failed=%u ticks=%u hp=%u",db_v.failed,(unsigned)db_v.window,H(a,0x13d6));
    }
    if(lust&&mv&&db_v.window<=0){
        db_v.infected=1;db_v.window=7200;
    }
    if(db_v.infected){
        db_v.progress+=mv;
        if(mv)TRACE("[db] frenzy mv=%u sum=%u hp=%u",mv,db_v.progress,H(a,0x13d6));
        if(db_v.progress>=600+100*db_v.clears){
            db_wire_grant(a);
            if(db_v.clears<4)db_v.clears++;
            db_v.progress=db_v.infected=0;
            (void)db_rules(selected,DB_PULSE,1,0); /* Coalescence */
            db_v.window=lust==3?5400:3600;
            db_v.drain=0;
            unsigned end=H(a,db_berserk_active(a)?0x13d8:0x13da),hp=H(a,0x13d6);
            if(end>hp){
                Word survived=0;
                db_v.internal=1;
                call(0x2f0c9c,a,end-hp,(Word)(uintptr_t)&survived,4);
                db_v.internal=0;
                if(db_berserk_active(a))db_berserk_red(a);
            }
            TRACE("[db] overcome crit=%u ticks=%u hp=%u",db_cured_affinity(a),(unsigned)db_v.window,H(a,0x13d6));
        }else if((db_v.drain+=dt)>=60){
            db_v.drain-=60;
            unsigned hp=H(a,0x13d6);
            if(hp>1){
                Word survived=0;
                call(0x2f0c9c,a,0u-1,(Word)(uintptr_t)&survived,4);
                if(db_berserk_active(a))db_berserk_red(a);
                else if(H(a,0x13da)<hp)H(a,0x13da)=hp;
            }
            TRACE("[db] infection hp=%u blue=%u",H(a,0x13d6),page);
        }
    }
    if(db_v.failed&&!db_berserk_active(a)&&H(a,0x13da)>H(a,0x13d6)){
        TRACE("[db] frenzy remove red=%u hp=%u",H(a,0x13da),H(a,0x13d6));
        H(a,0x13da)=H(a,0x13d6);
    }
    unsigned hp=H(a,0x13d6),end=H(a,0x13da);
    bool red=!db_berserk_active(a)&&end>hp;
    bool boosted=db_life.actor==a&&db_life.boost>0.f;
    bool blocked=db_v.blight||db_v.failed||db_v.infected||db_scroll_level(DB_DERELICTION_SHIFT);
    if(red&&(blocked||speed||boosted)&&F(a,0x279c)>=0&&F(a,0x279c)<7)F(a,0x279c)=7;
    /* Recovery Speed affects only ordinary recoverable red. It cannot
     * multiply Kushala ticks or turn the Berserk pool into free HP. */
    /* Red recovery and Kushala have independent cadences. Neither may
       spend a partial tick earned by the other. */
    if(red!=db_v.red_phase){
        db_v.red_phase=red;
        db_v.regen=0;
    }
    float interval=red&&(speed||boosted)&&!blocked?120.f/(speed+1):
                   (!red&&!blocked&&kush>=3?60.f:0.f);
    if(!interval||hp>=H(a,0x13d8)){
        db_v.regen=0;
        if(hp>=H(a,0x13d8))db_v.rem=0;
        return;
    }
    /* Bleed relief speeds red recovery and Kushala. GU Immunizer only
       speeds Kushala here. Overlap is capped at one doubling. */
    float step=(boosted||(!red&&F(a,0x13ec)>0.f))?2.f*dt:dt;
    if((db_v.regen+=step)>=interval){
        db_v.regen-=interval;
        if(red){
            Word survived=0;
            db_v.internal=1;
            call(0x2f0c9c,a,1,(Word)(uintptr_t)&survived,4);
            db_v.internal=0;
            TRACE("[db] red speed=%u hp=%u end=%u",speed,H(a,0x13d6),end);
        }else db_grant(a,100,101);
    }
}
