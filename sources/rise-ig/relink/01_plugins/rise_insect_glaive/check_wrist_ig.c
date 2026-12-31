/* Private host.frame scene fixture. The packet is supplied by the test.
   Vertex generation, resource decoding and extension calls are unmodified. */
#include <assert.h>
#include <stdio.h>
#include "mod_native.h"
#include "wrist_scene.inc"

static struct IgWristFrame sample;
static ReCamera view;
static unsigned requests,uploads,sent,peak,tries,nonempty,failed;
static int missing,old,full;
static int fetch(const RmHostApi *api,uint32_t address,void *out,int bytes){
    ++requests;
    if(missing)return -1;
    if(address==0x3000&&bytes==sizeof sample)memcpy(out,&sample,sizeof sample);
    else if(address==0x4030&&bytes==sizeof view)memcpy(out,&view,sizeof view);
    else return -1;
    return 0;
}
static void report(const RmHostApi *api,int level,const char *text){
    assert(level==2&&text&&*text);
    ++failed;
}
static int page(const RmHostApi *api,const RmSceneAtlasV1 *atlas){
    ++uploads;
    assert(atlas->size==sizeof *atlas&&atlas->version==1&&atlas->rgba);
    assert(atlas->bytes==4*atlas->width*atlas->height&&atlas->bytes<=sizeof ig_blob_atlas);
    return full?-1:0;
}
static int send_batch(const RmHostApi *api,const RmSceneBatchV1 *b){
    ++tries;
    if(old&&b->flags&RM_SCENE_DEPTH_FADE_V1)return -1;
    assert(b->version==1&&(b->flags&5)==5&&b->count&&b->count%3==0);
    assert(b->count<=RM_SCENE_MAX_VERTICES_V1&&b->vertices);
    unsigned live=0;
    for(unsigned i=0;i<b->count;i++){
        const RmSceneVertexV1 *v=b->vertices+i;
        for(unsigned j=0;j<4;j++)assert(isfinite(v->clip[j]));
        assert(isfinite(v->uv[0])&&isfinite(v->uv[1]));
        if(v->rgba&255)live++;
    }
    if(live)++nonempty;
    if(b->count>peak)peak=b->count;
    ++sent;
    return 0;
}
static RmHostApi api={.guest_read_bytes=fetch,.log=report};
static void draw(void){wrist_draw(&api,0x3000);assert(!ig_scene.draw.overflow);}
static void begin(void){
    sample=(struct IgWristFrame){.actor=1,.enabled=1,.area=4,.camera=0x4000,.dt=1};
    view=(ReCamera){.near_z=1,.far_z=100000,.aspect=16.f/9,.fov=55,.eye={20,150,-520},.up={0,1,0},.target={0,0,0}};
    ig_scene.clock.actor=0;
}
int main(void){
    setbuf(stdout,NULL);
    begin();
    assert(!wrist_open(NULL,page)&&!wrist_open(send_batch,NULL));
    draw();assert(!requests);
    bool ok=wrist_open(send_batch,page);
    printf("textures %u mesh %u layers %u mask %llx\n",ig_scene.atlas.n,ig_scene.atlas.m,
            ig_scene.back.n,(unsigned long long)ig_scene.response.layers);
    assert(ok);
    sample.actor=0;draw();assert(!sent&&!uploads);
    begin();
    unsigned hz[]={30,60,90,120,144,240};
    for(unsigned j=0;j<6;j++){
        begin();unsigned h=hz[j];
        sample.dt=60.f/h;
        unsigned visible=nonempty;
        for(unsigned k=0;k<=h;k++){
            for(unsigned i=0;i<3;i++)sample.inbound[i]=60.f*(h-k)/h;
            sample.hand[0]=k*30.f/h;sample.ready=k==h?7:0;
            draw();
        }
        float interval=sample.dt*ceilf(.49f/sample.dt);
        for(unsigned i=0;i<3;i++)assert(ig_scene.clock.flight[i].count>=9.f/interval);
        assert(ig_scene.clock.glow.age==60&&nonempty-visible>=h-2);
        sample.ready=0;sample.dt=0;
        unsigned n=ig_scene.clock.flight[0].count;
        for(unsigned i=0;i<10;i++)draw();
        assert(ig_scene.clock.glow.age==60&&ig_scene.clock.flight[0].count==n);
        sample.dt=60.f/h;
        unsigned flash=nonempty;
        for(unsigned i=0;i<2*h;i++)draw();
        assert(nonempty>flash+h/4&&!ig_scene.clock.flight[0].count&&ig_scene.clock.glow.age>=140);
        printf("W13 wrist %u Hz approach=%u flash=%u peak=%u\n",h,flash-visible-10,nonempty-flash,peak);
    }
    assert(uploads==1);
    unsigned starts=sent;
    for(unsigned i=0;i<4;i++){
        begin();sample.manual=615+i;
        for(unsigned j=0;j<25;j++){sample.frame=j;sample.hand[0]=j*4.f;draw();}
        sample.manual=0;draw();assert(!ig_scene.clock.evade.count);
    }
    assert(sent-starts==4*24);
    begin();sample.ready=1;draw();
    sample.area=5;sample.ready=0;draw();assert(!ig_scene.clock.glow.scale);
    sample.ready=2;draw();sample.ready=0;missing=1;draw();missing=0;draw();
    assert(!ig_scene.clock.glow.scale);
    sample.frame=NAN;draw();assert(!ig_scene.clock.actor);sample.frame=0.f;
    sample.hand[1]=NAN;draw();assert(!ig_scene.clock.actor);sample.hand[1]=0.f;
    sample.ready=128;draw();assert(!ig_scene.clock.actor);
    sample.ready=1;view.near_z=-1;draw();assert(!ig_scene.clock.actor);
    begin();old=1;ig_scene.features=(ReSceneSupport){0};
    unsigned t=tries,z=sent;
    sample.manual=615;draw();sample.frame=1;sample.hand[0]=1;draw();
    sample.frame=2;sample.hand[0]=2;draw();
    assert(tries==t+4&&sent==z+2&&ig_scene.features.depth==-1);
    full=1;ig_scene.registered=false;draw();draw();
    assert(uploads==2&&failed==1&&!ig_scene.enabled);
    puts("W13 wrist pass: four manual evades, cancellation, optional interface/atlas, invalid data, camera, zone, old extension");
}
