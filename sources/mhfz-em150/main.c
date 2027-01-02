#include "mod_native.h"
#include "mod_native_monster.h"
#include "mod_native_pcm.h"
#include "rmod_wasm.h"
#include "../combat/controller.h"
#ifndef FZ_UNIFIED
#include "hunt.h"
#endif
#include "ai.h"
#include "voice.h"
#define FZ_TRACE_PREFIX "em150"
#define FZ_TRACE_JOINTS 2,4,9,14,16,17,18,23,28,37,38,39,43,47
#include "../shiginryu/trace.h"
#include "../shared/corpse.h"

#ifndef FZ_UNIFIED
static RmMonsterExchangeV2 exchange;
static int16_t samples[SAMPLE_COUNT+1];
#endif
static unsigned voiced;
static void sound(const RmMonsterFrameV1 *f,int cue) {
    RmPcmV1 c={.size=sizeof c,.op=RM_PCM_STOP,.actor=f->instance};
    if(cue>=0) {
        const unsigned *v=sounds[cue];
        if(!(voiced & (1u<<v[4])))return;
        c.op=RM_PCM_PLAY;c.first=v[0];c.count=v[1];c.rate=v[2];c.page=FZ_FROST_PAGE+v[4];
        c.left=c.right=(v[3]/127.f)/(1+f->distance/3000.f);
    }
    if(rm_pcm_v1(&c)<0)rm_log(1,RM_STR("em150: PCM rejected"));
}

#include "scene.h"
#include "freeze.h"

FZ_INIT(frost, samples) {
#ifndef FZ_UNIFIED
    trace_init();
    if(rm_event_add(RM_STR("host.frame"),0,RM_STR("draw_frost"))<1)return 2;
#endif
    for(unsigned i=0;i<LENGTH(pages);i++) {
        char name[]="em150_0.pcm";name[6]+=(char)i;
        if(rm_asset_read(RM_STR(name),samples,SAMPLE_COUNT*2+2)!=(int)pages[i]*2)return 1;
        RmPcmV1 p={.size=sizeof p,.op=RM_PCM_STORE,.count=pages[i],.samples=samples,.page=FZ_FROST_PAGE+i};
        if(!rm_pcm_v1(&p))voiced|=1u<<i;
        else rm_log(1,RM_STR("em150: PCM unavailable"));
    }
    if(!load_particles())return 1;
#ifdef FZ_UNIFIED
    return 0;
#else
    return rm_register_monsters_v2(RM_STR(content),&exchange);
#endif
}

typedef struct {
    unsigned instance,seed,pending,after,finish,runs,channels,detached;
    float height,angle,turned,fury;
    FzLock lock;
} State;
static State actor;

static unsigned request(unsigned clip) {
    actor.seed=(actor.seed?actor.seed:1)*176u%0xff53u;
    return clip;
}
static void jump(const RmMonsterFrameV1 *f) {
    if(f->flags&RM_MONSTER_ENTRY)actor.height=0;
    if(f->delta<=0 && actor.height<=0)return;
    for(unsigned j=0;j<LENGTH(jumps);j++) {
        if(f->move!=jumps[j][0])continue;
        unsigned last=jumps[j][2]-1;
        const float *curve=heights+jumps[j][1];
        float at=clamp(f->sample,0,last);
        unsigned i=(unsigned)at;
        float y=i==last?0:lerp(curve[i],curve[i+1],at-i);
        if(y<=0 && actor.height<=0)return;
        float dy=clamp(y-actor.height,-191*f->delta,191*f->delta);
        RmMonsterActionV1 a={.size=sizeof a,.version=1,.kind=RM_ACTION_AIR_STEP,
                            .data.air={.dy=dy,.probe=y<=0?4:-1}};
        if(!rm_monster_action_v1(&a))actor.height+=dy;
        return;
    }
}

// Vita descriptor actions 1..22 share the original five distance bands.
// Snowy Mountains has no FZ arena-centre query. Face the live GU target,
// cap forward loops at the original two intermediate clips and reacquire
// between attacks. Releases on either flank keep their original direction.
static unsigned select_move(const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f=&v->base;
    unsigned rage=!!(f->flags&RM_MONSTER_ENRAGED),band=0;
    actor.after=actor.finish=actor.runs=actor.pending=0;
    if(v->signals&RM_MONSTER_BLIND)return request(blind[rage][actor.seed&31]);
    while(band<4 && f->distance>limits[band])band++;
    float abs=__builtin_fabsf(f->bearing);
    unsigned id=0;
    for(unsigned roll=0;roll<32;roll++) {
        id=choices[rage][band][(actor.seed+roll)&31];
        if((id==4||id==18) && abs<30)continue;
        if((id==19||id==20) && abs<15)continue;
        break;
    }
    unsigned turn=1,clip=46;
    switch(id) {
        case 1:clip=21;break;
        case 2:clip=f->bearing>=0?55:56;turn=0;break;
        case 3:clip=46;break;
        case 4:clip=47;break;
        case 5:clip=41;break;
        case 6:clip=59;turn=0;break;
        case 7:clip=25;break;
        case 8:clip=100;break;
        case 9:clip=110;break;
        case 10:clip=120;break;
        case 11:clip=125;turn=0;break;
        case 12:clip=130;break;
        case 13:clip=140;break;
        case 14:clip=150;actor.after=165;break;
        case 15:clip=155;turn=0;break;
        case 16:clip=160;actor.after=165;break;
        case 17:clip=f->distance>1800?165:59;break;
        case 18:case 19:case 20:
            if(abs>135){clip=155;turn=0;}
            else if(id!=19 && abs>29.5f){clip=f->bearing>0?55:56;turn=0;}
            else clip=id==18?47:41;
            break;
        case 21:clip=150;actor.after=21;actor.finish=165;break;
        case 22:clip=25;actor.after=21;break;
    }
    if(clip==21)actor.runs=f->distance>=4800?2:f->distance>=2900?1:0;
    if(turn && abs>12) {
        actor.angle=f->bearing;
        actor.turned=0;
        actor.pending=clip;
        return request(f->bearing>=0?8:9);
    }
    return request(clip);
}
static void break_state(const RmMonsterViewV2 *v,RmMonsterControlV2 *o) {
    const RmMonsterFrameV1 *f=&v->base;
    unsigned horn=v->breaks[0]||v->staggers[0]>=2;
    unsigned wing=v->breaks[2]||v->staggers[2]>=2;
    unsigned cut=f->broken_parts&1;
    o->draw_mask=31u<<10;
    o->draw_visible=(!wing?1u<<10:0) | (1u<<(cut?11:12)) | (1u<<(horn?14:13));
    o->gate_mask=2;
    o->gate_set=horn?2:0;
    if(!cut && v->breaks[5] && !(f->flags&(RM_MONSTER_SLAIN|RM_MONSTER_SUSPEND|RM_MONSTER_RETIRED|RM_MONSTER_AREA_CHANGED))) {
        o->flags|=RM_CONTROL_DETACH;
        o->tail_joint=17;
    }
    if(cut && !actor.detached)rm_log(0,RM_STR("em150: tail detached"));
    actor.detached=cut;
}
FZ_THINK(frost)(RmMonsterExchangeV2 *x) {
    const RmMonsterViewV2 *v=&x->view;
    const RmMonsterFrameV1 *f=&v->base;
    RmMonsterControlV2 *o=&x->control;
    unsigned flags=f->flags,m=f->move;
    if(v->size!=sizeof *v || v->version!=2 || !f->instance || f->species!=150 || flags&RM_MONSTER_REPLICA)
        return RM_MONSTER_DEFAULT;
    if(actor.instance!=f->instance || flags&RM_MONSTER_SPAWN) {
        actor=(State){.instance=f->instance,.seed=(0x8150u^f->instance)&65535};
        request(32);
        rm_log(0,RM_STR("em150: active"));
    }
    int focus=fz_target(&actor.lock,v);
    pose.size=sizeof pose;pose.version=1;pose.flags=0;
    if(rm_monster_pose_v1(&pose))pose.joint_count=0;
    fz_fx_camera(&pose);
    trace_hunt(v);
    scene(f);
    hunter_frost(v);
    break_state(v,o);
    corpse_collision(f,o);
    if(flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_AREA_CHANGED|RM_MONSTER_SLAIN|RM_MONSTER_REACTION|RM_MONSTER_SEEK)) {
        actor.after=actor.finish=actor.pending=actor.channels=actor.runs=0;
        actor.height=0;
    }
    if(flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_SLAIN|RM_MONSTER_AREA_CHANGED)) {
        if(flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND))sound(f,-1);
        if((flags&RM_MONSTER_SLAIN) && (flags&RM_MONSTER_ENTRY))rm_log(0,RM_STR("em150: slain"));
        if(flags&RM_MONSTER_RETIRED)actor.instance=0;
        return RM_MONSTER_DEFAULT;
    }
    if(!(flags&RM_MONSTER_ENRAGED) && f->damage) {
        unsigned hp=f->max_hp?(unsigned)((uint64_t)f->hp*10/f->max_hp):10;
        actor.fury+=f->damage*gains[hp>10?0:10-hp];
        if(actor.fury>=RAGE_THRESHOLD) {
            actor.fury=0;o->flags|=RM_CONTROL_RAGE;o->rage_frames=RAGE_TIME;
            rm_log(0,RM_STR("em150: enraged"));
        }
    }
    if(flags&RM_MONSTER_REACTION && !(flags&RM_MONSTER_SEEK) && v->signals&RM_MONSTER_IN_FLIGHT) {
        // Only continue an existing GU-owned jump. Probe each descending
        // step so a stagger cannot leave the actor suspended above a slope.
        RmMonsterActionV1 fall={.size=sizeof fall,.version=1,.kind=RM_ACTION_AIR_STEP,
                                .data.air={.dy=-64*f->delta,.probe=0}};
        if(f->delta>0)rm_monster_action_v1(&fall);
    }
    if(flags&(RM_MONSTER_REACTION|RM_MONSTER_SEEK|RM_MONSTER_RIDING))return RM_MONSTER_DEFAULT;
    jump(f);
    o->flags|=RM_CONTROL_SPEED;
    o->speed=(flags&RM_MONSTER_ENRAGED)?RAGE_SPEED:1.f;
    if(f->open_channels&~actor.channels)rm_log(0,RM_STR("em150: attack open"));
    actor.channels=f->open_channels;
    if(!(flags&RM_MONSTER_TARGET)){
        actor.pending=actor.after=actor.finish=actor.runs=0;
        return RM_MONSTER_DEFAULT;
    }
    if(focus==FZ_LOCKED)fz_windup(v,o);
    if(m==7 && (f->sample>=2 || flags&RM_MONSTER_END))return select_move(v);
    if((m==8||m==9) && actor.pending) {
        if(focus==FZ_LOCKED) {
            o->flags|=RM_CONTROL_TURN;
            o->turn_degrees=fz_live_turn(f,o->speed,10,68);
            actor.turned+=o->turn_degrees;
        } else if(f->delta>0 && focus==FZ_ORIGINAL) {
            float desired=actor.angle*clamp((f->sample-10)/58,0,1);
            o->flags|=RM_CONTROL_TURN;o->turn_degrees=clamp(desired-actor.turned,-180,180);
            actor.turned+=o->turn_degrees;
        }
        if(flags&RM_MONSTER_END) {
            unsigned clip=actor.pending;actor.pending=0;
            return request(clip);
        }
    }
    if(flags&RM_MONSTER_END) {
        if(m==140)return request(f->bearing>=0?142:141);
        if((m==21||m==22) && actor.runs) {
            actor.runs--;
            return request(m==21?22:23);
        }
        if((m==151||m==161||m==26||m==24) && actor.after) {
            unsigned clip=actor.after;
            actor.after=actor.finish;actor.finish=0;
            return request(clip);
        }
    }
    return RM_MONSTER_DEFAULT;
}
