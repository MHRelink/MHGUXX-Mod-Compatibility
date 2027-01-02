// Supplementary, short-lived details. The hit cues, solid meshes and
// vapor are independent of this optional host service and never disappear
// on a cold start, a refused PLAY or an older build of Relink.
#if __has_include("rmod_wasm_effects.h")
#include "rmod_wasm_effects.h"
#else
#include "../../vendor/relink/rmod_wasm_effects.h"
#endif
static RmFxPortV1 port;
static const RmFxFileV1 files[] = {
    {FZ_SHATTER,"shatter.efkefc"}, {FZ_SHATTER,"flake.png"}, {FZ_SHATTER,"chip.png"}, {FZ_SHATTER,"frost.png"},
    {FZ_RIME,"rime.efkefc"}, {FZ_RIME,"snow.png"}, {FZ_RIME,"frost.png"},
    {FZ_SPLASH,"splash.efkefc"}, {FZ_SPLASH,"spray.png"}, {FZ_SPLASH,"shine.png"},
    {FZ_EDGE,"edge.efkefc"}, {FZ_EDGE,"streak.png"}, {FZ_EDGE,"shine.png"},
    {FZ_SLEEP,"sleep.efkefc"}, {FZ_SLEEP,"cloud.png"}, {FZ_SLEEP,"swirl.png"}, {FZ_SLEEP,"dust.png"},
    {FZ_BREATH,"breath.efkefc"}, {FZ_BREATH,"drift.png"}, {FZ_BREATH,"dust.png"},
};
RM_FX_EXPORT_V1(port, files)
_Static_assert(sizeof(RmFxPortV1)==1036 && FZ_BREATH<RM_FX_PORTS,"Relink FX ABI");

typedef struct { unsigned instance,species; } FxOwner;
typedef struct { FxOwner owner; RmFxCommandV1 cmd; } FxBurst;
static struct {
    FxOwner actor,live[RM_FX_SLOTS],sent[RM_FX_BATCH];
    FxBurst pending[RM_FX_BATCH];
    RmFxViewV1 view;
    unsigned count,stop,has_view,serial,sequence,reported;
    struct { FxOwner owner; float elapsed; } clock[12];
} fx;

static int same(FxOwner a,FxOwner b) {
    return a.instance==b.instance && a.species==b.species;
}

static void fx_begin(const RmMonsterFrameV1 *f) {
    fx.actor=(FxOwner){0};
    if(port.reply.state<=0 || !f->instance || (f->flags&RM_MONSTER_REPLICA))return;
    FxOwner owner={f->instance,f->species};
    unsigned stop=f->flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_AREA_CHANGED|
        RM_MONSTER_SEEK|RM_MONSTER_CAPTURED|RM_MONSTER_REACTION|RM_MONSTER_RIDING|RM_MONSTER_SLAIN);
    if(stop || (f->flags&RM_MONSTER_SPAWN)) {
        for(unsigned i=0;i<RM_FX_SLOTS;i++)
            if(fx.live[i].instance==f->instance)fx.stop|=1u<<i;
        unsigned n=0;
        for(unsigned i=0;i<fx.count;i++)
            if(fx.pending[i].owner.instance!=f->instance)fx.pending[n++]=fx.pending[i];
        fx.count=n;
    }
    if(stop)return;
    fx.actor=owner;
    // One owner may run several simulation ticks before host.frame.
    // Several owners in the same tick must not accelerate the clock.
    for(unsigned i=0;i<sizeof fx.clock/sizeof fx.clock[0];i++) {
        if(fx.clock[i].owner.instance && !same(fx.clock[i].owner,owner))continue;
        fx.clock[i].owner=owner;
        if(f->delta>0)fx.clock[i].elapsed+=f->delta;
        break;
    }
}

int fz_fx_enabled(void) { return fx.actor.instance!=0; }

static float fx_sine(float x) {
    float u=x*x;
    return x*(1-u*(1/6.f-u*(1/120.f-u*(1/5040.f-u*(1/362880.f-u/39916800.f)))));
}
static int fx_unit(float v[3]) {
    float length=__builtin_sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if(!(length>.00001f && length<1e8f))return 0;
    for(unsigned i=0;i<3;i++)v[i]/=length;
    return 1;
}
void fz_fx_camera(const RmMonsterPoseV1 *p) {
    if(!fx.actor.instance || p->instance!=fx.actor.instance || !(p->flags&RM_POSE_CAMERA_V1))return;
    if(!(p->fov>1 && p->fov<179 && p->aspect>.1f && p->near_z>.000001f &&
         p->far_z>p->near_z && p->far_z<1e8f))return;
    float a=p->fov*.00872664626f;
    float sy=fx_sine(1.57079632679f-a)/fx_sine(a);
    RmFxViewV1 v={.near_z=p->near_z,.far_z=p->far_z,.sy=sy,.sx=sy/p->aspect};
    if(!(v.sx>.001f && v.sx<256 && v.sy>.001f && v.sy<256))return;
    for(unsigned i=0;i<3;i++) {
        if(!(__builtin_fabsf(p->eye[i])<1e6f))return;
        v.eye[i]=p->eye[i];
        v.forward[i]=p->target[i]-p->eye[i];
    }
    if(!fx_unit(v.forward))return;
    float projection=0;
    for(unsigned i=0;i<3;i++)projection+=p->up[i]*v.forward[i];
    for(unsigned i=0;i<3;i++)v.up[i]=p->up[i]-v.forward[i]*projection;
    if(!fx_unit(v.up))return;
    fx.view=v;
    fx.has_view=1;
}

void fz_fx_play(unsigned id,const float p[3],float yaw,float scale) {
    if(!fx.actor.instance || fx.count>=RM_FX_BATCH || id>FZ_BREATH || !(port.reply.ready_ports&(1u<<id)))return;
    if(!(scale>0 && scale<=256 && __builtin_fabsf(yaw)<1e5f))return;
    for(int i=0;i<3;i++)if(!(__builtin_fabsf(p[i])<1e6f))return;
    // A separate seed keeps presentation independent of all AI draws.
    unsigned seed=(++fx.serial*0x9e3779b9u)^fx.actor.instance;
    RmFxCommandV1 c={.op=RM_FX_PLAY,.index=id,.seed=seed,.x=p[0],.y=p[1],.z=p[2],
                     .yaw=yaw*.01745329252f,.scale=scale,.gain=.85f,.speed=1};
    if(id==FZ_SLEEP || id==FZ_BREATH) {
        c.flags=RM_FX_WITH_TINT;
        c.rgb[0]=fx.actor.species==686?.81f:1;
        c.rgb[1]=fx.actor.species==430?.52f:1;
        c.rgb[2]=fx.actor.species==430?.69f:1;
    }
    fx.pending[fx.count++]=(FxBurst){fx.actor,c};
}

static void fx_publish(void) {
    if(port.reply.state>0 && port.sequence==port.reply.completed) {
        unsigned active=port.reply.active_slots,count=0;
        fx.stop&=active;
        port.has_view=fx.has_view;
        port.view=fx.view;
        float elapsed=0;
        for(unsigned i=0;i<sizeof fx.clock/sizeof fx.clock[0];i++)
            if(fx.clock[i].elapsed>elapsed)elapsed=fx.clock[i].elapsed;
        port.view.step=elapsed>6?6:elapsed;
        // A STOP cannot free its slot until the render thread responds.
        for(unsigned j=0;j<RM_FX_SLOTS;j++) {
            if(!(active&(1u<<j)))fx.live[j]=(FxOwner){0};
            if(fx.stop&(1u<<j))
                port.commands[count++]=(RmFxCommandV1){.op=RM_FX_STOP,.slot=j};
        }
        for(unsigned i=0;i<fx.count && count<RM_FX_BATCH && fx.has_view;i++) {
            const FxBurst *burst=&fx.pending[i];
            unsigned j=0;
            while(j<RM_FX_SLOTS && (active&(1u<<j)))j++;
            if(j==RM_FX_SLOTS)break;
            active|=1u<<j;
            port.commands[count]=burst->cmd;
            port.commands[count].slot=j;
            fx.sent[count++]=burst->owner;
        }
        fx.sequence=rm_fx_submit_v1(&port,count);
    }
    // Never replay a dropped command, even when the bank comes online.
    fx.has_view=fx.count=0;
    memset(fx.clock,0,sizeof fx.clock);
}

RM_EXPORT("rmod_fx_complete_v1") void fx_complete(uint32_t seq) {
    if(!seq || fx.sequence!=seq || port.reply.completed!=seq)return;
    for(unsigned i=0;i<port.count;i++) {
        if(!rm_fx_accepted_v1(&port,seq,i))continue;
        const RmFxCommandV1 *c=&port.commands[i];
        unsigned bit=1u<<c->slot;
        if(c->op==RM_FX_PLAY) {
            fx.live[c->slot]=fx.sent[i];
            if(!fx.reported) {
                fx.reported=1;
                rm_log(0,RM_STR("FZ: Effekseer playback accepted"));
            }
        } else if(c->op==RM_FX_STOP)fx.stop&=~bit;
    }
    fx.sequence=0;
}
