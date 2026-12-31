/* Local final view. Restore a component only if the next owner left
 * exactly the value that we wrote. Both camera chains always continue. */
struct ViewKey {uint16_t mid,frame,lane,curve;float span,near,x,y,z;};
struct PulseKey {uint16_t mid,frame;float span,hz,x,y,z,roll;};
#include "view_keys.h"
struct Blend {
    float from[3],to[3],value[3],age,duration,near;
    unsigned curve;
};
static struct {
    Word actor;
    unsigned area,mid,key,pulse;
    struct Blend track[3];
    const struct PulseKey *shake;
    float elapsed;
    bool changed;
} lens;
static Call camera_update,camera_finish;
static struct {
    Word camera;
    float before[10],after[10];
    unsigned fields;
} view_write;
static const uint8_t view_fields[]={0x3c,0x40,0x44,0x48,0x50,0x54,0x58,0x60,0x64,0x68};

static void view_clear(void){
    lens.actor=0;lens.mid=0;lens.shake=0;lens.changed=false;
    for(unsigned i=0;i<3;i++){
        struct Blend *t=&lens.track[i];
        t->duration=t->age=t->near=0;
        for(unsigned j=0;j<3;j++)t->value[j]=0.f;
    }
}
static float easing(float u,unsigned kind){
    if(u>=1.f)return 1.f;
    if(u<=0.f)return 0.f;
    if(kind==1)return .5f-.5f*hm_hud_sine(16384u+(unsigned)(u*32768.f));
    if(kind==2)return hm_hud_sine((unsigned)(u*16384.f));
    return kind==3?u*(2.f-u):u;
}
static void blend_key(struct Blend *t,float x,float y,float z,float span,unsigned kind,float near){
    for(unsigned j=0;j<3;j++)t->from[j]=t->value[j];
    t->to[0]=x;t->to[1]=y;t->to[2]=z;
    t->age=0;t->duration=span;t->curve=kind;t->near=near;
}
static void release_view(void){
    if(lens.mid)for(unsigned i=0;i<3;i++)blend_key(lens.track+i,0,0,0,12,1,lens.track[i].near);
    lens.mid=0;
}
static void view_frame(float f){
    if(!lens.mid)return;
    while(lens.key<ARRAY_SIZE(view_keys)){
        const struct ViewKey *k=view_keys+lens.key;
        if(k->mid!=lens.mid||f<k->frame)break;
        ++lens.key;
        blend_key(&lens.track[k->lane],k->x,k->y,k->z,k->span,k->curve,k->near);
        lens.changed=true;
        TRACE("[hh] cam key mid=%u f=%u lane=%u",k->mid,k->frame,k->lane);
    }
    while(lens.pulse<ARRAY_SIZE(pulse_keys)){
        const struct PulseKey *p=pulse_keys+lens.pulse;
        if(p->mid!=lens.mid||f<p->frame)break;
        ++lens.pulse;
        lens.shake=p;lens.elapsed=0;lens.changed=true;
        TRACE("[hh] cam pulse mid=%u f=%u",p->mid,p->frame);
    }
}
static void start_view(Word a,unsigned mid,float entry,float first){
    if(lens.actor!=a||lens.area!=B(a,0x1054))view_clear();
    release_view();
    lens.actor=a;lens.area=B(a,0x1054);
    lens.mid=mid;lens.key=lens.pulse=0;
    while(lens.key<ARRAY_SIZE(view_keys)&&view_keys[lens.key].mid<mid)++lens.key;
    while(lens.pulse<ARRAY_SIZE(pulse_keys)){
        const struct PulseKey *p=pulse_keys+lens.pulse;
        if(p->mid>mid||(p->mid==mid&&p->frame>=entry))break;
        ++lens.pulse;
    }
    view_frame(first);
}
static void advance_view(Word a,float dt){
    if(!lens.actor)return;
    if(lens.actor!=a||lens.area!=B(a,0x1054)){view_clear();return;}
    if(lens.shake&&(lens.elapsed+=dt)>=lens.shake->span)lens.shake=0;
    bool active_view=lens.shake!=0;
    for(unsigned i=0;i<3;i++){
        struct Blend *t=&lens.track[i];
        if(t->age<t->duration){
            t->age+=dt;
            float u=easing(t->age/t->duration,t->curve);
            for(unsigned j=0;j<3;j++)
                t->value[j]=u>=1.f?t->to[j]:t->from[j]+u*(t->to[j]-t->from[j]);
        }
        for(unsigned j=0;j<3;j++)if(t->value[j]!=0.f)active_view=true;
    }
    lens.changed=active_view;
    if(!lens.mid&&!lens.changed)lens.actor=0;
}
static Word view_before(Word view,Word b,Word c,Word d){
    if(view&&view_write.camera==view){
        for(unsigned i=0;i<ARRAY_SIZE(view_fields);i++)
            if((view_write.fields&(1u<<i))&&F(view,view_fields[i])==view_write.after[i])
                F(view,view_fields[i])=view_write.before[i];
        view_write.camera=0;view_write.fields=0;
    }
    return camera_update(view,b,c,d);
}
static bool line_free(Word a,const float *origin,const float *to){
    typedef unsigned (*Ray)(Word,const float*,const float*,unsigned,float*,float*,unsigned,unsigned);
    _Alignas(16) float hit[4]={0},normal[4]={0};
    if(((Ray)(uintptr_t)(base+0x49d00))(a,origin,to,lens.area,hit,normal,0,16)!=1)return true;
    float x=hit[0]-to[0],y=hit[1]-to[1],z=hit[2]-to[2];
    return x*x+y*y+z*z<=36.f;
}
static float length3(float square){
    float len;
    __asm__ volatile("vsqrt.f32 %0,%1":"=t"(len):"t"(square));
    return len;
}
static float height_factor(Word a,const struct Blend *t){
    if(!t->near)return 1.f;
    float amount=(F(a,0x44)-F(a,0x10f0))/t->near;
    return !(amount>0.f)?0.f:amount>=1.f?1.f:amount;
}
static const float *hang_point(Word a);
/* The wire uses a fixed world end. In GU's closer camera, MOT1062's
   2 m dolly can lift the end past the top edge. Keep the user's camera
   direction. Scale only our own displacement, leaving room for the glow. */
static float hang_ratio(const float point[3],const float eye[3],const float next[3],
                        const float axis[3],float len,float flat,float fov){
    unsigned half=(unsigned)(fov*(65536.f/720.f));
    float limit=.76f*hm_hud_sine(half)/hm_hud_sine(half+16384u);
    float up[]={-axis[0]*axis[1]/(len*flat),flat/len,-axis[2]*axis[1]/(len*flat)};
    float before=0,after=0;
    for(unsigned j=0;j<3;j++){
        float normal=-limit*axis[j]/len-up[j];
        before+=(point[j]-eye[j])*normal;
        after+=(point[j]-next[j])*normal;
    }
    if(!(after<0&&after<before))return 1.f;
    return before>0?before/(before-after):0.f;
}
static void publish_component(Word view,unsigned i,float value){
    float old=F(view,view_fields[i]);
    if(old==value)return;
    view_write.fields|=1u<<i;
    view_write.before[i]=old;view_write.after[i]=value;
    F(view,view_fields[i])=value;
}
static Word view_after(Word view,Word b,Word c,Word d){
    Word r=camera_finish(view,b,c,d);
#ifdef HH_TRACE
    if(view&&owner&&U(view,0x85c)==owner)check_pose_boundary(owner,1);
#endif
    Word a=lens.actor;
    if(!lens.changed||!a||a!=owner||!view||view_write.camera==view||U(view,0x85c)!=a||
       U(a,0)!=base+VT||B(a,0x1054)!=lens.area||!H(a,0x13d6)||blocked())return r;
    /* The old quest view may already have been freed on a transition.
       Never dereference a stored pointer just to undo its contribution. */
    if(view_write.camera){view_write.camera=0;view_write.fields=0;}
    float fov=F(view,0x3c);
    if(!(fov>15.f&&fov<105.f))return r;
    _Alignas(16) float eye[4]={0},aim[4]={0},next[4]={0},focus[4]={0};
    float axis[3],square=0;
    for(unsigned i=0;i<3;i++){
        eye[i]=F(view,0x40+4*i);aim[i]=F(view,0x60+4*i);
        axis[i]=eye[i]-aim[i];
        square+=axis[i]*axis[i];
    }
    if(!(square>=6400.f&&square<25000000.f))return r;
    float len=length3(square),flat=length3(axis[0]*axis[0]+axis[2]*axis[2]);
    if(!(flat>1.f))return r;
    const float right[3]={axis[2]/flat,0,-axis[0]/flat};
    const struct Blend *camera=lens.track,*target=lens.track+1;
    float far=height_factor(a,camera),pivot=height_factor(a,target);
    float zoom=far*camera->value[2];
    if(zoom<0.f&&len+zoom<160.f)zoom=len>160.f?160.f-len:0.f;
    const struct PulseKey *p=lens.shake;
    float wave=p?(1.f-lens.elapsed/p->span)*
      hm_hud_sine(16384u+(unsigned)(lens.elapsed*p->hz*(65536.f/60.f))):0.f;
    float roll=p?p->roll*.0174532925f*wave:0.f;
    float travel=0.f;
    for(unsigned j=0;j<3;j++){
        float up=j==1?1.f:0.f,away=axis[j]/len;
        /* Same GU impulse scale as Dual Blades. The camera, player and
           vertical angles stay under GU's native follow controller. */
        float pulse=p?14.f*wave*(right[j]*p->x+up*p->y+away*p->z):0.f;
        float shift=pivot*(right[j]*target->value[0]+up*target->value[1]+away*target->value[2])+pulse;
        float change=shift+zoom*away+far*(right[j]*camera->value[0]+up*camera->value[1]);
        next[j]=eye[j]+change;focus[j]=aim[j]+shift;
        travel+=change*change+shift*shift;
    }
    if(next[1]<F(a,0x10f0)+20.f&&next[1]<eye[1])next[1]=eye[1];
    if((lens.mid==1062||lens.mid==1063)&&!p){
        const float *point=hang_point(a);
        if(point){
            float ratio=hang_ratio(point,eye,next,axis,len,flat,fov);
            if(ratio<1.f){
                for(unsigned i=0;i<3;i++){
                    next[i]=eye[i]+ratio*(next[i]-eye[i]);
                    focus[i]=aim[i]+ratio*(focus[i]-aim[i]);
                }
                travel*=ratio*ratio;zoom*=ratio;
            }
        }
    }
    bool clear=travel<.0001f;
    unsigned cuts=0;
    while(!clear){
        if(line_free(a,eye,next)&&line_free(a,focus,next)){clear=true;break;}
        if(cuts>=3)break;
        ++cuts;
        for(unsigned i=0;i<3;i++){
            next[i]=(next[i]+eye[i])*.5f;focus[i]=(focus[i]+aim[i])*.5f;
        }
    }
    if(clear){
        for(unsigned i=0;i<3;i++){
            publish_component(view,1+i,next[i]);
            publish_component(view,7+i,focus[i]);
        }
    }
    if(roll)for(unsigned i=0;i<3;i++)
        publish_component(view,4+i,F(view,0x50+4*i)+right[i]*roll);
    float final=fov+lens.track[2].value[0];
    if(final>15.f&&final<110.f)publish_component(view,0,final);
    if(view_write.fields){
        view_write.camera=view;
#ifdef HH_TRACE
        static Word previous;
        static unsigned mark;
        unsigned phase=(unsigned)(F(a,0x500)/15.f);
        if(previous!=node||mark!=phase){
            TRACE("[hh] camera node=%u f=%u fov100=%u zoom=%d cuts=%u clear=%u fields=%x",
              node,(unsigned)F(a,0x500),(unsigned)(F(view,0x3c)*100.f),(int)zoom,cuts,clear,view_write.fields);
            previous=node;mark=phase;
        }
#endif
    }
    return r;
}
static bool install_view(void){
    if(!morph_weapon_entry(0x21a90,0xe92d4070,0xed2d8b10)||
       !morph_weapon_entry(0x22350,0xe92d4830,0xed2d8b04))return false;
    forge_hook_create((void*)(base+0x21a90),(void*)view_before,(void**)&camera_update);
    forge_hook_create((void*)(base+0x22350),(void*)view_after,(void**)&camera_finish);
    return camera_update&&camera_finish;
}
