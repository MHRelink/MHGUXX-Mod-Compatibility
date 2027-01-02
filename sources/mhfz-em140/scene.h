#include "particle.h"

// Timed and moving visual effects are independent of GU attack slots.
// In particular a short capsule must not kill an emitter's delayed layers.
enum { FOLLOW=8, JOINT_BASIS=256, GROUND=512, WORLD=1024 };
typedef struct { const Shot *shot;float p[3],end[3],yaw,age;int fired,splashed; } Burst;
typedef struct {
    const Effect *event;
    unsigned route,seed,slot,trail;
    float p[3],yaw,age,life,previous;
    float radial[3],direction[3],speed;
} Particle;
typedef struct {
    unsigned instance,move,serial,ready,slain;
    float last,elapsed;int spin;
    RmMonsterPoseV1 view;
    Burst pending[64],active[32];
    Particle effect[160];
} Timeline;
static Timeline scenes[2];

static Particle *spawn(Timeline *sc,unsigned route,const float p[3],float yaw,float age,float duration) {
    float life=routes[route].life;
    if(duration && (!life || duration<life))life=duration;
    if(age>=life)return NULL;
    unsigned i=0;while(i<LENGTH(sc->effect)&&sc->effect[i].life)i++;
    if(i==LENGTH(sc->effect)){
        static int warned;
        if(!warned){warned=1;rm_log(1,RM_STR("em140: particles full"));}
        return NULL;
    }
    Particle *b=&sc->effect[i];
    *b=(Particle){.route=route,.seed=mix(++sc->serial),.yaw=yaw,.age=age,.life=life,.previous=-1};
    memcpy(b->p,p,sizeof b->p);
    return b;
}
static Basis particle_basis(const Particle *b,const RmMonsterPoseV1 *view) {
    if(b->event && b->event->flags&JOINT_BASIS){
        const float (*j)[3]=rm_monster_pose_joint(view,b->event->joint);
        if(j){Basis m;memcpy(m.axis,j,sizeof m.axis);return m;}
    }
    if(b->speed){
        const float *d=b->direction;
        Basis m={{{d[2],0,-d[0]},{0,0,0},{d[0],d[1],d[2]}}};
        if(!normalize(m.axis[0]))m.axis[0][0]=1;
        cross(m.axis[1],d,m.axis[0]);
        return m;
    }
    if(b->trail==FX_SWEEP){
        const float *d=b->direction;
        return (Basis){{{d[2],0,-d[0]},{0,1,0},{d[0],0,d[2]}}};
    }
    return heading(b->yaw);
}
static void place_event(Particle *b,const RmMonsterFrameV1 *f) {
    const Effect *e=b->event;
    anchor(b->p,f,e->joint,e->offset);
    if(e->flags&GROUND)b->p[1]=f->position[1];
    b->yaw=(e->flags&WORLD)?0:f->yaw;
}
static void orbit(Particle *b,const RmMonsterFrameV1 *f) {
    // Standard shell 12. EMD row 148 has -10 degrees per 30 Hz tick
    // for 50 ticks. Recompute from the initial heading to avoid drift.
    float angle=-5*b->age;
    rotate(b->direction,b->radial,smooth_sin(angle),smooth_sin(angle+90));
    for(int i=0;i<3;i++)b->p[i]=f->position[i]+1200*b->direction[i];
    b->p[1]+=200;
}
static void fly_blade(Particle *b) {
    for(int i=0;i<3;i++)b->p[i]=b->radial[i]+b->age*b->speed*b->direction[i];
}

static float ground_y(float x,float y,float z) {
    RmMonsterTraceV1 ray={.size=sizeof ray,.version=1,.start={x,y+300,z},.end={x,y-700,z}};
    RmMonsterTraceResultV1 hit={.size=sizeof hit,.version=1};
    if(!rm_monster_trace_v1(&ray,&hit) && hit.flags&RM_TRACE_HIT)return hit.position[1];
    return y;
}

// Zenith Z4 -> Z5. Freeze both endpoints at release. Even after the blade
// disappears, the ground emitter has its own delayed fragments and dust.
static void dive(Timeline *sc,const float from[3],float x,float y,float z,float speed,float age) {
    y=ground_y(x,y,z);
    float to[3]={x,y,z},d[3]={x-from[0],y-from[1],z-from[2]};
    float time=__builtin_sqrtf(dot(d,d))/speed;
    if(age<time && normalize(d)){
        Particle *blade=spawn(sc,FX_DIVE,from,0,age,time);
        if(blade){
            blade->speed=speed;
            memcpy(blade->radial,from,sizeof blade->radial);
            memcpy(blade->direction,d,sizeof d);
            fly_blade(blade);
        }
    }
    spawn(sc,FX_LAND,to,0,age-time,0);
}

static void volley(Timeline *sc,const RmMonsterFrameV1 *f,const Volley *v,float age) {
    const float (*joint)[3]=rm_monster_pose_joint(&pose,v->joint);
    const float *root=f->position,*from=joint?joint[3]:root;
    for(unsigned i=0;i<LENGTH(v->targets);i++){
        float r=v->targets[i][0],a=f->yaw+v->targets[i][1];
        dive(sc,from,root[0]+r*smooth_sin(a),root[1],root[2]+r*smooth_sin(a+90),v->speed,age);
    }
    // The extra aimed blade is conditional on a live hunter in front.
    // Use the local area mask, never an AI target that could be a Palico.
    if(!fz_read_world())return;
    Basis m=heading(f->yaw);
    for(unsigned j=0;j<LENGTH(world.hunter);j++)if(world.hunters&(1u<<j)){
        const float *p=world.hunter[j];
        float x=p[0]-root[0],z=p[2]-root[2],r=__builtin_sqrtf(x*x+z*z);
        if(r>3000 || r<.001f || x*m.axis[2][0]+z*m.axis[2][2]<r*sine[10])continue;
        dive(sc,from,p[0],p[1],p[2],v->speed,age);
    }
}
static void advance(Timeline *sc,const RmMonsterFrameV1 *f) {
    for(unsigned j=0;j<LENGTH(sc->effect);j++){
        Particle *b=&sc->effect[j];if(!b->life)continue;
        b->age+=f->delta;
        if(b->age>=b->life){b->life=0;continue;}
        if(b->slot){
            const Burst *a=&sc->active[b->slot-1];
            if(!a->shot){b->life=0;continue;}
            memcpy(b->p,a->end,sizeof b->p);
        }else if(b->speed)fly_blade(b);
        else if(b->trail==FX_SWEEP)orbit(b,f);
        else if(b->event && b->event->flags&FOLLOW && b->event->move==f->move)
            place_event(b,f);
    }
}

static void emit_children(Timeline *sc,Particle *b,unsigned delay,unsigned until,unsigned period,
                          unsigned route,const float offset[3]) {
    float time=delay;
    if(time<=b->previous){
        if(!period)return;
        time+=period*(1+(unsigned)((b->previous-time)/period));
    }
    if(time>b->age || time>=until)return;
    float p[3];Basis m=particle_basis(b,&pose);
    transform(p,&m,offset);for(int j=0;j<3;j++)p[j]+=b->p[j];
    do{
        spawn(sc,route,p,b->yaw,b->age-time,0);
        if(!period)break;
        time+=period;
    }while(time<=b->age && time<until);
}
static void trails(Timeline *sc) {
    static const float zero[3]={0,0,0};
    for(unsigned i=0;i<LENGTH(sc->effect);i++){
        Particle *b=&sc->effect[i];
        if(!b->life||b->age<0||b->age==b->previous)continue;
        if(b->route==FX_LAND && b->previous<0 && b->age<6)
            fz_fx_play(FZ_EDGE,b->p,b->yaw,.85f);
        const Route *r=&routes[b->route];
        for(unsigned j=r->child;j<r->child+r->children;j++){
            const Child *c=&children[j];
            emit_children(sc,b,c->delay,c->until,c->period,c->route,c->offset);
        }
        if(b->trail==FX_SKIM) {
            // update_14 samples the terrain every fifth 30 Hz tick.
            // Trail positions remain on the floor when the missile moves.
            float t=b->previous<0?0:10*(1+(unsigned)(b->previous/10));
            if(t<=b->age) {
                float p[3]={b->p[0],ground_y(b->p[0],b->p[1],b->p[2]),b->p[2]};
                spawn(sc,FX_SKIM,p,b->yaw,b->age-t,0);
            }
        } else if(b->trail)emit_children(sc,b,0,b->life,10,b->trail,zero);
        b->previous=b->age;
    }
}
static void stationary(Timeline *sc,const Burst *b,const RmMonsterFrameV1 *f) {
    const Shot *s=b->shot;
    if(!s->route)return;
    if(s->shell==142 || s->shell==23){
        // Standard 23 and Zenith Z42. The streak and the repeated 1171:6 callbacks use
        // the same frozen strike point, ahead of joint 22. Don't sample
        // stale coordinates before clip 150 initializes it at 140.
        static const float zero[3]={0,0,0};
        float p[3],reach=s->move==150?1000:600;
        anchor(p,f,22,zero);
        p[0]+=reach*smooth_sin(f->yaw);
        p[2]+=reach*smooth_sin(f->yaw+90);
        p[1]=ground_y(p[0],f->position[1],p[2]);
        spawn(sc,s->route,p,b->yaw,f->sample-s->frame,0);
        fz_fx_play(FZ_EDGE,p,b->yaw,1.4f);
        for(unsigned t=s->frame;t<168;t+=10)spawn(sc,FX_TAIL,p,0,f->sample-t,0);
    }else if(s->shell==12){
        fz_fx_play(FZ_EDGE,b->p,b->yaw,1);
        Particle *p=spawn(sc,s->route,b->p,b->yaw,0,100);
        if(!p)return;
        p->trail=FX_SWEEP;
        p->radial[0]=b->p[0]-f->position[0];p->radial[2]=b->p[2]-f->position[2];
        if(!normalize(p->radial))p->radial[2]=1;
        orbit(p,f);
    }else{
        // The descending metal reaches the ground on local sample 20.
        float wait=(s->shell==8||s->shell==131)?s->delay-20.f:0;
        unsigned limit=routes[s->route].life>=900?s->delay+s->life:0;
        spawn(sc,s->route,b->p,b->yaw,-wait,limit);
        if(s->shell==103 || s->shell==118 || s->shell==124 || s->shell==5 || s->shell==130)
            fz_fx_play(FZ_SPLASH,b->p,b->yaw,1);
    }
}
static int launch(Timeline *scene,Burst *b) {
    const Shot *r=b->shot;unsigned slot=0;while(slot<32&&scene->active[slot].shot)slot++;
    if(slot==32){rm_log(1,RM_STR("em140: attack slots full"));return 0;}
    int fly=dot(r->velocity,r->velocity)>0;
    RmMonsterActionV1 cmd={.size=sizeof cmd,.version=1,.slot=slot,.kind=fly?RM_ACTION_LAUNCH:RM_ACTION_ATTACK};
    cmd.data.attack.row=r->row;cmd.data.attack.radius=r->radius;cmd.data.attack.frames=r->life;
    float s=sin_d(b->yaw),c=sin_d(90+b->yaw);
    rotate(cmd.data.attack.start,r->start,s,c);rotate(cmd.data.attack.end,r->end,s,c);rotate(cmd.data.attack.velocity,r->velocity,s,c);
    for(int i=0;i<3;i++){cmd.data.attack.start[i]+=b->p[i];cmd.data.attack.end[i]+=b->p[i];}
    rm_monster_hit_group(&cmd,r->row+1,1);
    if(rm_monster_action_v1(&cmd)){rm_log(1,RM_STR("em140: attack rejected"));return 0;}
    memcpy(b->end,cmd.data.attack.end,sizeof b->end);
    scene->active[slot]=*b;
    if(fly && r->shell!=104){
        Particle *p=spawn(scene,r->route,cmd.data.attack.end,b->yaw,0,r->life);
        if(p){
            p->slot=slot+1;
            if(r->shell==7)p->trail=FX_COLUMN;
            if(r->shell==14 || r->shell==145)p->trail=FX_SKIM;
        }
    }
    if(tracing)rm_log(0,fly?"em140: missile":"em140: capsule",14);
    return 1;
}
static void reset_scene(Timeline *scene,unsigned flags) {
    for(unsigned i=0;i<LENGTH(scene->active);i++) if(scene->active[i].shot){
        if(!(flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_SPAWN|RM_MONSTER_SLAIN))){
            RmMonsterActionV1 cmd={.size=sizeof cmd,.version=1,.kind=RM_ACTION_CANCEL,.slot=i};
            if(rm_monster_action_v1(&cmd))rm_log(1,RM_STR("em140: cancel rejected"));
        }
        scene->active[i].shot=0;
    }
    for(unsigned i=0;i<LENGTH(scene->pending);i++)scene->pending[i].shot=0;
    for(unsigned i=0;i<LENGTH(scene->effect);i++)scene->effect[i].life=0;
    scene->move=0;scene->last=-1;scene->spin=0;scene->ready=0;
    scene->slain=0;scene->serial=0;scene->elapsed=0;
    memset(pressure,0,sizeof pressure);
}

static void run_scene(unsigned zen,const RmMonsterFrameV1 *f,RmMonsterControlV2 *out) {
    Timeline *sc=&scenes[zen];unsigned flags=f->flags;
    unsigned move=f->move;float dt=f->delta,at=f->sample;
    if(sc->instance!=f->instance)flags|=RM_MONSTER_SPAWN;
    sc->instance=f->instance;
    int terminal=flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_REACTION|RM_MONSTER_SEEK|RM_MONSTER_CAPTURED);
    unsigned slain=!!(flags&RM_MONSTER_SLAIN);
    if(terminal||flags&(RM_MONSTER_SPAWN|RM_MONSTER_AREA_CHANGED)||sc->slain!=slain)reset_scene(sc,flags);
    sc->slain=slain;
    if(terminal||flags&RM_MONSTER_AREA_CHANGED||(slain&&move!=68))return;
    if(!textured && (pose.flags&RM_POSE_CAMERA_V1)){
        static int warned;
        textured=upload_atlas();
        if(!textured&&!warned){warned=1;rm_log(1,RM_STR("em140: atlas rejected"));}
    }
    sc->ready=textured && (pose.flags&RM_POSE_CAMERA_V1);
    if(sc->ready){sc->view=pose;sc->elapsed+=dt;}
    if(sc->move!=move || flags&RM_MONSTER_ENTRY || at<sc->last){sc->move=move;sc->last=-1;sc->spin=0;}
    float prev=sc->last;sc->last=at;
    int total=0;
    for(unsigned i=0;i<LENGTH(turns);i++) {
        const Turn *r=&turns[i];if(r->move!=move||at<=r->from)continue;
        total+=(int)(r->degrees*(65536.f/360)*(at>=r->to?1.f:(at-r->from)/(r->to-r->from)));
    }
    if(total!=sc->spin&&dt>0){
        int diff=total-sc->spin;if(diff>32768)diff=32768;if(diff< -32768)diff=-32768;
        out->flags|=RM_CONTROL_TURN;out->turn_degrees=diff*(360.f/65536);sc->spin+=diff;
    }
    for(unsigned i=0;i<LENGTH(cues);i++)if(cues[i].move==move&&prev<cues[i].frame&&at>=cues[i].frame)sound(f,cues[i].cue);
    for(unsigned i=0;i<LENGTH(sc->active);i++) {
        Burst *b=&sc->active[i];if(!b->shot)continue;
        RmMonsterActionStateV1 state={.size=sizeof state,.version=1};
        int rc=rm_monster_action_state_v1(i,&state);
        unsigned shell=b->shot->shell;
        int contact=!rc && (state.status==RM_ACTION_TERRAIN || state.status==RM_ACTION_HIT);
        if(!rc && shell==4 && !b->splashed && (state.status==RM_ACTION_ACTIVE || contact)) {
            // update_4 freezes a silver pool when the projectile has
            // travelled 2000 units from the owner. Honor an earlier GU hit.
            float x=state.end[0]-f->position[0],z=state.end[2]-f->position[2];
            if(contact || x*x+z*z>=FX_POOL_RANGE*FX_POOL_RANGE) {
                float p[3]={state.end[0],ground_y(state.end[0],f->position[1],state.end[2]),state.end[2]};
                spawn(sc,FX_POOL,p,b->yaw,-dt,0);
                fz_fx_play(FZ_SPLASH,p,b->yaw,1.4f);
                b->splashed=1;
            }
        }
        if(contact && shell==34 && state.status==RM_ACTION_TERRAIN) {
            spawn(sc,FX_LAND,state.end,b->yaw,-dt,0);
            fz_fx_play(FZ_SPLASH,state.end,b->yaw,1);
        }
        if(contact && (shell==7 || shell==14 || shell==145 || shell==117))
            fz_fx_play(FZ_EDGE,state.end,b->yaw,1);
        if(rc || state.status!=RM_ACTION_ACTIVE){
            if(state.status==RM_ACTION_REJECTED)rm_log(1,RM_STR("em140: live row rejected"));
            if(tracing && state.status==RM_ACTION_HIT)rm_log(0,RM_STR("em140: projectile hit"));
            b->shot=0;continue;
        }
        b->age+=dt;
        memcpy(b->end,state.end,sizeof b->end);
    }
    // Expire old trails before an attack slot can be reused.
    advance(sc,f);
    for(unsigned i=0;i<LENGTH(sc->pending);i++)if(sc->pending[i].shot)sc->pending[i].age+=dt;
    for(unsigned i=0;i<LENGTH(shots);i++) {
        const Shot *r=&shots[i];if(r->zen!=zen||r->move!=move||prev>=r->frame||at<r->frame)continue;
        unsigned j=0;while(j<LENGTH(sc->pending)&&sc->pending[j].shot)j++;
        if(j==LENGTH(sc->pending)){rm_log(1,RM_STR("em140: pending full"));break;}
        Burst *b=&sc->pending[j];b->shot=r;b->age=0;b->fired=b->splashed=0;b->yaw=f->yaw+r->angle;
        anchor(b->p,f,r->joint,r->offset);
        if(r->shell==124)memcpy(b->p,f->target,sizeof b->p);
        if(!dot(r->velocity,r->velocity))stationary(sc,b,f);
    }
    for(unsigned i=0;i<LENGTH(sc->pending);i++) {
        Burst *b=&sc->pending[i];const Shot *r=b->shot;if(!r)continue;
        if(b->age>=r->delay && !b->fired) {
            b->fired=1;launch(sc,b);
            if(dot(r->velocity,r->velocity)>0){b->shot=0;continue;}
        }
        if(b->age>=r->delay+r->life)b->shot=0;
    }
    for(unsigned i=0;i<LENGTH(effects);i++) {
        const Effect *e=&effects[i];if(e->move!=move||prev>=e->frame||at<e->frame)continue;
        Particle *b=spawn(sc,e->route,f->position,f->yaw,at-e->frame,e->duration);
        if(b){b->event=e;place_event(b,f);}
    }
    if(zen && move==162)for(unsigned i=0;i<LENGTH(volleys);i++){
        const Volley *v=&volleys[i];
        if(prev<v->frame && at>=v->frame)volley(sc,f,v,at-v->frame);
    }
    trails(sc);
}

static void warnings(const Timeline *sc) {
    // Z4's pre-existing GU hit test is a single straight projectile.
    // Keep a subtle cue at its reported position even after the separate
    // fan of visible blades has landed. Never create more hit tests.
    for(unsigned i=0;i<LENGTH(sc->active);i++){
        const Burst *b=&sc->active[i];const Shot *r=b->shot;
        if(!r||r->shell!=104)continue;
        float a=clamp((b->age+1)/5,0,1)*clamp((r->life-b->age)/6,0,1);
        warning(b->end,r->radius*.65f,22*a);
    }
    for(unsigned i=0;i<LENGTH(sc->pending);i++){
        const Burst *b=&sc->pending[i];const Shot *r=b->shot;if(!r)continue;
        float t=b->age-r->delay;
        if(r->route && (r->delay<20 || t>=0))continue;
        float a=clamp((b->age+1)/6,0,1)*clamp((r->life-t)/6,0,1);
        if(r->route)a*=clamp(-t/12,0,1);
        float strength=a*(r->route?14:t<0?32:48);
        float size=r->radius*(.5f+.3f*clamp((t+12)/16,0,1));
        unsigned n=r->end[2]-r->start[2]>500?13:1;
        float s=sin_d(b->yaw),c=sin_d(90+b->yaw);
        for(unsigned j=0;j<n;j++){
            float local[3],p[3];
            for(int h=0;h<3;h++)local[h]=lerp(r->start[h],r->end[h],n>1?j/12.f:.5f);
            rotate(p,local,s,c);
            for(int h=0;h<3;h++)p[h]+=b->p[h];
            warning(p,size,strength);
        }
    }
}

// The simulation can run more than once before presentation. Submit the
// latest snapshot once, in the same host.frame as the renderer's queue.
FZ_FRAME("draw_silver") void draw_silver(int kind) {
    if(kind!=1)return;
    begin_draw();
    float elapsed=0;
    for(unsigned z=0;z<LENGTH(scenes);z++){
        Timeline *sc=&scenes[z];
        if(!sc->ready)continue;
        sc->ready=0;
        if(sc->elapsed>elapsed)elapsed=sc->elapsed;
        sc->elapsed=0;
        if(!camera(&sc->view))continue;
        warnings(sc);
        for(unsigned i=0;i<LENGTH(sc->effect);i++){
            const Particle *p=&sc->effect[i];
            if(!p->life||p->age<0||!p->route)continue;
            Basis basis=particle_basis(p,&sc->view);
            float fade=clamp((p->life-p->age)/(p->speed?2:6),0,1);
            enqueue(p->route,p->age,p->p,&basis,p->seed,fade);
        }
    }
    if(used||additive)submit(elapsed);
    else if(elapsed)memset(pressure,0,sizeof pressure);
}
