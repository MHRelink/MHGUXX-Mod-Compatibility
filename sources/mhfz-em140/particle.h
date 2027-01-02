// Packed data from effects.py. Only the atlas and two ordinary textured
// batches cross the WASM scene interface. All offsets use element counts.
#define LENGTH(a) (sizeof(a)/sizeof((a)[0]))
typedef struct { unsigned first,n; } Range;
typedef struct {
    unsigned first_vertex,vertices;
    Range lod[7];
    float centre[3],radius,tile[2],scale,origin[2],low[2],high[2];
} Mesh;
typedef struct {
    unsigned delay,life,key,drift,copies,flags,blend,uniform,group,priority;
    float spread[3][3];
} Layer;
typedef struct { unsigned delay,until,period,route;float offset[3]; } Child;
typedef struct { unsigned first,n,child,children,life; } Route;
typedef struct { unsigned move,frame,joint,route,flags,duration;float offset[3]; } Effect;
typedef struct { unsigned frame,joint;float speed,targets[6][2]; } Volley;
typedef struct { unsigned move,frame,cue; } Cue;
typedef struct { unsigned move,from,to; int degrees; } Turn;
typedef struct {
    unsigned zen,move,frame,shell,joint; int angle; unsigned row,life,delay;
    float radius,offset[3],start[3],end[3],velocity[3];unsigned route;
} Shot;
#include "events.h"
typedef struct { float p[3],angle[3],scale[3],depth,uv[2];uint8_t rgba[4];uint16_t model,pad; } Key;
typedef struct { float v[3][3]; } Drift;
typedef struct { float p[3],uv[2];uint8_t rgba[4]; } Vertex;
typedef struct {
    Key key[KEYS];
    Drift drift[DRIFTS];
    Vertex vertex[VERTS];
    uint16_t index[INDICES];
    uint16_t pad; // reserve room to detect a length mismatch on read
} Bank;
static Bank bank;
#define ATLAS_BYTES (4*ATLAS_SIDE*ATLAS_SIDE)
_Static_assert(sizeof(Key)==56 && sizeof(Drift)==36 && sizeof(Vertex)==24,"particle layout");
_Static_assert(LODS==LENGTH(mesh[0].lod) && (SAMPLE_COUNT+1)*2>=ATLAS_BYTES,"particle storage");
#ifndef FX_FILE
#define FX_FILE "silver"
#define FX_OWNER "em140"
#define FX_HALF 0
#endif
static int textured;
static int load_particles(void) {
    if (rm_asset_read(RM_STR(FX_FILE ".bin"),&bank,sizeof bank)!=(int)offsetof(Bank,pad)) return 0;
#ifndef FZ_UNIFIED
    if (rm_asset_read(RM_STR(FX_FILE ".rgba"),samples,sizeof samples)!=ATLAS_BYTES) return 0;
#else
    _Static_assert(ATLAS_SIDE==FZ_SIDE, "Combined atlas tile size");
    _Static_assert(SAMPLE_COUNT<=FZ_MAX_SAMPLES, "PCM page exceeds shared buffer");
#endif
    for(unsigned i=0;i<LENGTH(mesh);i++) {
        const Mesh *m=&mesh[i];
        if(m->first_vertex>VERTS || m->vertices>VERTS-m->first_vertex)return 0;
        for(unsigned k=0;k<LODS;k++) {
            Range r=m->lod[k];
            if(r.first>INDICES || r.n>INDICES-r.first || r.n%3)return 0;
            if(k && r.first==m->lod[k-1].first && r.n==m->lod[k-1].n)continue;
            for(unsigned j=0;j<r.n;j++)if(bank.index[r.first+j]>=m->vertices)return 0;
        }
    }
    for (unsigned i=0;i<KEYS;i++) if (bank.key[i].model>=LENGTH(mesh)) return 0;
    return 1;
}

static int upload_atlas(void) {
#ifdef FZ_UNIFIED
    return fz_atlas_ready();
#else
    return !rm_scene_atlas_v1(ATLAS_SIDE,ATLAS_SIDE,samples,ATLAS_BYTES);
#endif
}

static inline float atlas_v(float v) {
#ifdef FZ_UNIFIED
    return (v+FX_HALF)*.5f;
#else
    return v;
#endif
}

// Keep the original rounded sine for attack shapes and projectile directions.
static float sin_d(float angle) {
    int a=(int)(angle+(angle>=0?.5f:-.5f));a=(a%360+360)%360;
    int i=a%180;return (a<180?1:-1)*sine[i>90?180-i:i];
}
static void rotate(float dst[3],const float v[3],float s,float c) {
    dst[0]=v[0]*c+v[2]*s;dst[1]=v[1];dst[2]=v[2]*c-v[0]*s;
}
static void anchor(float p[3],const RmMonsterFrameV1 *f,unsigned joint,const float v[3]) {
    const float (*m)[3]=rm_monster_pose_joint(&pose,joint);
    if (!m) {
        rotate(p,v,sin_d(f->yaw),sin_d(f->yaw+90));
        for (int i=0;i<3;i++) p[i]+=f->position[i];
    } else for (int i=0;i<3;i++) p[i]=m[3][i]+m[0][i]*v[0]+m[1][i]*v[1]+m[2][i]*v[2];
}

static float lerp(float a,float b,float f) {return a+(b-a)*f;}
static float clamp(float v,float lo,float hi) {return v<lo?lo:v>hi?hi:v;}
static float smooth_sin(float angle) {
    float n=__builtin_floorf(angle);
    return lerp(sin_d(n),sin_d(n+1),angle-n);
}
static void cross(float d[3],const float a[3],const float b[3]) {
    for(int i=0;i<3;i++) d[i]=a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3];
}
static float dot(const float a[3],const float b[3]) {return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
static int normalize(float a[3]) {
    float d=__builtin_sqrtf(dot(a,a));if (!(d>0.0001f))return 0;
    for(int i=0;i<3;i++)a[i]/=d;
    return 1;
}
typedef struct {float axis[3][3];} Basis;
static Basis heading(float yaw) {
    float s=smooth_sin(yaw),c=smooth_sin(yaw+90);
    return (Basis){{{c,0,-s},{0,1,0},{s,0,c}}};
}
static void transform(float out[3],const Basis *basis,const float v[3]) {
    const float (*a)[3]=basis->axis;
    for(int j=0;j<3;j++)out[j]=v[0]*a[0][j]+v[1]*a[1][j]+v[2]*a[2][j];
}
static void spin(Basis *b,int i,int j,float radians) {
    if(radians==0)return;
    float a=radians*57.29577951f,s=smooth_sin(a),c=smooth_sin(a+90);
    for(int k=0;k<3;k++){
        float x=b->axis[i][k],y=b->axis[j][k];
        b->axis[i][k]=x*c+y*s;b->axis[j][k]=y*c-x*s;
    }
}
typedef struct {
    const float *eye;
    float forward[3],right[3],up[3],fx,fy,sideX,sideY,near,far,zScale;
    Basis facing,upright;
} Camera;
static Camera cam;
static int camera(const RmMonsterPoseV1 *p) {
    if (!(p->flags&RM_POSE_CAMERA_V1)||!(p->aspect>.1f&&p->fov>1&&p->fov<179&&p->far_z>p->near_z))return 0;
    cam.eye=p->eye;
    for(int i=0;i<3;i++)cam.forward[i]=p->target[i]-p->eye[i];
    cross(cam.right,cam.forward,p->up);
    if (!normalize(cam.forward)||!normalize(cam.right))return 0;
    cross(cam.up,cam.right,cam.forward);
    cam.fy=smooth_sin(90-p->fov*.5f)/smooth_sin(p->fov*.5f);cam.fx=cam.fy/p->aspect;
    cam.sideX=__builtin_sqrtf(1+cam.fx*cam.fx);cam.sideY=__builtin_sqrtf(1+cam.fy*cam.fy);
    cam.near=p->near_z;cam.far=p->far_z;cam.zScale=cam.far/(cam.far-cam.near);
    for(int j=0;j<3;j++){
        cam.facing.axis[0][j]=cam.right[j];cam.facing.axis[1][j]=cam.up[j];
        cam.facing.axis[2][j]=-cam.forward[j];
    }
    cam.upright=cam.facing;
    cam.upright.axis[0][1]=0;
    if(normalize(cam.upright.axis[0])){
        cam.upright.axis[1][0]=cam.upright.axis[1][2]=0;cam.upright.axis[1][1]=1;
        cross(cam.upright.axis[2],cam.upright.axis[0],cam.upright.axis[1]);
    }else cam.upright=cam.facing;
    return 1;
}
static void project(float q[3],const float p[3]) {
    q[0]=dot(p,cam.right)*cam.fx;q[1]=dot(p,cam.up)*cam.fy;q[2]=dot(p,cam.forward);
}
static int outside(const float q[3],float r) {
    return q[2]+r<cam.near || q[2]-r>cam.far ||
           __builtin_fabsf(q[0])>q[2]+r*cam.sideX || __builtin_fabsf(q[1])>q[2]+r*cam.sideY;
}

// Random variation is a pure function of spawn, emitter and copy. This
// cannot affect the AI ticket or jump when another particle leaves view.
static unsigned mix(unsigned v) {
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
static float variation(unsigned seed) {return (mix(seed)>>8)*(1.f/8388608.f)-1.f;}

enum { FX_CLASSES=4, FX_BUCKETS=64 };
typedef struct {
    const Mesh *mesh;
    float column[4][3],uv[2],color[4];
    unsigned priority,add,next,rank;
} Draw;
static Draw jobs[1024];
static unsigned used,heads[FX_BUCKETS],cost[FX_CLASSES][LODS],alpha,additive;
static RmSceneVertexV1 buffer[RM_SCENE_MAX_VERTICES_V1];
static float pressure[FX_CLASSES][LODS];

static void begin_draw(void) {
    used=alpha=additive=0;
    memset(heads,0,sizeof heads);memset(cost,0,sizeof cost);
}
static float component(float a,float b,float f,const Layer *l,unsigned index,int axis,int j,float rnd) {
    float value=lerp(a,b,f);
    float spread=l->spread[axis][j];
    if(l->drift){
        const Drift *d=&bank.drift[l->drift-1+index];
        spread+=lerp(d[0].v[axis][j],d[1].v[axis][j],f);
    }else if(axis==2)spread*=value;
    return value+spread*rnd;
}

static void enqueue_scaled(unsigned route,float age,const float from[3],const Basis *origin,
                           unsigned seed,float fade,const float *stretch) {
    const Route *r=&routes[route];
    for(unsigned i=r->first;i<r->first+r->n;i++){
        const Layer *l=&layers[i];
        float t=age-l->delay;
        if(t<0||t>=l->life)continue;
        unsigned index=(unsigned)t/2;
        float f=t*.5f-index;
        const Key *k=&bank.key[l->key+index];
        const Mesh *m=&mesh[k->model];
        float coverage=lerp(k[0].rgba[3],k[1].rgba[3],f)*fade;
        if(coverage<1)continue;
        for(unsigned n=0;n<l->copies;n++){
            unsigned id=mix(seed^l->group^(n*0x9e3779b9u));
            float offset[3],angles[3],scale[3],d[3],maxScale=0;
            for(int j=0;j<3;j++){
                offset[j]=component(k[0].p[j],k[1].p[j],f,l,index,0,j,variation(id+j));
                angles[j]=component(k[0].angle[j],k[1].angle[j],f,l,index,1,j,variation(id+3+j));
                float s=component(k[0].scale[j],k[1].scale[j],f,l,index,2,j,variation(id+6+(l->uniform?0:j)));
                scale[j]=l->drift&&s<0?0:s;
                if(stretch) {
                    offset[j]*=stretch[j];
                    scale[j]*=stretch[j];
                }
                if(__builtin_fabsf(scale[j])>maxScale)maxScale=__builtin_fabsf(scale[j]);
            }
            if(maxScale<.0001f)continue;
            transform(d,origin,offset);
            for(int j=0;j<3;j++)d[j]+=from[j]-cam.eye[j];
            float q[3];project(q,d);
            q[2]-=lerp(k[0].depth,k[1].depth,f);
            Basis b=l->flags&1?cam.facing:l->flags&2?cam.upright:*origin;
            spin(&b,0,1,angles[2]);spin(&b,2,0,angles[1]);spin(&b,1,2,angles[0]);
            if(used>=LENGTH(jobs))return;
            Draw *job=&jobs[used];
            float centre[3]={q[0],q[1],q[2]};
            for(int j=0;j<3;j++){
                project(job->column[j],b.axis[j]);
                for(int h=0;h<3;h++){
                    job->column[j][h]*=scale[j];
                    centre[h]+=job->column[j][h]*m->centre[j];
                }
            }
            if(outside(centre,maxScale*m->radius))continue;
            // The GU pass is unlit and two-sided, without particle depth
            // writes. Leave headroom for both highlight faces and bloom.
            float gain=(l->blend==1?.18f:.57f)/255;
            float opacity=coverage;  // No cumulative fade across copies.
            float extent=maxScale*m->radius;
            float distance=clamp(centre[2]/(2*extent+1),0,1);
#if FX_HALF == 1
            // Bursts contain up to 30 overlapping two-sided flashes. GU
            // adds these after the solids, then blooms the result again.
            if(l->blend==1) {
                gain*=(.09f+.22f*distance)/__builtin_sqrtf((float)l->copies);
                // The three large swirling vapor meshes overlap up to
                // 30 times on a single impact. Preserve their original
                // fade curves without washing out the underlying slabs.
                if(ice_haze[k->model])opacity*=.16f;
            }
            else if(extent>300)opacity*=.18f+.82f*distance;
#else
            // Let a nearby pool surround the player without an opaque
            // sheet of silver across the camera when it crosses the rim.
            if(extent>500 && distance<.6f)opacity*=.22f+1.3f*distance;
#endif
            for(int j=0;j<3;j++){
                job->column[3][j]=q[j];
                job->color[j]=lerp(k[0].rgba[j],k[1].rgba[j],f)*gain;
            }
            for(int j=0;j<2;j++){
                float phase=m->origin[j]+lerp(k[0].uv[j],k[1].uv[j],f);
                job->uv[j]=m->tile[j]+(phase-__builtin_floorf(phase))*m->scale;
            }
            job->color[3]=opacity*(1.f/255);
            job->add=l->blend==1;job->mesh=m;job->priority=l->priority;
            // Thin dense secondary sprays by copy number, independently of
            // camera depth. Always give the first copy of each layer a turn.
            job->rank=n?1+((n-1)*15/l->copies):0;
#if FX_HALF == 1
            // When copies compete, retire smaller distant ones first.
            // Copy zero stays eligible even at the far end of a wall.
            if(n && centre[2]>12*extent && job->rank<15)job->rank++;
#endif
            unsigned bin=(unsigned)clamp(centre[2]/100,0,FX_BUCKETS-1);
            job->next=heads[bin];heads[bin]=++used;
            for(unsigned a=0;a<LODS;a++)cost[l->priority][a]+=m->lod[a].n;
        }
    }
}

static void enqueue(unsigned route,float age,const float from[3],const Basis *origin,unsigned seed,float fade) {
    enqueue_scaled(route,age,from,origin,seed,fade,NULL);
}

// A soft warning is still needed where the attack has no source visual.
// It uses the same atlas/pass as the effects and shares their vertex limit.
static void warning(const float at[3],float size,float strength) {
    static const int8_t uv[6][2]={{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}};
    float d[3],q[3];
    if(strength<1||additive>=540)return;
    for(int j=0;j<3;j++)d[j]=at[j]-cam.eye[j];
    project(q,d);if(q[2]<cam.near||outside(q,size))return;
    additive+=6;
    RmSceneVertexV1 *list=buffer+LENGTH(buffer)-additive;
    for(int i=0;i<6;i++){
        RmSceneVertexV1 *v=&list[i];v->rgba=0x98d8ff00u|(unsigned)strength;
        v->clip[0]=q[0]+size*uv[i][0]*cam.fx;v->clip[1]=q[1]+size*uv[i][1]*cam.fy;
        v->clip[2]=(q[2]-cam.near)*cam.zScale;v->clip[3]=q[2];
        v->uv[0]=(64+63*uv[i][0])/1024.f;v->uv[1]=atlas_v((960-63*uv[i][1])/1024.f);
    }
}

static void triangles(const Draw *job,Range range) {
    RmSceneVertexV1 *out;
    if(job->add){
        additive+=range.n;out=buffer+LENGTH(buffer)-additive;
    }else{
        out=buffer+alpha;alpha+=range.n;
    }
    const float (*c)[3]=job->column;
    const Mesh *m=job->mesh;
    for(unsigned i=0;i<range.n;i++){
        const Vertex *v=&bank.vertex[m->first_vertex+bank.index[range.first+i]];
        const float *p=v->p;
        // Keep homogeneous coordinates through clipping. Dropping a whole
        // face when one corner crossed the near plane made close shots pop.
        float w=c[3][2]+c[0][2]*p[0]+c[1][2]*p[1]+c[2][2]*p[2];
        out->clip[3]=w;out->clip[2]=(w-cam.near)*cam.zScale;
        for(int h=0;h<2;h++){
            out->clip[h]=c[3][h]+c[0][h]*p[0]+c[1][h]*p[1]+c[2][h]*p[2];
            out->uv[h]=clamp(job->uv[h]+v->uv[h],m->low[h],m->high[h]);
        }
        out->uv[1]=atlas_v(out->uv[1]);
        unsigned color=0;
        for(int j=0;j<4;j++)color=(color<<8)|(unsigned)(v->rgba[j]*job->color[j]+.5f);
        out->rgba=color;
        out++;
    }
}

static int send_batch(unsigned blend,const RmSceneVertexV1 *list,unsigned n) {
    static unsigned depth=RM_SCENE_CENTER_DEPTH_V1;
    if(!n)return 0;
    unsigned flags=RM_SCENE_TEXTURED_V1|blend;
    int rc=rm_scene_submit_v1(flags|depth,list,n,0);
    if(rc && depth){
        rc=rm_scene_submit_v1(flags,list,n,0);
        if(!rc)depth=0;
    }
    return rc;
}
// Even the coarsest LOD can overflow when three walls part at once.
// Cull whole copies before choosing LOD. Keep the draw order bucketed by
// depth and reserve room for at least eight faces on the main solids.
static void trim_spray(unsigned space) {
    const unsigned last=LODS-1;
    unsigned total=0;
    for(unsigned p=1;p<FX_CLASSES;p++)total+=cost[p][last];
    // The rising faces can use 64 triangles each, leaving at least half
    // the budget to their ground marks, fragments and surrounding spray.
    unsigned solid=cost[0][FX_HALF?3:last-1];
    if(solid>space/2)solid=space/2;
    if(solid<cost[0][last])solid=cost[0][last];
    if(solid+total<=space)return;
    unsigned free=space;
    for(unsigned p=0;p<FX_CLASSES;p++) {
        unsigned keep=p?cost[p][last]:solid;
        if(keep<=free){free-=keep;continue;}
        unsigned by_rank[16]={0};
        for(unsigned j=0;j<used;j++)if(jobs[j].priority==p)
            by_rank[jobs[j].rank]+=jobs[j].mesh->lod[last].n;
        unsigned cut=0;
        while(cut<16 && by_rank[cut]<=free)free-=by_rank[cut++];
        for(unsigned j=0;j<used;j++) {
            Draw *job=&jobs[j];
            if(job->priority!=p || job->rank<cut)continue;
            const Mesh *m=job->mesh;
            if(job->rank==cut && m->lod[last].n<=free) {
                free-=m->lod[last].n;
                continue;
            }
            for(unsigned a=0;a<LODS;a++)cost[p][a]-=m->lod[a].n;
            job->mesh=NULL;
        }
    }
}
static void submit(float elapsed) {
    static int accepted,failed;
    // Choose one resolution for all visible instances of each class.
    // Reserve a full coarse mesh for smaller secondary effects before
    // spending spare vertices on the surfaces and their highlights.
    unsigned left=LENGTH(buffer)-additive,level[FX_CLASSES],budget[FX_CLASSES];
    // Use the four-triangle fallback only if even the eight-triangle
    // meshes would overflow. Leave the usual detail balance intact.
    trim_spray(left);
    unsigned coarse=LODS-2,total=0;
    for(unsigned p=0;p<FX_CLASSES;p++)total+=cost[p][coarse];
    if(total>left)coarse++;
    for(unsigned p=0;p<FX_CLASSES;p++){
        unsigned reserve=0;
        for(unsigned q=p+1;q<FX_CLASSES;q++)reserve+=cost[q][coarse];
        unsigned available=left-(reserve>left?left:reserve);
        if(available<cost[p][coarse])available=cost[p][coarse];
        // Sprays last 22 samples and overlap for two samples every ten.
        // Downgrade immediately, but only promote after one full interval
        // with room to spare. A paused or repeated frame cannot advance it.
        unsigned k=LODS-1;
        for(unsigned a=0;a<LODS-1;a++){
            float held=pressure[p][a];
            if(!cost[p][a])held=0;
            else if(cost[p][a]>available)held=10;
            else if(held>0)held-=elapsed;
            pressure[p][a]=held;
            if(k==LODS-1 && held<=0 && cost[p][a]<=available)k=a;
        }
        level[p]=k;
        budget[p]=cost[p][k]<left?cost[p][k]:left;
        left-=budget[p];
    }
    for(int b=FX_BUCKETS-1;b>=0;b--){
        for(unsigned i=heads[b];i;i=jobs[i-1].next){
            const Draw *job=&jobs[i-1];
            if(!job->mesh)continue;
            unsigned p=job->priority;
            Range range=job->mesh->lod[level[p]];
            if(range.n>budget[p]){
                static int exhausted;
                if(!exhausted){exhausted=1;rm_log(1,RM_STR(FX_OWNER ": particle budget exhausted"));}
                continue;
            }
            budget[p]-=range.n;
            triangles(job,range);
        }
    }
    if(!alpha&&!additive)return;
    int rc=send_batch(0,buffer,alpha);
    rc|=send_batch(RM_SCENE_ADDITIVE_V1,buffer+LENGTH(buffer)-additive,additive);
    if(rc && !failed){failed=1;rm_log(1,RM_STR(FX_OWNER ": scene rejected"));}
    if(!rc && !accepted){accepted=1;rm_log(0,RM_STR(FX_OWNER ": textured scene accepted"));}
}
