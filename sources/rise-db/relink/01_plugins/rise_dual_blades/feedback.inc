/* Motion clocks and live contacts use separate queues. Hold the source
 * camera's additive offsets only between GU's final view and next update. */
#include "db_waves.h"
static struct {float hold;unsigned priority,sent;} motor;
static void rumble(Word a,unsigned type,unsigned priority){
    if(!a||a!=owner||type>=ARRAY_SIZE(db_waves)||!db_waves[type]||
       motor.sent>=priority||(motor.hold>0.f&&priority<motor.priority))return;
    Word driver=U(base,0x1896f5c),p=U(base,0x183cbfc);
    if(!driver||!B(driver,0x1c20)||!p||!U(p,0))return;
    const float gain[2]={1.f,1.f};
    const uint32_t *wave=db_waves[type];
    call(0xbac628,U(p,0),0,(Word)(uintptr_t)wave,(Word)(uintptr_t)gain);
    call(0xbac764,U(p,0),0,0,0);
    motor.sent=motor.priority=priority;
    motor.hold=wave[2]*.075f;
    TRACE("[db] rumble type=%u node=%u f=%u",type,node,(unsigned)F(a,0x500));
}
struct CameraKey {uint16_t mid,frame;uint8_t lane,curve;float span,near,x,y,z;};
struct PulseKey {uint16_t mid,frame;float span,hz,x,y,z,angle;};
#include "db_lens.h"
struct Lane {
    float src[3],end[3],now[3],age,span,ground;
    unsigned curve;
};
static struct {
    struct Lane lanes[3];
    struct PulseKey pulse;
    float age;
    unsigned mid,key,shock,area;
    bool enabled,busy;
} lens;
/* Smooth only the translation inherited from a moving attachment.
   Leave the player's camera direction and GU's terrain solution intact. */
static struct {
    float anchor[3],offset[3],inset,clearance,hold;
    unsigned area;
    bool following,pending;
} focus;
static void reset_focus(void){
    focus.following=focus.pending=false;focus.inset=focus.clearance=focus.hold=0;
    for(unsigned i=0;i<3;i++)focus.offset[i]=0;
}
/* error is the displacement since the last sample minus its offset.
   Keep the 60 Hz response under a late update. Applying dt*response
   all at once used to drop the entire offset on a 3-5 tick frame.
   Interpolate the actor, never the camera orientation or its raycast. */
static float focus_shift(float prior,float error,float response,float dt){
    if(dt==1.f)return error*(response-1.f);
    if(dt<1.f)return prior*(1.f-response*dt)-(error+prior)*(1.f-response);
    float velocity=(error+prior)/dt;
    while(dt>=1.f){prior=(prior-velocity)*(1.f-response);dt-=1.f;}
    return prior*(1.f-response*dt)-velocity*dt*(1.f-response);
}
static void attachment_focus(Word a,float dt){
    bool ours=bound(a),approach=ours&&thrust(node);
    bool attached=ours&&(approach||node==4316||node==4317||drilling(node)||
        (moves[node].mid==219&&drill.mark.target));
    if(focus.area!=B(a,0x1054)||!hud_visible||H(a,0x2506)>=64)reset_focus();
    if(!hud_visible||!dt)return;
    /* Frame a long back from above its plates. Only the length fixed
       on attachment matters. Never chase the waving head or tail. */
    float goal=ours&&(node==4316||node==4317)&&spine.live?(ride.limit-1250.f)/450.f:0.f;
    goal=goal<0.f?0.f:goal>1.f?1.f:goal;
    if(focus.hold>0.f){
        focus.hold-=dt;
        if(goal>focus.clearance)goal=focus.clearance;
    }
    float difference=goal-focus.clearance,change=dt/20.f;
    focus.clearance+=difference>change?change:difference< -change?-change:difference;
    if(!ours||(node!=4316&&node!=4317&&node!=4313))focus.inset=0;
    else if(focus.inset>0.f)focus.inset=focus.inset>dt*3.f?focus.inset-dt*3.f:0.f;
    if(!attached){
        /* Remember the last windup sample. Starting at the hit alone
           leaves an unsmoothed 75-unit dive followed by a dead stop. */
        focus.following=ours&&(moves[node].mid==212||moves[node].mid==221);
        focus.area=B(a,0x1054);
        for(unsigned j=0;j<3;j++){
            float v=focus_shift(focus.offset[j],-focus.offset[j],1.f/6.f,dt);
            focus.offset[j]=absolute(v)<.15f?0:v;
            focus.anchor[j]=F(a,0x40+4*j)+focus.offset[j];
        }
        return;
    }
    focus.area=B(a,0x1054);
    float sq=0,step[3];
    for(unsigned j=0;j<3;j++){
        float now=F(a,0x40+4*j);
        if(!focus.following)focus.anchor[j]=now+focus.offset[j];
        step[j]=now-focus.anchor[j];
        sq+=step[j]*step[j];
    }
    if(!(sq<450.f*450.f)){reset_focus();return;}
    focus.following=true;
    for(unsigned j=0;j<3;j++){
        float response=approach?.45f:j==1?.235f:.32f;
        float v=focus_shift(focus.offset[j],step[j],response,dt);
        float max=approach?92.f:j==1?74.f:66.f;
        focus.offset[j]=v>max?max:v< -max?-max:v;
        focus.anchor[j]=F(a,0x40+4*j)+focus.offset[j];
    }
}
static float curve(float u,unsigned k){
    if(u>=1)return 1;
    if(u<=0)return 0;
    float v=1-u;
    switch(k){
    case 1:return .5f-.5f*hm_hud_sine(16384+(unsigned)(32768*u));
    case 2:return hm_hud_sine((unsigned)(16384*u));
    case 3:return u*u*u;
    case 4:return 1-v*v;
    case 5:return 1-v*v*v*v;
    case 6:return u*u;
    default:return u;
    }
}
static void ramp(struct Lane *s,float x,float y,float z,float span,unsigned kind,float ground){
    for(unsigned i=0;i<3;i++)s->src[i]=s->now[i];
    s->end[0]=x;s->end[1]=y;s->end[2]=z;
    s->span=span;s->age=0;s->curve=kind;s->ground=ground;
}
static void release_camera(void){
    if(lens.mid)for(unsigned i=0;i<3;i++)ramp(lens.lanes+i,0,0,0,12,1,0);
    lens.mid=0;
}
static void camera_keys(float f){
    if(!lens.mid)return;
    while(lens.key<ARRAY_SIZE(camerakeys)){
        const struct CameraKey *q=camerakeys+lens.key;
        if(q->mid!=lens.mid||q->frame>f)break;
        lens.key++;
        if(q->lane==0&&q->mid>=212&&q->mid<=222){
            /* With GU's close camera the source -2 -> +1.2 switch is
               a 320-unit reversal. Ease through it across the windup,
               thrust, attachment and release without a one-frame cut. */
            float span=q->mid==212?26:q->mid<=215?15:q->frame>=40?20:19;
            if(q->mid==214||q->mid==215)span=9;
            ramp(lens.lanes,q->x,q->y*.42f,q->z*.32f,span,1,0);
        }else ramp(lens.lanes+q->lane,q->x,q->y,q->z,q->span,q->curve,q->near*100.f);
        TRACE("[db] camera mid=%u frame=%u track=%u",q->mid,q->frame,q->lane);
    }
    while(lens.shock<ARRAY_SIZE(pulsekeys)){
        const struct PulseKey *p=pulsekeys+lens.shock;
        if(p->mid!=lens.mid||p->frame>f)break;
        lens.shock++;
        lens.pulse=*p;lens.age=0;
        if(p->mid==219){
            lens.pulse.span=10.f;
            lens.pulse.angle=0;
            lens.pulse.x*=.42f;lens.pulse.y*=.55f;
        }
        TRACE("[db] shake mid=%u frame=%u",p->mid,p->frame);
    }
}
static void camera_start(Word a,unsigned m,float entry,float frame){
    release_camera();
    lens.area=B(a,0x1054);
    lens.mid=m;lens.key=lens.shock=0;
    while(lens.key<ARRAY_SIZE(camerakeys)&&camerakeys[lens.key].mid<m)lens.key++;
    while(lens.shock<ARRAY_SIZE(pulsekeys)&&(pulsekeys[lens.shock].mid<m||
        (pulsekeys[lens.shock].mid==m&&pulsekeys[lens.shock].frame<entry)))lens.shock++;
    camera_keys(frame);
}
/* Contact classes 0 and 1 are small secondary impulses. Strong timeline
   events (e.g. the Spiral Slash finisher) keep priority over them. */
static void contact_feedback(Word a,const struct Strike *s){
    if(s->pad!=255&&(!rapid_chain(node)||motor.hold<=0.f))rumble(a,s->pad,2);
    if(rapid_chain(node))return;
    if(s->cam<0||s->cam>1||lens.age<lens.pulse.span)return;
    lens.pulse=(struct PulseKey){0,0,10,10,.01f,s->cam?.09f:.045f,0,0};
    lens.age=0;
}
static void feedback_tick(Word a,float dt){
    motor.sent=0;
    if(motor.hold>0)motor.hold-=dt;
    if(lens.area!=B(a,0x1054)){lens.enabled=false;reset_focus();return;}
    /* The world update precedes the final physics integration. Sampling
       the actor there would apply the *previous* frame's correction. */
    focus.pending=true;
    lens.busy=false;
    if(focus.offset[0]||focus.offset[1]||focus.offset[2]||focus.inset>0.f||focus.clearance>0.f)lens.busy=true;
    if(lens.age<lens.pulse.span){lens.busy=true;lens.age+=dt;}
    for(unsigned i=0;i<3;i++){
        struct Lane *s=lens.lanes+i;
        s->age+=dt;
        float t=s->span>0?curve(s->age/s->span,s->curve):1.f;
        for(unsigned j=0;j<3;j++){
            s->now[j]=t>=1?s->end[j]:s->src[j]+t*(s->end[j]-s->src[j]);
            if(s->now[j]!=0.f)lens.busy=true;
        }
    }
    lens.enabled=lens.busy&&hud_visible;
}
static Call old_camera_begin,old_camera_end;
/* Last view of the local hunter, for clipping world-space silk well
   before the wide glow crosses the camera near plane. */
static struct {Word actor;unsigned area;float eye[3],forward[3];} thread_view;
static void thread_camera(Word a,Word view){
    float v[3],q=0;
    for(unsigned j=0;j<3;j++){
        v[j]=F(view,0x60+4*j)-F(view,0x40+4*j);
        q+=v[j]*v[j];
    }
    thread_view.actor=0;
    if(!(q>100.f&&q<25000000.f))return;
    float inv=1.f/pin_length(q);
    for(unsigned j=0;j<3;j++){
        thread_view.eye[j]=F(view,0x40+4*j);
        thread_view.forward[j]=v[j]*inv;
    }
    thread_view.actor=a;thread_view.area=B(a,0x1054);
}
static struct {
    Word view;
    float old[10],added[10];
    bool logged;
} published;
static const unsigned component[]={0x3c,0x40,0x44,0x48,0x50,0x54,0x58,0x60,0x64,0x68};
static void undo_camera(Word view){
    if(!view||view!=published.view)return;
    for(unsigned i=0;i<ARRAY_SIZE(component);i++){
        if(F(view,component[i])==published.added[i])F(view,component[i])=published.old[i];
    }
    published.view=0;
}
static Word read_camera(Word view,Word b,Word c,Word d){
    undo_camera(view);
    return old_camera_begin(view,b,c,d);
}
static bool sight(Word a,const float *from,const float *to){
    typedef unsigned (*Ray)(Word,const float*,const float*,unsigned,float*,float*,unsigned,unsigned);
    _Alignas(16) float hit[4]={0},normal[4]={0};
    if(((Ray)(uintptr_t)(base+0x49d00))(a,from,to,lens.area,hit,normal,0,16)!=1)return true;
    float x=hit[0]-to[0],y=hit[1]-to[1],z=hit[2]-to[2];
    return x*x+y*y+z*z<=36.f;
}
static bool fit_view(Word a,Word view,const float *eye,float *next,float *aim){
    if(!focus.inset&&sight(a,eye,next)&&sight(a,aim,next))return true;
    if((node!=4316&&node!=4317&&!(node==4313&&focus.inset))||!bound(a))return false;
    /* First move along the view axis. A wall may constrain the eye
       without requiring a sideways jump of both eye and target. */
    float depth=wire_length(next[0]-aim[0],next[1]-aim[1],next[2]-aim[2]);
    if(depth>160.f){
        float inset=focus.inset>0.f?focus.inset:8.f;
        for(unsigned k=0;k<5;k++){
            if(inset>depth-160.f)inset=depth-160.f;
            float pos[3];
            for(unsigned j=0;j<3;j++)pos[j]=next[j]+(aim[j]-next[j])*inset/depth;
            if(sight(a,eye,pos)&&sight(a,aim,pos)){
                if(inset>focus.inset)TRACE("[db] camera clipped node=%u inset=%d",node,(int)inset);
                focus.inset=inset;
                for(unsigned j=0;j<3;j++)next[j]=pos[j];
                return true;
            }
            if(inset>=depth-160.f||inset>=72.f)break;
            inset+=8.f*(1u<<k);
            if(inset>72.f)inset=72.f;
        }
    }
    /* A narrow corner may also block the lateral move from GU's
       solved eye. Reduce only the additional translation there. */
    focus.inset=0;
    if(sight(a,eye,next)&&sight(a,aim,next))return true;
    for(unsigned k=1;k<=3;k++){
        for(unsigned j=0;j<3;j++){
            next[j]=.5f*(eye[j]+next[j]);
            aim[j]=.5f*(F(view,0x60+4*j)+aim[j]);
            focus.offset[j]*=.5f;
            focus.anchor[j]=F(a,0x40+4*j)+focus.offset[j];
        }
        if(sight(a,eye,next)&&sight(a,aim,next)){
            TRACE("[db] camera clipped node=%u divide=%u",node,1u<<k);
            return true;
        }
    }
    reset_focus();
    return false;
}
static float weight(Word a,struct Lane *s){
    if(!s->ground)return 1;
    float t=(F(a,0x44)-F(a,0x10f0))/s->ground;
    return t<=0?0:t>=1?1:t;
}
static Word show_camera(Word view,Word b,Word c,Word d){
    Word result=old_camera_end(view,b,c,d);
    Word a=owner;
#ifdef DB_TRACE
    if(a&&view&&U(view,0x85c)==a&&node&&
       ((node>=4313&&node<=4317)||node==4171||node==4170||thrust(node)||drilling(node)||
        moves[node].mid==212||moves[node].mid==219||moves[node].mid==221))
        TRACE("[db] view n=%u f=%d eye=%d,%d,%d aim=%d,%d,%d y=%d k=%d",node,(int)(F(a,0x500)*10.f),
            (int)F(view,0x40),(int)F(view,0x44),(int)F(view,0x48),
            (int)F(view,0x60),(int)F(view,0x64),(int)F(view,0x68),(int)F(a,0x44),
            (int)(100.f*lens.lanes[0].now[2]));
#endif
    if(!a||!view||published.view||U(view,0x85c)!=a||lens.area!=B(a,0x1054)||blocked()||!hud_visible)return result;
    thread_camera(a,view);
    if(focus.pending){
        focus.pending=false;
        attachment_focus(a,delta(a));
    }
    if(!lens.enabled&&!focus.offset[0]&&!focus.offset[1]&&!focus.offset[2]&&!focus.clearance)return result;
    float fov=F(view,0x3c);
    if(!(fov>15.f&&fov<105.f))return result;
    _Alignas(16) float eye[4]={0},next[4]={0},aim[4]={0};
    float square=0;
    for(unsigned j=0;j<3;j++){
        eye[j]=F(view,0x40+4*j);
        aim[j]=F(view,0x60+4*j);
        float x=eye[j]-aim[j];square+=x*x;
    }
    if(!(square>=6400.f&&square<25000000.f))return result;
    float length=pin_length(square),x=eye[0]-aim[0],z=eye[2]-aim[2],flat=pin_length(x*x+z*z);
    if(!(flat>1))return result;
    float right[3]={z/flat,0,-x/flat},y[3]={0,1,0};
    const struct PulseKey *p=&lens.pulse;
    float w=lens.age<p->span?(1.f-lens.age/p->span)*hm_hud_sine(16384u+(unsigned)(lens.age*p->hz*(65536.f/60.f))):0.f;
    float roll=p->angle*.0174532925f*w;
    float camera=100.f*weight(a,lens.lanes),target=100.f*weight(a,lens.lanes+1);
    float zoom=camera*lens.lanes[0].now[2];
    if(length+zoom<160.f)zoom=length>160.f?160.f-length:0;
    float up[3];
    for(unsigned j=0;j<3;j++){
        float away=(eye[j]-aim[j])/length;
        float pulse=14.f*w*(right[j]*p->x+y[j]*p->y+away*p->z);
        float change=target*(right[j]*lens.lanes[1].now[0]+y[j]*lens.lanes[1].now[1]+away*lens.lanes[1].now[2])+pulse+focus.offset[j];
        next[j]=eye[j]+change+zoom*away+camera*(right[j]*lens.lanes[0].now[0]+y[j]*lens.lanes[0].now[1]);
        aim[j]+=change;
        up[j]=F(view,0x50+4*j)+right[j]*roll;
    }
    if(next[1]<F(a,0x10f0)+20.f&&next[1]<eye[1])next[1]=eye[1];
    if(!fit_view(a,view,eye,next,aim))return result;
    if(focus.clearance>0.f){
        /* Preserve the target point, azimuth and manual pitch control.
           Pull in the extra view before sacrificing GU's terrain fix. */
        /* GU retracts the solved camera from ~490 towards ~215 near
           rock faces. Yield that space before a ray hits the wall.
           Leave close camera settings alone and recover gradually. */
        float room=(length-280.f)/210.f;
        if(room<focus.clearance)focus.clearance=room>0.f?room:0.f;
        float requested=focus.clearance;
        focus.clearance=0;
        for(unsigned k=4;k&&requested>0.f;k--){
            float amount=requested*(.25f*k),lift=amount*flat/length;
            _Alignas(16) float pos[4]={next[0]+75.f*x/length*lift,next[1]+152.f*lift,
                                      next[2]+75.f*z/length*lift,0};
            if(sight(a,next,pos)&&sight(a,aim,pos)){
                for(unsigned j=0;j<3;j++)next[j]=pos[j];
                focus.clearance=amount;
                break;
            }
        }
        if(focus.clearance<requested){
            focus.hold=8.f;
            TRACE("[db] camera clipped node=%u lift=%u",node,(unsigned)(focus.clearance*100));
        }
    }
    float add=lens.lanes[2].now[0]*weight(a,lens.lanes+2);
    published.view=view;
    for(unsigned i=0;i<ARRAY_SIZE(component);i++){
        published.old[i]=F(view,component[i]);
        published.added[i]=i==0?fov+add:i<=3?next[i-1]:i<=6?up[i-4]:aim[i-7];
        F(view,component[i])=published.added[i];
    }
    thread_camera(a,view);
    if(!published.logged){
        published.logged=true;
        TRACE("[db] final view actor=%x fov100=%u deltaY=%d deltaZ=%d",a,(unsigned)(100*(fov+add)),(int)(next[1]-eye[1]),(int)(next[2]-eye[2]));
    }
    TRACE("[db] view applied n=%u eye=%d,%d,%d aim=%d,%d,%d",node,
        (int)next[0],(int)next[1],(int)next[2],(int)aim[0],(int)aim[1],(int)aim[2]);
    return result;
}
static Word camera_with_effects(Word view,Word b,Word c,Word d){
    Word result=show_camera(view,b,c,d);
    fx_camera(view);
    return result;
}
static bool camera_site(Word address,Word first,Word second){
    return (U(address,0)==first&&U(address,4)==second)||
        (U(address,0)==0xe51ff004&&U(address,4)&&!(U(address,4)&3));
}
static void install_lens(void){
    if(!camera_site(base+0x21a90,0xe92d4070,0xed2d8b10)||!camera_site(base+0x22350,0xe92d4830,0xed2d8b04))return;
    forge_hook_create((void*)(base+0x21a90),(void*)read_camera,(void**)&old_camera_begin);
    if(old_camera_begin)forge_hook_create((void*)(base+0x22350),(void*)camera_with_effects,(void**)&old_camera_end);
}
