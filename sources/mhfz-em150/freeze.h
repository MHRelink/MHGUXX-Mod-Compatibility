// em150 hunter reactions. The Frontier condition clock runs at 30 Hz.
// GU scene deltas and the source pose samples are in 60 Hz frames.
enum { CHILL=190, SHIVER, THAW, HARDEN, FROZEN, BREAK_FREE };
typedef struct {
    unsigned instance,target,hp,waiting,clip,effort,pulse;
    float window,exposure,clock,time,sample,age;
} FrostState;
static FrostState frost;

static void stop_freeze(void) {
    snow.shell.life=0;
    frost.clip=frost.waiting=frost.effort=frost.pulse=0;
    frost.age=frost.sample=frost.time=frost.window=0;
}
static void frost_transition(unsigned clip,const float *p) {
    snow.shell.life=0;
    frost.clip=clip;
    frost.sample=0;
    if(clip==FROZEN) {
        frost.effort=10;
        frost.time=240;
        emit(frost_routes[1],p,0,0,0);
        emit(frost_routes[3],p,0,0,120);
        fz_fx_play(FZ_RIME,p,0,.65f);
        snow.shell=(Plume){.route=frost_routes[0],.seed=mix(++snow.serial)};
    }
    char note[]="em150: hunter 190";
    note[sizeof note-2]+=(char)(clip-CHILL);
    rm_log(0,RM_STR(note));
}
static void frost_start(unsigned type,int aura,const float *p) {
    stop_freeze();
    frost.clock=0;
    if(frost.exposure>=40000)frost.exposure=10000;
    frost.time=aura?120:180;
    frost.effort=48;
    frost_transition(type==2?FROZEN:CHILL,p);
}
static void frost_tick(const float *p) {
    if(frost.clip==THAW||frost.clip==BREAK_FREE)return;
    frost.time--;
    if(frost.pulse && frost.effort) {
        frost.effort--;
        if(frost.clip==FROZEN) {
            if(!frost.effort) {
                frost.effort=10;
                frost.time-=5;
                emit(frost_routes[2],p,0,0,0);
            }
        } else if(!(frost.effort%6))emit(frost_routes[2],p,0,0,0);
    }
    frost.pulse=0;
    if(frost.clip==FROZEN) {
        if(frost.time<=0)frost_transition(BREAK_FREE,p);
    } else if(frost.age>=30 && !frost.effort) {
        frost_transition(THAW,p);
    } else if(frost.time<=0) {
        frost_transition(FROZEN,p);
    } else if(frost.time<44 && frost.clip!=HARDEN) {
        frost_transition(HARDEN,p);
    }
}
static void frost_advance(float dt,const float *p) {
    while(dt>0 && frost.clip) {
        float step=dt<2-frost.clock?dt:2-frost.clock;
        frost.clock+=step;
        frost.age+=step;
        frost.sample+=step*(frost.clip==SHIVER?1.5f:frost.clip==HARDEN?2.f:1.f);
        dt-=step;
        if(frost.clip==CHILL && frost.sample>=79) {
            float over=frost.sample-79;
            frost_transition(SHIVER,p);
            frost.sample=over*1.5f;
        }
        if((frost.clip==THAW && frost.sample>=113)||(frost.clip==BREAK_FREE && frost.sample>=117)) {
            stop_freeze();
            return;
        }
        if(frost.clock>=2) {
            frost.clock=0;
            frost_tick(p);
        }
    }
}

// Reduced GU action classes. Exposure depends on the local hunter, never
// the monster's attack speed. Hot drinks only block ambient accumulation.
static int cold_rate(unsigned action) {
    unsigned group=action>>16,slot=action&65535;
    if(group==1 && slot==0)return 200;
    if(group==2)return slot==2||slot==3?-50:40;
    if(group==4)return -20;
    if(group==64)return 10;
    return 10;
}
static unsigned frost_contact(const RmMonsterWorldV1 *w) {
    unsigned type=0;
    for(unsigned i=0;i<w->event_count && i<RM_WORLD_EVENTS;i++) {
        const RmMonsterContactV1 *e=w->events+i;
        if(e->kind!=RM_EVENT_PROJECTILE_HIT || e->hunter!=w->target ||
           e->source_row>=LENGTH(frost_kind) || !e->amount)continue;
        unsigned kind=frost_kind[e->source_row];
        if(kind>type)type=kind;
    }
    return type;
}
static void hunter_frost(const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f=&v->base;
    unsigned sig=v->signals;
    if(frost.instance!=f->instance || f->flags&RM_MONSTER_SPAWN) {
        stop_freeze();frost=(FrostState){0};
    }
    if((f->flags&(RM_MONSTER_SLAIN|RM_MONSTER_RETIRED|RM_MONSTER_AREA_CHANGED|RM_MONSTER_RIDING|
                  RM_MONSTER_CAPTURED|RM_MONSTER_SEEK|RM_MONSTER_SUSPEND|RM_MONSTER_REPLICA)) ||
       (sig&(RM_HUNTER_SOLO|RM_HUNTER_ACTIVE))!=(RM_HUNTER_SOLO|RM_HUNTER_ACTIVE) ||
       sig&RM_HUNTER_COLD_IMMUNE || !v->hunter_hp || !(f->delta>=0 && f->delta<=8)) {
        stop_freeze();frost=(FrostState){0};return;
    }
    if(!fz_read_world()||world.instance!=f->instance||world.target_kind!=1||
       world.target>=4||!(world.hunters&(1u<<world.target))) {
        stop_freeze();frost=(FrostState){0};return;
    }
    const float *p=world.hunter[world.target];
    if(frost.target!=world.target || !frost.instance) {
        stop_freeze();
        frost=(FrostState){.instance=f->instance,.target=world.target,.hp=v->hunter_hp};
    }
    unsigned hurt=v->hunter_hp<frost.hp;
    frost.hp=v->hunter_hp;
    unsigned ready=(sig&RM_HUNTER_REACTION_READY) && !(sig&(RM_HUNTER_AIRBORNE|RM_HUNTER_RESTRAINED));
    int aura=(f->flags&RM_MONSTER_ENRAGED) && !(f->flags&RM_MONSTER_REACTION);
    if(frost.clip && (hurt || !ready || !(sig&RM_HUNTER_REACTION_ACTIVE)))stop_freeze();
    if(!frost.clip) {
        // A hit report carries power, even on a blocked contact. Require the
        // same snapshot to confirm HP loss and the GU damage action. A new
        // injury replaces the old pending reaction, including during get-up.
        if(hurt) {
            frost.waiting=(v->hunter_action>>16)==64?frost_contact(&world):0;
            // Row 16 can keep the hunter in GU 64/5 -> 64/120 for 325
            // scene frames. Count only the ongoing damage/recovery action.
            frost.window=frost.waiting?480:0;
        } else if(frost.waiting) {
            frost.window-=f->delta;
            if(frost.window<=0 || (!ready && (v->hunter_action>>16)!=64))stop_freeze();
        }
        frost.clock+=f->delta;
        while(frost.clock>=2) {
            frost.clock-=2;
            int rate=cold_rate(v->hunter_action);
            if((!aura || sig&RM_HUNTER_HOT_DRINK) && rate>=0)rate=-1;
            frost.exposure=clamp(frost.exposure+rate,0,50000);
        }
        if(!ready || f->delta<=0)return;
        if(frost.waiting)frost_start(frost.waiting,aura,p);
        else if(frost.exposure>=40000)frost_start(1,aura,p);
        else return;
    } else {
        if(sig&RM_HUNTER_STRUGGLE)frost.pulse=1;
        frost_advance(f->delta,p);
        if(!frost.clip)return;
    }
    if(frost.clip==FROZEN) {
        snow.shell.age=frost.sample;
        snow.shell.life=frost.sample+2*frost.time-frost.clock;
        memcpy(snow.shell.p,p,sizeof snow.shell.p);
    }
    float weight=clamp((frost.age+1)/6,0,1);
    if(frost.clip==THAW||frost.clip==BREAK_FREE)
        weight=clamp(((frost.clip==THAW?113:117)-frost.sample)/10,0,1);
    RmMonsterActionV1 a={.size=sizeof a,.version=1,.kind=RM_ACTION_REACTION_TRACK,
        .data.grip_track={.track=frost.clip,.sample=frost.sample,.weight=weight}};
    if(rm_monster_action_v1(&a)) {
        stop_freeze();
        rm_log(1,RM_STR("em150: hunter reaction rejected"));
    }
}
