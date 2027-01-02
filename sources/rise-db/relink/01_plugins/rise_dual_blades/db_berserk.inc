/* Sunbreak patch 014, skills.user rows 151-154 and 189-191.
 * GU keeps the live pool as real HP, so ailments, items and fainting
 * see the right amount. Only the local gauge renders it as all red. */
static bool db_berserk_ready;
static Call db_native_health_gauge;
static Word db_berserk_contact;
static unsigned db_berserk_guts;
static struct {
    Word actor;
    float clock,stamina;
    unsigned twice_rate,tenths,quarters;
#ifdef DB_TRACE
    bool hud_seen;
#endif
} db_berserk;

static void db_berserk_reset(void){
    /* The old actor can already be gone. Never dereference it here. */
    db_berserk.actor=db_berserk_contact=0;
    db_berserk_guts=0;
    db_berserk.clock=db_berserk.stamina=0.f;
    db_berserk.twice_rate=2;
    db_berserk.tenths=db_berserk.quarters=0;
#ifdef DB_TRACE
    db_berserk.hud_seen=false;
#endif
}
static bool db_berserk_local(Word a){
    return a&&a==owner&&!quest_ended&&!area_paused&&U(a,0)==base+VT&&
        !U(a,0x13c8)&&(int16_t)H(a,0x13d6)>0&&(int16_t)H(a,0x13d8)>0&&
        H(a,0x2506)!=256&&H(a,0x2506)<512;
}
static bool db_berserk_active(Word a){
    return a&&a==db_berserk.actor&&page==1&&db_berserk_ready&&
        db_berserk_local(a)&&db_level(DB_BERSERK)>0;
}
static unsigned db_strife_tier(Word a){
    if(!db_berserk_local(a))return 0;
    int hp=H(a,0x13d6),cap=H(a,0x13d8),end=(int16_t)H(a,0x13da);
    int red=db_berserk_active(a)?hp:(end>cap?cap:end)-hp;
    return red<=0?0:red*5>=cap*3?2:1;
}
static unsigned db_strife_affinity(Word a){
    static const uint8_t add[][3]={{0,0,0},{0,5,10},{0,10,15},{0,10,20}};
    unsigned lv=db_level(DB_STRIFE);
    return lv&&lv<=3?add[lv][db_strife_tier(a)]:0;
}
static float db_strife_element(Word a){
    unsigned lv=db_level(DB_STRIFE);
    unsigned tier=lv&&lv<=3?db_strife_tier(a):0;
    return tier?1.f+.05f*(lv+tier-1):1.f;
}
static bool db_strife_unlimited(Word a){
    return db_level(DB_STRIFE)==3&&db_strife_tier(a)==2;
}
/* Both stamina() and db_fixed_cost() respect Strife. For GU's own sprint
 * and roll, keep natural recovery and respect changes to the food cap.
 * No shared hook or global infinite-stamina status is needed. */
static void db_strife_stamina(Word a){
    if(!db_strife_unlimited(a)){db_berserk.stamina=0.f;return;}
    float cap=F(a,0x13e4),now=F(a,0x13e0),held=db_berserk.stamina;
    if(!(cap>0.f&&now>=0.f)){db_berserk.stamina=0.f;return;}
    if(held>cap)held=cap;
    if(now<held)F(a,0x13e0)=now=held;
    db_berserk.stamina=now;
}
static void db_berserk_red(Word a){
    /* GU's natural regeneration can only run when end > current. */
    if(H(a,0x13da)!=H(a,0x13d6))H(a,0x13da)=H(a,0x13d6);
}
static void db_berserk_hit(Word a,unsigned damage){
    unsigned rate=damage>=60?8:damage>=30?4:3;
    if(db_berserk.twice_rate<rate)db_berserk.twice_rate=rate;
    TRACE("[db] TB hit a=%x hp=%u damage=%u rate100=%u",a,H(a,0x13d6),damage,db_berserk.twice_rate*50);
}
/* f_4f0c9c still tests the pre-dispatch delta against the original HP
 * after +4f0 returns. Of contact modes 1/2 only mode 2 can use Guts.
 * Temporarily close only equipped, unused 32-bit survival flags for a
 * lethal converted contact. A pre-spent charge must stay spent. */
static void db_berserk_protect_guts(Word a,unsigned damage){
    unsigned hp=H(a,0x13d6);
    if(hp<64||damage<hp||!U(a,0x13c4))return;
    if(!U(a,0x2874)&&(call(0x2864c4,a,0xc0,0,0)||call(0x2864c4,a,0x138,0,0)||
                       call(0x2864e0,a,0x59,0,0)==1)){
        U(a,0x2874)=1;db_berserk_guts|=1;
    }
    if(!U(a,0x2878)&&call(0x2864d4,a,0x2b,0,0)==1){
        U(a,0x2878)=1;db_berserk_guts|=2;
    }
}
/* Only the optional Sunbreak survival snapshot grants ownership.
 * Transient state belongs to one life, not a scroll or equipment record. */
static struct {
    Word actor;
    unsigned bank;
    bool bleeding,spent;
    float move,boost;
} db_life;
static bool db_life_local(Word a){
    return (db_vitals&0x8000u)&&db_berserk_ready&&db_external()&&
           quest_slot==selected&&selected<3&&!db_skills_inactive()&&db_berserk_local(a);
}
static void db_life_reset(void){
    db_life.actor=db_life.bank=0;
    db_life.bleeding=db_life.spent=false;
    db_life.move=db_life.boost=0.f;
}
static void db_life_sync(Word a){
    if(db_life.actor!=a){db_life_reset();db_life.actor=a;}
    bool bleeding=(int8_t)B(a,0x29b8)>0;
    if(bleeding){
        /* Only GU's action damage timer. Never touch its cure timer,
           fire or poison. GU's timer threshold exceeds a full actor tick. */
        F(a,0x29c0)=0.f;
        if(!db_life.bleeding){
            db_life.bank=15;
            TRACE("[db] bleed start bank=15");
        }
    }else if(db_life.bleeding){
        TRACE("[db] bleed cleared bank=%u",db_life.bank);
        db_life.bank=0;db_life.move=0.f;db_life.boost=3600.f;
    }
    db_life.bleeding=bleeding;
}
static void db_bleed_action(Word a,unsigned add){
    if(!add||!db_life_local(a))return;
    db_life_sync(a);
    if(!db_life.bleeding||db_life.bank>=60)return;
    db_life.bank+=add;
    if(db_life.bank>60)db_life.bank=60;
    TRACE("[db] bleed add=%u bank=%u",add,db_life.bank);
}
static void db_life_step(Word a,float dt,bool running){
    if(!db_life_local(a)){
        if(quest_ended||(a&&a==owner&&U(a,0)==base+VT&&
           ((int16_t)H(a,0x13d6)<=0||H(a,0x2506)==256)))db_life_reset();
        return;
    }
    if(!(dt>0.f&&dt<=6.f))return;
    if(db_life.boost>0.f)db_life.boost-=dt;
    db_life_sync(a);
    if(!running||!db_life.bleeding){db_life.move=0.f;return;}
    if((db_life.move+=dt)>=120.f){
        db_life.move-=120.f;db_bleed_action(a,1);
    }
}
static unsigned db_life_contact(Word a,unsigned damage,bool blue,Word mode){
    if(!damage||!db_life_local(a))return damage;
    db_life_sync(a);
    if(db_life.bank){
        TRACE("[db] bleed contact base=%u extra=%u",damage,db_life.bank);
        damage+=db_life.bank;db_life.bank=0;
    }
    unsigned lv=(db_vitals>>13)&3u,hp=H(a,0x13d6);
    if(!blue&&lv&&!db_life.spent&&hp>=88-8*lv&&damage>=hp){
        if(mode==2)db_berserk_protect_guts(a,damage);
        db_life.spent=true;
        TRACE("[db] guts lv=%u hp=%u damage=%u",lv,hp,damage);
        return hp-1;
    }
    return damage;
}

/* The existing DB damage path opens this scope only after Redirection,
 * Vault and the queued dodge check have had a chance to consume the hit. */
static Word db_berserk_damage(Call next,Word a,Word b,Word c,Word d){
    if(!db_berserk_active(a)&&!db_life_local(a)&&a&&a==owner&&((db_mantles&15)||(db_dragon&12))&&B(a,0x31e0)&&(int16_t)H(a,0x321c)>0){
        Word prior=db_berserk_contact;
        db_berserk_contact=a;
        Word ret=next(a,b,c,d);
        if(db_berserk_contact==a)db_berserk_contact=prior;
        return ret;
    }
    if((!db_berserk_active(a)&&!db_life_local(a))||!B(a,0x31e0)||(int16_t)H(a,0x321c)<=0)return next(a,b,c,d);
    Word old=db_berserk_contact,equip=U(a,0x13c4);
    unsigned saved=db_berserk_guts,area=B(a,0x1054);
    db_berserk_contact=a;db_berserk_guts=0;
    Word result=next(a,b,c,d);
    if(db_berserk_contact!=a)return result; /* owner reset during native call */
    unsigned held=db_berserk_guts;
    db_berserk_contact=old;
    db_berserk_guts=saved;
    if(a!=owner||quest_ended||area_paused||(db_berserk.actor!=a&&db_life.actor!=a))return result;
    Word manager=U(base,0x1885b58);
    if(!manager||call(0x276278,manager,0,0,0)!=a||B(a,0x1054)!=area||U(a,0x13c4)!=equip)return result;
    if((held&1)&&U(a,0x2874)==1)U(a,0x2874)=0;
    if((held&2)&&U(a,0x2878)==1)U(a,0x2878)=0;
    if(db_berserk_active(a))db_berserk_red(a);
    return result;
}
/* Only w11's +4f0 virtual slot. Positive deltas have already gone
 * through GU item and recovery skills. Carry fractional healing so
 * multiple small doses (e.g. moving medicine) are not rounded away. */
static Word db_berserk_hp(Word a,Word amount,Word mode,Word d){
    bool blue=db_berserk_active(a);
    unsigned keep=0;
    if(a&&a==db_berserk_contact&&(int32_t)amount<0&&(mode==1||mode==2)){
        unsigned damage=db_mantle_damage(a,0u-amount);
        if(damage&&db_blight_contact(a)&&!blue)keep=H(a,0x13d6);
        amount=0u-db_life_contact(a,damage,blue,mode);
    }
    if((int32_t)amount>0&&db_internal_heal())return call(0x2a451c,a,amount,mode,d);
    if(!blue){
        if((int32_t)amount>0&&db_vital_up(a))amount=db_vital_scale(a,amount,false,mode);
        Word result=call(0x2a451c,a,amount,mode,d);
        if(keep)db_blight_keep(a,keep);
        return result;
    }
    int32_t change=(int32_t)amount;
    if(change<0&&a==db_berserk_contact&&(mode==1||mode==2)){
        db_berserk_hit(a,0u-amount);
        if(mode==2)db_berserk_protect_guts(a,0u-amount);
        amount=0;
    }else if(change>0&&db_vital_up(a)){
        amount=db_vital_scale(a,amount,true,mode);
    }else if(change>0){
        unsigned heal=amount*3+db_berserk.quarters;
        amount=heal/4;
        db_berserk.quarters=heal%4;
    }
    Word result=call(0x2a451c,a,amount,mode,d);
    if(db_berserk_active(a)){
        db_berserk_red(a);
        if(H(a,0x13d6)>=H(a,0x13d8))db_berserk.quarters=0;
        if(change>0)TRACE("[db] TB heal a=%x raw=%d scaled=%u hp=%u rem=%u",a,change,amount,H(a,0x13d6),db_berserk.quarters);
    }
    return result;
}
static void db_berserk_step(Word a,float dt){
    if(!a||a!=owner)return;
    if(quest_ended||(int16_t)H(a,0x13d6)<=0||H(a,0x2506)==256){db_berserk_reset();return;}
    if(!db_berserk_local(a)){db_berserk.stamina=0.f;return;}
    if(db_berserk.actor&&db_berserk.actor!=a)db_berserk_reset();
    unsigned lv=page==1&&db_berserk_ready?db_level(DB_BERSERK):0;
    unsigned hp=H(a,0x13d6),cap=H(a,0x13d8);
    if(!lv){
        if(db_berserk.actor==a){
            if(hp>cap)hp=cap;
            H(a,0x13d6)=(hp+1)/2;
            H(a,0x13da)=hp;
            TRACE("[db] TB exit a=%x hp=%u end=%u",a,H(a,0x13d6),hp);
            db_berserk_reset();
        }
        db_strife_stamina(a);
        return;
    }
    if(db_berserk.actor!=a){
        unsigned end=(int16_t)H(a,0x13da)>0?H(a,0x13da):0;
        db_berserk_reset();
        db_berserk.actor=a;
        if(end>hp)hp=end;
        H(a,0x13d6)=hp>cap?cap:hp;
        TRACE("[db] TB enter a=%x lv=%u hp=%u max=%u",a,lv,H(a,0x13d6),cap);
    }
    db_berserk_red(a);
    /* Zero-time page commits are idempotent. GU delta is in 60 Hz
     * ticks and is clamped to six by delta(), below one 0.2 s period. */
    if(dt>0.f&&dt<=6.f){
        db_berserk.clock+=dt;
        if(db_berserk.clock>=12.f){
            db_berserk.clock-=12.f;
            unsigned total=db_berserk.tenths+(lv==1?3:2)*db_berserk.twice_rate;
            db_berserk.tenths=total%10;
            if(total>=10){
                /* GU +2f0c9c mode 1 permits zero and dispatches the
                 * native faint action, unlike nonlethal modes 3/4. */
                Word survived=0;
                call(0x2f0c9c,a,0u-total/10,(Word)(uintptr_t)&survived,1);
                TRACE("[db] TB slip a=%x debit=%u hp=%u rate100=%u rem=%u",a,total/10,H(a,0x13d6),db_berserk.twice_rate*50,db_berserk.tenths);
                if((int16_t)H(a,0x13d6)<=0){db_berserk_reset();return;}
                db_berserk_red(a);
            }
        }
    }
    db_strife_stamina(a);
}
/* f_845868 fills the local health meter before f_79768c consumes
 * it. Resolve the very same HUD hunter again, never a party slot. */
static Word db_berserk_gauge(Word hud,Word b,Word c,Word d){
    Word result=db_native_health_gauge(hud,b,c,d);
    if(hud&&db_berserk.actor&&db_berserk.actor==owner&&!quest_ended&&!area_paused){
        Word manager=U(base,0x1885b58);
        Word a=manager?call(0x276278,manager,0,0,0):0;
        if(db_berserk_active(a)){
            F(hud,0xcc)=F(hud,0x60);
            F(hud,0x60)=0.f;
#ifdef DB_TRACE
            if(!db_berserk.hud_seen){
                TRACE("[db] TB hud a=%x gauge=%x green=%u red=%u",a,hud,(unsigned)F(hud,0x60),(unsigned)F(hud,0xcc));
                db_berserk.hud_seen=true;
            }
#endif
        }
    }
    return result;
}
static bool camera_site(Word,Word,Word);
static void db_berserk_install(void){
    Word slot=base+VT+0x4f0,site=base+0x645868;
    static const Call handler=db_berserk_hp;
    static Patch patch;
    if(U(slot,0)==base+0x2a451c&&camera_site(site,0xe92d48f0,0xe1a04000)){
        db_add_hook((void*)(uintptr_t)site,(void*)db_berserk_gauge,(void**)&db_native_health_gauge);
        if(db_native_health_gauge){
            patch=db_make_patch((void*)(uintptr_t)slot,&handler,4,0);
            if(patch.address)db_enable_patch(&patch);
            if(U(slot,0)==(Word)(uintptr_t)handler){db_berserk_ready=true;return;}
            if(patch.enabled)db_disable_patch(&patch);
        }
    }
    db_log(2,"[db] Berserk disabled: health gauge or w11 HP entry unavailable");
}
