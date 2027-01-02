#include "ig_cells.h"
#include "silk_frame.h"
/* W13 uses the horn renderer, but has its own guest packet and atlas.
   Relink permits only one immutable scene texture per runtime mod. */
#include "../rise_hunting_horn/insect_scene.inc"
static RmSceneAtlasFnV1 wire_upload;
static RmSceneSubmitFnV1 wire_send;
static bool wire_registered;
static int wire_page(const RmHostApi *api,const RmSceneAtlasV1 *request){
    if(wire_registered)return 0;
    const ReAtlas *a=&ig_scene.atlas;
    if(!wire_upload||!a->pixels||a->w<1024||a->h+384>RM_SCENE_MAX_SIDE_V1)return -1;
    unsigned row=4*a->w,size=row*(a->h+384);
    uint8_t *rgba=calloc(1,size);
    if(!rgba)return -1;
    memcpy(rgba,a->pixels,row*a->h);
    for(unsigned y=0;y<256;y++)memcpy(rgba+row*(a->h+y),bug_tex+1024*y,1024);
    RmSceneAtlasV1 page={sizeof page,1,a->w,a->h+384,size,rgba};
    for(unsigned i=0;i<18;i++)for(unsigned y=0;y<128;y++)for(unsigned x=0;x<128;x++){
        uint8_t *p=rgba+row*(a->h+128*(i/6)+y)+4*(256+128*(i%6)+x);
        p[0]=p[1]=p[2]=255;p[3]=cells[i][128*y+x];
    }
    int rc=wire_upload(api,&page);
    free(rgba);
    wire_registered=!rc;
    if(!rc)api->log(api,1,"[ig] combined wrist and wirebug atlas ready");
    return rc;
}
static int wire_batch(const RmHostApi *api,const RmSceneBatchV1 *batch){
    if(batch->flags&RM_SCENE_TEXTURED_V1){
        if(batch->vertices!=bug.draw.vertices||batch->count!=958*3)return -1;
        const ReAtlas *a=&ig_scene.atlas;
        for(unsigned i=0;i<batch->count;i++){
            float *uv=bug.draw.vertices[i].uv;
            uv[0]=(.5f+255*uv[0])/a->w;
            uv[1]=(a->h+.5f+255*uv[1])/(a->h+384);
        }
#ifdef IG_TRACE
        char msg[100];
        snprintf(msg,sizeof msg,"[ig] wire mesh vertices=%u",batch->count);
        api->log(api,1,msg);
#endif
    }
    return wire_send(api,batch);
}
static void wire_open(const RmHostApi *api){
    bug_open(api);
    wire_registered=false;
    if(!bug.submit||!bug.upload||!ig_scene.enabled){
        image[ENTRY_insect]=0;bug.submit=NULL;return;
    }
    wire_upload=bug.upload;
    wire_send=bug.submit;
    ig_scene.upload=bug.upload=wire_page;
    bug.submit=wire_batch;
    /* Scale the original wrist tile coordinates once. All vertices,
       including retry batches, are generated from these same tiles. */
    ReAtlas *a=&ig_scene.atlas;
    float scale=(float)a->h/(a->h+384);
    for(unsigned i=0;i<a->n;i++){
        a->tiles[i].v*=scale;
        a->tiles[i].h*=scale;
    }
    api->log(api,1,"[ig] wirebug scene ready");
}
