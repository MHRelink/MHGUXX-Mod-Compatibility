// Use the common Frontier renderer and em150's own texture atlas and motion events.
#define FX_FILE "frost"
#define FX_OWNER "em150"
#define FX_HALF 1
typedef struct { unsigned first,count,contact; float size; } IceSpan;
typedef struct { unsigned delay,route; float scale[3],turn,limit; } IceStage;
#include "../shiginryu/particle.h"
_Static_assert(LENGTH(ice_spans)==LENGTH(shots),"one visual timeline per ice shot");

typedef struct {
    unsigned route, seed, slot;
    float age, life, p[3], yaw, previous;
    const Effect *event;
    float scale[3],start,velocity[3];
    unsigned motion,detail;
} Plume;
typedef struct {
    const Shot *shot;
    float point[3], yaw, age;
} Ice;
typedef struct { float point[3],age,next,yaw; } FrostMark;
typedef struct {
    unsigned instance,move,slain,serial,ready,marks;
    FrostMark mark[8];
    float last,elapsed;
    Ice pending[48],active[32];
    Plume plumes[112],shell; // Hunter-owned, independent of the monster attack queue.
    RmMonsterPoseV1 view;
} Field;
static Field snow;

static Plume *emit(unsigned route,const float p[3],float yaw,float age,float limit) {
    float life=routes[route].life;
    if (limit>0 && limit<life) life=limit;
    if (!route || age>=life) return NULL;
    for(unsigned i=0;i<LENGTH(snow.plumes);i++) {
        Plume *h=&snow.plumes[i];
        if(h->life)continue;
        *h=(Plume){.route=route,.seed=mix(++snow.serial),.age=age,.previous=-1,.life=life,.yaw=yaw,.scale={1,1,1}};
        memcpy(h->p,p,sizeof h->p);
        return h;
    }
    rm_log(1,RM_STR("em150: emitters full"));
    return NULL;
}
static void stages(const Ice *ice) {
    const Shot *s=ice->shot;
    const IceSpan *span=&ice_spans[s-shots];
    for(unsigned i=0;i<span->count;i++) {
        const IceStage *stage=&ice_stages[span->first+i];
        Plume *h=emit(stage->route,ice->point,ice->yaw+stage->turn,ice->age-stage->delay,stage->limit);
        if(!h)continue;
        if(s->move==125)h->detail=1+(i?FZ_SHATTER:FZ_RIME);
        else if((s->shell==19 && i==3) || (s->shell==47 && i==1) || (s->shell==41 && i==3))
            h->detail=1+FZ_SHATTER;
        else if(s->shell==13 || s->shell==20 || s->shell==34 || s->shell==43 || s->move==111)
            h->detail=1+FZ_RIME;
        memcpy(h->scale,stage->scale,sizeof h->scale);
        if(s->move==125 || s->shell==41) {
            // Both the marks and the fracture must follow the motion
            // sample even when rage accelerates it or a frame is skipped.
            h->motion=s->move;
            h->start=s->frame+stage->delay;
        }
    }
}
static float ground(float x,float y,float z) {
    RmMonsterTraceV1 ray={.size=sizeof ray,.version=1,.start={x,y+450,z},.end={x,y-950,z}};
    RmMonsterTraceResultV1 hit={.size=sizeof hit,.version=1};
    if (!rm_monster_trace_v1(&ray,&hit) && hit.flags&RM_TRACE_HIT) return hit.position[1];
    return y;
}
#include "ice_shapes.h"
enum { ICE_FOLLOW=8,ICE_MOUTH=256,ICE_GROUND=512,ICE_WING=1024 };
static void place(Plume *h,const RmMonsterFrameV1 *f) {
    const Effect *e=h->event;
    anchor(h->p,f,e->joint,e->offset);
    if(e->flags&ICE_GROUND)h->p[1]=ground(h->p[0],f->position[1],h->p[2]);
    if(e->flags&ICE_MOUTH) {
        float u=clamp((f->sample-ICE_SWELL_FROM)/(ICE_SWELL_TO-ICE_SWELL_FROM),0,1);
        for(unsigned i=0;i<3;i++)h->scale[i]=lerp(ICE_SWELL_SIZE,1,u*u*u);
    }
    h->yaw=f->yaw;
}
static Basis ice_basis(const Plume *h) {
    const Effect *e=h->event;
    Basis m=heading(h->yaw);
    if(!e || !(e->flags&(ICE_WING|ICE_MOUTH)))return m;
    const float (*end)[3]=rm_monster_pose_joint(&snow.view,e->joint);
    if(!end)return m;
    if(e->flags&ICE_MOUTH) {
        Basis mouth;
        memcpy(mouth.axis,end,sizeof mouth.axis);
        for(unsigned i=0;i<3;i++)if(!normalize(mouth.axis[i]))return m;
        return mouth;
    }
    const float (*root)[3]=rm_monster_pose_joint(&snow.view,e->joint-1);
    if(!root)return m;
    Basis along;
    for(unsigned i=0;i<3;i++)along.axis[1][i]=end[3][i]-root[3][i];
    if(!normalize(along.axis[1]))return m;
    cross(along.axis[0],along.axis[1],m.axis[2]);
    if(!normalize(along.axis[0]))return m;
    cross(along.axis[2],along.axis[0],along.axis[1]);
    return along;
}
static void clear_field(unsigned flags) {
    for(unsigned i=0;i<LENGTH(snow.active);i++) {
        if(!snow.active[i].shot)continue;
        if(!(flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_SPAWN|RM_MONSTER_SLAIN))) {
            RmMonsterActionV1 cancel={.size=sizeof cancel,.version=1,.kind=RM_ACTION_CANCEL,.slot=i};
            RmMonsterActionStateV1 st={.size=sizeof st,.version=1};
            if(!rm_monster_action_state_v1(i,&st) && st.status==RM_ACTION_ACTIVE &&
               rm_monster_action_v1(&cancel))rm_log(1,RM_STR("em150: cancel rejected"));
        }
        snow.active[i].shot=NULL;
    }
    for(unsigned i=0;i<LENGTH(snow.pending);i++) snow.pending[i].shot=NULL;
    for(unsigned i=0;i<LENGTH(snow.plumes);i++)snow.plumes[i].life=0;
    snow.marks=0;snow.move=0;snow.last=-1;snow.ready=0;snow.elapsed=0;
    memset(pressure,0,sizeof pressure);
}
static void attack(const Ice *ice) {
    const Shot *s=ice->shot;
    unsigned slot=0;
    while(slot<LENGTH(snow.active) && snow.active[slot].shot)slot++;
    if(slot>=LENGTH(snow.active)){rm_log(1,RM_STR("em150: hit slots full"));return;}
    int flying=s->velocity[2]!=0;
    RmMonsterActionV1 cmd={.size=sizeof cmd,.version=1,.slot=slot,.kind=flying?RM_ACTION_LAUNCH:RM_ACTION_ATTACK};
    cmd.data.attack.row=s->row;
    cmd.data.attack.radius=s->radius;
    cmd.data.attack.frames=s->life;
    Basis basis=heading(ice->yaw);
    transform(cmd.data.attack.start,&basis,s->start);
    transform(cmd.data.attack.end,&basis,s->end);
    transform(cmd.data.attack.velocity,&basis,s->velocity);
    for(int j=0;j<3;j++) {
        cmd.data.attack.start[j]+=ice->point[j];
        cmd.data.attack.end[j]+=ice->point[j];
    }
    if(flying)memcpy(cmd.data.attack.end,cmd.data.attack.start,sizeof cmd.data.attack.start);
    rm_monster_hit_group(&cmd,s->row+1,1);
    if(rm_monster_action_v1(&cmd)) {rm_log(1,RM_STR("em150: ice rejected"));return;}
    snow.active[slot]=*ice;
    snow.active[slot].age=0;
    if(flying) {
        Plume *h=emit(s->route,ice->point,ice->yaw,0,s->life);
        if(h)h->slot=slot+1;
    }
    if(tracing)rm_log(0,RM_STR("em150: ice active"));
}
static void advance(const RmMonsterFrameV1 *f,int entry) {
    for(unsigned i=0;i<LENGTH(snow.active);i++) {
        Ice *ice=&snow.active[i];
        if(!ice->shot)continue;
        RmMonsterActionStateV1 st={.size=sizeof st,.version=1};
        if(rm_monster_action_state_v1(i,&st) || st.status!=RM_ACTION_ACTIVE) {
            if(st.status==RM_ACTION_REJECTED)rm_log(1,RM_STR("em150: live row rejected"));
            if(tracing && st.status==RM_ACTION_HIT)rm_log(0,RM_STR("em150: ice hit"));
            const IceSpan *span=&ice_spans[ice->shot-shots];
            if(span->contact && (st.status==RM_ACTION_HIT || st.status==RM_ACTION_TERRAIN)) {
                // advance() ages all plumes below, including this new one.
                Plume *h=emit(span->contact,st.end,ice->yaw,-f->delta,0);
                if(h) {
                    h->detail=1+FZ_SHATTER;
                    for(int j=0;j<3;j++)h->scale[j]=span->size;
                }
            }
            if(ice->shot->shell==52 && st.status==RM_ACTION_HIT)emit(ICE_IMPACT,st.end,ice->yaw,-f->delta,0);
            if(ice->shot->shell==32 && st.status==RM_ACTION_TERRAIN && f->move==130 && f->sample<ICE_MARK_END) {
                Plume *mark=emit(ICE_MARK,st.end,ice->yaw,0,ICE_MARK_END-f->sample);
                if(mark){mark->motion=130;mark->start=f->sample;}
            }
            ice->shot=NULL;
            continue;
        }
        ice->age+=f->delta;
        memcpy(ice->point,st.end,sizeof ice->point);
    }
    for(unsigned i=0;i<LENGTH(snow.plumes);i++) {
        Plume *b=&snow.plumes[i];
        if(!b->life)continue;
        if(b->motion==59) {
            if((f->move!=59 && f->move!=60) || (entry && f->move==59)){b->life=0;continue;}
            b->age+=f->delta;
        } else if(b->event && (b->event->flags&(ICE_MOUTH|ICE_WING))) {
            if(entry || b->event->move!=f->move){b->life=0;continue;}
            b->age=f->sample-b->event->frame;
        } else if(b->motion) {
            if(entry || b->motion!=f->move){b->life=0;continue;}
            b->age=f->sample-b->start;
        } else {
            b->age+=f->delta;
            for(unsigned j=0;j<3;j++)b->p[j]+=f->delta*b->velocity[j];
        }
        if(b->slot) {
            const Ice *a=&snow.active[b->slot-1];
            if(!a->shot){b->life=0;continue;}
            // The source projectile plume is shorter than its travel time.
            // Keep it moving until GU signals impact, expiry or cancellation.
            while(b->age>=b->life){b->age-=b->life;b->previous=-1;}
            memcpy(b->p,a->point,sizeof b->p);
        } else if(b->age>=b->life){b->life=0;continue;}
        else if(b->event && (b->event->flags&ICE_FOLLOW) && b->event->move==f->move)place(b,f);
    }
    for(unsigned i=0;i<LENGTH(snow.pending);i++)if(snow.pending[i].shot)snow.pending[i].age+=f->delta;
}
static void children_at_sample(void) {
    for(unsigned i=0;i<LENGTH(snow.plumes);i++) {
        Plume *b=&snow.plumes[i];
        if(!b->life||b->age<0||b->age==b->previous)continue;
        const Shot *projectile=b->slot?snow.active[b->slot-1].shot:NULL;
        if(projectile && projectile->shell==52) {
            // The FZ 52 callback leaves a short stationary puff every
            // two PC ticks. It must not move with the missile afterwards.
            float t=b->previous<0?0:ICE_TRAIL_STEP*(1+(unsigned)(b->previous/ICE_TRAIL_STEP));
            if(t<=b->age)emit(ICE_TRAIL,b->p,b->yaw,b->age-t,0);
        }
        if(b->detail) {
            if(b->age<6)fz_fx_play(b->detail-1,b->p,b->yaw,b->scale[0]);
            b->detail=0;
        }
        const Route *r=&routes[b->route];
        for(unsigned j=r->child;j<r->child+r->children;j++){
            const Child *c=&children[j];
            float t=c->delay;
            if(t<=b->previous) {
                if(!c->period)continue;
                t+=c->period*(1+(unsigned)((b->previous-t)/c->period));
            }
            if(t>b->age || t>=c->until)continue;
            Basis m=heading(b->yaw);
            float p[3],v[3];
            for(int k=0;k<3;k++)v[k]=c->offset[k]*b->scale[k];
            transform(p,&m,v);
            for(int k=0;k<3;k++)p[k]+=b->p[k];
            do {
                Plume *child=emit(c->route,p,b->yaw,b->age-t,0);
                if(child)memcpy(child->scale,b->scale,sizeof child->scale);
                if(!c->period)break;
                t+=c->period;
            }while(t<=b->age && t<c->until);
        }
        b->previous=b->age;
    }
}
static void scene(const RmMonsterFrameV1 *f) {
    unsigned flags=f->flags,move=f->move,slain=!!(flags&RM_MONSTER_SLAIN);
    if(slain && move==169)move=68;
    if(snow.instance!=f->instance)flags|=RM_MONSTER_SPAWN;
    snow.instance=f->instance;
    unsigned stop=flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_AREA_CHANGED|RM_MONSTER_SEEK|RM_MONSTER_CAPTURED);
    if(stop || flags&RM_MONSTER_SPAWN || (flags&RM_MONSTER_REACTION && flags&RM_MONSTER_ENTRY) || snow.slain!=slain)
        clear_field(flags);
    snow.slain=slain;
    if(stop || (slain&&move!=68))return;
    // Even a staggered monster may have a frozen hunter in view.
    unsigned interrupted=flags&(RM_MONSTER_REACTION|RM_MONSTER_RIDING) && !slain;
    if(interrupted && snow.move)clear_field(flags);
    if(!textured && pose.flags&RM_POSE_CAMERA_V1) {
        textured=upload_atlas();
#ifdef FZ_UNIFIED
        static int warned;
        if(!textured&&!warned){warned=1;rm_log(1,RM_STR("em150: atlas rejected"));}
#else
        if(!textured)rm_log(1,RM_STR("em150: atlas rejected"));
#endif
    }
    snow.ready=textured && (pose.flags&RM_POSE_CAMERA_V1);
    if(snow.ready){snow.view=pose;snow.elapsed+=f->delta;}
    if(interrupted)return;
    float now=f->sample;
    if(snow.move!=move || flags&RM_MONSTER_ENTRY || now<snow.last){snow.move=move;snow.last=-1;}
    float prev=snow.last;
    snow.last=now;
    if(prev<0)for(unsigned i=0;i<LENGTH(snow.pending);i++) {
        Ice *b=&snow.pending[i];
        if(b->shot && b->shot->move==125)b->shot=NULL;
    }
    advance(f,prev<0);
    frost_marks(f,prev,now);
    icefall(f,prev,now);
    if(move==101)ring_patches(f,prev,now);
    if(move==130 && prev<ICE_FAN && now>=ICE_FAN)ice_fan_at(f,now-ICE_FAN);
    for(unsigned i=0;i<LENGTH(cues);i++)
        if(cues[i].move==move && prev<cues[i].frame && now>=cues[i].frame)sound(f,cues[i].cue);
    for(unsigned i=0;i<LENGTH(effects);i++) {
        const Effect *e=&effects[i];
        if(e->move!=move || prev>=e->frame || now<e->frame || ((f->broken_parts&1)&&e->joint==17))continue;
        Plume *h=emit(e->route,f->position,f->yaw,now-e->frame,e->duration);
        if(h){
            h->event=e;
            for(unsigned k=0;k<3;k++)h->scale[k]=event_scale[i];
            place(h,f);
        }
    }
    for(unsigned i=0;i<LENGTH(shots);i++) {
        const Shot *s=&shots[i];
        if(s->move!=move || prev>=s->frame || now<s->frame)continue;
        if((f->broken_parts&1) && s->shell==43)continue;
        unsigned j=0;
        while(j<LENGTH(snow.pending)&&snow.pending[j].shot)j++;
        if(j==LENGTH(snow.pending)){rm_log(1,RM_STR("em150: ice queue full"));break;}
        Ice *b=&snow.pending[j];
        b->shot=s;b->age=now-s->frame;b->yaw=f->yaw+s->angle;
        anchor(b->point,f,s->joint,s->offset);
        if(!s->velocity[2]) {
            b->point[1]=ground(b->point[0],f->position[1],b->point[2]);
        }
        stages(b);
    }
    for(unsigned i=0;i<LENGTH(snow.pending);i++) {
        Ice *b=&snow.pending[i];
        if(!b->shot)continue;
        if((f->broken_parts&1) && b->shot->shell==43){b->shot=NULL;continue;}
        if(b->shot->move==110 || b->shot->move==111) {
            // The motion clock can run faster than the simulation under rage.
            // Wait for clip 111's landing, then fire all three marks together.
            if(move==110 && b->shot->move==110)continue;
            if(move!=111){b->shot=NULL;continue;}
            if(b->shot->move==110 && prev<ICE_TRIPLET_TIME && now>=ICE_TRIPLET_TIME) {
                Plume *h=emit(ICE_TRIPLET,b->point,b->yaw,now-ICE_TRIPLET_TIME,0);
                if(h)for(unsigned k=0;k<3;k++)h->scale[k]=ICE_TRIPLET_SCALE;
            }
            if(now<LANDING_HIT)continue;
        } else if(b->shot->move==125) {
            if(move!=125){b->shot=NULL;continue;}
            b->age=now-b->shot->frame;
            if(b->age<b->shot->delay)continue;
        } else if(b->age<b->shot->delay)continue;
        attack(b);b->shot=NULL;
    }
    children_at_sample();
}
FZ_FRAME("draw_frost") void draw_frost(int kind) {
    if(kind!=1 || !snow.ready)return;
    snow.ready=0;
    float elapsed=snow.elapsed;
    snow.elapsed=0;
    if(!camera(&snow.view))return;
    begin_draw();
    for(unsigned i=0;i<LENGTH(snow.pending);i++) {
        const Ice *b=&snow.pending[i];
        if(!b->shot)continue;
        float t=b->shot->delay-b->age;
        warning(b->point,b->shot->radius*.72f,12+25*clamp((30-t)/30,0,1));
    }
    for(unsigned i=0;i<LENGTH(snow.active);i++) {
        const Ice *b=&snow.active[i];
        if(!b->shot||!b->shot->velocity[2])continue;
        warning(b->point,b->shot->radius,35);
    }
    for(unsigned i=0;i<LENGTH(snow.plumes);i++) {
        Plume *h=&snow.plumes[i];
        if(!h->life||h->age<0)continue;
        Basis m=ice_basis(h);
        enqueue_scaled(h->route,h->age,h->p,&m,h->seed,clamp((h->life-h->age)/6,0,1),h->scale);
    }
    if(snow.shell.life) {
        const Plume *h=&snow.shell;
        Basis m=heading(h->yaw);
        enqueue(h->route,h->age,h->p,&m,h->seed,clamp((h->life-h->age)/6,0,1));
    }
    if(used||additive)submit(elapsed);
    else if(elapsed)memset(pressure,0,sizeof pressure);
}
