/* gcc -std=c11 with SDK, 06_tools and the private generated headers on the include path. */
#include <assert.h>
#include <stdio.h>
#include "mod_native.h"
#define ENTRY_insect 0
static uint32_t base_arm=0x1000;
static unsigned char image[4];
static void (*sa_optional(const RmHostApi *api,const char *s))(void){return NULL;}
#include "insect_scene.inc"
static struct BugFrame snap;
static ReCamera cam;
static unsigned nmesh,particles,pages,disabled;
static int reject;
static void log_line(const RmHostApi *api,int level,const char *msg){}
static int read_guest(const RmHostApi *api,uint32_t addr,void *dst,int n){
    if(addr==base_arm&&n==sizeof snap)memcpy(dst,&snap,n);
    else if(addr==0x2030&&n==sizeof cam)memcpy(dst,&cam,n);
    else return -1;
    return 0;
}
static int write_guest(const RmHostApi *api,uint32_t addr,uint32_t v){
    assert(addr==base_arm&&v==0);disabled++;return 0;
}
static int sync_end(const RmHostApi *api,uint32_t addr,const void *src,int size){
    assert(addr==base_arm+offsetof(struct BugFrame,position)&&size==12);
    memcpy(snap.position,src,size);
    return 0;
}
static int atlas(const RmHostApi *api,const RmSceneAtlasV1 *a){
    assert(a->bytes==256*256*4&&a->rgba==bug_tex);
    pages++;return reject==1;
}
static int submit(const RmHostApi *api,const RmSceneBatchV1 *b){
    assert(b->version==1&&b->count&&b->count%3==0&&b->count<=6144);
    if(b->flags==4){assert(b->count==2874);nmesh++;}
    else {assert(b->flags==3&&b->count<=372);particles++;}
    for(unsigned i=0;i<b->count;i++){
        const RmSceneVertexV1 *v=b->vertices+i;
        if(b->flags==4){
            assert(fabsf(v->clip[0])<=.961f*v->clip[3]);
            assert(fabsf(v->clip[1])<=.861f*v->clip[3]);
            assert(v->clip[2]>0);
        }
        for(int k=0;k<4;k++)assert(isfinite(v->clip[k]));
        for(int k=0;k<2;k++)assert(isfinite(v->uv[k])&&fabsf(v->uv[k])<=1.f);
    }
    return reject==2;
}
int main(void){
    RmHostApi api={.guest_read_bytes=read_guest,.guest_write_bytes=sync_end,.guest_write_u32=write_guest,.log=log_line};
    bug_open(&api);assert(!image[0]);bug_draw(&api);assert(!nmesh);
    snap=(struct BugFrame){.enabled=1,.actor=1,.camera=0x2000,.area=1,.sequence=1,.kind=2,.cs=1};
    cam=(ReCamera){.far_z=50000,.near_z=1,.aspect=1.78f,.fov=45,.up={0,1,0}};
    bug.submit=submit;bug.upload=atlas;
    for(int tick=0;tick<1920;tick++){
        float angle=tick*.009f;
        cam.eye=re_vec(600*sinf(angle),80,600*cosf(angle));
        snap.age=tick*.5f;bug_draw(&api);
    }
    assert(nmesh==1920&&particles==1920&&pages==1&&bug.count==16);
    snap.sequence++;bug_draw(&api);assert(bug.count==1);
    snap.actor=0;bug_draw(&api);assert(!bug.count&&nmesh==1921);
    snap.actor=1;
    cam.eye=re_vec(0,0,30);
    for(int i=0;i<720;i++){
        snap.kind=1+i%5;snap.age+=1;
        snap.position[0]=600*sinf(i*.04f);
        snap.position[1]=490*cosf(i*.04f);
        snap.position[2]=80*sinf(i*.07f);
        cam.aspect=i%2?1.78f:1.33f;
        bug_draw(&api);
    }
    assert(nmesh==2641&&pages==1);
    puts("720 close camera frames, both axes, 5 kinds, mesh inside safe area");
    for(reject=1;reject<=3;reject++){
        bug_open(&api);bug.submit=submit;bug.upload=atlas;
        if(reject==3)cam.fov=0;
        bug_draw(&api);assert(!bug.submit&&disabled==reject);
    }
    puts("W12 scene: 1920 draws, half ticks, camera orbit, 12 loops, 1 atlas, ownership reset, missing API, upload/submit/camera fallback");
}
