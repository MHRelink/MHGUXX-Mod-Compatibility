/* Native scene presentation. No guest addresses survive db_fx_render.
 * All instances, clocks, texture IDs and limits are private to rise-db. */
#include <stdbool.h>
#include "re_efx/scene.h"
#include "re_efx/player_rim.h"
#include "dbfx.h"
enum FxGeom { G_CARD,G_MESH,G_NODE,G_WARP,G_FOLLOW,G_CHAIN,G_STRAIN,G_RIBBON,G_POINTS,G_LENGTH };
struct FxLayer {
    unsigned geom,index,tile,frames,mesh,local,delay,gap,loops,cap,count;
    float rise,hold,fade,rate;
    uint32_t color;
    float power;
    unsigned flags;
    ReVec pos,rot,spin;
    float roll,variation,scale[2];
    ReVec size;
    float at,grow,coef,growXY[2],decayXY[2];
    ReVec velocity,cone;
    float speed[2],drag;
    ReVec box,cloud[8];
    float depth[4];
};
struct FxVertex {ReVec pos;float uv[2];uint8_t alpha,light;};
struct FxMesh {const struct FxVertex *v;const uint16_t *tri;unsigned count,num,id;};
struct FxGroup {unsigned first,n;};
#include "db_effects.h"
#include "fx_pressure.inc"
enum { FX_CENTER_RUNS=8 };
typedef struct {
    int support;
    bool eligible,announced,finishing;
    unsigned n,total,accepted,tail,tail_announced;
    struct {unsigned first,end;} run[FX_CENTER_RUNS];
} FxCenter;
#define DB_LEN(t) (sizeof(t)/sizeof(*(t)))
_Static_assert(sizeof(ReCamera)==60 && sizeof(struct DbFxEvent)==44,"camera and event transfer");
_Static_assert(sizeof(struct DbFxPacket)<4096,"packet must fit a guest read");
enum { FX_HISTORY=96, FX_INSTANCES=40 };
typedef struct {
    float time,angle;
    ReVec root,cog,arm[2],returning[3];
} FxPose;
typedef struct {
    unsigned kind,seed,line;
    float start,duration,angle;
    ReVec p,scale;
    ReVec axis;
    float phase;
} FxInstance;
typedef struct {
    float next,born[2],end[2];
    unsigned seed[2],sequence;
} FxArc;
static struct {
    int state;
    FxArc arcs[2];
    RmSceneSubmitFnV1 submit;
    ReSceneSupport support;
    bool announced,refused,stacked,pair,rim_failed,rim_seen;
    RePlayerRim rim;
    FxWind wind;
    FxCenter center;
    unsigned epoch,serial,mode,tail,samples,seed;
    float clock,onset,enhanced,charged,turn,pitch,wrist_share;
    struct {float started,angle,remaining;} recall[3];
    FxPose pose,past[FX_HISTORY];
    FxInstance pool[FX_INSTANCES];
    ReDraw add,alpha;
    unsigned clipped;
} dbfx;
#ifdef DB_TRACE
#define FX_LOG(...) do {char text_[240];snprintf(text_,sizeof text_,__VA_ARGS__);host->log(host,1,text_);}while(0)
#else
#define FX_LOG(...) ((void)0)
#endif
static void db_fx_shutdown(void){memset(&dbfx,0,sizeof dbfx);}
static bool db_fx_prepare(void){
    if(dbfx.state)return dbfx.state>0;
    dbfx.state=-1;
    RmSceneAtlasFnV1 reg=(RmSceneAtlasFnV1)cb_export(host,"rm_native_scene_atlas_v1");
    dbfx.submit=(RmSceneSubmitFnV1)cb_export(host,"rm_native_scene_submit_v1");
    if(!reg||!dbfx.submit||!host->asset_read||!host->asset_free){
        host->log(host,1,"[db] EFX GU fallback: no textured scene API");return false;
    }
    void *buf=NULL;int size=0;
    int rc=host->asset_read(host,"effects.rgba",&buf,&size);
    const uint8_t *p=buf;
    if(!rc&&p&&size==20+DB_ATLAS_W*DB_ATLAS_H*4&&!memcmp(p,"DBX1",4)&&
       re_u(p+4)==DB_ATLAS_W&&re_u(p+8)==DB_ATLAS_H&&re_u(p+12)==DB_LEN(fx_tiles)&&re_u(p+16)==0x60001){
        RmSceneAtlasV1 atlas={sizeof atlas,RM_SCENE_VERSION_V1,DB_ATLAS_W,DB_ATLAS_H,(uint32_t)size-20,p+20};
        if(!reg(host,&atlas))dbfx.state=1;
    }
    if(buf)host->asset_free(buf);
    host->log(host,dbfx.state>0?1:2,dbfx.state>0?"[db] Sunbreak EFX atlas registered":
              "[db] EFX GU fallback: effects.rgba missing, mismatched or rejected");
    return dbfx.state>0;
}
static ReVec fx_vec(const float *v){return re_vec(v[0],v[1],v[2]);}
static ReVec fx_times(ReVec a,ReVec b){return re_vec(a.x*b.x,a.y*b.y,a.z*b.z);}
static ReVec fx_yaw(ReVec p,float sn,float cs){return re_vec(p.x*cs+p.z*sn,p.y,p.z*cs-p.x*sn);}
static float fx_rand(unsigned seed){
    seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;seed*=0x846ca68bu;seed^=seed>>16;
    return (float)(seed>>8)*(1.f/8388608.f)-1.f;
}
static ReVec fx_noise(unsigned seed){return re_vec(fx_rand(seed),fx_rand(seed+1),fx_rand(seed+2));}
static float fx_sum(float time,float decay){
    if(time<=0)return 0;
    if(fabsf(decay-1.f)<.0001f)return time;
    return (1.f-powf(fmaxf(decay,0),time))/(1.f-decay);
}
static unsigned fx_room(void){
    unsigned n=dbfx.alpha.n+dbfx.add.n;
    return n<RM_SCENE_MAX_VERTICES_V1?RM_SCENE_MAX_VERTICES_V1-n:0;
}
static float fx_near(ReVec pos){
    ReView *v=&dbfx.add.view;
    return re_unit((re_dot(re_mad(pos,v->eye,-1),v->z)-v->near_z-22.f)/122.f);
}
static float fx_depth(const struct FxLayer *l,ReVec pos){
    const float *k=l->depth;
    if(!k[1]&&!k[3])return fx_near(pos);
    const ReView *v=&dbfx.add.view;
    float z=re_dot(re_mad(pos,v->eye,-1.f),v->z);
    float alpha=re_camera_fade(z,k[0],k[1],k[2],k[3]);
#ifdef DB_TRACE
    if((l->index==4&&k[0]==1&&k[3]==30&&dbfx.serial%10==0)||
       (l->index==10&&k[1]==1&&k[3]==30))
        FX_LOG("[db] depth tick=%u layer=%u z=%.1f alpha=%.4f",(unsigned)dbfx.clock,l->index,z,alpha);
#endif
    return alpha;
}
static ReVec fx_pos(const FxPose *p,unsigned idx){
    if(idx>=4)return p->returning[idx-4];
    return !idx?p->cog:idx==3?p->root:p->arm[idx-1];
}
static ReVec fx_previous(float time,unsigned idx){
    const FxPose *prev=&dbfx.pose;
    for(unsigned k=0;k<dbfx.samples;k++){
        unsigned i=(dbfx.tail+FX_HISTORY-1-k)%FX_HISTORY;
        const FxPose *p=dbfx.past+i;
        if(p->time<=time){
            float d=prev->time-p->time;
            return re_mix(fx_pos(p,idx),fx_pos(prev,idx),d>.0001f?re_unit((time-p->time)/d):0);
        }
        prev=p;
    }
    return fx_pos(prev,idx);
}
static void fx_spawn(const struct DbFxEvent *e){
    if(!e->kind||e->kind>=FX_COUNT)return;
    ReVec at=fx_vec(e->origin);
    if(!isfinite(at.x)||!isfinite(at.y)||!isfinite(at.z))return;
    /* One rotating outside mesh per kunai. A new hit on that same
       register refreshes its impact and sparks without restarting the
       rotation. The other pin and every final burst remain independent. */
    if(e->kind==FX_PIERCE||e->kind==FX_DETONATE){
        for(unsigned i=0;i<FX_INSTANCES;i++){
            FxInstance *s=dbfx.pool+i;
            if(s->kind!=FX_PIERCE||s->line!=e->line)continue;
            if(e->kind==FX_DETONATE){s->kind=0;continue;}
            float elapsed=dbfx.clock-s->start;
            if(elapsed>16.f||elapsed<0.f)continue;
            s->phase+=elapsed;
            s->start=dbfx.clock;s->p=at;
            return;
        }
    }
    /* 213 -> 214 restarts the same range. The HIT and HITLOOP groups
       also share the exact outside6 mesh. Keep the existing phase. */
    if(e->kind==FX_DASH||e->kind==FX_DRILL){
        for(unsigned i=0;i<FX_INSTANCES;i++){
            FxInstance *s=dbfx.pool+i;
            bool bore=e->kind==FX_DRILL&&s->kind==FX_HIT;
            if(!bore&&(s->kind!=e->kind||dbfx.clock-s->start>16.f))continue;
            if(bore)s->kind=FX_DRILL;
            s->duration=fmaxf(s->duration,dbfx.clock-s->start+e->span);
            return;
        }
    }
    unsigned slot=0;
    for(unsigned i=0;i<FX_INSTANCES;i++){
        FxInstance *s=dbfx.pool+i;
        if(!s->kind){slot=i;break;}
        if(s->start<dbfx.pool[slot].start)slot=i;
    }
    unsigned k=e->kind;
    float span=e->span?e->span:1;
    if(k==FX_TRAIL)span=20;
    FxInstance *born=dbfx.pool+slot;
    *born=(FxInstance){k,++dbfx.seed,e->line,dbfx.clock-e->lag,span,e->angle,at,fx_vec(e->scale),{0},0};
    if(k==FX_CUT||k==FX_STRIKE){
        /* Keep the arc of the nearer blade as it passed the contact.
           A stationary or missing wrist falls back to a short diagonal. */
        ReVec a=re_mad(at,dbfx.pose.arm[0],-1),b=re_mad(at,dbfx.pose.arm[1],-1);
        unsigned hand=re_dot(a,a)>re_dot(b,b);
        ReVec axis=re_mad(dbfx.pose.arm[hand],fx_previous(dbfx.clock-2.f,hand+1),-1);
        if(re_dot(axis,axis)<1.f||!re_normalize(&axis))
            axis=re_mad(dbfx.add.view.x,dbfx.add.view.y,hand?.48f:-.48f);
        else if(fabsf(re_dot(axis,dbfx.add.view.z))>.89f)
            axis=re_mad(axis,dbfx.add.view.x,hand?.55f:-.55f);
        re_normalize(&axis);born->axis=axis;
    }
}
static void fx_bug_trace(unsigned joint,float history,float width,float fade,const ReTile *tile);
static void fx_polish(const struct DbFxPacket *,const struct FxLayer *,float,float);
#include "fx_center.inc"
#include "fx_coverage.inc"
#include "fx_layers.inc"
#include "fx_strands.inc"

static int fx_submit(ReDraw *d,bool add){
    if(!d->n)return 0;
    RmSceneBatchV1 batch={sizeof batch,RM_SCENE_VERSION_V1,RM_SCENE_TEXTURED_V1|
                          (add?RM_SCENE_ADDITIVE_V1:0),d->n,d->vertices};
    if(!add&&dbfx.center.eligible)return fx_center_submit(&batch);
    float edge=add?re_depth_span(&d->view,dbfx.pose.cog,11.f):0;
    return re_submit_scene(&dbfx.support,host,dbfx.submit,&batch,edge);
}
/* EPV 150:110 uses an untextured PlayerMaterialParts event. The shared
 * renderer resamples validated local geometry and visibility on this
 * frame. Its data is separate from the two wrist cards of EPV 150:120. */
static float fx_rim_blend(float age){
    const float (*curve)[2]=db_rim_curve;
    float t=fmodf(fmaxf(age,0.f),curve[2][0]);
    unsigned i=t<curve[1][0]?0:1;
    float w=(t-curve[i][0])/(curve[i+1][0]-curve[i][0]);
    return curve[i][1]+(curve[i+1][1]-curve[i][1])*w;
}
static void fx_material(uint32_t actor,const struct DbFxPacket *p){
    if(!(p->mode&1)||!actor)return;
    /* Keep the original source reservation for every rim part. Only
       expanded indices need space for the second pressure plane. */
    unsigned used=dbfx.alpha.n+dbfx.add.n+dbfx.wind.accepted+dbfx.center.accepted;
    unsigned expanded=used+dbfx.wind.accepted;
    if(used+3>RM_SCENE_MAX_VERTICES_V1||expanded+3>RM_SCENE_MAX_INDICES_V1)return;
    float blend=fx_rim_blend(p->clock-dbfx.onset);
    RePlayerRim *s=&dbfx.rim;
    int n=re_player_rim(s,host,dbfx.submit,&dbfx.add.view,actor,DB_RIM_PARTS,
                        db_rim_rgb,db_rim_blur,db_rim_intensity,blend,
                        RM_SCENE_MAX_VERTICES_V1-used,RM_SCENE_MAX_INDICES_V1-expanded);
    if(n<0&&!dbfx.rim_failed){
        dbfx.rim_failed=true;
        host->log(host,2,"[db] player rim rejected, preserving primary effects");
    }
    if(n>0&&!dbfx.rim_seen){
        dbfx.rim_seen=true;
        host->log(host,1,s->path==1?"[db] 150:110 per-pixel rim active":"[db] 150:110 vertex rim active");
    }
    FX_LOG("[db] rim tick=%u mid=%u age=%.2f blend=%.5f path=%d mask=%x available=%x n=%d ix=%u used=%u kept=%u/%u",
           (unsigned)p->clock,p->mid,p->clock-dbfx.onset,blend,s->path,s->mask,s->available,n,
           s->expanded,used,s->kept,s->candidates);
}
static unsigned db_fx_render(uint32_t address,uint32_t actor){
    if(!address||dbfx.state<0)return 0;
    struct DbFxPacket p;
    if(transfer(address,&p,sizeof p,0)||p.events>FX_MAX_KEYS||p.lines>=1u<<FX_LINES||!isfinite(p.clock))return 0;
    if(!dbfx.state&&!p.events&&!p.lines&&!(p.mode&11)&&
       !(p.inbound[0]>0||p.inbound[1]>0||p.inbound[2]>0))return 0;
    if(!db_fx_prepare())return 0;
    ReCamera view;
    memcpy(&view,p.cam,sizeof view);
    if(!re_begin(&dbfx.add,&view))return 0;
    /* One camera, two blend modes. Keep the two vertex pools separate. */
    dbfx.alpha.n=0;dbfx.alpha.overflow=dbfx.alpha.compact=false;
    dbfx.alpha.view=dbfx.add.view;
    FxPose pose={p.clock,p.facing,fx_vec(p.root),fx_vec(p.cog),{fx_vec(p.arm[0]),fx_vec(p.arm[1])},{{0}}};
    ReVec jump=re_mad(pose.root,dbfx.pose.root,-1);
    bool reset=p.epoch!=dbfx.epoch||p.clock<dbfx.clock;
    if(reset||re_dot(jump,jump)>900*900){
        /* Drop paths across discontinuities without retriggering the
           same owner's material pulse or wrist emitters. */
        dbfx.epoch=p.epoch;dbfx.samples=dbfx.tail=0;
        if(reset)dbfx.mode=0;
        memset(dbfx.pool,0,sizeof dbfx.pool);
        memset(dbfx.recall,0,sizeof dbfx.recall);
    }
    dbfx.serial=p.serial;dbfx.clock=p.clock;dbfx.clipped=0;
    dbfx.turn=p.turn;dbfx.pitch=re_clip(p.pitch,-1.f,1.f);
    fx_recall_pose(&pose,&p);
    dbfx.pose=pose;
    if(!dbfx.samples||pose.time-dbfx.past[(dbfx.tail+FX_HISTORY-1)%FX_HISTORY].time>=.49f){
        dbfx.past[dbfx.tail]=pose;
        dbfx.tail=(dbfx.tail+1)%FX_HISTORY;
        if(dbfx.samples<FX_HISTORY)dbfx.samples++;
    }
    if((p.mode&1)&&!(dbfx.mode&1))dbfx.onset=p.clock;
    if((p.mode&3)==2&&(dbfx.mode&3)!=2){
        dbfx.enhanced=p.clock;
        memset(dbfx.arcs,0,sizeof dbfx.arcs);
    }
    if((p.mode&3)!=(dbfx.mode&3))
        FX_LOG("[db] kijin tick=%u mid=%u mode=%u epv=%u hands=%u",(unsigned)p.clock,p.mid,p.mode,
               (p.mode&1)?110:(p.mode&2)?120:0,p.hands);
    if((p.mode&8)&&!(dbfx.mode&8))dbfx.charged=p.clock;
    dbfx.mode=p.mode;
    for(unsigned i=0;i<p.events;i++)fx_spawn(p.event+i);
    unsigned pins=(p.lines>>2)&3;
    for(unsigned i=0;i<FX_INSTANCES;i++){
        const FxInstance *s=dbfx.pool+i;
        if((s->kind==FX_PIERCE||s->kind==FX_DETONATE)&&s->line<2)pins|=1u<<s->line;
    }
    dbfx.pair=pins==3;
    dbfx.stacked=pins&&p.mid>=212&&p.mid<=221;
    bool demon_rim=(p.mode&1)&&dbfx.rim.path==1&&dbfx.support.depth>0;
    bool spiral=p.mid==217&&demon_rim;
    /* MOT156 can be a one-frame fall between the finisher and landing.
       It does not emit a new effect. Require actual surviving gray air. */
    bool tail=demon_rim&&((p.mid==219&&p.frame>=30.f)||p.mid==156||p.mid==220);
    fx_center_begin(spiral||tail);
    dbfx.center.finishing=tail;
    /* Until the first alpha submission, retain both choices so that the
       first old-host frame has exactly the same pair as subsequent ones. */
    fx_wind_begin(&dbfx.wind,spiral&&(!dbfx.center.eligible||!dbfx.center.support));
    unsigned mask=fx_draw_lines(&p);
    if(p.inbound[0]>0||p.inbound[1]>0||p.inbound[2]>0)fx_draw_recall(&p);
    if(p.mode&1){
        FxInstance aura={FX_AURA,61,0,dbfx.onset,1.e8f,p.facing,pose.cog,{1,1,1},{0},0};
        fx_group(&aura,&p);
    }else if(p.mode&2){
        fx_arch(&p);
    }
    if((p.mode&24)==24)fx_draw_buff(&p);
    /* Foreground hand effects and contacts first. All meshes are atomic,
       so an exhausted scene budget cannot cut a strip in the middle. */
    for(unsigned pass=0;pass<2;pass++)for(unsigned i=0;i<FX_INSTANCES;i++){
        FxInstance *s=dbfx.pool+i;
        if(!s->kind)continue;
        if((s->kind>=FX_KICK&&s->kind<=FX_TOUCH)!=(pass==1))continue;
        if(!fx_group(s,&p))s->kind=0;
    }
    if(tail&&!dbfx.center.tail)dbfx.center.eligible=false;
    int a=fx_submit(&dbfx.alpha,false);
    if(!a&&dbfx.alpha.n&&dbfx.center.eligible&&dbfx.center.support>0){
        fx_center_wind(re_depth_span(&dbfx.add.view,dbfx.pose.cog,11.f));
    }else if(!a&&dbfx.alpha.n&&dbfx.wind.collect&&dbfx.wind.count){
        float span=re_depth_span(&dbfx.add.view,dbfx.pose.cog,11.f);
        int split=fx_wind_send(&dbfx.wind,&dbfx.add,span,host,dbfx.submit);
        if(split<0)host->log(host,2,"[db] spiral wind fallback, original batch retained");
        else if(split&&!dbfx.wind.announced){
            dbfx.wind.announced=true;
            host->log(host,1,"[db] spiral wind 217 mixed depth pair active");
        }
    }
    int b=fx_submit(&dbfx.add,true);
    if(!a&&!b)fx_material(actor,&p);
    if((a||b)&&!dbfx.refused){
        dbfx.refused=true;
        host->log(host,2,"[db] scene batch rejected, retaining private GU fallback");
    }
    if(!dbfx.announced&&!b&&dbfx.add.n){
        dbfx.announced=true;
        char msg[125];
        snprintf(msg,sizeof msg,"[db] EFX scene active, depth=%d edge=%d",dbfx.support.depth,dbfx.support.edge);
        host->log(host,1,msg);
    }
    if(p.events||dbfx.clipped||a||b||(p.mid&&p.serial%9==0))
        FX_LOG("[db] scene tick=%u mid=%u f=%u mode=%u lines=%x events=%u add=%u alpha=%u skip=%u rc=%d/%d",
               (unsigned)p.clock,p.mid,(unsigned)p.frame,p.mode,mask,p.events,dbfx.add.n,dbfx.alpha.n,dbfx.clipped,a,b);
    return b||!dbfx.add.n?0:mask;
}
