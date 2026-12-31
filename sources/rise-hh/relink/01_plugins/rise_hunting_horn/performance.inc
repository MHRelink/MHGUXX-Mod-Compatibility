/* GU owns application, caps, expiration, armor-skill duration and
 * zone checks. Never synthesize a tune, modify equipment, or send a
 * network packet. Each distinct note lane invokes its native buff. */
static bool repertoire(Word a){
    for(unsigned i=0;i<3;i++)tones[i]=call(0x27c708,a,0x1b+i,0,0);
    for(unsigned j=0;j<ARRAY_SIZE(tone_table);j++){
        const uint8_t *row=tone_table[j];
        if(tones[0]!=row[0]||tones[1]!=row[1]||tones[2]!=row[2])continue;
        for(unsigned i=0;i<3;i++)songs[i]=row[3+i];
        return true;
    }
    return false;
}
/* +278460 looks up the local hunter again and uses +1051 to select one
   of four recipients. A staff or skill callback can precede world_update. */
static bool staff_owner(Word a){
    if(!a||a!=owner||B(a,0x1054)==0xff||(int16_t)H(a,0x13d6)<=0)return false;
#ifdef HH_SYNTHETIC_ACTOR
    if(!verified.equipment)return true;
#endif
    return verified.equipment&&!action_locked(a)&&current_hunter(a);
}
/* One staff or performance can make several GU calls. Capture its
   recipient and motion once. A valid new area or a new reaction is
   not a continuation of the preceding song. Do not undo a song GU
   has already accepted, or send the remaining lanes to the new area. */
struct Recital {
    struct MotionStamp motion;
    Word manager,equipment,pool;
    unsigned lane,source;
};
static struct Recital recital(Word a){
    return (struct Recital){motion_stamp(a),U(base,0x1885b58),verified.equipment,bank,B(a,0x1051),node};
}
static bool same_staff(Word a,const struct Recital *r){
    if(a!=owner||node!=r->source||bank!=r->pool||verified.equipment!=r->equipment||
       U(base,0x1885b58)!=r->manager||!staff_owner(a)||B(a,0x1051)!=r->lane||
       !same_motion(a,r->motion))return false;
    return !verified.equipment||!active||(action_area==r->motion.area&&bound(a));
}
static bool same_recital(Word a,const struct Recital *r){
    return r->lane<4&&same_staff(a,r);
}
/* +278498 applies to the stage's local hunter. For a self buff,
   +278584 records the actor's separate +1051 index for the later
   +5c0 effect on the roster entry. Both must resolve to this actor. */
static bool seated(Word a,Word manager,unsigned lane){
    return manager&&lane<4&&U(manager,0x1c+4*lane)==a;
}
static bool recital_ready(Word a){
#ifdef HH_SYNTHETIC_ACTOR
    if(!verified.equipment)return true;
#endif
    return seated(a,U(base,0x1885b58),B(a,0x1051));
}
static bool same_recipient(Word a,const struct Recital *r){
    return same_recital(a,r)&&seated(a,r->manager,r->lane);
}
static bool play_song(Word a,unsigned id,const struct Recital *r){
    Word mgr=r->manager;
    if(id>=75||!same_recipient(a,r))return false;
    typedef void (*Apply)(Word,Word,Word,Word,Word);
    unsigned area=r->motion.area;
    bool skilled=call(0x2864c4,a,0xae,0,0)!=0;
    if(!same_recipient(a,r))return false;
    if(!skilled){
        skilled=call(0x2864c4,a,0x109,0,0)!=0;
        if(!same_recipient(a,r))return false;
    }
    unsigned flags=skilled?256u:0;
    ((Apply)(uintptr_t)(base+0x278460))(mgr,id|flags,0xffff,area,0xffffffff);
    if(!same_recipient(a,r))return false;
    /* GU score 58 schedules the native sonic event (effect 41). The
       Sunbreak Shell004 also emits its second, damaging shape. Use that
       small attack once, not a second copy of the large utility event. */
    if(id==58){
        const struct Emitter *sound=emitters+15;
        float p[3];
        position(a,sound->pos,p);
        enqueue(a,11,p,0.f,sound->life,0);
    }
    TRACE("[hh] song=%u skill=%u area=%u self=%u atk=%u def=%u",id,flags,B(a,0x1054),
          (unsigned)F(a,0x29fc),(unsigned)F(a,0x2a00),(unsigned)F(a,0x2a04));
    return true;
}
static bool consume_staff(Word a){
    /* +666dec queues staff animation 3. Its last step clears the
       displayed notes (+64989c), independently of +3325. Send it at
       consumption, never on a pair or a self buff that keeps notes.
       The native command-table switch at +2e9b7c must stay out.
       +2b5d98 takes the actor directly. Neither that erase nor its
       local HUD command indexes a song recipient at +1051. */
    struct Recital r=recital(a);
    if(!same_staff(a,&r))return false;
    bool shown=B(a,0x3325)!=0;
    erase_notes(&score);
    call(0x2b5d98,a,0,0,0);
    if(!same_staff(a,&r))return false;
    if(shown)call(0x666dec,0,0,0,0);
    TRACE("[hh] staff clear node=%u shown=%u",node,shown);
    return !shown||same_staff(a,&r);
}
#include "cocoon.h"
static struct Cocoon bead,bloom;
static void explode(Word a){
    unsigned level=egg_rank(bloom.energy);
    if(bloom.area==B(a,0x1054))enqueue(a,13+level,bloom.pos,0,wave_hits[13+level].length,bloom_radius[level]);
    bloom.remaining=0;
    TRACE("[hh] bloom energy=%u stage=%u",bloom.energy,level);
}
static bool resonant(Word a,unsigned add,unsigned mask,bool big,const struct Recital *r){
    if(!same_recital(a,r))return false;
    /* Pairs, Echo, self, trio and Infernal all look up the local
       speaker. +70 is its installation hit, not a melody cooldown.
       GU applies ordinary songs to the area already. Do not send a
       second dose of a heal or stack an equivalent attack tier. */
    if(hears_bead(&bead,B(a,0x1054),F(a,0x40),F(a,0x44),F(a,0x48),big)){
        unsigned song=bead_attack(tones[0],songs,mask);
        enqueue(a,9,bead.pos,0,10,0);
        if(song&&!play_song(a,song,r))return false;
        TRACE("[hh] cocoon play=%u mask=%x big=%u age=%u",song,mask,big,(unsigned)bead.age);
    }
    if(bloom_add(&bloom,r->motion.area,add)){
        TRACE("[hh] bloom up=%u amount=%u",bloom.energy,add);
    }
    return true;
}
static void put_bead(Word a,bool blast){
    struct Cocoon *q=blast?&bloom:&bead;
    if(blast&&bloom_ready(q,B(a,0x1054)))explode(a);
    q->remaining=blast?BLOOM_START+BLOOM_TIME:BEAD_TIME;
    q->age=0.f;q->energy=0;q->area=B(a,0x1054);
    fx.seed[blast]=0;
    position(a,emitters[blast?14:11].pos,q->pos);
    TRACE("[hh] cocoon blast=%u area=%u pos=%d,%d,%d",blast,q->area,(int)q->pos[0],(int)q->pos[1],(int)q->pos[2]);
    if(!blast)for(unsigned i=0;i<3;i++)enqueue(a,10,q->pos,70+i*10,10,0);
}
static void cocoon_step(Word a,float dt){
    if(bead.remaining>0){
        bead.age+=dt;bead.remaining-=dt;
        if(bead.area!=B(a,0x1054))bead.remaining=0;
    }
    if(bloom.remaining>0&&bloom_tick(&bloom,B(a,0x1054),dt,dist2(a,bloom.pos)))explode(a);
}
static bool add_note(Word a,unsigned note){
    if(note<1||note>3)return true;
    struct Recital r=recital(a);
    if(!same_recital(a,&r))return false;
    unsigned mask=record_note(&score,note,echo);
    call(0x11c93f0,a,note-1,0,0);
    if(!same_recital(a,&r))return false;
    TRACE("[hh] note=%u color=%u n=%u used=%x auto=%x trio=%u echo=%u native=%u",note,tones[note-1],
          score.count,score.used,mask,score.trio,echo,B(a,0x3325));
    if(mask){
        if(!play_song(a,songs[note-1],&r))return false;
        unsigned tone=tones[note-1];
        if(tone&&tone<=8)chest_light(a,FX_WHITE+tone-1);
        return resonant(a,EGG_SMALL,mask,false,&r);
    }
    return true;
}
static bool applied;
static bool execute_performance(Word a,unsigned id,float frame){
    if(applied)return true;
    /* A transient seat mismatch is local to the recital. Leave the
       score available until the next tick of this same action. Normal
       recovery and cancellation must still work if it never resolves. */
    if(!recital_ready(a))return !action_locked(a);
    struct Recital r=recital(a);
    if(!same_recital(a,&r))return false;
    applied=true;
    if(id==4074){
        if(score.gauge!=100)return true;
        score.gauge=0;
        infernal=INFERNAL_DURATION;
        chest_light(a,FX_RAGE);
        if(!resonant(a,EGG_INFERNAL,0,true,&r))return false;
        TRACE("[hh] infernal=%u",INFERNAL_DURATION);
        return true;
    }
    bool big=id==4030;
    if(!big&&id!=4024&&id!=4028&&id!=4029)return true;
    if(big&&!score.trio)return true;
    unsigned mask=perform(&score,echo,big);
    if(echo&&!big&&!consume_staff(a))return false;
    if(!play_song(a,tones[0]-1,&r))return false;
    for(unsigned j=0;j<3;j++)if((mask&(1u<<j))&&!play_song(a,songs[j],&r))return false;
    chest_light(a,big?FX_TRIO:FX_GOLD);
    if(!resonant(a,expansion(mask,echo,big),mask,big,&r))return false;
    TRACE("[hh] performed node=%u f100=%u mask=%x trio=%u",id,(unsigned)(frame*100),mask,score.trio);
    (void)frame;
    return true;
}
static void emit(Word a,unsigned shell){
    if(shell==11||shell==14){put_bead(a,shell==14);return;}
    const struct Emitter *e=emitters+shell;
    float p[3];
    if(shell==10){
        bool ok=tether_point(a,p);
        anchor.target=0;
        if(!ok){TRACE("[hh] quake skipped invalid target");return;}
    }else position(a,e->pos,p);
    const struct Strike *s=wave_hits+e->index;
    float life=s->length?s->length:e->life;
    if(shell==8){
        for(unsigned j=0;j<3;j++)enqueue(a,e->index,p,j*20,20,0);
    }else enqueue(a,e->index,p,0,life,0);
}
static unsigned next_event;
static bool events(Word a,const struct Move *m,float frame){
    if(haptic.remaining)pad_feedback(a,255,frame);
    /* Trio has both a hit and a new wave at F12. Do not start a
       second event if GU handed the motion away during the first. */
    if(!physical(a,m,frame))return false;
    for(;next_event<4&&m->events[next_event].shell;next_event++){
        const struct Event *e=m->events+next_event;
        if(frame<e->frame)break;
        emit(a,e->shell-1);
    }
    if(m->buff&&!applied&&frame>=m->buff&&!execute_performance(a,node,frame))return false;
    if(pending_waves)advance_waves(a,0.f);
    return true;
}
