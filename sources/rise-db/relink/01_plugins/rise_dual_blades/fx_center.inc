/* Optional flag, same ABI and layouts as the original scene API. */
#ifndef RM_SCENE_CENTER_DEPTH_V1
#define RM_SCENE_CENTER_DEPTH_V1 128u
#endif
static void fx_center_begin(bool active){
    FxCenter *c=&dbfx.center;
    c->eligible=active&&c->support>=0&&dbfx.support.edge>0;
    c->n=c->total=c->accepted=c->tail=0;
    c->finishing=false;
}
/* A single ordinary alpha batch (including the Demon base and dust)
   would route all additive fades through the eight-instance path.
   Use real work to negotiate; only a successful plain retry is evidence
   that the extension is unavailable. Never submit an accepted batch twice. */
static int fx_center_submit(RmSceneBatchV1 *b){
    FxCenter *c=&dbfx.center;
    b->flags|=RM_SCENE_CENTER_DEPTH_V1;
    int result=dbfx.submit(host,b);
    b->flags&=~RM_SCENE_CENTER_DEPTH_V1;
    if(!result){c->support=1;return 0;}
    result=dbfx.submit(host,b);
    if(!result){
        c->support=-1;
        host->log(host,1,"[db] spiral center unavailable, keeping legacy wind");
    }
    return result;
}
/* Store ranges only. The two separate paths use the original triangles;
   there is no new vertex budget and no work for other motions. */
static void fx_wind_range(const FxInstance *s,const struct FxMesh *m,
                          const RmSceneVertexV1 *q,const uint8_t *out,unsigned first,unsigned end){
    FxCenter *c=&dbfx.center;
    if(s->kind==FX_DASH&&dbfx.wind.collect)fx_wind_mesh(&dbfx.wind,m,q,out,first,end);
    if(!c->eligible||first>=end)return;
    if(c->finishing){
        if(m->id!=1105&&m->id!=1111)return;
        if(s->kind==FX_FINISH)c->tail|=1;
        else if(s->kind==FX_LAND)c->tail|=2;
        else if(s->kind!=FX_DRILL&&s->kind!=FX_HIT)return;
        /* The last drill fold may overlap FINISH until 219 F35.
           It cannot by itself turn on the special submission. */
    }else if(!((s->kind==FX_DASH&&(m->id==1105||m->id==1205))||
               ((s->kind==FX_START||s->kind==FX_HIT)&&m->id==1111)))return;
    if(c->n&&c->run[c->n-1].end==first)c->run[c->n-1].end=end;
    else{
        if(c->n>=FX_CENTER_RUNS){c->eligible=false;return;}
        c->run[c->n].first=first;c->run[c->n++].end=end;
    }
    c->total+=end-first;
}
static void fx_center_wind(float span){
    FxCenter *c=&dbfx.center;
    ReDraw *d=&dbfx.add;
    if(!c->eligible||!c->total||c->total>d->n||c->run[c->n-1].end>d->n||
       !(span>0.f&&span<=1.f))return;
    /* The host has already copied the accepted alpha batch. Its storage
       is scratch space if contacts separate the neutral pressure meshes. */
    RmSceneVertexV1 *v=d->vertices+c->run[0].first;
    if(c->n>1){
        v=dbfx.alpha.vertices;
        unsigned offset=0;
        for(unsigned i=0;i<c->n;i++){
            unsigned at=c->run[i].first,count=c->run[i].end-at;
            memcpy(v+offset,d->vertices+at,count*sizeof *v);
            offset+=count;
        }
    }
    RmSceneDepthFadeV1 batch={{sizeof batch,RM_SCENE_VERSION_V1,
        RM_SCENE_TEXTURED_V1|RM_SCENE_ADDITIVE_V1|RM_SCENE_DEPTH_FADE_V1,c->total,v},span};
    if(fx_center_submit(&batch.batch))return; /* Both failed; keep in primary batch. */
    unsigned src=c->run[0].first,dst=src;
    for(unsigned i=0;i<c->n;i++){
        src=c->run[i].end;
        unsigned stop=i+1<c->n?c->run[i+1].first:d->n;
        if(stop>src){
            memmove(d->vertices+dst,d->vertices+src,(stop-src)*sizeof *v);
            dst+=stop-src;
        }
    }
    c->accepted=c->total;d->n=dst;
    if(c->finishing){
        unsigned first=c->tail&~c->tail_announced;
        if(c->support>0&&first){
            if(first&1)host->log(host,1,"[db] spiral FINISH center depth accepted");
            if(first&2)host->log(host,1,"[db] spiral LAND center depth accepted");
            c->tail_announced|=first;
        }
    }else if(!c->announced&&c->support>0){
        c->announced=true;
        host->log(host,1,"[db] spiral 217 center depth accepted: alpha + wind");
    }
}
