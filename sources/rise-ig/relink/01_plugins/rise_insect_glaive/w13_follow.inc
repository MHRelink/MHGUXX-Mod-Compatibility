/* The second finisher nominates one live monster. Never reuse a slot after
   a despawn or read a saved pointer before checking the active roster. */
static struct {
    Word target,uid,pose,map;
    float dx,dz,side,advance;
    float x,z,vx,vz,wing_x,wing_z,wx,wz;
    bool sampled,wing;
    bool active;
} chase;
static struct { Word target;bool armed; } dive_push;
static bool in_zone(Word a,Word m){
    Word pool=U(base,0x1851fe0);
    if(!pool||!m)return false;
    for(unsigned i=0;i<10;i++)if(U(pool,0x1c+i*4)==m)
        return B(m,0x1054)==B(a,0x1054)&&(int32_t)U(m,0x17b0)>0;
    return false;
}
#include "w13_part.inc"
static Word (*next_mount)(Word);
/* runtime.c dispatches only GU's automatic check here. Direct interaction
   requests (including Wyvern Riding) continue down the shared chain. */
static Word dance_mount(Word a){
    if(!a||a!=owner||ig_locked(a))return next_mount(a);
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    if(!(H(a,0x1404)&0x100)||drawn(a)||air.live||B(a,0x2505)||
       (U(a,0x2514)&0x400)||B(a,0x31e0)||forge_graphics_isMenuOpen()||menu_open()||
       !((g==1&&n<37)||(g==2&&n>=1&&n<=3)))return 0;
    Word p=pad();
    if(!p||((U(p,0x1d0)|U(p,0x1e0))&(0x100|X|Y|ROLL|R|ZR|ZL)))return 0;
    Word result=next_mount(a);
    TRACE("[ig] manual ride result=%u",result);
    return result;
}
static void follow_contact(Word a,Word target,unsigned req,Word h){
    if(node==4094&&req==43&&(aerial_count==1||aerial_count==2))
        remember_part(a,target,h);
    if(node==4137&&dive_push.armed&&!dive_push.target)dive_push.target=target;
    if(node!=4094||req!=43||aerial_count!=1||!in_zone(a,target))return;
    chase.sampled=chase.wing=false;
    chase.target=target;
    chase.uid=U(target,0x1428);
    chase.pose=U(target,0x494);
    chase.map=U(target,0x498);
}
static void follow_start(Word a,unsigned id,unsigned prev){
    if(id==4140){
        dive_push.armed=prev==4134;
        dive_push.target=0;
    }else if(!((id==4137&&prev==4140)||(id==4138&&prev==4137)||
               (id==4139&&(prev==4137||prev==4138)))){
        dive_push.armed=false;dive_push.target=0;
    }
    if(id!=4091&&id!=4134&&id!=4140&&id!=4137)part.stage=0;
    if(id==4091&&prev!=4134)part.stage=0;
    chase.active=false;
    if(id==4134&&prev==4094&&aerial_count==1)return;
    if(id==4091&&prev==4134&&aerial_count==2&&chase.target&&H(a,0x1410)>=50){
        unsigned yaw=H(a,0xfec);
        chase.dx=hm_hud_sine(yaw);chase.dz=hm_hud_sine(yaw+16384);
        chase.side=chase.advance=0;chase.active=true;
    }else chase.target=0;
}
/* Estimate translation separately from rotation of the struck volume.
   A reversal discards the old velocity rather than leading into the turn. */
static float lead_speed(float past,float diff,float dt){
    float now=clampf(diff/dt,-13.f,13.f);
    if(past*now<0.f)past=0.f;
    return past+(now-past)*clampf(.32f*dt,0.f,1.f);
}
static bool track_part(Word a,float dt){
    Word m=chase.target;
    if(!m||blocked()||!in_zone(a,m)||!chase.uid||U(m,0x1428)!=chase.uid||
       U(m,0x494)!=chase.pose||U(m,0x498)!=chase.map)return false;
    float x=F(m,0x40),z=F(m,0x48),px,pz;
    float dx=x-chase.x,dz=z-chase.z;
    bool step=chase.sampled&&dt<=4.f;
    if(step&&!(dx*dx+dz*dz<=1600.f*dt*dt))return false;
    chase.vx=step?lead_speed(chase.vx,dx,dt):0.f;
    chase.vz=step?lead_speed(chase.vz,dz,dt):0.f;
    bool valid=part_at(a,2,&px,&pz);
    float u=valid?px-x:0.f,v=valid?pz-z:0.f;
    step=step&&valid&&chase.wing;
    chase.wx=step?lead_speed(chase.wx,u-chase.wing_x,dt):0.f;
    chase.wz=step?lead_speed(chase.wz,v-chase.wing_z,dt):0.f;
    chase.wing_x=u;chase.wing_z=v;chase.wing=valid;
    chase.x=x;chase.z=z;chase.sampled=true;
    return true;
}
static void pursue(Word a,float f,float dt){
    if(!(dt>0.f))return;
    if(node==4134){
        if(chase.target&&!track_part(a,dt))chase.target=0;
        return;
    }
    if(!chase.active||node!=4091)return;
    float want=0,along=0;
    if(f<76.f&&track_part(a,dt)){
        float x=chase.x-F(a,0x40),z=chase.z-F(a,0x48);
        float front=x*chase.dx+z*chase.dz,side=x*chase.dz-z*chase.dx;
        if(front>60.f&&front<1250.f&&side*side<.36f*front*front){
            float t=clampf(front/9.f,0.f,76.f-f);
            float lateral=chase.vx*chase.dz-chase.vz*chase.dx;
            float wing=chase.wing_x*chase.dz-chase.wing_z*chase.dx;
            float turn=chase.wx*chase.dz-chase.wz*chase.dx;
            float lead=clampf(lateral*clampf(t,0.f,20.f),-150.f,150.f);
            float arc=clampf(turn*clampf(t,0.f,6.f),-42.f,42.f);
            side+=lead+clampf(wing*.75f+arc,-180.f,180.f);
            want=clampf(side*9.f/front,-2.25f,2.25f);
            along=clampf((chase.vx*chase.dx+chase.vz*chase.dz)*.45f,-1.2f,1.2f);
            if(previous<10.f&&f>=10.f)TRACE("[ig] predict lead=%d arc=%d front=%d",(int)lead,(int)arc,(int)front);
        }else chase.target=0;
    }else chase.target=0;
    float delta=clampf(want-chase.side,-.22f*dt,.22f*dt);
    float speed=clampf(along-chase.advance,-.12f*dt,.12f*dt);
    chase.side+=delta;chase.advance+=speed;
    F(a,0x1010)+=delta*chase.dz+speed*chase.dx;
    F(a,0x1018)+=speed*chase.dz-delta*chase.dx;
    if(!chase.target&&chase.side==0&&chase.advance==0)chase.active=false;
}
static Word (*next_body)(Word,Word,Word,Word);
static Word glaive_body(Word mgr,Word a,Word m,Word arg){
    if(!a||a!=owner||!m||m!=dive_push.target||!dive_push.armed||
       (node!=4137&&node!=4138&&node!=4139)||!bound(a)||B(a,0x31e0))
        return next_body(mgr,a,m,arg);
    float f=F(a,0x500);
    float blend=node==4139?clampf((f-24.f)/22.f,0.f,1.f):0.f;
    if(blend>=1.f)return next_body(mgr,a,m,arg);
    float x=F(a,0x1040),z=F(a,0x1048);
    Word result=next_body(mgr,a,m,arg);
    float dx=F(a,0x1040)-x,dz=F(a,0x1048)-z;
    float extent=wire_length(dx,0,dz),cap=.4f+8.f*blend*blend;
    if(extent*blend>cap)blend=cap/extent;
    if(extent>1.f)TRACE("[ig] push n=%u f=%u raw=%d pct=%d",node,(unsigned)f,(int)extent,(int)(blend*100));
    F(a,0x1040)=x+dx*blend;F(a,0x1048)=z+dz*blend;
    return result;
}
