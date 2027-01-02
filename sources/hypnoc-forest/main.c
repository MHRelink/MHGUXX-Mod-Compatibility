#include "mod_native.h"
#include "mod_native_monster.h"
#include "mod_native_pcm.h"
#include "rmod_wasm.h"
#include "hunt.h"
#include "../combat/controller.h"

#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define DEG (360.f / 65536.f)
static RmMonsterPoseV1 pose = {.size=sizeof pose, .version=1};
static int voiced, textured;
#ifndef FZ_UNIFIED
static RmMonsterExchangeV2 exchange;
static int16_t pcm[SAMPLES+1];
static uint32_t atlas[MIST_SIDE*MIST_SIDE];
#else
_Static_assert(SAMPLES <= FZ_MAX_SAMPLES, "Hypnocatrice PCM page exceeds shared buffer");
void hypnoc_write_mist(uint32_t *pixels) {
    _Static_assert(MIST_SIDE==256, "Reserved silver atlas tile");
    for (unsigned y=0;y<MIST_SIDE;y++) for (unsigned x=0;x<MIST_SIDE;x++)
        pixels[(FZ_MIST_Y+y)*FZ_SIDE+FZ_MIST_X+x]=0xffffffu|((uint32_t)vapor[y*MIST_SIDE+x]<<24);
}
#endif

typedef struct {
    uint32_t area, dest, set_id, revision;
    unsigned accepted, fled;
    float combat, retry, elapsed;
} Route;

typedef struct {
    uint32_t instance, rng, anger, active, hits, n, pending, followed;
    float angle, height, traveled, reach, vy;
    uint16_t credit[8];
    uint8_t staggers[8], queued_pose, shiny;
    float queue_left, recovery;
    Route route;
    FzLock lock;
    unsigned extra_turn;
    uint8_t type[4], variant;
    float velocity[3][3];
    RmSceneVertexV1 mist[4*9*6];
} Bird;
static Bird birds[8];

FZ_INIT(hypnoc, pcm) {
    unsigned count = SAMPLES;
    RmPcmV1 page = {.size=sizeof page, .op=RM_PCM_STORE, .count=count, .samples=pcm};
    if (rm_asset_read(RM_STR("voice.pcm"),pcm,count*2+2) != (int)(count*2)) return 1;
    voiced = !rm_pcm_v1(&page);
    if (!voiced) rm_log(1,RM_STR("voice bank unavailable"));
#ifdef FZ_UNIFIED
    return 0;
#else
    // RGBA8 in little-endian WASM. The renderer copies the atlas once.
    for (unsigned i=0;i<COUNT(atlas);i++) atlas[i]=0xffffffu|((uint32_t)vapor[i]<<24);
    textured=!rm_scene_atlas_v1(MIST_SIDE,MIST_SIDE,atlas,sizeof atlas);
    if (rm_event_add(RM_STR("host.frame"),0,RM_STR("draw_mist")) < 1) return 2;
    return rm_register_monsters_v2(RM_STR(content), &exchange);
#endif
}

static unsigned form(uint32_t species) {
    return species==174 ? 0u : species==430 ? 1u : species==686 ? 2u : 3u;
}

static void voice(const RmMonsterFrameV1 *f, int clip) {
    if (!voiced) return;
    RmPcmV1 v = {.size=sizeof v, .op=RM_PCM_STOP, .actor=f->instance};
    if (clip >= 0) {
        v.op=RM_PCM_PLAY;
        unsigned k=form(f->species);
        v.first=sounds[k][clip][0]; v.count=sounds[k][clip][1]; v.rate=48000;
        // The short breath and contact cues have the highest RMS in both banks.
        static const float gain[5]={.30f,.24f,.23f,.27f,.31f};
        float distance=f->distance>0 ? f->distance : 0;
        v.left=v.right=gain[clip]/(1.f+distance/3500.f);
    }
    if (rm_pcm_v1(&v) < 0) rm_log(1,RM_STR("voice command declined"));
}

// Fold degrees into the first quadrant; wasm32 has no native sine instruction.
static float sine(float d) {
    d -= 360.f*__builtin_floorf((d+180.f)/360.f);
    if (d>90) d=180-d;
    if (d<-90) d=-180-d;
    float x=d*0.01745329252f, u=x*x;
    return x*(1-u*(1/6.f-u*(1/120.f-u*(1/5040.f-u/362880.f))));
}
static float dot(const float a[3], const float b[3]) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}
static void cross(float out[3], const float a[3], const float b[3]) {
    for (int i=0;i<3;i++) out[i]=a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3];
}
static int unit(float v[3]) {
    float length=__builtin_sqrtf(dot(v,v));
    if (!(length>0.0001f)) return 0;
    for (int i=0;i<3;i++) v[i]/=length;
    return 1;
}
static float saturate(float n) {
    return n>0 ? (n<1 ? n : 1) : 0;
}

typedef struct {float dir[3], r[3], u[3], zoom;} Camera;
static int camera(Camera *c) {
    if (!(pose.flags&RM_POSE_CAMERA_V1) || !(pose.aspect>0 && pose.fov>0 && pose.fov<180 &&
        pose.near_z>0 && pose.far_z>pose.near_z)) return 0;
    for (int i=0;i<3;i++) c->dir[i]=pose.target[i]-pose.eye[i];
    cross(c->r,c->dir,pose.up);
    if (!unit(c->dir) || !unit(c->r)) return 0;
    cross(c->u,c->r,c->dir);
    c->zoom=sine(90-pose.fov*.5f)/sine(pose.fov*.5f);
    return 1;
}

// Straight alpha. Each tuft has its own depth, tilt, density field and tint.
// A declined atlas falls back to the same non-additive wisps with soft edges.
static void tuft(Bird *b,const Camera *c,const float pos[3],float sx,float sy,
                 float w0,float h0,float angle,unsigned mask,float alpha) {
    if (b->n+6>COUNT(b->mist)) return;
    float rel[3];
    for (int k=0;k<3;k++) rel[k]=pos[k]-pose.eye[k];
    float w=dot(c->dir,rel),near=pose.near_z,far=pose.far_z;
    if (!(w>near && w<far)) return;
    // Avoid an opaque sheet as the camera moves through a plume.
    unsigned a=(unsigned)(alpha*saturate((w-near)/(1.45f*w0)));
    if (a<2) return;
    float x=dot(c->r,rel)+sx, y=dot(c->u,rel)+sy, z=(w-near)*far/(far-near);
    float cs=sine(90-angle),sn=sine(angle);
    if (__builtin_fabsf(x)>w*pose.aspect/c->zoom+w0+h0 ||
        __builtin_fabsf(y)>w/c->zoom+w0+h0) return;
    static const int8_t corner[6][2]={{-1,1},{1,1},{-1,-1},{-1,-1},{1,1},{1,-1}};
    // Smoke, wispy strip, points and vortex. The family palettes come
    // from Frontier 104/122/380. Keep the bright centre translucent.
    static const uint32_t tint[3][4]={
        {0xc8c8ff00u,0xc8dcff00u,0xedfaff00u,0xacb5ff00u},
        {0xd5c5fa00u,0xe7adce00u,0xffacc400u,0xff507800u},
        {0xc8dcff00u,0xc8c8ff00u,0xf2fcff00u,0xb3d5ff00u}
    };
    mask&=3;
    for (unsigned k=0;k<6;k++) {
        float dx=corner[k][0],dy=corner[k][1];
        float u=textured ? .5f*(mask&1)+.25f+dx*.248f : dx;
        float v=textured ? .5f*(mask>>1)+.25f-dy*.248f : dy;
#ifdef FZ_UNIFIED
        if (textured) {
            u=(FZ_MIST_X+MIST_SIDE*u)/FZ_SIDE;
            v=(FZ_MIST_Y+MIST_SIDE*v)/(2*FZ_SIDE);
        }
#endif
        b->mist[b->n++]=(RmSceneVertexV1){
            {(x+w0*dx*cs-h0*dy*sn)*c->zoom/pose.aspect,
             (y+w0*dx*sn+h0*dy*cs)*c->zoom,z,w},{u,v},tint[b->variant][mask]|a};
    }
}

static void mist(Bird *b,const Camera *c,unsigned slot,const float pos[3],float left) {
    unsigned type=b->type[slot];
    float r=radius[type], life=type<2 ? 98 : duration[type-2];
    float t=life*saturate(1-left/life);
    float opacity=saturate(left/(life*.17f));
    float phase=slot*79.f+(b->instance%7)*18.f;
    if (type<2) {
        // Reconstruct earlier points of this exact ballistic shot. Clamp the
        // wake to its age so it never begins behind the muzzle.
        for (int j=5;j>=0;j--) {
            float lag=j*r*.26f/30.f;
            if (lag>t) lag=t;
            float p[3], a=phase+j*131+t*3.3f;
            for (int k=0;k<3;k++) p[k]=pos[k]-lag*b->velocity[slot][k];
            p[1]+=.75f*lag*(t-.5f*lag)+r*.045f*j;
            float dx=r*(.09f+.035f*j)*sine(a);
            float dy=r*(.14f+.027f*j)*sine(a+90);
            float size=r*(1-.063f*j)*(.80f+.20f*saturate(t/8));
            static const uint8_t mask[]={3,0,1,0,2,0};
            unsigned m=mask[j];
            float spin=m==3?t*(slot&1?-5.f:5.f):31*sine(a+33)+t*(j%2?-.7f:.7f);
            float width=size*(m==2?1.42f:1.10f);
            float height=m==3?width:m==1?size*.47f:size*.82f;
            tuft(b,c,p,dx,dy,width,height,spin,m,opacity*(m==2?110:113-11*j));
        }
        return;
    }
    if (type==3) {
        // The point in a joint ATTACK is already transformed by GU. Use the
        // current mouth basis to exhale along its animated forward axis.
        const float (*mouth)[3]=rm_monster_pose_joint(&pose,0);
        if (!mouth) return;
        float spread=.35f+.65f*saturate(t/11);
        for (int j=6;j>=0;j--) {
            float a=phase+j*141+t*4.4f, p[3];
            for (int k=0;k<3;k++) p[k]=pos[k]+mouth[2][k]*r*spread*(.10f+.115f*j);
            float size=r*spread*(.38f+.065f*j);
            static const uint8_t mask[]={3,0,1,0,2,0,1};
            unsigned m=mask[j];
            tuft(b,c,p,size*.33f*sine(a),size*(.33f*sine(a+90)+.1f),
                 size,size*(m==1?.5f:.90f),m==3?-t*3:41*sine(a+7),m,
                 opacity*(m==2?112:104-6*j));
        }
        return;
    }
    // Low, expanding vapor. The short impact lifts faster than the persistent
    // area field. Anchor all lobes to the collision point, not the actor.
    float end=t/life, bloom=saturate(end*(type==2?2.8f:5.f));
    float spread=.30f+.70f*bloom;
    for (int j=0;j<9;j++) {
        float a=phase+137.5f*j+t*(type==2?1.9f:.36f);
        float d=j ? spread*r*(.36f+.19f*(j&1)+.05f*sine(2*a)) : 0;
        float rise=(.11f+.24f*end+.07f*sine(a+t*2))*(type==2?1.25f:1);
        float p[3]={pos[0]+d*sine(a),pos[1]+rise*r,pos[2]+d*sine(90-a)};
        float size=r*(j?.75f:.98f)*(.52f+.48f*bloom);
        static const uint8_t mask[]={3,0,1,0,2,0,1,0,2};
        unsigned m=mask[j];
        if(m==2)p[1]+=r*(.08f+.35f*end);
        tuft(b,c,p,0,0,size,size*((m==1?.34f:.52f)+.085f*sine(a)+.12f*end),
             m==3?t*(type==2?2.3f:.6f):13*sine(a*2),m,opacity*(m==2?112:j?83:95));
    }
}

FZ_FRAME("draw_mist") void draw(int kind) {
    if (kind!=1) return;
    for (int i=0;i<8;i++) {
        Bird *b=&birds[i];
        if (b->n) rm_scene_submit_v1(textured ? RM_SCENE_TEXTURED_V1 : RM_SCENE_RADIAL_V1,b->mist,b->n,0);
        b->n=0;
    }
}

// PC field types 41/42/43: impact, attached breath, and a large ground cloud.
static void cloud(Bird *b, const RmMonsterFrameV1 *f, unsigned i, unsigned k, const float origin[3]) {
    RmMonsterActionV1 a={.size=sizeof a,.version=1,.slot=i,.kind=RM_ACTION_LAUNCH,
        .data.attack={.row=FIELD_ROW+k,.radius=radius[2+k],.frames=duration[k],.flags=RM_ACTION_PIERCE}};
    if (k==1) {
        a.kind=RM_ACTION_ATTACK;
        a.data.attack.flags=RM_ACTION_JOINT;
        a.data.attack.joint=34;
    } else {
        // A stationary launch keeps a single GU contact serial across animation changes.
        float *p=a.data.attack.start;
        for (int j=0;j<3;j++) p[j]=origin[j];
        if (k==2) {
            // shortcut: keep the initial midpoint fixed after impact; GU launches cannot be reshaped.
            RmMonsterTraceV1 ray={.size=sizeof ray,.version=1};
            RmMonsterTraceResultV1 floor={.size=sizeof floor,.version=1};
            for (int j=0;j<3;j+=2) p[j]=ray.start[j]=ray.end[j]=(p[j]+f->position[j])*midpoint;
            ray.start[1]=p[1]+800; ray.end[1]=p[1]-1000;
            if (!rm_monster_trace_v1(&ray,&floor) && (floor.flags&RM_TRACE_HIT)) p[1]=floor.position[1];
        }
    }
    if (rm_monster_action_v1(&a)) {rm_log(1,RM_STR("sleep cloud not queued"));return;}
    if(k!=1)fz_fx_play(FZ_SLEEP,a.data.attack.start,f->yaw,k==2?1.7f:1);
    b->active|=1u<<i;
    b->type[i]=2+k;
    if (k==1) voice(f,1);
}

static void breath(Bird *b, const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f=&v->base;
    uint32_t shoot=f->markers & 15u;
    if (!(b->active|shoot) && !fz_fx_enabled()) return;
    int posed=!rm_monster_pose_v1(&pose) && pose.instance==f->instance;
    if(posed)fz_fx_camera(&pose);
    if(!(b->active|shoot))return;
    Camera view;
    int drawing=posed && camera(&view);
#ifdef FZ_UNIFIED
    if (drawing && !textured) textured=fz_atlas_ready();
#endif
    const float (*mouth)[3]=posed?rm_monster_pose_joint(&pose,0):NULL;
    int launched=0;
    for (unsigned i=0;i<4;i++) {
        unsigned bit=1u<<i;
        if (!((b->active|shoot)&bit)) continue;
        RmMonsterActionStateV1 s={.size=sizeof s,.version=1};
        if (rm_monster_action_state_v1(i,&s)) continue;
        if (s.status==RM_ACTION_ACTIVE) {
            if (drawing && (b->active&bit) && s.instance==f->instance && s.slot==i &&
                !(b->type[i]==3 && ((f->flags&RM_MONSTER_REACTION) || f->move!=103)))
                mist(b,&view,i,s.end,s.remaining);
            continue;
        }
        if (b->active&bit) {
            b->active&=~bit;
            if (s.status==RM_ACTION_HIT) {
                rm_log(0,RM_STR("sleep shot: GU contact"));
                if(b->type[i]<2)fz_fx_play(FZ_SLEEP,s.end,f->yaw,.75f);
            }
            if (s.status==RM_ACTION_REJECTED) rm_log(1,RM_STR("sleep shot rejected"));
            if (s.status==RM_ACTION_TERRAIN && b->type[i]<2 && !(f->flags&RM_MONSTER_REACTION)) {
                cloud(b,f,i,2*b->type[i],s.end);
                continue;
            }
        }
        if (!(shoot&bit) || (f->flags&RM_MONSTER_REACTION)) continue;
        if (i==3) {
            cloud(b,f,i,1,NULL);
            if(mouth && (b->active&bit))fz_fx_play(FZ_BREATH,mouth[3],f->yaw,1.35f);
            continue;
        }
        if (!mouth && !(v->joint_mask&1)) continue;
        const int *shot=NULL;
        for (unsigned k=0;k<COUNT(rounds);k++) {
            if ((unsigned)rounds[k][0]==f->move && (unsigned)rounds[k][1]==i) shot=rounds[k];
        }
        if (!shot) continue;
        float yaw=f->yaw+shot[3]*DEG, pitch=shot[4]*DEG;
        if (f->move==108) {
            unsigned j=0;
            while (j+1<COUNT(aim) && (unsigned)f->distance>(unsigned)aim[j][0]) j++;
            pitch=aim[j][1];
        }
        float speed=30*sine(90-pitch);
        RmMonsterActionV1 a={.size=sizeof a,.version=1,.kind=RM_ACTION_LAUNCH,.slot=i,
            .data.attack={.row=SHOT_ROW+shot[2],.velocity={speed*sine(yaw),-30*sine(pitch),speed*sine(90-yaw)},
                          .radius=radius[shot[2]],.frames=98,.gravity=-.75f}};
        for (int j=0;j<3;j++) a.data.attack.start[j]=mouth?mouth[3][j]+100*mouth[2][j]:v->joint[0][j];
        if (!rm_monster_action_v1(&a)) {
            b->active|=bit;
            b->type[i]=shot[2];
            for (int j=0;j<3;j++) b->velocity[i][j]=a.data.attack.velocity[j];
            if (drawing) mist(b,&view,i,a.data.attack.start,98);
            if(!launched)fz_fx_play(FZ_BREATH,a.data.attack.start,yaw,1);
            launched=1;
        } else rm_log(1,RM_STR("sleep shot not queued"));
    }
    // A skipped frame can cross several shot markers of the same volley.
    if (launched) voice(f,1);
}

static float clamp(float x, float cap) {
    return x>cap ? cap : x < -cap ? -cap : x;
}

// Interpolate PC height and forward displacement; GU owns contact and the per-tick travel cap.
static void flight(Bird *b,const RmMonsterFrameV1 *f,RmMonsterControlV2 *o) {
    const float (*values)[3];
    unsigned last;
    if (f->move==18) {values=path18; last=COUNT(path18)-1;}
    else if (f->move==40) {values=path40; last=COUNT(path40)-1;}
    else if (f->move==52) {values=path52; last=COUNT(path52)-1;}
    else return;
    if (f->flags&RM_MONSTER_ENTRY) {
        b->height=b->traveled=b->vy=0;
        b->reach=f->distance;
    }
    float t=f->sample;
    if (f->delta<=0 || t<=values[1][0]) return;
    unsigned i=2;
    while (i<last && t>values[i][0]) i++;
    const float *a=values[i-1], *d=values[i];
    float k=clamp((t-a[0])/(d[0]-a[0]),1);
    float h=a[1]+k*(d[1]-a[1]), z=a[2]+k*(d[2]-a[2]);
    if (f->move==18) {
        // AIR_STEP resets to the floor on clip entry. Full flight survives into 11's landing.
        float vy=clamp((h-b->height)/f->delta,95);
        RmMonsterActionV1 lift={.size=sizeof lift,.version=1,.kind=RM_ACTION_FLIGHT,
            .data.flight={.mode=vy>0?RM_FLIGHT_TAKEOFF:RM_FLIGHT_MOVE,.velocity={0,vy,0}}};
        if (!rm_monster_action_v1(&lift)) b->height+=vy*f->delta;
        return;
    }
    if (f->move==40) {
        if (b->traveled>=b->reach) {
            b->vy+=dive_gravity*f->delta;
            h=b->height+b->vy*f->delta;
        } else b->vy=(d[1]-a[1])/(d[0]-a[0]);
        // shortcut: finish an out-of-range dive within the GU clip's last ten frames.
        if (t>path40[last][0]) h=path40[last][1]*(1-(t-path40[last][0])/9);
    }
    float dz=clamp(z-b->traveled,95*f->delta);
    if (dz!=0) {
        o->flags|=RM_CONTROL_TRAVEL;
        o->travel_x=dz*sine(f->yaw); o->travel_z=dz*sine(90-f->yaw);
        b->traveled+=dz;
    }
    float dy=clamp(h-b->height,190.f*f->delta);
    RmMonsterActionV1 jump={.size=sizeof jump,.version=1,.kind=RM_ACTION_AIR_STEP,
        .data.air={.dy=dy,.probe=h<=0?4:-1}};
    if (!rm_monster_action_v1(&jump)) b->height+=dy;
}

// em082 group 3:37. Commit to the target at lift-off, then leave terrain
// and contact checks to GU. Fit the ascent to 120 and use 121 for descent.
static void silver_leap(Bird *b, const RmMonsterFrameV1 *f) {
    if (f->flags&RM_MONSTER_ENTRY) {
        b->height=b->traveled=0;
        b->reach=-1;
    }
    if (f->sample<lift_at || !(f->delta>0)) return;
    if (b->reach<0) {
        b->reach=(f->flags&RM_MONSTER_TARGET) ? clamp(f->distance,leap_limit) : 0;
        b->angle=f->yaw+f->bearing;
    }
    float t=clamp((f->sample-lift_at+f->delta)/(138.f-lift_at),1);
    float vy=clamp((1500.f*t*(2-t)-b->height)/f->delta,43.f);
    float dz=clamp((b->reach*t-b->traveled)/f->delta,78.f);
    if (vy<=0 && dz<=0) return;
    RmMonsterActionV1 lift={.size=sizeof lift,.version=1,.kind=RM_ACTION_FLIGHT,
        .data.flight={.mode=vy>0 ? RM_FLIGHT_TAKEOFF : RM_FLIGHT_MOVE,
                      .velocity={dz*sine(b->angle),vy,dz*sine(90-b->angle)}}};
    if (rm_monster_action_v1(&lift)==0) {
        b->height+=vy*f->delta;
        b->traveled+=dz*f->delta;
    }
}

static unsigned face(float angle) {
    if (__builtin_fabsf(angle)<=turn[1]*DEG) return turn[2];
    return angle<0?turn[3]:turn[4];
}

static int restrained(const RmMonsterViewV2 *v) {
    return (v->base.flags&(RM_MONSTER_REACTION|RM_MONSTER_RIDING|RM_MONSTER_SEEK)) ||
           (v->signals&(RM_MONSTER_ASLEEP|RM_MONSTER_PARALYZED|RM_MONSTER_STUNNED|RM_MONSTER_SHOCK_TRAP)) ||
           v->trap_left>0 || v->ailment_left>0;
}

// Re-read GU's roster. A roster index is neither a slot nor a stable identity.
// The world buffer belongs to the synchronous guest callback, never to an actor.
static const RmMonsterMemberV1 *own_member(const RmMonsterFrameV1 *f) {
    if (!fz_read_world() || world.instance!=f->instance || world.count>RM_WORLD_ROSTER ||
        world.set_id>=65535 || world.revision>255) return NULL;
    const RmMonsterMemberV1 *owner=NULL;
    unsigned slots=0;
    for (unsigned i=0;i<world.count;i++) {
        const RmMonsterMemberV1 *m=&world.roster[i];
        if (m->slot>=RM_WORLD_ROSTER || (slots&(1u<<m->slot))) return NULL;
        slots|=1u<<m->slot;
        if (m->species!=f->species) continue;
        if (owner || m->local!=1 || !m->hp || m->hp!=f->hp || m->max_hp!=f->max_hp ||
            m->area!=f->area || m->set_id!=world.set_id || m->revision!=world.revision) return NULL;
        owner=m;
    }
    return owner;
}

static int wounded(const RmMonsterFrameV1 *f) {
    return f->hp<=.40f*f->max_hp;
}

static void route_tick(Route *r, const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f=&v->base;
    if (f->flags&RM_MONSTER_AREA_CHANGED) {
        // Returning to the same area after the hunter leaves also sets AREA_CHANGED.
        if (r->area!=f->area) {
            if (r->dest==f->area && own_member(f) && r->set_id==world.set_id && r->revision==world.revision) {
                if (r->dest==4) rm_log(0,RM_STR("forest: arrived 4"));
                if (r->dest==5) rm_log(0,RM_STR("forest: arrived 5"));
                if (r->dest==7) rm_log(0,RM_STR("forest: arrived 7"));
            }
            if (wounded(f)) r->fled=1;
            r->area=f->area;
            r->combat=r->retry=0;
            r->dest=r->accepted=0;
        } else if (r->dest && !r->accepted) {
            // The acknowledgment was lost when the action packet was unloaded.
            r->retry=900;
            r->dest=0;
        }
        return;
    }
    float dt=clamp(f->delta,8);
    if (!(dt>0) || r->area!=f->area) return;
    if (r->retry>0) r->retry-=dt;
    if (r->dest) {
        r->elapsed+=dt;
        if (!r->accepted) {
            const RmMonsterMemberV1 *m=own_member(f);
            if (m && r->set_id==world.set_id && r->revision==world.revision &&
                (world.flags&RM_WORLD_RELOCATE_REQUESTED)) {
                r->accepted=1;
                rm_log(0,RM_STR("forest: request accepted"));
            } else if (m || r->elapsed>=8) {
                rm_log(0,RM_STR("forest: no acknowledgement, resume hunt"));
                r->retry=900;
                r->dest=0;
            }
        } else if (r->elapsed>=300 && r->accepted==1) {
            // Do not wait in an idle animation or spam another command.
            // A late real area change can still be recognized during the cooldown.
            r->accepted=2;
            r->retry=1800;
            rm_log(0,RM_STR("forest: still in original area, resume hunt"));
        } else if (r->accepted==2 && r->retry<=0) r->dest=r->accepted=0;
    }
    if ((f->flags&RM_MONSTER_TARGET) && !restrained(v) && r->combat<5400) r->combat+=dt;
}

static int leave_area(Bird *b, const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f=&v->base;
    Route *r=&b->route;
    if (r->dest || r->retry>0 || r->area!=f->area || f->area>=COUNT(destination) ||
        !destination[f->area] || f->move!=1 || !(f->sample>=2) || !(f->delta>0) ||
        !(f->flags&RM_MONSTER_TARGET) || (f->flags&(RM_MONSTER_SPAWN|RM_MONSTER_AREA_CHANGED|RM_MONSTER_DAMAGE)) ||
        f->markers || f->open_channels || f->damage || b->active || b->queued_pose || b->recovery>0 ||
        restrained(v) || (v->signals&(RM_MONSTER_IN_FLIGHT|RM_MONSTER_BLIND)) ||
        f->hp<=.05f*f->max_hp || !f->max_hp ||
        (r->combat<5400 && (r->combat<1800 || r->fled || !wounded(f)))) return 0;
    const RmMonsterMemberV1 *m=own_member(f);
    r->retry=600;
    if (!m || m->action!=f->action || (m->action>>8)!=3 || !world.hunters ||
        (world.hunters&(world.hunters-1)) || (world.flags&(RM_WORLD_SYNC|RM_WORLD_FLYING|RM_WORLD_RELOCATE_REQUESTED)))
        return 0;
    unsigned to=destination[f->area];
    RmMonsterActionV1 a={.size=sizeof a,.version=1,.kind=RM_ACTION_RELOCATE,.slot=m->slot,
        .data.relocate={.species=m->species,.set_id=m->set_id,.revision=m->revision,.area=to}};
    if (rm_monster_action_v1(&a)) {
        rm_log(0,RM_STR("forest: host declined, resume hunt"));
        return 0;
    }
    r->set_id=m->set_id; r->revision=m->revision; r->dest=to;
    r->elapsed=0; r->accepted=0;
    b->pending=b->hits=b->followed=0;
    if (to==4) rm_log(0,RM_STR("forest: request 7 -> 4"));
    if (to==5) rm_log(0,RM_STR("forest: request 4 -> 5"));
    if (to==7) rm_log(0,RM_STR("forest: request 5 -> 7"));
    return 1;
}

static unsigned part_pose(unsigned part) {
    // DTT/BDD slots: torso, wings, legs, neck, head and tail.
    static const uint8_t by_part[8]={64,61,62,160,161,64,60,63};
    return part<8 ? by_part[part] : 66;
}

static unsigned reaction(const RmMonsterViewV2 *v, unsigned part) {
    unsigned slot=v->base.action&255;
    if (v->base.flags&RM_MONSTER_RIDING) return 66;
    if (v->base.move==162) return 162;  // preserve the host's vertical landing
    if (slot==29 || slot==30 || (v->signals & RM_MONSTER_ASLEEP)) return 31;
    if (slot==31 || (v->signals & RM_MONSTER_PARALYZED)) return 76;
    if (slot==32 || slot==167 || (v->signals & RM_MONSTER_STUNNED)) return 164;
    if ((slot>=96 && slot<=102) || v->trap_left>0 || (v->signals&RM_MONSTER_SHOCK_TRAP)) return 96;
    if (part<8) return part_pose(part);
    if (slot==7 || slot==14 || slot==20) return part_pose(v->reaction_part);
    return slot==0?60:66;
}

static int recovering(unsigned move) {
    return (move>=60 && move<=64) || move==66 || (move>=160 && move<=162);
}

// A queued contact can precede HP settlement. Count only GU's per-part
// receipts, never poison ticks or an inferred body part from total HP loss.
static unsigned damage_pose(Bird *b, const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f=&v->base;
    int reset=f->flags&(RM_MONSTER_SPAWN|RM_MONSTER_AREA_CHANGED);
    RmMonsterCombatV1 c={.size=sizeof c,.version=1};
    int received=!reset && !rm_monster_combat_v1(&c) && c.instance==f->instance &&
                 c.size==sizeof c && c.version==1;
    int part_hit=received && (c.flags&RM_COMBAT_REACTION) &&
                 !(c.flags&RM_COMBAT_GUARDED) && (c.reaction==3 || c.reaction==14);
    unsigned part=part_hit ? c.part : 255;
    if (part_hit && c.reaction==14 && (c.secondary==3 || c.secondary==4))
        part=c.secondary;
    // Do not override a guarded request, ailment or other native transition.
    // A fresh area packet can contain a counter baseline, never a new hit.
    int other=received && (c.flags&(RM_COMBAT_REACTION|RM_COMBAT_GUARDED)) && !part_hit;
    int occupied=restrained(v) || recovering(f->move) || other;
    if (reset || occupied) {
        b->queued_pose=0;
        b->queue_left=0;
        b->recovery=occupied ? 45.f : 0;
    } else if (f->delta>0) {
        if (b->recovery>0) b->recovery-=f->delta;
        if (b->queued_pose && (b->queue_left-=f->delta)<=0) b->queued_pose=0;
    }
    for (unsigned i=0;i<8;i++) {
        // More than one break can settle between guest callbacks. A counter
        // decreasing or being reset must not be interpreted as a wraparound.
        int stagger=v->staggers[i]>b->staggers[i];
        b->staggers[i]=v->staggers[i];
        if (reset) {b->credit[i]=0; continue;}
        unsigned hit=received ? c.accepted[i] : 0;
        int crossed=hit>=(unsigned)stagger_hp[i]-b->credit[i];
        if (stagger || crossed || part==i) {
            b->credit[i]=0;
            if (!occupied && b->recovery<=0) {
                unsigned pose_id=part_pose(i);
                if (!b->queued_pose || pose_id>=160) b->queued_pose=pose_id;
                b->queue_left=90.f;
            }
        } else if (!occupied) b->credit[i]+=hit;
    }
    if (f->flags&RM_MONSTER_REACTION) return reaction(v,part);
    // The host owns native status and flight. Fallback only when GU did
    // not enter group 10 after a real threshold crossing on the ground.
    if (!b->queued_pose || !(f->delta>0) || !f->hp || part_hit ||
        (v->signals&RM_MONSTER_IN_FLIGHT) || f->move==11 || f->move==18 ||
        f->move==40 || f->move==52 || f->move==120 || f->move==121 ||
        (f->move==122 && f->sample<follow_at) ||
        (f->sample<2 && !(f->flags&RM_MONSTER_END))) return 0;
    unsigned result=b->queued_pose;
    b->queued_pose=0;
    b->recovery=45.f;
    return result;
}

static float reaction_speed(unsigned move) {
    return (move>=60 && move<=64) ? 1.75f : move==66 ? 1.4f : 1.f;
}

FZ_THINK(hypnoc)(RmMonsterExchangeV2 *x) {
    const RmMonsterViewV2 *v=&x->view;
    const RmMonsterFrameV1 *f=&v->base;
    RmMonsterControlV2 *o=&x->control;
    uint32_t flags=f->flags;
    if (v->size!=sizeof *v || v->version!=2 || !f->instance || flags&RM_MONSTER_REPLICA) return RM_MONSTER_DEFAULT;
    unsigned variant=form(f->species);
    if (variant>=3) return RM_MONSTER_DEFAULT;
    Bird *b=NULL;
    for (int i=0;i<8;i++) {
        if (birds[i].instance==f->instance) {b=&birds[i]; break;}
        if (!birds[i].instance) b=&birds[i];
    }
    if (!b) return RM_MONSTER_DEFAULT;
    b->variant=(uint8_t)variant;
    b->n=0;
    if (!b->instance || flags&RM_MONSTER_SPAWN) {
        b->instance=f->instance; b->rng=f->instance^0xa3513eu; b->anger=b->active=b->hits=b->pending=b->followed=0; b->height=0;
        b->shiny=0; b->queued_pose=0; b->queue_left=b->recovery=0;
        b->route.area=f->area;
        b->route.dest=b->route.accepted=b->route.fled=0;
        b->route.combat=b->route.retry=b->route.elapsed=0;
        for (unsigned i=0;i<8;i++) { b->credit[i]=0; b->staggers[i]=v->staggers[i]; }
    }
    int focus=fz_target(&b->lock,v);
    if (flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND|RM_MONSTER_SLAIN)) {
        b->active=b->hits=b->pending=b->followed=0;
        if (flags&(RM_MONSTER_RETIRED|RM_MONSTER_SUSPEND)) voice(f,-1);
        else {
            // GU applies gate changes even on group 11 and creates the carve
            // point when the death clip ends. Do not hide or move the body.
            o->gate_mask=o->gate_set=CORPSE_GATE;
            if (flags&RM_MONSTER_ENTRY) {
                voice(f,-1);
                if (!(flags&RM_MONSTER_CAPTURED)) voice(f,4);
            }
        }
        if (flags&RM_MONSTER_RETIRED) b->instance=0;
        return RM_MONSTER_DEFAULT;
    }
    if (flags&RM_MONSTER_SPAWN) {
        if (f->broken_parts&CORPSE_GATE) o->gate_mask=CORPSE_GATE;
        voice(f,0);
        if (variant==0) rm_log(0,RM_STR("em174_00: active"));
        else if (variant==1) rm_log(0,RM_STR("em174_01: active"));
        else rm_log(0,RM_STR("em174_02: active"));
    }
    if (flags&RM_MONSTER_AREA_CHANGED) b->active=b->hits=b->pending=b->followed=0;
    route_tick(&b->route,v);
    int angry=!!(flags&RM_MONSTER_ENRAGED);
    // shortcut: GU damage meter until this PC build's rank-specific EMD is available.
    if (!angry && b->anger<600) b->anger+=f->damage>600 ? 600 : f->damage;
    unsigned hurt=damage_pose(b,v);
    o->flags=RM_CONTROL_SPEED; o->speed=1;
    // Offer one native shiny on confirmed beak break. GU places it on terrain.
    if (!b->shiny && (v->breaks[6] || v->staggers[6]>=2) && (v->joint_mask&1u)) {
        o->flags|=RM_CONTROL_DROP;
        o->drop_watch=0;
        b->shiny=1;
    }
    if (flags&RM_MONSTER_REACTION) {
        b->hits=b->pending=b->followed=0;
        breath(b,v);
        o->speed=reaction_speed((flags&RM_MONSTER_ENTRY) ? hurt : f->move);
        if (flags&RM_MONSTER_ENTRY) {
            o->flags|=RM_CONTROL_REACTION; o->reaction_move=hurt;
            if (o->reaction_move==31) {o->flags|=RM_CONTROL_RAGE; o->rage_frames=0; b->anger=0;}
        }
        return RM_MONSTER_DEFAULT;
    }
    if (hurt || recovering(f->move)) {
        b->hits=b->pending=b->followed=0;
        o->speed=reaction_speed(f->move);
        if (!hurt) breath(b,v);
        return hurt ? hurt : RM_MONSTER_DEFAULT;
    }
    breath(b,v);
    if (f->move==165) {
        if (!b->route.dest || f->area>=COUNT(departure_yaw))
            return f->sample>=1 ? 1 : RM_MONSTER_DEFAULT;
        if (f->delta>0 && !restrained(v)) {
            float gap=departure_yaw[f->area]-f->yaw;
            gap-=360.f*__builtin_floorf((gap+180.f)/360.f);
            o->flags|=RM_CONTROL_TURN;
            o->turn_degrees=clamp(gap,2.5f*f->delta);
        }
        return RM_MONSTER_DEFAULT;
    }
    if (leave_area(b,v)) return 165;
    if (f->open_channels & ~b->hits) voice(f,2);
    b->hits=f->open_channels;
    if ((flags&RM_MONSTER_ENTRY) && (f->move==18 || f->move==40)) voice(f,3);
    if (angry && f->move!=11 && f->move!=120 && f->move!=121 && f->move!=220) o->speed=1.3f;
    if (variant==2) {
        if (f->move==120) {
            if (flags&RM_MONSTER_ENTRY) voice(f,3);
            silver_leap(b,f);
        }
        if (f->move==121 && (v->signals&RM_MONSTER_LANDED)) return 122;
        if (f->move==122 && (flags&RM_MONSTER_ENTRY)) b->followed=0;
        if (f->move==122 && f->sample>=follow_at && !b->followed) {
            b->followed=1;
            if ((flags&RM_MONSTER_TARGET) && f->distance<=follow_range) {
                b->followed=0;
                return 126;
            }
        }
        if (f->move==122 && (flags&RM_MONSTER_END)) b->followed=0;
        // 3:39 only reacts during its thirty PC ticks. No second selector roll.
        if (f->move==220 && f->sample>=1 && !(flags&RM_MONSTER_END) &&
            (flags&RM_MONSTER_TARGET) && f->distance<=dodge_range) return dodge[b->rng%3];
    }
    if ((v->signals&RM_MONSTER_LANDED) && (f->move==40 || f->move==52))
        return f->move==40?41:57;
    flight(b,f,o);
    if (!(flags&RM_MONSTER_TARGET)) {
        b->pending=0;
        return RM_MONSTER_DEFAULT;
    }
    if (b->pending && (f->move==turn[2] || f->move==turn[3] || f->move==turn[4])) {
        const float duration=f->move==turn[2]?58.f:70.f;
        if (focus==FZ_LOCKED) b->angle=f->bearing;
        if (focus!=FZ_HOLD) {
            float step=clamp(b->angle,turn[0]*DEG*f->delta*o->speed/duration);
            o->flags|=RM_CONTROL_TURN; o->turn_degrees=step; b->angle-=step;
        }
        if (!(flags&RM_MONSTER_END)) return RM_MONSTER_DEFAULT;
        // A circling hunter must not keep the bird in an endless turn.
        if (__builtin_fabsf(b->angle)>2 && (focus==FZ_ORIGINAL || (focus==FZ_LOCKED && !b->extra_turn))) {
            b->extra_turn=1;
            return face(b->angle);
        }
        unsigned next=b->pending; b->pending=0;
        return next;
    }
    for (unsigned i=0;i<COUNT(pursuit);i++) {
        const float *p=pursuit[i];
        if (f->move==p[0] && f->sample>=p[1] && f->sample<p[2] && f->distance>=p[4]) {
            o->flags|=RM_CONTROL_TURN;
            o->turn_degrees=clamp(f->bearing,p[3]*f->delta);
        }
    }
    if (focus==FZ_LOCKED) fz_windup(v,o);
    if (f->move!=1 || f->sample<2) return RM_MONSTER_DEFAULT;
    if (!angry && b->anger>=600) {
        b->anger=0; angry=1;
        o->flags|=RM_CONTROL_RAGE; o->rage_frames=3600; o->speed=1.3f;
    }
    unsigned band=0;
    while (band<COUNT(limits[0]) && f->distance>=limits[variant][band]) band++;
    b->rng=b->rng*1664525u+1013904223u;
    const unsigned char *macro=attacks[choices[variant][angry][band][b->rng>>27]];
    if (!macro[1]) return macro[0];
    b->pending=macro[0]; b->angle=f->bearing; b->extra_turn=0;
    return face(b->angle);
}
