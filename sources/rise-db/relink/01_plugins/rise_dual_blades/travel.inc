static bool recovery_bug[4];
#include "sky.inc"
static bool inv_set,buffed,healed,countered,evaded;
static struct {
    Word source,work;
    unsigned request;
} honed_hit;
/* The stock sphere pass can keep submitting the same moving volume as
   long as it overlaps the hunter. A later swing (even from the same
   actor and work buffer) has its own id and must pass the timer again. */
static struct EvasionContact {
    Word source,work;
    unsigned request,area;
    float first,last;
} avoided_hits[8];
static float contact_clock;
static void reset_evades(void){
    contact_clock=0;
    for(unsigned i=0;i<ARRAY_SIZE(avoided_hits);i++)avoided_hits[i].work=0;
    honed_hit.work=0;
}
static float light_left;
static unsigned light_area;
static unsigned ready_bugs(void){
    unsigned ready=0;
    for(unsigned j=0;j<db_wire_count();j++)ready+=bug_left[j]<=0;
    return ready;
}
#include "field.inc"
#include "surface.inc"
#include "spiral.inc"
#include "pierce.inc"
#include "backride.inc"
/* Airborne attacks and GU's monster separation try to move the hunter
   in opposite directions. Filter this monster's contribution only.
   The original call still handles contacts, terrain and other actors. */
static Call native_body_push;
static Word db_body_push(Word manager,Word a,Word monster,Word arg){
    if(!a||a!=owner||quest_ended||!bound(a)||!monster)
        return native_body_push(manager,a,monster,arg);
    float f=F(a,0x500),weight=1.f;
    bool arrival=node==4315||node==4164||node==4280||node==4411||node==4434||
        node==4419||node==4435||node==4410||node==4444||node==4451;
    if((node==4269||node==4264)&&f>=30&&f<65){
        weight=f<36?(36.f-f)/6.f:f>50?(f-50.f)/15.f:0.f;
    }else if(air.live&&(rapid_chain(node)||node==4265||node==4270||node==4171||node==4287||
             node==4405||node==4440||node==4165||node==4167||node==4214||
             node==4403||node==4407||node==4438||node==4442)){
        weight=0;
    }else if(arrival&&f<18.f)weight=f/18.f;
    if(weight>=1.f)return native_body_push(manager,a,monster,arg);
    float x=F(a,0x1040),z=F(a,0x1048);
    Word result=native_body_push(manager,a,monster,arg);
    float dx=F(a,0x1040)-x,dz=F(a,0x1048)-z;
    float extent=absolute(dx)+absolute(dz);
    if(extent>1.f){
        float cap=1.5f+15.f*weight*weight;
        if(extent*weight>cap)weight=cap/extent;
        TRACE("[db] separation n=%u f=%u delta=%d,%d pct=%u",node,(unsigned)f,(int)dx,(int)dz,(unsigned)(100*weight));
    }
    F(a,0x1040)=x+weight*dx;F(a,0x1048)=z+weight*dz;
    return result;
}
static bool spend(unsigned id){
    const struct Special *s=special+id;
    if(ready_bugs()<s->cost)return false;
    unsigned n=0;
    for(unsigned j=0;j<db_wire_count()&&n<s->cost;j++)if(bug_left[j]<=0){
        recovery_bug[j]=id==1079||id==1086;
        bug_max[j]=s->time;bug_left[j]=bug_max[j]*++n;
        TRACE("[db] paid node=%u bug=%u frames=%u remain=%u",id,j,s->time,ready_bugs());
    }
    if(n&&id>=4000)db_wind_start(owner);
    return true;
}
static unsigned silk_route(Word a,unsigned target){
    unsigned id=0;
    if(target==284||target==4062)id=silk_a?0:demon(a)?4241:4235;
    if(target==318||target==4130)id=silk_a?(demon(a)?4468:4467):0;
    if((target==287||target==4066)&&!silk_x)id=demon(a)?4256:4260;
    if((target==287||target==4066||target==286||target==4063)&&silk_x==1)
        id=demon(a)?(air.live?4251:4253):(air.live?4248:4244);
    if((target==313||target==4125)&&silk_x==2)
        id=demon(a)?(air.live?4440:4445):(air.live?4405:4400);
    return ready_bugs()>=special[id].cost?id:0;
}
static void attack_event(Word a,Word target,Word work,unsigned hit){
    drill_contact(a,target,work);
    pierce_contact(a,target,work,hit);
    ride_contact(a,target,work);
}
static void resource_step(Word a,float dt){
    if(dt<=0)return;
    contact_clock+=dt;
    if(light_left>0){
        float left=light_left-dt;
        light_left=left>0&&drawn(a)&&B(a,0x1054)==light_area&&H(a,0x2506)<64?left:0;
    }
    bool recovered=false;
    for(unsigned i=0;i<db_wire_count();i++)if(bug_left[i]>0){
        bug_left[i]-=dt*db_wire_speed(a,recovery_bug[i]);
        if(bug_left[i]<=0.f){bug_left[i]=0;recovered=true;}
    }
    if(recovered&&!area_paused){
        audible(a,SND_bug16+voice_choice(SND_bug16_count));
        fx_at(a,FX_RETURN,0,.39f);
    }
    if(burst_left>0.f){
        burst_left-=dt;
        if(burst_left<0.f)burst_left=0;
    }
}
static void heal_edge(Word a,unsigned amount){
    unsigned now=U(a,0x2774),max=U(a,0x2778);
    if(now<max&&max<10000u)call(0x2ad288,a,amount>max-now?max-now:amount,0,0);
    TRACE("[db] sharp node=%u now=%u max=%u to=%u",node,now,max,U(a,0x2774));
}
static void special_timers(Word a,float f){
    const struct Special *s=special+node;
    if(!inv_set&&s->inv&&f>=s->start){
        float inv=s->inv;
        if(F(a,0x2b40)<inv)F(a,0x2b40)=inv;
        inv_set=true;
    }
    if(node==4467||node==4468){
        if(!buffed&&f>=65){burst_left=DB_SharpnessRecoveryBuffValidMaxTimer*60;buffed=true;}
        if(!healed&&f>=70){heal_edge(a,DB_SharpnessRecoveryBuffHealValue);rumble(a,21,4);healed=true;}
    }
}
static Call native_damage,native_flinch;
static Word guarding;
/* This is GU's light flinch query only. Neither the damage amount,
   the strong armor test, nor the KO and status packets are modified. */
static Word light_check(Word a,Word b,Word c,Word d){
    Word ordinary=native_flinch(a,b,c,d);
    if(a&&a==guarding){
        TRACE("[db] light node=%u f=%u left=%u type=%u native=%u",node,(unsigned)F(a,0x500),(unsigned)light_left,B(a,0x3216),ordinary);
        return 1;
    }
    return ordinary;
}
static bool resist(Word a){
    if(bound(a))return defense[node].light||light_left>0;
    unsigned g=H(a,0x2506);
    return drawn(a)&&(g==1||g==2)&&!H(a,0x250a)&&(demon(a)||light_left>0);
}
static void honed(Word a){
    if(evaded||burst_left<=0.f)return;
    evaded=true;
    unsigned before=U(a,0x2774);
    heal_edge(a,DB_SharpnessRecoveryBuffHealValue);
    if(U(a,0x2774)>before)silk_note(a,SND_hone);
    hone_light();
    fx_pulse(a);
    rumble(a,27,4);
}
static bool recovery_open(Word a){
    /* DamageReflex.update uses the start frame, then watches the live
       invulnerability clock. Type 8 reads the move's own start value
       (Demon Flight, Tower Vault); types 0..7 use the weapon settings. */
    return defense[node].evade&&F(a,0x500)>=defense[node].first&&F(a,0x2b40)>0;
}
static void roll_clock(Word a,unsigned id){
    float prior=F(a,0x2b40),timer=pioneer(id)?PIONEER_INV:ESCAPE_INV;
    if(escape_id(id)||id==5){
        /* The DB carrier is 16/0, so GU never initialized the roll's
           equipment modifiers. Query the player's real skill tier once. */
        call(0x2a6844,a,0,0,0);
        float native=F(a,0x2b40);
        if(native>=12.f)timer+=native-12.f;
        else if(native>0&&native<timer)timer=native;
        /* GU supplies existing evasion frames. Keep the longer window. */
        unsigned infection=db_infection(a);
        if(infection&&timer<ESCAPE_INV+infection)timer=ESCAPE_INV+infection;
        TRACE("[db] dodge clock node=%u native=%u grant100=%u",id,(unsigned)native,(unsigned)(timer*100+.5f));
    }
    F(a,0x2b40)=prior>timer?prior:timer;
}
static bool avoid_guard(Word a){
    /* Recognise continued overlaps for Wirefall as well. A distinct
       request after the clock ends still goes straight through. Honing
       below remains limited to recovery_open, never Wirefall itself. */
    return F(a,0x2b40)>0.f&&(recovery_open(a)||escape_id(node)||pioneer(node)||node==465||node==5||recovering(node));
}
/* A successful manual roll is separate from Ironshine's wider set of
 * moves, Wirefall, Shrouded Vault and an automatic Redirection jump. */
static bool db_manual_dodge(void){
    return escape_id(node)||(pioneer(node)&&!redirection.automatic);
}
/* The contact pass tests invulnerability before allocating damage.
   +0xb0 is scoped to DB. Both call sites carry the source attack in r5. */
static Word __attribute__((used,noinline)) avoided(Word a,Word hit,Word link){
    Word result=call(0x2a680c,a,0,0,0);
    if(!a||a!=owner||quest_ended||!bound(a)||(B(a,0x274a)&1)||
       (link!=base+0x16b3d8&&link!=base+0x16b574)||hit<0x200000||hit>=0xff000000||
       (B(hit,0x10)!=1&&B(hit,0x6e)!=1))return result;
    Word source=U(hit,0xc);
    unsigned request=H(hit,0x34),area=B(a,0x1054);
    if(!source||source==a)return result;
    if(recovering(node))TRACE("[db] recovery touch node=%u work=%x req=%u f100=%u inv100=%u skip=%u",
        node,hit,request,(unsigned)(F(a,0x500)*100+.5f),(unsigned)(F(a,0x2b40)*100+.5f),result);
    struct EvasionContact *oldest=avoided_hits;
    for(unsigned i=0;i<ARRAY_SIZE(avoided_hits);i++){
        struct EvasionContact *h=avoided_hits+i;
        if(h->work==hit&&h->source==source&&h->request==request&&h->area==area&&
           contact_clock-h->last<=delta(a)+.25f&&contact_clock-h->first<24.f){
            h->last=contact_clock;
            if(!result)TRACE("[db] same evade work=%x req=%u node=%u",hit,request,node);
            return 1;
        }
        if(!h->work||h->last<oldest->last)oldest=h;
    }
    if(!result||!avoid_guard(a))return result;
    *oldest=(struct EvasionContact){source,hit,request,area,contact_clock,contact_clock};
    TRACE("[db] evade probe return=%x work=%x frame=%u node=%u",link,hit,(unsigned)F(a,0x500),node);
    if(db_manual_dodge())db_timed_dodge(a);
    if(drawn(a)&&!evaded&&burst_left>0&&recovery_open(a)){
        /* Flight swaps nodes at F50 while the same monster sweep can
           still overlap both sides of the jump. One GU attack ID may
           pay once. A different enemy or a new hit ID is eligible. */
        if(honed_hit.work==hit&&honed_hit.source==source&&honed_hit.request==request){
            if(F(a,0x500)<3)TRACE("[db] skipped repeated evade work=%x source=%x req=%u",hit,source,request);
            return result;
        }
        honed_hit.work=hit;honed_hit.source=source;honed_hit.request=request;
        TRACE("[db] successful evade node=%u work=%x source=%x req=%u",node,hit,source,request);
        honed(a);
    }
    return result;
}
static void __attribute__((naked)) evade_check(void){
    __asm__ volatile("mov r1,r5\nmov r2,lr\nb avoided");
}
/* Only the synchronous dispatch of a validated monster packet gets
   armor. Keep the host chain, KO, ailments and normal swap intact. */
static Call db_native_armor;
static Word db_brace_actor;
static Word db_redirect_armor(Word a,Word kind,Word c,Word d){
    Word result=db_native_armor(a,kind,c,d);
    if(a&&a==db_brace_actor&&a==owner&&bound(a)&&!quest_ended)switch(kind){
        case 2:case 3:case 4:case 5:case 6:case 7:case 10:case 13:
        case 18:case 19:case 30:case 31:case 49:return 1;
    }
    return result;
}
static Word damage(Word a,Word b,Word c,Word d){
    if(db_brace_actor){
        Word outer=db_brace_actor,prior=guarding;
        db_brace_actor=guarding=0;
        Word result=db_berserk_damage(native_damage,a,b,c,d);
        db_brace_actor=outer;guarding=prior;
        return result;
    }
    if(a&&a==owner&&!quest_ended&&bound(a)&&B(a,0x31e0)&&(int16_t)H(a,0x321c)>=0&&(int16_t)H(a,0x13d6)>0){
        unsigned kind=B(a,0x3216);
        float f=F(a,0x500);
        TRACE("[db] incoming node=%u frame100=%u type=%u value=%u hp=%u light=%u",node,
              (unsigned)(100*f),kind,H(a,0x321c),H(a,0x13d6),resist(a));
        bool eligible=evasive_damage(kind);
        if(redirection.braced){
            redirection.braced=false;
            unsigned ring=redirection.ring;
            if(eligible&&db_redirect()==1&&swap_pending&&swap_id(node)&&!blocked()&&
               redirection.area==B(a,0x1054)&&B(a,0x31e8)==(ring+1)%20&&
               H(a,0x3214)==redirection.tag&&H(a,0x31ea+ring*2)==redirection.request){
                Word prior=guarding;
                db_brace_actor=guarding=a;
                unsigned raw=H(a,0x321c);
                H(a,0x321c)=(raw*3+9)/10;
                TRACE("[db] redirection lv1 packet=%u reduced=%u hp=%u",raw,H(a,0x321c),H(a,0x13d6));
                Word result=db_berserk_damage(native_damage,a,b,c,d);
                db_brace_actor=0;guarding=prior;
                TRACE("[db] redirection lv1 after hp=%u bound=%u",H(a,0x13d6),bound(a));
                return result;
            }
        }
        if(eligible&&(node==4235||node==4241)&&f>=0&&f<61){
            countered=true;B(a,0x31e0)=0;
            TRACE("[db] vault from=%u f100=%u damage=%u",node,(unsigned)(f*100),H(a,0x321c));
        }else if(eligible&&avoid_guard(a)){
            /* A hit already queued when this frame opened has passed the
               sphere test. Consume this packet even without Ironshine. */
            if(db_manual_dodge()&&!db_perks.dodged&&
               (db_level(DB_ADRENALINE)||db_level(DB_BLADESCALE))){
                Word manager=U(base,0x1857830);
                unsigned cursor=B(a,0x31e8);
                if(manager&&cursor<20&&redirect_source(manager,a,(cursor+19)%20))
                    db_timed_dodge(a);
            }
            B(a,0x31e0)=0;
            TRACE("[db] evaded pending node=%u frame100=%u hp=%u",node,(unsigned)(100*f),H(a,0x13d6));
        }
        if(eligible&&!B(a,0x31e0)&&drawn(a)&&(recovery_open(a)||countered)){
            honed(a);
        }
    }
    if(!a||a!=owner||quest_ended||!B(a,0x31e0)||(int16_t)H(a,0x321c)<0||!resist(a))
        return db_berserk_damage(native_damage,a,b,c,d);
    Word before=guarding;
    guarding=a;
    Word ret=db_berserk_damage(native_damage,a,b,c,d);
    guarding=before;
    return ret;
}
static bool special_step(Word a,float f,float dt){
    special_timers(a,f);
    if(ride_step(a,f,dt))return true;
    if(drill_step(a,f,dt))return true;
    if((node==4264||node==4269)&&connected&&(ride.launch_wait||(f>=50&&(f<52||F(a,0x500)<50.f)))){
        /* A late second blade can start hitstop on the last grounded
           frame. GU clears an upward impulse while physics is frozen.
           Latch this accepted window across the remaining hitstop,
           even if a 30 Hz update then steps past F52. */
        /* 4296 / 4292 have already selected the hit branch at F50.
           Physics may stall here, but a fresh edge belongs to the
           destination's F0 pre-input window. Only reserve, never play
           during hitstop. 4270 admits early X, 4265 does not. */
        unsigned next=node==4264?4265:4270;
        Word held,edge;
        if(!ride.launch_wait)queue.g=0;
        if(!snapshot(&held,&edge))queue.g=0;
        else if(edge)reserve_input(a,next,0.f,held,edge,false);
        if(F(a,0x27ac)>0.f){
            ride.launch_wait=true;
            TRACE("[db] flight wait node=%u f100=%u stop100=%u",node,(unsigned)(f*100),(unsigned)(F(a,0x27ac)*100));
            return true;
        }
        struct Input follow=queue;
        play(a,next,0,10);
        if(node==next&&bound(a))queue=follow;
        return true;
    }
    if(countered&&(node==4235||node==4241)){
        play(a,node==4235?4236:4242,0,4);return true;
    }
    if(connected&&staged_pin.target&&(node==4256||node==4260)){
        play(a,node==4256?4257:4259,0,4);return true;
    }
    return sky_step(a,f,dt);
}
