/* Local W12 scene only. Relink copies submitted vertices, without writing
 * the depth buffer. Sort the insect back to front for self-occlusion. */
#include "re_efx/scene.h"
#include "insect_frame.h"
#include <stddef.h>
#include "bug_data.h"
static struct {
    RmSceneSubmitFnV1 submit;
    RmSceneAtlasFnV1 upload;
    bool loaded;
    ReDraw draw;
    RmSceneVertexV1 vertex[890];
    int bins[256],link[958];
    ReVec history[16];
    unsigned count,serial;
    float last,born[16];
    bool returning;
} bug;
static void bug_open(const RmHostApi *api){
    memset(&bug,0,sizeof bug);
    bug.submit=(RmSceneSubmitFnV1)sa_optional(api,"rm_native_scene_submit_v1");
    bug.upload=(RmSceneAtlasFnV1)sa_optional(api,"rm_native_scene_atlas_v1");
    image[ENTRY_insect]=!!(bug.submit&&bug.upload);
    if(!image[ENTRY_insect])api->log(api,1,"[hh] wirebug GU cards");
}
static void bug_fallback(const RmHostApi *api){
    if(api->guest_write_u32(api,base_arm+ENTRY_insect,0))return;
    bug.submit=NULL;
    api->log(api,2,"[hh] wirebug scene rejected, switching to GU cards");
}
// Project the visual endpoint into the camera frustum, with room for
// the beating wings. Keep the physical anchor and camera untouched.
static ReVec bug_fit(const struct BugFrame *f,ReVec center){
    const ReView *v=&bug.draw.view;
    ReVec delta=re_mad(center,v->eye,-1);
    float z=re_dot(delta,v->z);
    float radius=(f->kind==2?111.f:149.f)*.41f*(1-.8f*f->release);
    float depth=fmaxf(z,fmaxf(v->near_z+radius+1,2.55f*radius*fmaxf(v->sx,v->sy)));
    center=re_mad(center,v->z,depth-z);
    for(int i=0;i<2;i++){
        float slope=(i?.86f:.96f)/(i?v->sy:v->sx);
        ReVec axis=i?v->y:v->x;
        float limit=fmaxf(0,depth*slope-radius*sqrtf(1+slope*slope));
        float offset=re_dot(delta,axis);
        float excess=fabsf(offset)-limit;
        float soft=fminf(radius*.5f,limit);
        if(excess> -soft){
            float correction=excess>=soft?excess:(excess+soft)*(excess+soft)/(4*soft);
            center=re_mad(center,axis,-copysignf(correction,offset));
        }
    }
    return center;
}
static void bug_mesh(const struct BugFrame *f,ReVec center){
    ReDraw *d=&bug.draw;
    const ReTile whole={.w=1,.h=1};
    float phase=fmodf(f->age,80.f);
    unsigned k=(unsigned)phase;
    float q[4],norm=0;
    for(unsigned i=0;i<4;i++){
        q[i]=re_lerp(bug_q[k][i],bug_q[k+1][i],phase-k);
        norm+=q[i]*q[i];
    }
    ReVec axis=re_vec(q[0],q[1],q[2]);
    float scale=(f->kind==2?111.f:149.f)*(1-.8f*f->release);
    float depth=re_dot(re_mad(center,d->view.eye,-1),d->view.z);
    float a=f->age*.3926990817f;
    float fore=.56f*sinf(a),rear=.44f*sinf(a-.79f);
    // The membranes have coincident front/back surfaces. Use lower alpha
    // per surface and a brighter distal tint to preserve the wing outlines.
    float cf=cosf(fore),sf=sinf(fore),cr=cosf(rear),sr=sinf(rear);
    float rim[4];
    for(int i=0;i<4;i++){
        ReVec n=re_vec((i&1?1:-1)*(i>=2?sr:sf),0,i>=2?cr:cf);
        ReVec r=re_cross(axis,n);
        n=re_mad(n,re_mad(re_cross(axis,r),r,q[3]),2.f/norm);
        n=re_vec(-f->cs*n.x-f->sn*n.z,n.y,f->sn*n.x-f->cs*n.z);
        float grazing=1-re_unit(fabsf(re_dot(n,d->view.z)));
        rim[i]=grazing*grazing;
    }
    float lo=depth-scale*.42f;
    for(unsigned i=0;i<890;i++){
        const float *v=bug_pos[i];
        ReVec p=re_vec(v[0],v[1],v[2]);
        if(i>=594){
            float span=fmaxf(fabsf(p.x)-.038f,0.f);
            p.x+=copysignf(span,p.x)*((i<742?cf:cr)-1.f);
            p.z+=span*(i<742?sf:sr);
        }
        ReVec r=re_cross(axis,p);
        p=re_mad(p,re_mad(re_cross(axis,r),r,q[3]),2.f/norm);
        ReVec world=re_vec(-f->cs*p.x-f->sn*p.z,p.y,f->sn*p.x-f->cs*p.z);
        uint32_t tint=0x3a4942ffu;
        if(i>=594){
            float edge=re_unit((fabsf(v[0])-.045f)*4.6f);
            float beat=i<742?sf:sr;
            ReVec color=re_mix(re_vec(.14f,.28f,.26f),re_vec(.46f,.47f,.40f),edge);
            float sheen=rim[2*(i>=742)+(v[0]>0)];
            color=re_mix(color,re_vec(.42f,.57f,.63f),sheen*(.19f+.31f*edge));
            tint=re_color(color,(i<742?.34f:.29f)+.13f*edge+.05f*beat+.13f*sheen);
        }
        tint=(tint&~255u)|(unsigned)((tint&255)*(1.f-f->release));
        bug.vertex[i]=re_vertex(&d->view,re_mad(center,world,scale),&whole,v[3],v[4],tint);
    }
    memset(bug.bins,-1,sizeof bug.bins);
    for(int i=0;i<958;i++){
        const unsigned short *t=bug_tri[i];
        float z=0;
        for(int j=0;j<3;j++)z+=bug.vertex[t[j]].clip[3];
        unsigned bin=(unsigned)(255*re_unit((z/3.f-lo)/(scale*.84f)));
        bug.link[i]=bug.bins[bin];bug.bins[bin]=i;
    }
    for(int bin=255;bin>=0;bin--)
        for(int i=bug.bins[bin];i>=0;i=bug.link[i])
            for(int j=0;j<3;j++)d->vertices[d->n++]=bug.vertex[bug_tri[i][j]];
}
static void bug_dust(const struct BugFrame *f,ReVec center){
    if(bug.serial!=f->sequence||f->age<bug.last||f->age-bug.last>6)bug.count=0;
    // A camera cut on release must not drag the old endpoint across the HUD.
    if(f->release>0&&!bug.returning)bug.count=0;
    bug.returning=f->release>0;
    if(!bug.count||f->age>bug.last){
        if(bug.count<16)++bug.count;
        memmove(bug.history+1,bug.history,(bug.count-1)*sizeof(ReVec));
        memmove(bug.born+1,bug.born,(bug.count-1)*sizeof(float));
        bug.born[0]=f->age;
        bug.history[0]=center;
        bug.serial=f->sequence;bug.last=f->age;
    }
    ReDraw *d=&bug.draw;
    const ReTile point={.u=-1,.v=-1,.w=2,.h=2};
    float fade=1-f->release;
    ReVec hand=re_vec(f->hand[0],f->hand[1],f->hand[2]);
    ReVec diff=re_mad(center,hand,-1);
    if(re_dot(diff,diff)>100 && re_dot(re_mad(hand,d->view.eye,-1),d->view.z)>d->view.near_z){
        // Share the fitted tip with the mesh even on the last GU emitter frame.
        const ReTile silk={.u=-1,.w=2};
        ReVec strand[13];float alpha[13];
        for(int i=0;i<13;i++){
            float t=i/12.f;
            float slack=t*(1-t)*(f->kind==2?13:23);
            strand[i]=re_mad(hand,diff,t);
            strand[i].y-=slack;
            strand[i]=re_mad(strand[i],d->view.x,slack*.32f*sinf(f->age*.19f+t*5));
            alpha[i]=fade*(.82f+.16f*sinf(t*7-f->age*.38f));
        }
        re_tape(d,strand,alpha,13,3.4f,re_vec(.66f,.94f,.87f),&silk,0,0);
        re_tape(d,strand,alpha,13,9.f,re_vec(.035f,.14f,.12f),&silk,0,0);
    }
    re_sprite(d,center,57,57,0,&point,re_color(re_vec(.04f,.25f,.20f),.13f*fade));
    if(f->release>0 || (f->kind!=2 && f->age<=14)){
        // The point shader evaluates radius in signed UV. V stays zero
        // along the strip so only the cross section gets softened.
        const ReTile band={.u=-1,.w=2};
        float alpha[16],width[16];
        ReVec trail[8];
        unsigned n=bug.count<8?bug.count:8;
        for(unsigned i=0;i<n;i++){
            trail[i]=i?bug_fit(f,bug.history[i]):center;
            float q=1-i/7.f;
            alpha[i]=q*q*.38f*fade;width[i]=.24f+.76f*q;
        }
        re_strip(d,trail,alpha,n,8,width,re_vec(.12f,.59f,.55f),&band,0,0);
    }
    for(unsigned i=1;i<bug.count;i++){
        float t=(f->age-bug.born[i])/16.f,angle=bug.born[i]*2.4f;
        if(t>=1)continue;
        float radius=(f->kind==2?52:35)*t;
        ReVec p=re_mad(bug.history[i],re_vec(cosf(angle),sinf(angle)+.22f-.72f*t,sinf(angle*.5f)),radius);
        float pulse=.5f+.5f*sinf(3*angle+9*t);
        float size=(1-t)*(4+4*pulse)+1.4f;
        ReVec delta=re_mad(p,d->view.eye,-1);
        float depth=re_dot(delta,d->view.z);
        if(depth<d->view.near_z)continue;
        float border=fmaxf(fabsf(re_dot(delta,d->view.x))*d->view.sx,
                           fabsf(re_dot(delta,d->view.y))*d->view.sy)/depth;
        float visibility=1-re_smoothstep((border-.78f)*6);
        size*=visibility;
        if(pulse>.65f)
            re_sprite(d,p,size*.45f,size*.45f,0,&point,re_color(re_vec(.62f,1,.87f),.8f*fade*(1-t)));
        re_sprite(d,p,size,size,0,&point,re_color(re_vec(.15f,.43f,.36f),.82f*(1-t)*fade));
    }
}
static void bug_draw(const RmHostApi *api){
    if(!bug.submit||!bug.upload)return;
    struct BugFrame f;
    ReCamera camera;
    if(api->guest_read_bytes(api,base_arm+ENTRY_insect,&f,sizeof f)||!f.actor||!f.enabled){
        bug.count=0;return;
    }
    if(!f.camera||f.camera>UINT32_MAX-0x100||f.area>=255||!f.kind||f.kind>=6||
       !(f.release>=0&&f.release<1&&f.age>=0&&f.age<100000&&fabsf(f.sn*f.sn+f.cs*f.cs-1)<.01f)||
       api->guest_read_bytes(api,f.camera+0x30,&camera,sizeof camera)||!re_begin(&bug.draw,&camera)){
        bug_fallback(api);return;
    }
    for(unsigned i=0;i<3;i++)if(!(fabsf(f.position[i])<200000&&fabsf(f.hand[i])<200000)){bug_fallback(api);return;}
    if(!bug.loaded){
        RmSceneAtlasV1 page={sizeof page,1,256,256,sizeof bug_tex,bug_tex};
        if(bug.upload(api,&page)){bug_fallback(api);return;}
        bug.loaded=true;
    }
    ReVec center=re_vec(f.position[0],f.position[1],f.position[2]);
    ReVec fitted=bug_fit(&f,center);
    ReVec move=re_mad(fitted,center,-1);
    if(re_dot(move,move)>.000001f){
        float end[3]={fitted.x,fitted.y,fitted.z};
        // The private snapshot also drives the end of the GU silk.
        if(api->guest_write_bytes(api,base_arm+ENTRY_insect+offsetof(struct BugFrame,position),end,sizeof end)){
            bug_fallback(api);return;
        }
        center=fitted;
    }
    bug_mesh(&f,center);
    RmSceneBatchV1 batch={sizeof batch,1,RM_SCENE_TEXTURED_V1,bug.draw.n,bug.draw.vertices};
    if(bug.submit(api,&batch)){bug_fallback(api);return;}
    bug.draw.n=0;
    bug_dust(&f,center);
    batch.count=bug.draw.n;batch.flags=RM_SCENE_ADDITIVE_V1|RM_SCENE_RADIAL_V1;
    int rc=batch.count?bug.submit(api,&batch):0;
    if(rc)bug_fallback(api);
#ifdef HH_TRACE
    char msg[176];
    snprintf(msg,sizeof msg,"[hh] insect serial=%u kind=%u tick=%.2f eye=%.1f,%.1f,%.1f pos=%.1f,%.1f,%.1f return=%.2f dust=%u rc=%d",
        f.sequence,f.kind,f.age,camera.eye.x,camera.eye.y,camera.eye.z,center.x,center.y,center.z,f.release,batch.count,rc);
    api->log(api,1,msg);
#else
    (void)rc;
#endif
}
