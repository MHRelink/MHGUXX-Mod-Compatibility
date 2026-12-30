/* The 3732fa1b scene queue uses eight depth slices for DEPTH_FADE
 * in a mixed alpha/additive pass. An entirely filtered frame has only
 * one draw per triangle, so never split one of those. Only START_AFTER
 * 12/14 can fill the screen three times during a confirmed 217. */
enum { FX_WIND_VERTS=198+3*108, FX_WIND_IX=960+3*384 };
typedef struct {
    bool collect,rejected,announced;
    unsigned begin,count,n,accepted;
    RmSceneVertexV1 plane[2*FX_WIND_VERTS];
    uint16_t ix[2*FX_WIND_IX];
} FxWind;
static void fx_wind_begin(FxWind *w,bool active){
    w->collect=active&&!w->rejected;
    w->begin=w->count=w->n=w->accepted=0;
}
/* Keep the original expanded copy until the extra batch succeeds. A
   gap, overflow or a different mesh layout just leaves that copy alone. */
static void fx_wind_mesh(FxWind *w,const struct FxMesh *m,const RmSceneVertexV1 *q,
                         const uint8_t *out,unsigned first,unsigned end){
    if(!w->collect||end<=first)return;
    if((m->id!=1105&&m->id!=1205)||w->n+m->count>FX_WIND_VERTS||
       w->count+m->num>FX_WIND_IX||(w->count&&w->begin+w->count!=first)){
        w->collect=false;return;
    }
    if(!w->count)w->begin=first;
    unsigned base=w->n;
    for(unsigned i=0;i<m->count;i++)w->plane[2*(base+i)]=q[i];
    w->n+=m->count;
    for(unsigned i=0;i+2<m->num;i+=3){
        if(out[m->tri[i]]&out[m->tri[i+1]]&out[m->tri[i+2]])continue;
        for(unsigned j=0;j<3;j++){
            unsigned idx=(base+m->tri[i+j])*2;
            w->ix[2*w->count+j]=idx;
            w->ix[2*w->count+3+j]=idx+1;
        }
        w->count+=3;
    }
    if(w->begin+w->count!=end)w->collect=false;
}
static int fx_wind_send(FxWind *w,ReDraw *d,float span,const RmHostApi *api,RmSceneSubmitFnV1 submit){
    if(!w->collect||!w->count||w->begin+w->count>d->n||2*w->n>w->count||
       !(span>0.f&&span<=1.f))return 0;
    /* Integrate the low and high halves of the original smoothstep.
       Each half has weight 0.5. The weighted-median depths are taps
       2 and 5 of 0..7. Preserve the exact byte sum, including odd tails. */
    for(unsigned i=0;i<w->n;i++){
        RmSceneVertexV1 *a=w->plane+2*i,*b=a+1;
        *b=*a;
        float z=a->clip[2],dz=fmaxf(0.f,fminf(span*a->clip[3],fminf(z,a->clip[3]-z)));
        a->clip[2]=z+dz*.3125f;b->clip[2]=z+dz*.6875f;
        unsigned alpha=a->rgba&255,rgb=a->rgba&~255u;
        a->rgba=rgb|((alpha+1)/2);b->rgba=rgb|(alpha/2);
    }
    RmSceneIndexedV1 batch={{sizeof batch,RM_SCENE_VERSION_V1,
        RM_SCENE_INDEXED_V1|RM_SCENE_ADDITIVE_V1|RM_SCENE_TEXTURED_V1,2*w->n,w->plane},
        0,2*w->count,w->ix};
    if(submit(api,&batch.batch)){
        w->rejected=true;return -1;
    }
    memmove(d->vertices+w->begin,d->vertices+w->begin+w->count,
            (d->n-w->begin-w->count)*sizeof *d->vertices);
    d->n-=w->count;
    w->accepted=w->count;
    return 1;
}
