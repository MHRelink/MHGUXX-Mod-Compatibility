/* Work after the normal camera solve. Restore only fields still carrying
   our exact last value before GU starts its next update. */
#ifndef HM_VIEW_TAG
#define HM_VIEW_TAG "[hammer]"
#endif
/* Consumers with their own transfer test can reject a pending
   camera release before their next action update. */
#ifndef HM_VIEW_LOCKED
#define HM_VIEW_LOCKED(a) (quest_ended)
#endif
struct HammerViewKey {
    unsigned short mid,frame;
    float life,hz,x,y,z;
    unsigned quart;
    float roll_span,roll_hz,roll_degrees;
};
struct HammerLensKey {
    unsigned short mid,frame,lane,ease;
    float duration,near_ground,x,y,z;
};
#include "hm_lens.h"
struct HammerCurve {
    float start[3],now[3],end[3];
    float duration,age,near_ground;
    unsigned ease;
};
static struct {
    Word actor,area;
    unsigned mid,curve_cursor,pulse_cursor;
    const struct HammerViewKey *key;
    float last,age;
    struct HammerCurve lanes[3];
    bool active,reported;
    unsigned mark;
} lens;
static Call view_next,finish_next;
static const unsigned char view_offsets[]={0x3c,0x40,0x44,0x48,0x50,0x54,0x58,0x60,0x64,0x68};
static struct {
    Word camera,owner;
    float original[10],published[10];
    unsigned used;
} camera_write;
static void reset_view(void){
    lens.actor=0;lens.mid=0;lens.active=false;lens.key=0;
    for(unsigned i=0;i<3;i++){
        struct HammerCurve *q=lens.lanes+i;
        q->duration=q->age=q->near_ground=0;
        for(unsigned j=0;j<3;j++)q->now[j]=0.f;
    }
}
static void set_view_lane(struct HammerCurve *lane,float duration,float near_ground,unsigned ease,
                          float x,float y,float z){
    lane->duration=duration;lane->age=0.f;
    lane->near_ground=near_ground;lane->ease=ease;
    lane->end[0]=x;lane->end[1]=y;lane->end[2]=z;
    for(unsigned j=0;j<3;j++){
        lane->start[j]=lane->now[j];
        if(duration<=0.f){
            lane->now[j]=lane->end[j];
            if(lane->now[j]!=0.f)lens.active=true;
        }
    }
}
static void release_view(void){
    if(lens.mid){
        for(unsigned i=0;i<3;i++){
            struct HammerCurve *q=lens.lanes+i;
            set_view_lane(q,12.f,q->near_ground,1,0.f,0.f,0.f);
        }
    }
    lens.mid=0;lens.key=0;
}
static void view_keys_until(float frame){
    if(!lens.mid||frame<lens.last)return;
    while(lens.curve_cursor<sizeof lens_keys/sizeof *lens_keys){
        const struct HammerLensKey *k=&lens_keys[lens.curve_cursor];
        if(k->mid!=lens.mid||k->frame>frame)break;
        ++lens.curve_cursor;
        set_view_lane(lens.lanes+k->lane,k->duration,k->near_ground,k->ease,k->x,k->y,k->z);
    }
    while(lens.pulse_cursor<sizeof view_keys/sizeof *view_keys){
        const struct HammerViewKey *k=&view_keys[lens.pulse_cursor];
        if(k->mid!=lens.mid||k->frame>frame)break;
        ++lens.pulse_cursor;
        if(k->frame<=lens.last)continue;
        /* MOT145 F114 ends position vibration and starts 80 ticks of
           roll. MOT146 and MOT193 also have independent roll durations. */
        lens.key=k;
        lens.age=0.f;
        lens.active=true;
        lens.reported=false;
    }
    lens.last=frame;
}
static void begin_view(Word a,unsigned mid,float start){
    if(lens.actor!=a||lens.area!=B(a,0x1054))reset_view();
    release_view();
    lens.actor=a;lens.area=B(a,0x1054);lens.mid=mid;
    lens.last=start-.01f;lens.mark=~0u;
    lens.pulse_cursor=lens.curve_cursor=0;
    while(lens.pulse_cursor<sizeof view_keys/sizeof *view_keys&&view_keys[lens.pulse_cursor].mid<mid)++lens.pulse_cursor;
    while(lens.curve_cursor<sizeof lens_keys/sizeof *lens_keys&&lens_keys[lens.curve_cursor].mid<mid)++lens.curve_cursor;
    view_keys_until(start);
}
static float hammer_ease(float x,unsigned kind){
    if(x>=1.f)return 1.f;
    if(kind==1)return .5f-.5f*hm_hud_sine(16384u+(unsigned)(32768.f*x));
    if(kind==2)return x*x*x*x;
    return x;
}
static __attribute__((noinline)) void view_advance(Word a){
    if(!lens.actor)return;
    if(!a||a!=lens.actor||lens.area!=B(a,0x1054)||lens.area==0xff||HM_VIEW_LOCKED(a)||
       (int16_t)H(a,0x13d6)<=0){reset_view();return;}
    float dt=F(a,0x1c);
    if(!(dt>0.f&&dt<=6.f))return;
    if(lens.key){
        /* A contact (mid zero) can arrive between the game and camera
           callbacks. Keep age zero for its first solve in either order.
           Action keys are already advanced at the correct point. */
        if(!lens.key->mid&&!lens.reported)lens.reported=true;
        else lens.age+=dt;
        if(lens.age>=lens.key->life&&lens.age>=lens.key->roll_span)lens.key=0;
    }
    lens.active=lens.key!=0;
    for(unsigned i=0;i<3;i++){
        struct HammerCurve *q=lens.lanes+i;
        if(q->age<q->duration){
            q->age+=dt;
            float k=hammer_ease(q->age/q->duration,q->ease);
            for(unsigned j=0;j<3;j++)
                q->now[j]=k==1.f?q->end[j]:q->start[j]+k*(q->end[j]-q->start[j]);
        }
        if(q->now[0]!=0.f||q->now[1]!=0.f||q->now[2]!=0.f)lens.active=true;
    }
    if(!lens.active&&!lens.mid)lens.actor=0;
}
static void lens_publish(Word view,unsigned index,float value){
    unsigned offset=view_offsets[index];
    float old=F(view,offset);
    if(old==value)return;
    camera_write.original[index]=old;
    camera_write.published[index]=value;
    camera_write.used|=1u<<index;
    F(view,offset)=value;
}
static Word begin_solve(Word view,Word b,Word c,Word d){
    if(view&&view==camera_write.camera){
        if(U(view,0x85c)==camera_write.owner){
            for(unsigned j=0;j<10;j++)if((camera_write.used&(1u<<j))&&
                F(view,view_offsets[j])==camera_write.published[j])
                F(view,view_offsets[j])=camera_write.original[j];
        }
        camera_write.camera=0;camera_write.used=0;
    }
    return view_next(view,b,c,d);
}
static float lens_sqrt(float v){
    float r;
    __asm__ volatile("vsqrt.f32 %0,%1":"=t"(r):"t"(v));
    return r;
}
static float zoom_scale(Word a,const struct HammerCurve *q){
    if(q->near_ground<=0.f)return 1.f;
    float k=(F(a,0x44)-F(a,0x10f0))/q->near_ground;
    return k>=1.f?1.f:k>0.f?k:0.f;
}
static float motion_impulse(float duration,float hz,unsigned decay){
    if(lens.age>=duration)return 0.f;
    float envelope=1.f-lens.age/duration;
    /* Keep the original track encoding: 0 linear, 1 out-quart.
       Player contact presets also use 2 for out-cubic. */
    if(decay==1)envelope=envelope*envelope*envelope*envelope;
    if(decay==2)envelope=envelope*envelope*envelope;
    return envelope*hm_hud_sine(16384u+(unsigned)(lens.age*hz*(65536.f/60.f)));
}
static bool hammer_view_blocked(Word a,const float *from,const float *to,float tolerance2){
    typedef Word (*Ray)(Word,const float*,const float*,Word,float*,float*,Word,Word);
    _Alignas(16) float hit[4]={0},normal[4]={0};
    if(((Ray)(uintptr_t)(base+0x49d00))(a,from,to,lens.area,hit,normal,0,16)!=1)return false;
    float x=hit[0]-to[0],y=hit[1]-to[1],z=hit[2]-to[2];
    return x*x+y*y+z*z>tolerance2;
}
static const float *hm_hang_point(Word a);
static float hang_weight(Word a,const float *eye,const float *next,const float *axis,
                         float len,float flat,float fov){
    if(lens.mid!=1062&&lens.mid!=1063)return 1.f;
    const float *p=hm_hang_point(a);
    if(!p)return 1.f;
    /* Restrict only the inward pan, keeping the wire anchor on screen. */
    unsigned half=(unsigned)(fov*(65536.f/720.f));
    float max_up=.76f*hm_hud_sine(half)/hm_hud_sine(half+16384u);
    float top[3]={-axis[0]*axis[1]/(len*flat),flat/len,-axis[2]*axis[1]/(len*flat)};
    float before=0,after=0;
    for(unsigned j=0;j<3;j++){
        float dot=-max_up*axis[j]/len-top[j];
        before+=(p[j]-eye[j])*dot;
        after+=(p[j]-next[j])*dot;
    }
    if(after>=0.f||after>=before)return 1.f;
    return before>0.f?before/(before-after):0.f;
}
static Word hammer_view(Word view,Word b,Word c,Word d){
    Word result=finish_next(view,b,c,d);
    Word a=lens.actor;
    if(!lens.active||!view||!a||a!=owner||U(view,0x85c)!=a||view==camera_write.camera)return result;
    if(HM_VIEW_LOCKED(a)||lens.area==0xff||B(a,0x1054)!=lens.area||
       (int16_t)H(a,0x13d6)<=0||forge_graphics_isMenuOpen()||menu_open()){
        reset_view();
        return result;
    }
    /* A normal or forced handoff may still have a 12-tick release.
       Never restart an old motion just to finish its camera effect. */
    if(lens.mid&&(!bound(a)||H(a,0x2506)!=16||(!drawn(a)&&!travelling(node)))){
        release_view();
        return result;
    }
    float fov=F(view,0x3c);
    if(!(fov>15.f&&fov<105.f))return result;
    _Alignas(16) float eye[4]={0},next_eye[4]={0},aim[4]={0},next_aim[4]={0};
    float axis[3],square=0;
    for(unsigned j=0;j<3;j++){
        eye[j]=F(view,0x40+j*4);aim[j]=F(view,0x60+j*4);
        axis[j]=eye[j]-aim[j];square+=axis[j]*axis[j];
    }
    if(!(square>=6400.f&&square<25000000.f))return result;
    float len=lens_sqrt(square),flat=lens_sqrt(axis[0]*axis[0]+axis[2]*axis[2]);
    if(!(flat>1.f))return result;
    const float right[3]={axis[2]/flat,0.f,-axis[0]/flat};
    const struct HammerCurve *cam=lens.lanes,*pivot=lens.lanes+1;
    float camera_gain=zoom_scale(a,cam),target_gain=zoom_scale(a,pivot);
    float zoom=cam->now[2]*camera_gain;
    if(zoom<0.f&&len+zoom<160.f)zoom=len>160.f?160.f-len:0.f;
    const struct HammerViewKey *k=lens.key;
    float w=k?14.f*motion_impulse(k->life,k->hz,k->quart):0.f;
    float roll=k?k->roll_degrees*.01745329252f*motion_impulse(k->roll_span,k->roll_hz,false):0.f;
    unsigned yaw=H(view,0x9e4);
    float si=hm_hud_sine(yaw),co=hm_hud_sine(yaw+16384u);
    float pulse[3]={0,0,0};
    if(k){
        pulse[0]=w*(k->x*co+k->z*si);
        pulse[1]=w*k->y;
        pulse[2]=w*(k->z*co-k->x*si);
    }
    float travel=0;
    for(unsigned j=0;j<3;j++){
        float away=axis[j]/len,up=j==1?1.f:0.f;
        float shift=pulse[j]+target_gain*(right[j]*pivot->now[0]+up*pivot->now[1]+away*pivot->now[2]);
        float move_eye=shift+zoom*away+camera_gain*(right[j]*cam->now[0]+up*cam->now[1]);
        next_eye[j]=eye[j]+move_eye;
        next_aim[j]=aim[j]+shift;
        travel+=move_eye*move_eye+shift*shift;
    }
    if(next_eye[1]<eye[1]&&next_eye[1]<F(a,0x10f0)+20.f)next_eye[1]=eye[1];
    float ratio=hang_weight(a,eye,next_eye,axis,len,flat,fov);
    if(ratio<1.f){
        for(unsigned j=0;j<3;j++){
            next_eye[j]=eye[j]+ratio*(next_eye[j]-eye[j]);
            next_aim[j]=aim[j]+ratio*(next_aim[j]-aim[j]);
        }
        travel*=ratio*ratio;
    }
    bool visible=travel<.0001f;
    unsigned cuts=0;
    while(!visible){
        if(!hammer_view_blocked(a,eye,next_eye,.01f)&&!hammer_view_blocked(a,next_aim,next_eye,36.f)){
            visible=true;break;
        }
        /* Reject a blocked micro-pulse. Only ease back nonzero offsets. */
        if((!cam->now[1]&&!zoom&&!pivot->now[1])||cuts>=3)break;
        for(unsigned j=0;j<3;j++){
            next_eye[j]=.5f*(eye[j]+next_eye[j]);
            next_aim[j]=.5f*(aim[j]+next_aim[j]);
        }
        cuts++;
    }
    /* Snapshot only changed components. A previous camera pointer is
       never dereferenced after the game replaces it. */
    camera_write.camera=0;camera_write.used=0;
    if(visible)for(unsigned j=0;j<3;j++){
        lens_publish(view,1+j,next_eye[j]);
        lens_publish(view,7+j,next_aim[j]);
    }
    if(roll!=0.f)for(unsigned j=0;j<3;j++)
        lens_publish(view,4+j,F(view,0x50+4*j)+right[j]*roll);
    float target_fov=fov+lens.lanes[2].now[0];
    if(target_fov>15.f&&target_fov<110.f)lens_publish(view,0,target_fov);
    if(camera_write.used){
        camera_write.camera=view;
        camera_write.owner=a;
    }
    if(k&&!lens.reported&&visible){
        lens.reported=true;
        if(k->mid)forge_log(1,HM_VIEW_TAG " view mot=%u key=%u age100=%u dy100=%d roll1000=%d",k->mid,k->frame,
            (unsigned)(lens.age*100.f+.5f),(int)(pulse[1]*100.f),(int)(roll*1000.f));
    }
#ifdef HM_TRACE_CLOCKS
    unsigned mark=lens.mid?(unsigned)(F(a,0x500)/10.f):0;
    if(lens.mark!=mark||cuts){
        lens.mark=mark;
        forge_log(1,HM_VIEW_TAG " lens mot=%u f100=%u fov100=%u zoom=%d visible=%u cuts=%u mask=%u",
            lens.mid,(unsigned)(F(a,0x500)*100.f+.5f),(unsigned)(100.f*F(view,0x3c)+.5f),
            (int)zoom,visible,cuts,camera_write.used);
    }
#endif
    return result;
}
static bool hammer_camera_site(Word p,Word a,Word b,Word c,Word d){
    return U(p,8)==c&&U(p,12)==d&&((U(p,0)==a&&U(p,4)==b)||
           (U(p,0)==0xe51ff004&&U(p,4)&&!(U(p,4)&3)));
}
static bool install_hammer_view(void){
    Word start=base+0x21a90,end=base+0x22350;
    if(!hammer_camera_site(start,0xe92d4070,0xed2d8b10,0xe24dd008,0xe1a04000)||
       !hammer_camera_site(end,0xe92d4830,0xed2d8b04,0xe1a04000,0xe5d40a09))return false;
    if(!view_next)forge_hook_create((void*)start,(void*)begin_solve,(void**)&view_next);
    if(!finish_next)forge_hook_create((void*)end,(void*)hammer_view,(void**)&finish_next);
    return view_next&&finish_next;
}
