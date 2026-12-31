/* Optional Relink scene extension. The original GU insect, private PEL,
   silk endpoints, audio and cooldown clocks do not depend on this path. */
/* Same v2818730 9150/9110 records as the Switch Axe. */
#define RE_EFX_SAX_2818730
#include "re_efx/player.h"
#include "wrist_frame.h"
#include "ig_wrist_assets.h"

struct WristSample {ReVec p; float age;};
struct WristPath {struct WristSample q[24]; unsigned count; float left,heading;};
struct WristClock {
    uint32_t actor,camera,area,serial,manual,seed;
    struct WristPath flight[3],evade;
    float frame;
    ReInstance glow;
};
static struct {
    RmSceneSubmitFnV1 send;
    RmSceneAtlasFnV1 upload;
    ReSceneSupport features;
    ReEfx back;
    ReAtlas atlas;
    ReClip response;
    ReDraw draw;
    struct WristClock clock;
    bool registered,enabled;
} ig_scene;

static bool wrist_open(RmSceneSubmitFnV1 send,RmSceneAtlasFnV1 upload){
    if(!send||!upload)return false;
    if(!re_atlas(&ig_scene.atlas,ig_blob_atlas,sizeof ig_blob_atlas)||
       !re_read(&ig_scene.back,ig_blob_arrival,sizeof ig_blob_arrival,RE_EFX_VERSION)||
       ig_scene.back.n!=9||
       !re_bind(&ig_scene.response,&ig_scene.back,&ig_scene.atlas,-1,NULL)||
       !re_field(&ig_scene.back.layer[1],RE_SHAPE))return false;
    /* Root + incoming ribbon are driven here. Only the arrival layers
       feed the ordinary particle player. Manual evade uses bag alone. */
    ig_scene.response.layers=0x1fc;
    ig_scene.send=send;
    ig_scene.upload=upload;
    ig_scene.enabled=true;
    return true;
}
static void wrist_push(struct WristPath *path,float step,float window,ReVec pos,bool sample,bool force){
    unsigned n=0;
    for(unsigned j=0;j<path->count;j++){
        struct WristSample v=path->q[j];
        v.age+=step;
        if(v.age<window)path->q[n++]=v;
    }
    if(sample&&n){
        ReVec d=re_mad(pos,path->q[n-1].p,-1);
        if(re_dot(d,d)>340.f*340.f)n=0;
        else if(path->q[n-1].age<.49f&&!force)sample=false;
    }
    if(sample){
        if(n==24)memmove(path->q,path->q+1,--n*sizeof(path->q[0]));
        path->q[n++]=(struct WristSample){pos,0};
    }
    path->count=n;
}
static void wrist_strip(ReDraw *draw,const struct WristPath *path,const ReLayer *l,
                        float span,float window,float opacity){
    unsigned n=path->count;
    if(n<2||!(opacity>0)||!re_room(draw,6*(n-1)))return;
    const ReTile *tile=re_lookup(&ig_scene.atlas,l,0);
    if(!tile)return;
    ReVec p[24],head=re_rgb(ig_color[0]),tail=re_rgb(ig_color[1]);
    float a[24],w[24];
    for(unsigned j=0;j<n;j++){
        float u=re_unit(path->q[j].age/window);
        p[j]=path->q[j].p;
        a[j]=opacity*(1-u);
        w[j]=re_lerp(ig_taper[0],ig_taper[1],re_unit(u*2));
    }
    unsigned first=draw->n;
    re_strip(draw,p,a,n,span,w,tail,tile,1,0);
    for(unsigned i=first;i<draw->n;i++){
        unsigned j=(i-first)/6;
        float u=re_unit((path->q[j].age+path->q[j+1].age)/window);
        RmSceneVertexV1 *v=draw->vertices+i;
        v->rgba=re_color(re_mix(head,tail,u),(v->rgba&255)/255.f);
    }
}
static void wrist_paths(const struct IgWristFrame *f,ReVec hand){
    struct WristClock *c=&ig_scene.clock;
    if(c->actor!=f->actor||c->area!=f->area||c->camera!=f->camera){
        *c=(struct WristClock){.actor=f->actor,.area=f->area,.camera=f->camera,.seed=f->sequence+19};
    }
    ReDraw *draw=&ig_scene.draw;
    for(unsigned i=0;i<3;i++){
        struct WristPath *p=c->flight+i;
        float left=f->inbound[i];
        bool hit=(f->ready&(1u<<i))!=0;
        if(left>0&&(p->left<=0||left>p->left)){
            p->count=0;
            p->heading=6.2831853f*re_rand(&c->seed);
        }else if(!hit&&left==0&&p->left>0)p->count=0;
        float dt=left>0&&p->left>0?p->left-left:f->dt;
        bool moved=dt>0||!p->left;
        p->left=left;
        unsigned k=left<=31.f;
        float part=k?(31.f-left)/31.f:(60.f-left)/29.f;
        ReVec scale=re_mix(ig_return_curve[k],ig_return_curve[k+1],re_smoothstep(part));
        const ReLayer *l=ig_scene.back.layer+1;
        const uint8_t *axes=re_field(l,RE_SHAPE);
        ReVec tip=re_mad(hand,re_vec(re_f(axes)*scale.x*cosf(p->heading),re_f(axes+8)*scale.y,
                          re_f(axes+16)*scale.z*sinf(p->heading)),100.f);
        wrist_push(p,dt,11.f,hit?hand:tip,(left>0&&moved)||hit,hit);
        wrist_strip(draw,p,l,IG_RECALL_SIZE,11.f,re_unit((60.f-left)/30.f));
    }
    if(f->manual){
        bool reset=f->sequence!=c->serial||c->manual!=f->manual||f->frame<c->frame;
        if(reset)c->evade.count=0;
        float step=reset?0.f:f->frame-c->frame;
        wrist_push(&c->evade,step,IG_BAG_RISE+IG_BAG_HOLD,hand,reset||step>0,false);
        /* 9110's bag and 9150 layer 1 have identical UVSequence, taper
           and colours, checked by recall_keys. Only bag's width and life
           are needed here. Do not load 9110's unrelated mesh expressions. */
        wrist_strip(draw,&c->evade,ig_scene.back.layer+1,IG_BAG_SIZE,IG_BAG_RISE+IG_BAG_HOLD,
                    re_fade(f->frame,IG_BAG_RISE,IG_BAG_HOLD,IG_BAG_FADE));
    }else c->evade.count=0;
    c->manual=f->manual;c->serial=f->sequence;c->frame=f->frame;
    /* Simultaneous arrivals have individual paths but one wrist centre.
       Merge their coincident flash to keep the hunter's silhouette legible. */
    if(f->ready)c->glow=(ReInstance){.age=60.f,.scale=100.f,.seed=re_noise(++c->seed)};
    else if(c->glow.scale>0)c->glow.age+=f->dt;
    if(c->glow.scale&&c->glow.age<140.f){
        c->glow.attached=c->glow.origin=hand;
        re_play_layers(draw,&ig_scene.response,&c->glow,false);
    }
}

static bool wrist_valid(const struct IgWristFrame *f){
    if(!f->actor||!f->enabled||!f->camera||f->camera>UINT32_MAX-0x100||f->area>=255||
       f->ready>7||!(f->dt>=0&&f->dt<=6)||!(f->frame>=0&&f->frame<=512))return false;
    if(f->manual&&!((f->manual>=615&&f->manual<=618)||(f->manual>=625&&f->manual<=628)))return false;
    for(unsigned i=0;i<3;i++){
        if(!(fabsf(f->hand[i])<1.e6f)||!(f->inbound[i]>=0&&f->inbound[i]<=60.f))return false;
    }
    return true;
}
static void wrist_draw(const RmHostApi *api,uint32_t address){
    if(!ig_scene.enabled)return;
    struct IgWristFrame f;
    ReCamera view;
    ReDraw *draw=&ig_scene.draw;
    if(!address||api->guest_read_bytes(api,address,&f,sizeof f)||!wrist_valid(&f)||
       api->guest_read_bytes(api,f.camera+0x30,&view,sizeof view)||!re_begin(draw,&view)){
        ig_scene.clock.actor=0;
        return;
    }
    if(!ig_scene.registered){
        const ReAtlas *a=&ig_scene.atlas;
        RmSceneAtlasV1 page={sizeof page,RM_SCENE_VERSION_V1,a->w,a->h,4*a->w*a->h,a->pixels};
        if(ig_scene.upload(api,&page)){
            ig_scene.enabled=false;
            api->log(api,2,"[ig] wrist atlas unavailable, keeping GU effects");
            return;
        }
        ig_scene.registered=true;
    }
    ReVec hand=re_vec(f.hand[0],f.hand[1],f.hand[2]);
    wrist_paths(&f,hand);
    if(!draw->n||draw->overflow)return;
    RmSceneBatchV1 batch={sizeof batch,RM_SCENE_VERSION_V1,
                          RM_SCENE_TEXTURED_V1|RM_SCENE_ADDITIVE_V1,draw->n,draw->vertices};
    int rc=re_submit_scene(&ig_scene.features,api,ig_scene.send,&batch,
                           re_depth_span(&draw->view,hand,26.f));
#ifdef IG_TRACE
    static unsigned sampled;
    if(f.ready||rc||!sampled++||(f.manual&&f.frame<3)||sampled%20==0){
        char line[150];
        snprintf(line,sizeof line,"[ig] wrist draw mot=%u frame=%.2f ready=%u vertices=%u rc=%d",f.manual,f.frame,f.ready,draw->n,rc);
        api->log(api,1,line);
    }
#else
    (void)rc;
#endif
}
