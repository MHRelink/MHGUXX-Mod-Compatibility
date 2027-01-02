/* The second finisher nominates one live monster. Never reuse a slot after
   a despawn or read a saved pointer before checking the active roster. */
static struct {
    Word target,uid,pose,map;
    float dx,dz,side,advance,lateral,turn_age;
    float x,z,vx,vz,wing_x,wing_z,wx,wz;
    unsigned resample;
    bool sampled,wing;
    bool active,forward,back,sprint;
    float origin_x,origin_z,burst,step_x,step_z;
} chase;
static struct { Word target;bool armed,settle;float remaining,x,z; } dive_push;
static bool in_zone(Word a,Word m){
    Word pool=U(base,0x1851fe0);
    if(!pool||!m)return false;
    for(unsigned i=0;i<10;i++)if(U(pool,0x1c+i*4)==m)
        return B(m,0x1054)==B(a,0x1054)&&(int32_t)U(m,0x17b0)>0;
    return false;
}
#include "w13_part.inc"
/* Only a genuine enhanced second or third hit can arm the handoff. Keep the
   actor identity, not an unchecked pointer to a former roster slot. */
static struct {
    Word target,uid,pose,map;
    unsigned dance;
    float x,z,vx,vz,age;
    bool continuous;
} handoff;
static bool same_finish(Word a){
    Word m=handoff.target;
    return in_zone(a,m)&&handoff.uid&&U(m,0x1428)==handoff.uid&&
        U(m,0x494)==handoff.pose&&U(m,0x498)==handoff.map;
}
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
static void settle_impact(Word a,float f,float dt){
    if(!dive_push.settle||node!=4139||!(dt>0.f))return;
    float x=dive_push.x-F(a,0x40),z=dive_push.z-F(a,0x48);
    float d=wire_length(x,0,z);
    if(f>=24.f||!(d<64.f)||B(a,0x31e0)||blocked()||H(a,0x1410)>=50||
       !in_zone(a,dive_push.target)){
        dive_push.settle=false;
        return;
    }
    /* Add a bounded horizontal impulse to the ground pass only. */
    if(d>2.f){
        float k=clampf((d-2.f)*.42f,0.f,5.f)*clampf(dt,0.f,1.f)/d;
        F(a,0x1040)+=x*k;F(a,0x1048)+=z*k;
    }
}
static void impact_step(Word a,float f,float dt){
    if(!dive_push.armed||!dive_push.target||dive_push.remaining<=0.f)return;
    if((node!=4137&&node!=4138&&node!=4139)||(node==4139&&f>=36.f)||
       B(a,0x31e0)||blocked()){
        dive_push.remaining=0.f;return;
    }
    if(F(a,0x2b40)>=0.f&&F(a,0x2b40)<3.f)F(a,0x2b40)=3.f;
    dive_push.remaining-=dt;
}
/* GU may resolve enhanced strike 43 after its motion has advanced.
   4085 also carries unenhanced strike 12, which must stay independent. */
static bool enhanced_finish(unsigned id){
    return id==4094||id==4092||id==4085;
}
static void aerial_flash(Word a,Word h,bool dive);
static void follow_contact(Word a,Word target,unsigned req,Word h){
    bool finish=enhanced_finish(node)&&req==43&&(aerial_count==1||aerial_count==2);
    if(enhanced_finish(node)&&req==43&&aerial_count<AERIAL_LIMIT)
        aerial_flash(a,h,false);
    if(finish)
        remember_part(a,target,h);
    if(finish&&in_zone(a,target)){
        handoff.dance=aerial_count+1;
        handoff.target=target;handoff.uid=U(target,0x1428);
        handoff.pose=U(target,0x494);handoff.map=U(target,0x498);
        handoff.x=F(target,0x40);handoff.z=F(target,0x48);
        handoff.age=handoff.vx=handoff.vz=0.f;handoff.continuous=true;
    }
    /* The ordinary grounded opener has no dance guard, but its confirmed
       req 19 still owns the same piercing effect. */
    if(node==4137&&req==19&&target)aerial_flash(a,h,true);
    if(node==4137&&dive_push.armed&&!dive_push.target&&target){
        dive_push.target=target;
        dive_push.remaining=84.f;
        impact_step(a,0.f,0.f);
        TRACE("[ig] impact guard=%d",(int)dive_push.remaining);
    }
    if(!enhanced_finish(node)||req!=43||aerial_count!=1||!in_zone(a,target))return;
    chase.resample=0;
    chase.sampled=chase.wing=false;
    chase.target=target;
    chase.uid=U(target,0x1428);
    chase.pose=U(target,0x494);
    chase.map=U(target,0x498);
}
static void follow_start(Word a,unsigned id,unsigned prev){
    bool bounce=id==4134&&enhanced_finish(prev)&&aerial_count+1==handoff.dance;
    bool follow=prev==4134&&aerial_count==handoff.dance&&
        ((id==4091&&aerial_count==2)||(id==4140&&aerial_count==3));
    if(!bounce&&!follow)handoff.target=0;
    dive_push.settle=id==4139&&dive_push.armed&&dive_push.target&&
        (prev==4137||prev==4138);
    if(dive_push.settle){
        dive_push.x=F(a,0x40);dive_push.z=F(a,0x48);
    }
    if(id==4140){
        dive_push.armed=prev==4134;
        dive_push.target=0;
    }else if(!((id==4137&&prev==4140)||(id==4138&&prev==4137)||
               (id==4139&&(prev==4137||prev==4138)))){
        dive_push.armed=false;dive_push.target=0;
    }
    if(id!=4091&&id!=4134&&id!=4140&&id!=4137)part.stage=0;
    if(id==4091&&prev!=4134)part.stage=0;
    chase.active=chase.back=chase.sprint=false;
    chase.burst=0.f;
    if(id==4134&&enhanced_finish(prev)&&aerial_count==1)return;
    if(id==4091&&prev==4134&&aerial_count==2&&chase.target&&H(a,0x1410)>=50){
        unsigned yaw=H(a,0xfec);
        chase.forward=(uint16_t)(H(a,0x140c)-0x4000+4096)<=8192;
        chase.dx=hm_hud_sine(yaw);chase.dz=hm_hud_sine(yaw+16384);
        chase.side=chase.advance=chase.lateral=0;chase.turn_age=20.f;chase.active=true;
    }else chase.target=0;
}
/* Estimate translation separately from rotation of the struck volume.
   A reversal discards the old velocity rather than leading into the turn. */
static float lead_speed(float past,float diff,float dt){
    float now=clampf(diff/dt,-13.f,13.f);
    if(past*now<0.f)past=0.f;
    return past+(now-past)*clampf(.32f*dt,0.f,1.f);
}
static void dance_bridge(Word a,float dt){
    if(!handoff.target||aerial_count!=handoff.dance||!(dt>0.f))return;
    if(blocked()||!same_finish(a)||B(a,0x31e0)){
        handoff.target=0;return;
    }
    /* Refresh only a short native timer. Never discard pending damage
       or overwrite a longer existing timer. Stop after the transition. */
    handoff.age+=dt;
    /* Late A on the return arc can be ~104 steps after the second bounce.
       Directional pursuit may end earlier, including on neutral input. */
    bool second=handoff.dance==2;
    bool startup=node==(second?4091:4140)&&air.age<=12.f;
    if(handoff.age<=(second?120.f:66.f)&&(node==4134||startup)&&
       F(a,0x2b40)>=0.f&&F(a,0x2b40)<2.f)F(a,0x2b40)=2.f;
    if(second||node!=4134||!handoff.continuous)return;
    float x=F(handoff.target,0x40),z=F(handoff.target,0x48);
    float dx=x-handoff.x,dz=z-handoff.z;
    if(!(dt<=4.f&&dx*dx+dz*dz<104.f*104.f*dt*dt)){
        handoff.continuous=false;return;
    }
    handoff.vx=lead_speed(handoff.vx,dx,dt);
    handoff.vz=lead_speed(handoff.vz,dz,dt);
    handoff.x=x;handoff.z=z;
}
static bool track_part(Word a,float dt){
    Word m=chase.target;
    if(!m||blocked()||!in_zone(a,m)||!chase.uid||U(m,0x1428)!=chase.uid||
       U(m,0x494)!=chase.pose||U(m,0x498)!=chase.map)return false;
    float x=F(m,0x40),z=F(m,0x48),px,pz;
    float dx=x-chase.x,dz=z-chase.z;
    bool step=chase.sampled&&dt<=4.f;
    bool intercept=node==4091&&chase.active&&(chase.forward||chase.back);
    float max_step=(node==4134?80.f:intercept?104.f:40.f)*dt;
    if(intercept&&step&&dx*dx+dz*dz>32.f*32.f*dt*dt){
        if(dx*chase.step_x+dz*chase.step_z<=0.f)chase.burst=0.f;
        chase.burst+=clampf(dt,0.f,1.f);
        chase.step_x=dx;chase.step_z=dz;
        if(chase.burst>=3.f)chase.sprint=true;
    }else chase.burst=0.f;
    if(step&&!(dx*dx+dz*dz<=max_step*max_step)){
        if(node!=4134||!(dx*dx+dz*dz<180.f*180.f))return false;
        /* Drop stale velocity during a hitch, not the live target. */
        step=false;
        chase.resample=3;
        TRACE("[ig] resample shift=%d dt100=%d",(int)wire_length(dx,0,dz),(int)(dt*100));
    }else if(chase.resample){
        if(node!=4134)return false;
        chase.resample--;
    }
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
/* A forward stick also opts into a lateral intercept on the same monster.
   The slash still has its original cut frame and contact geometry. */
static void reach_pass(Word a,const struct Move *m){
    if(!chase.active||!m->cut)return;
    if(!track_part(a,1.f)){
        chase.target=0;chase.active=false;
        return;
    }
    float x=chase.x-F(a,0x40),z=chase.z-F(a,0x48);
    float front=x*chase.dx+z*chase.dz,d=wire_length(x,0,z);
    bool forward=(uint16_t)(H(a,0x140c)-0x4000+4096)<=8192;
    bool lateral=forward&&front>-.17f*d&&front<=.66f*d&&d>180.f;
    /* Use the launch gap, which can be tens of units longer than the
       first sample after launch. Avoid a speed discontinuity near 390. */
    float scale=F(chase.target,0x60);
    bool low=scale>0.f&&scale<.85f;
    bool close=forward&&d>100.f&&d<(low?520.f:390.f)&&front>-.50f*d;
    TRACE("[ig] intercept front=%d d=%d stick=%u",(int)front,(int)d,H(a,0x140c));
    if(!(d<2300.f&&(close||lateral||(d>920.f&&front>.66f*d))))return;
    x+=clampf(chase.vx*14.f,-130.f,130.f);
    z+=clampf(chase.vz*14.f,-130.f,130.f);
    uint16_t yaw=wire_aim_heading(x,z,H(a,0xfec));
    float speed=clampf((wire_length(x,0,z)+(close?205.f:130.f))/m->cut,
                       close?3.8f:lateral?5.f:9.f,21.f);
    face(a,yaw);
    chase.dx=hm_hud_sine(yaw);chase.dz=hm_hud_sine(yaw+16384);
    F(a,0x1010)=speed*chase.dx;F(a,0x1018)=speed*chase.dz;
    TRACE("[ig] reach gap=%d speed100=%d",(int)d,(int)(speed*100));
}
static void pursue(Word a,float f,float dt){
    if(!(dt>0.f))return;
    if(node==4134){
        if(chase.target&&!track_part(a,dt))chase.target=0;
        return;
    }
    if(!chase.active||node!=4091)return;
    float want=0,along=0,rate=.22f;
    if(f<76.f&&track_part(a,dt)){
        /* Follow a confirmed dash even if it crosses behind the launch
           line. The return pass only adjusts after real translation. */
        if(chase.sprint||chase.back){
            /* New velocity replaces both components of the old assist.
               Never unwind that old correction on a subsequent frame. */
            chase.side=chase.advance=0.f;
            float mx=chase.x-chase.origin_x,mz=chase.z-chase.origin_z;
            if(!chase.sprint&&mx*mx+mz*mz<48.f*48.f)return;
            float rx=chase.x-F(a,0x40),rz=chase.z-F(a,0x48);
            float gap=wire_length(rx,0,rz);
            if(!(gap>100.f&&gap<2300.f)){chase.active=false;return;}
            float lead=clampf(88.f-f,0.f,chase.sprint?9.f:14.f);
            rx+=lead*chase.vx;rz+=lead*chase.vz;
            float d=wire_length(rx,0,rz);
            if(!(d>1.f))return;
            float outgoing=clampf((rx*chase.vx+rz*chase.vz)/d,0.f,12.f);
            float speed=clampf((d+155.f)/(88.f-f)+outgoing*.75f,3.65f,
                               chase.sprint?24.f:gap>650.f?26.f:13.f);
            float vx=F(a,0x1010),vz=F(a,0x1018);
            float sx=rx*speed/d-vx,sz=rz*speed/d-vz;
            float delta=wire_length(sx,0,sz),limit=(chase.sprint?2.2f:.65f)*dt;
            float k=delta>limit?limit/delta:1.f;
            F(a,0x1010)=vx+sx*k;F(a,0x1018)=vz+sz*k;
            return;
        }
        float x=chase.x-F(a,0x40),z=chase.z-F(a,0x48);
        float front=x*chase.dx+z*chase.dz,side=x*chase.dz-z*chase.dx;
        /* A short excursion outside the cone used to cancel the entire
           approach. Retain the verified target until it actually passes. */
        if(front>60.f&&front<2300.f&&side*side<(chase.forward?1.44f:.36f)*front*front){
            float t=clampf(front/9.f,0.f,76.f-f);
            float lateral=chase.vx*chase.dz-chase.vz*chase.dx;
            float wing=chase.wing_x*chase.dz-chase.wing_z*chase.dx;
            float turn=chase.wx*chase.dz-chase.wz*chase.dx;
            if(lateral*chase.lateral<0.f&&
               (lateral>1.f||lateral<-1.f)){
                chase.turn_age=0.f;
                TRACE("[ig] redirect f=%d side=%d speed100=%d",(int)f,(int)side,(int)(lateral*100));
            }
            if(lateral>1.f||lateral<-1.f)chase.lateral=lateral;
            chase.turn_age+=dt;
            float lead=clampf(lateral*clampf(t,0.f,clampf(6.f+chase.turn_age,6.f,20.f)),-150.f,150.f);
            float arc=clampf(turn*clampf(t,0.f,6.f),-42.f,42.f);
            side+=lead+clampf(wing*.75f+arc,-180.f,180.f);
            float cap=2.25f;
            if(chase.forward){
                float cross=lateral<0.f?-lateral:lateral;
                cap+=clampf(cross*.28f,0.f,2.f);
                rate=chase.turn_age<9.f||side*chase.side<0.f?.72f:.36f;
            }
            want=clampf(side*9.f/front,-cap,cap);
            along=clampf((chase.vx*chase.dx+chase.vz*chase.dz)*.45f,-1.2f,1.2f);
            if(previous<10.f&&f>=10.f)TRACE("[ig] predict lead=%d arc=%d front=%d",(int)lead,(int)arc,(int)front);
        }else if(front<=0.f||front>=2300.f)chase.target=0;
    }else chase.target=0;
    float delta=clampf(want-chase.side,-rate*dt,rate*dt);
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
    float blend=node==4139?clampf((f-32.f)/18.f,0.f,1.f):0.f;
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
