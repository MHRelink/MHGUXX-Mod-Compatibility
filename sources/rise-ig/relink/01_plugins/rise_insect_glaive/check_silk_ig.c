/* Native rendering with a synthetic ARM packet, including full powder capacity. */
#include <assert.h>
#include <stdio.h>
#include "mod_native.h"
#include "wrist_scene.inc"
#include "silk_frame.h"
#include "ig_cells.h"
enum { base_arm=0x1000,ENTRY_silk_frame=0x2000 };
static bool wire_registered;
static struct SilkFrame packet;
static unsigned submissions,peak,shades;
static float span;
static uint32_t tint;
static int wire_page(const RmHostApi *api,const RmSceneAtlasV1 *unused){
    wire_registered=true;return 0;
}
static int submit(const RmHostApi *api,const RmSceneBatchV1 *b){
    assert(b->count%3==0&&b->count<=RM_SCENE_MAX_VERTICES_V1);
    if(b->flags==RM_SCENE_RADIAL_V1){
        assert(b->count==6&&packet.contact[0].left>0);
        for(unsigned i=0;i<6;i++){
            assert(fabsf(b->vertices[i].uv[0])==1&&fabsf(b->vertices[i].uv[1])==1);
            assert((b->vertices[i].rgba&255)<=82);
        }
        shades++;return 0;
    }
    assert(b->flags==(RM_SCENE_TEXTURED_V1|RM_SCENE_ADDITIVE_V1));
    span=0;tint=b->vertices[0].rgba;
    for(unsigned i=0;i<b->count;i++){
        const RmSceneVertexV1 *v=b->vertices+i;
        for(unsigned k=0;k<4;k++)assert(isfinite(v->clip[k]));
        span=fmaxf(span,fabsf(v->clip[0]));
        assert(v->uv[0]>.25f&&v->uv[0]<1&&v->uv[1]>132.f/516&&v->uv[1]<1);
    }
    if(b->count>peak)peak=b->count;
    submissions++;
    return 0;
}
static RmSceneSubmitFnV1 wire_send=submit;
#include "silk_scene.inc"
static int fetch(const RmHostApi *api,uint32_t addr,void *out,int bytes){
    ReCamera view={.near_z=1,.far_z=100000,.aspect=16.f/9,.fov=55,.eye={20,150,-520},.up={0,1,0}};
    if(addr==0x3000&&bytes==sizeof packet)memcpy(out,&packet,sizeof packet);
    else if(addr==0x4030&&bytes==sizeof view)memcpy(out,&view,sizeof view);
    else return -1;
    return 0;
}
int main(void){
    RmHostApi api={.guest_read_bytes=fetch};
    ig_scene.enabled=true;ig_scene.atlas.w=1024;ig_scene.atlas.h=132;
    packet=(struct SilkFrame){.camera=0x4000,.actor=1,.motion=4137,.age=7};
    silk_draw(&api);
    packet.motion=4139;silk_draw(&api);
    packet.motion=4209;silk_draw(&api);assert(submissions==2);
    packet.tow[2]=450;silk_draw(&api);assert(submissions==3);
    packet.tow[0]=NAN;silk_draw(&api);assert(submissions==3);packet.tow[0]=0;
    packet.motion=0;packet.count=7;packet.gather=.55f;
    for(unsigned j=0;j<7;j++)packet.kind[j]=1+j%4;
    silk_draw(&api);packet.count=8;silk_draw(&api);assert(submissions==4);
    packet.count=0;packet.remaining=20;packet.burst=3;packet.stock=2;packet.healing=1;silk_draw(&api);
    packet.remaining=0;silk_draw(&api);packet.motion=4137;packet.actor=0;silk_draw(&api);
    assert(submissions==5&&!ig_scene.draw.overflow);
    packet.actor=1;packet.motion=0;packet.remaining=10;packet.healing=0;
    float prior=0;
    for(unsigned i=1;i<=7;i++){
        packet.stock=i;silk_draw(&api);assert(span>prior);prior=span;
        unsigned plain=tint;
        packet.healing=i;packet.burst=4;silk_draw(&api);assert(tint!=plain);
        packet.healing=0;packet.burst=3;
    }
    packet.stock=8;silk_draw(&api);assert(submissions==19);
    packet.remaining=0;
    for(int i=0;i<=6;i++)packet.contact[i].left=8;
    silk_draw(&api);assert(submissions==20&&!ig_scene.draw.overflow);
    packet.tier=3;packet.motion=4137;
    silk_draw(&api);assert(submissions==21&&!ig_scene.draw.overflow);
    printf("PASS six simultaneous swarms plus tier 3 dive, %u / %u vertices\n",ig_scene.draw.n,RM_SCENE_MAX_VERTICES_V1);
    packet.tier=4;silk_draw(&api);assert(submissions==21);
    packet.motion=0;packet.tier=0;
    memset(packet.contact,0,sizeof packet.contact);
    packet.contact[0].left=8;
    unsigned last=0;
    for(unsigned j=0;j<4;j++){
        packet.tier=j;silk_draw(&api);
        assert(ig_scene.draw.n>last);last=ig_scene.draw.n;
        printf("tier %u hit vertices %u\n",j,last);
    }
    packet.contact[0].left=0;packet.contact[1].left=10;
    silk_draw(&api);assert(ig_scene.draw.n==780);
    printf("PASS single throw wave, two IG_Ins052 models, %u vertices\n",ig_scene.draw.n);
    /* First flash: alpha cap on the three tapes, including the centre. */
    packet.contact[1].left=0;packet.contact[0].left=17;packet.tier=0;
    silk_draw(&api);
    for(unsigned i=0;i<144;i++)assert((ig_scene.draw.vertices[i].rgba&255)<=72);
    packet.contact[0].left=0;
    for(int index=1;index<=6;index++){
        packet.contact[index].left=12;
        silk_draw(&api);
        assert(ig_scene.draw.n==780);
        /* Core quad, then a 30-vertex trail, mesh, spark and two mote lanes. */
        const RmSceneVertexV1 *verts=ig_scene.draw.vertices;
        float dx=verts[36].clip[0]-verts[444].clip[0];
        float dy=verts[36].clip[1]-verts[444].clip[1];
        assert(dx*dx+dy*dy>180.f*180.f);
        packet.contact[index].left=0;
    }
    assert(shades==7);
    puts("PASS first flash alpha <= 72/255 and separation for all six echo pairs");
    puts("PASS one through seven clouds, size, heal tint, invalid stock, pierce and six overlapping hits");
    printf("PASS fall, impact, tow, seven clouds, blast, bounds, expiry, disconnect, peak=%u\n",peak);
}
