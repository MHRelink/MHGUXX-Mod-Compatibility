static struct Flight {
    bool live,steered;
    unsigned jump;
    float original,used,age;
    unsigned guard;
    float fall_age;
    bool released;
} air;
static bool touched(Word a){
    return F(a,0x44)<=F(a,0x10f0)+1.f&&F(a,0x1014)<=0;
}
static bool landing_due(Word a,float age){
    return air.live&&age>1.f&&(!B(a,0x2505)||touched(a));
}
/* FallOverLoopCheck.start in 16.0.1 sets 0x45610000 (3600 frames).
   Preserve one parent timer across clips. A new flight or an explicit
   restart on the child gets a new timer. Only a valid GU flight above
   its floor can outlive the ordinary stall cap. */
static unsigned fall_enter(unsigned id){
    unsigned guard=id>=2423&&id<=2425?IG_DIVE_GUARD:
                   id<ARRAY_SIZE(move_index)?fall_guard[move_index[id]]:0;
    if(guard!=air.guard){air.guard=guard;air.fall_age=0.f;}
    return guard;
}
static bool fall_timeout(Word a,unsigned id,float dt,bool stalled){
    unsigned guard=fall_enter(id);
    if(guard)air.fall_age+=dt;
    bool invalid=!guard||B(a,0x2505)!=2||!__builtin_isfinite(F(a,0x44))||
                 !__builtin_isfinite(F(a,0x10f0))||!(F(a,0x44)>F(a,0x10f0)+1.f);
    if(air.fall_age<3600.f&&(!stalled||!invalid))return false;
    /* Native 4/1 is also the ordinary ledge entry. Do not immediately
       turn this same emergency handoff into a fresh jump. */
    air.released=true;
    TRACE("[ig] fall timeout n=%u guard=%u age=%u",id,guard,(unsigned)air.fall_age);
    return true;
}
static void impulse(Word a,unsigned heading,float up,float ahead,float gravity){
    if(!air.live){
        air.jump=B(a,0x2505)?0:B(a,0x2ed3);
        air.original=F(a,0x1024);
        air.guard=0;air.fall_age=0.f;
    }
    air.live=true;air.steered=false;air.age=0.f;
    air.released=false;
    B(a,0x2505)=2;B(a,0x2ed3)=1;
    F(a,0x1010)=hm_hud_sine(heading)*ahead;F(a,0x1014)=up;
    F(a,0x1018)=hm_hud_sine(heading+16384)*ahead;
    F(a,0x1024)=air.used=gravity;
    TRACE("[ig] launch node=%u frame=%u up100=%d forward100=%d gravity1000=%d height=%d",node,
        (unsigned)F(a,0x500),(int)(up*100),(int)(ahead*100),(int)(gravity*1000),(int)F(a,0x44));
}
static void stop_air(Word a,bool land){
    if(!air.live)return;
    air.live=false;
    air.guard=0;air.fall_age=0.f;
    if(F(a,0x1024)==air.used)F(a,0x1024)=air.original;
    if(land||B(a,0x2505)==2){
        if(B(a,0x2ed3)==1)B(a,0x2ed3)=air.jump;
        if(land){
            B(a,0x2505)=0;
            F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        }
    }
}
/* A handler later in the chain can run another floor query or finish
   a transfer before returning. Keep the faces and flags per call. */
static struct FloorQuery {
    Word actor,stage,world,roster,idx,gear,resource,library,source;
    uint8_t area;
    bool requested,dropped,kept;
} *floor_query;
static bool floor_same(Word a,const struct FloorQuery *q){
    if(!q||!a||a!=q->actor||a!=owner||q->source!=node||q->library!=bank||
       q->stage!=U(base,0x188ca48)||q->world!=U(base,0x21270e0)||
       q->roster!=U(base,0x1885b58)||q->idx!=U(q->stage,0x30))return false;
    return U(a,0)==base+VT&&q->area==B(a,0x1054)&&q->gear==U(a,0x13c4)&&
           q->resource==U(a,0xf18)&&bound(a);
}
static Word floor_check(Word a,Word b,Word c,Word d){
    struct FloorQuery *outer=floor_query;
    floor_query=0;
    if(!a||a!=owner||ig_locked(a)||!bound(a)){
        Word result=call(0x2e846c,a,b,c,d);
        floor_query=outer;
        return result;
    }
    stair_restore(a);
    bool jump=air.live&&B(a,0x2505)==2;
    uint8_t old=B(a,0x2ed3);
    if(jump)B(a,0x2ed3)=0;
    Word stage=U(base,0x188ca48);
    struct FloorQuery query={a,stage,U(base,0x21270e0),U(base,0x1885b58),
        U(stage,0x30),U(a,0x13c4),U(a,0xf18),bank,node,B(a,0x1054),
        U(a,0x2500)&1,U(a,0x2510)&0x08000000u,false};
    floor_query=&query;
    Word result=call(0x2e846c,a,b,c,d);
    floor_query=outer;
    if((jump||query.kept||stair_context(a))&&floor_same(a,&query)&&!ig_locked(a)){
        stair_lift(a);
        if(query.kept&&!query.dropped)U(a,0x2510)&=~0x08000000u;
        if(jump&&air.live&&B(a,0x2505)==2&&!B(a,0x2ed3))B(a,0x2ed3)=old;
    }
    return result;
}
static bool keep_floor(Word a,Word g,Word n,Word p){
    if(g!=4||n!=1||p||!floor_same(a,floor_query)||
       air.live||B(a,0x2505)!=2||roll_id(node))return false;
    float height=F(a,0x44)-F(a,0x10f0);
    if(!(height>30.f&&height<=120.f))return false;
    F(a,0x44)=F(a,0x10f0);F(a,0x1014)=0.f;B(a,0x2505)=0;
    floor_query->kept=true;
    if(!floor_query->requested)U(a,0x2500)&=~1u;
    TRACE("[ig] small drop=%d node=%u",(int)height,node);
    return true;
}

static float clampf(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
static float root_at(float t){
    unsigned last=length[clip]-1,i=(unsigned)clampf(t,0.f,last),idx=rootBase[clip]+i;
    float v=rootY[idx];
    if(i<last)v+=clampf(t-i,0,1)*(rootY[idx+1]-v);
    return v*.1f;
}
/* A turn is authored on the hips. During the clip GU keeps its starting
   world frame. Resolve a neutral exit in the actor's current pose. */
static uint16_t pose_heading(Word a,float f){
    unsigned yaw=H(a,0xfec);
    switch(node){
    case 33:case 34:case 1921:case 1922:case 1927:
    case 921:case 922:case 923:case 924:
    case 1908:case 1909:case 1910:case 1913:case 1914:case 1915:
    case 1916:case 1917:case 1918:case 1923:case 1924:case 1925:
    case 4176:case 4177:case 4157:break;
    default:return yaw;
    }
    unsigned last=length[clip]-1,i=(unsigned)clampf(f,0,last),idx=yawBase[clip]+i;
    float rot=rootYaw[idx];
    if(i<last)rot+=clampf(f-i,0,1)*(rootYaw[idx+1]-rot);
    return yaw+(int)rot;
}
static void reset_jump(void){dances=aerial_count=slashes=0;air_evaded=aimed=false;}
static void air_bonus(bool dance,bool slash){
    // The two Silkbind Vault starts add only a damage tier. Vaulting
    // Dance, a Kinsect Slash bounce and the two chase exits use a dance.
    if(dances<AERIAL_LIMIT)dances++;
    if(dance&&aerial_count<AERIAL_LIMIT)aerial_count++;
    if(slash&&slashes<=SLASH_LAST_INDEX)slashes++;
    air_evaded=false;
    TRACE("[ig] aerial n=%u tier=%u count=%u slash=%u",node,dances,aerial_count,slashes);
}
static void launch(Word a,const float *v){
    unsigned heading=H(a,0xfec);
    impulse(a,heading,v[1],v[2],v[4]);
    F(a,0x1010)+=hm_hud_sine(heading+16384)*v[0];
    F(a,0x1018)-=hm_hud_sine(heading)*v[0];
}
static float flight_x,flight_y,flight_z;
static bool directed;
static void glide_launch(Word a,unsigned id);
static void approach(Word a,unsigned n){
    bool awaken=n==4218;
    float dur=awaken?20:GLIDE_TARGET,g=awaken?-.33f:-1.f;
    float dx=flight_x-F(a,0x40),dy=flight_y-F(a,0x44),dz=flight_z-F(a,0x48);
    if(!directed||dx*dx+dy*dy+dz*dz>6000000.f){
        dur=GLIDE_FREE;g=-.8f;
        dx=hm_hud_sine(H(a,0xfec))*GLIDE_REACH;dy=GLIDE_HEIGHT;
        dz=hm_hud_sine(H(a,0xfec)+16384)*GLIDE_REACH;
    }
    impulse(a,H(a,0xfec),clampf(dy/dur-g*dur*.5f,2.f,70.f),0,g);
    F(a,0x1010)=dx/dur;F(a,0x1018)=dz/dur;
}
static bool lift_motion(unsigned id){
    return id==4155||(id>=4158&&id<=4160)||
           id==4136||id==4137||id==4140||id==4072||id==4122||
           id==4071||id==4070||id==4069||id==4120||id==4121||id==4119;
}
static struct {float x,y,z,ceiling;uint16_t heading;} slash_ray;
static void aim_slash(Word a){
    uint16_t heading=H(a,0xfec);
    float x,y,z;
    if(camera_ray(a,slash_reach,true,&heading,&x,&y,&z)){
        slash_ray.x=x;slash_ray.y=y;slash_ray.z=z;
        slash_ray.heading=heading;
        face(a,heading);
    }
}
static void sling(Word a,float speed,float gravity){
    impulse(a,slash_ray.heading,speed*slash_ray.y,0,gravity);
    F(a,0x1010)=speed*slash_ray.x;
    F(a,0x1018)=speed*slash_ray.z;
}
static uint16_t wire_aim_heading(float,float,uint16_t);
static struct {
    Word target,uid,pose,map;
    uint16_t reverse;
    bool valid;
} return_path;
static struct {
    float x,z,start_x,start_z;
    bool valid,adjusting;
} plunge;
static float wire_length(float,float,float);
#include "w13_follow.inc"
/* Keep a deliberate rear stick relative to the outgoing pass even when
   the camera recenters. Side inputs and neutral retain manual control. */
static bool returning(Word a,float *dx,float *dz){
    Word m=return_path.target;
    if(!return_path.valid||H(a,0x1410)<50||blocked()||!in_zone(a,m)||
       !return_path.uid||U(m,0x1428)!=return_path.uid||U(m,0x494)!=return_path.pose||
       U(m,0x498)!=return_path.map)return false;
    *dx=F(m,0x40)-F(a,0x40);*dz=F(m,0x48)-F(a,0x48);
    float d=(*dx)*(*dx)+(*dz)*(*dz);
    return d>1.f&&d<850.f*850.f;
}
static uint16_t return_yaw(Word a,uint16_t yaw){
    if((uint16_t)(H(a,0x140c)-0xc000+4096)<=8192)return return_path.reverse;
    return yaw;
}
static void return_pass(Word a,const struct Move *m){
    float dx,dz;
    if(!m->cut||!returning(a,&dx,&dz))return;
    uint16_t yaw=return_yaw(a,H(a,0xfec));
    float x=hm_hud_sine(yaw),z=hm_hud_sine(yaw+16384);
    float along=x*dx+z*dz,side=x*dz-z*dx;
    if(!(along>0.f&&side*side<2.25f*along*along))return;
    float d=wire_length(dx,0,dz);
    int diff=(int16_t)(wire_aim_heading(dx,dz,yaw)-yaw);
    yaw+=(int)clampf(diff*.86f,-6554.f,6554.f);
    float speed=clampf((d+194.f)/m->cut,3.65f,m->accel[2]);
    face(a,yaw);
    F(a,0x1010)=hm_hud_sine(yaw)*speed;
    F(a,0x1018)=hm_hud_sine(yaw+16384)*speed;
    float height=F(a,0x44)-F(a,0x10f0);
    if(height>760.f)F(a,0x1014)-=clampf((height-760.f)/m->cut,0.f,1.15f);
    TRACE("[ig] return distance=%d speed100=%d stick=%u yaw=%u",(int)d,(int)(speed*100),H(a,0x140c),yaw);
}
/* Correct root drift via ordinary horizontal motion. Never write the
   transform or override a large displacement, floor or wall contact. */
static void plumb(Word a,float dt){
    if(!plunge.valid||!(dt>0.f)||!air.live)return;
    /* Follow the last struck volume during the wind-up only. The
       reference is always the original stick-release position. */
    if(plunge.adjusting&&node==4140&&air.age<43.f){
        float px,pz;
        if(!part_at(a,3,&px,&pz))plunge.adjusting=false;
        else{
            float dx=px-plunge.start_x,dz=pz-plunge.start_z,d=wire_length(dx,0,dz);
            if(!(d<=260.f))plunge.adjusting=false;
            else{
                float margin=clampf(part.anchor.radius*.5f,32.f,65.f);
                float k=d>margin?clampf((d-margin)/d,0.f,165.f/d):0.f;
                float sx=plunge.start_x+dx*k-plunge.x,sz=plunge.start_z+dz*k-plunge.z;
                float step=wire_length(sx,0,sz);
                float pace=step>4.f*dt?4.f*dt/step:1.f;
                plunge.x+=sx*pace;plunge.z+=sz*pace;
                if(air.age<=dt||air.age+dt>=43.f)
                    TRACE("[ig] landing gap=%d offset=%d,%d",(int)d,
                          (int)(plunge.x-plunge.start_x),(int)(plunge.z-plunge.start_z));
            }
        }
    }
    float x=plunge.x-F(a,0x40),z=plunge.z-F(a,0x48);
    float d=wire_length(x,0,z);
    if(!(d<=110.f)||touched(a)||blocked()){
        plunge.valid=false;
        F(a,0x1010)=F(a,0x1018)=0.f;
        return;
    }
    float k=clampf(.85f/dt,0.f,1.f);
    if(d*k>6.f)k=6.f/d;
    F(a,0x1010)=x*k;F(a,0x1018)=z*k;
}
static void air_start(Word a,unsigned id,unsigned prev){
    follow_start(a,id,prev);
    if(id==4140&&prev==4134&&H(a,0x1410)<50){
        plunge.x=F(a,0x40);plunge.z=F(a,0x48);plunge.valid=true;
        plunge.start_x=plunge.x;plunge.start_z=plunge.z;
        plunge.adjusting=aerial_count==3&&part.stage==3;
    }else if(id!=4137||prev!=4140)plunge.valid=false;
    const struct Move *m=move(id);
    if(m->flight&&!m->start)launch(a,m->accel);
    if(return_path.valid&&prev==4134&&id==4091&&aerial_count==1)
        return_pass(a,m);
    if(id!=4134||prev!=4094)return_path.valid=false;
    switch(id){
    case 4010: case 4012: air_bonus(false,false);break;
    case 4134: case 4221: case 4222: air_bonus(true,false);break;
    case 4105: air_bonus(true,true);break;
    case 4113:air_evaded=true;break;
    case 4218:directed=throw_aim(a,&flight_x,&flight_y,&flight_z);approach(a,id);break;
    case 4202:case 4210:glide_launch(a,id);break;
    case 4107:sling(a,slash_first,0.f);break;
    case 4109:impulse(a,H(a,0xfec),0.f,100.f,0.f);break;
    case 4106:
        slash_ray.heading=H(a,0xfec);
        slash_ray.x=hm_hud_sine(slash_ray.heading);slash_ray.y=0;
        slash_ray.z=hm_hud_sine(slash_ray.heading+16384);
        slash_ray.ceiling=F(a,0x44)+slash_height;
        aim_slash(a);
        /* fall through */
    case 4108:
    case 4137: case 4140:impulse(a,H(a,0xfec),0,0,0);break;
    /* Grounded Diving Wyvern (MOT173) has a level F0. A zero-speed
       jump here is grounded again by the stock floor pass before F1.
       Let fly() start the jump on the first positive Root delta, just
       like the other grounded lifts. 174/177 start already airborne. */
    case 4136:break;
    /* GU refreshes the climb bit on a real collision each step. Keep
       a small inward displacement while the weapon is planted. */
    case 4155:case 4156:case 4157:
        impulse(a,H(a,0xfec),0.f,1.f,0.f);break;
    /* MOT183/184/185 Root can move outward by 2.60/1.48/1.11 cm
       per step. Keep a one cm contact margin over that displacement.
       GU still clips the motion and must confirm the vine every tick. */
    case 4158:case 4159:case 4160:
        impulse(a,H(a,0xfec),0.f,4.f,0.f);break;
    }
    if(id==4105||id==4222)impulse(a,H(a,0xfec),4.f,-3.f,0);
    if(id==4106||id==4108)aimed=id==4106;
    if(air.live)fall_enter(id);
}
/* Only brake stick-driven Vaulting Dance drift. Leave the launch impulse,
   vertical trajectory and all other airborne moves to their own motion. */
static void dance_drift(Word a,float dt){
    Word p=pad();
    if(!(dt>0.f)||!p||blocked()||((U(p,0x1d0)|U(p,0x1e0))&0x100))return;
    float vx=F(a,0x1010),vz=F(a,0x1018);
    if(H(a,0x1410)<50){
        if(!air.steered)return;
        float speed=wire_length(vx,0,vz);
        if(!(speed>=0.f&&speed<=6.01f))return;
        float keep=speed>1.5f*dt?1.f-1.5f*dt/speed:0.f;
        F(a,0x1010)=vx*keep;F(a,0x1018)=vz*keep;
        if(!keep)air.steered=false;
        return;
    }
    unsigned yaw=intent(a,false);
    float x=hm_hud_sine(yaw),z=hm_hud_sine(yaw+16384);
    float pace=6.f,dx,dz;
    if(aerial_count==1&&returning(a,&dx,&dz)){
        yaw=return_yaw(a,yaw);
        x=hm_hud_sine(yaw);z=hm_hud_sine(yaw+16384);
        float gap=dx*x+dz*z;
        if(gap>0.f&&gap<320.f)pace=clampf((gap-155.f)*.06f,0.f,6.f);
    }
    /* Cancel the old component on a reversal without accelerating
       beyond the normal full-stick speed. */
    float blend=clampf(dt*(vx*x+vz*z<0.f?.5f:.28f),0.f,1.f);
    F(a,0x1010)=vx+(pace*x-vx)*blend;
    F(a,0x1018)=vz+(pace*z-vz)*blend;
    steer(a,yaw,(unsigned)clampf(dt*12.f,1,180));
    air.steered=true;
}
static void fly(Word a,float f,float dt){
    const struct Move *m=move(node);
    if(lift_motion(node)){
        float y=root_at(f)-root_at(previous);
        if(!air.live&&y>.05f)impulse(a,H(a,0xfec),y/dt,0,0);
        if(air.live)F(a,0x1014)=y/dt;
    }
    if(m->flight&&m->start&&previous<m->start&&f>=m->start){
        if(node==4157){
            /* LocalTargetRotY is evaluated on entry to child 4164, not
               on the X/A edge. MOT151 has a half turn baked into Root. */
            unsigned yaw=pose_heading(a,f);
            Word p=pad();
            if(p&&!blocked()&&!((U(p,0x1d0)|U(p,0x1e0))&0x100)&&H(a,0x1410)>=50)
                yaw=intent(a,false);
            face(a,yaw+32768);
            impulse(a,yaw,m->accel[1],m->accel[2],m->accel[4]);
        }else launch(a,m->accel);
    }
    if(node==4106&&f<=20&&!blocked())aim_slash(a);
    if(node==4107&&previous<6&&f>=6)sling(a,slash_second,slash_g);
    if(node==4101||node==4104){
        F(a,0x1024)=air.used=node==4101?-.9f:-.86f;
        float slow=clampf(1.f-(node==4101?.1f:.33f)*dt/25.f,0.f,1.f);
        F(a,0x1010)*=slow;F(a,0x1018)*=slow;
    }
    if(!air.live)return;
    air.age+=dt;
    if(node==4091||node==4134)pursue(a,f,dt);
    if(node==4140||node==4137){plumb(a,dt);return;}
    if(node==4134){dance_drift(a,dt);return;}
    if(H(a,0x1410)>=50&&!blocked()){
        bool ascend=node==4073||node==4123||node==4105||node==4222;
        if(ascend){
            unsigned yaw=intent(a,false);
            float blend=clampf(dt*.28f,0,1);
            F(a,0x1010)+=(hm_hud_sine(yaw)*6-F(a,0x1010))*blend;
            F(a,0x1018)+=(hm_hud_sine(yaw+16384)*6-F(a,0x1018))*blend;
            air.steered=true;
        }
        if(node==4108&&f<=20)steer(a,intent(a,false),20);
    }
}
/* A ground contact can precede command sampling. Read the live item
   selector here, without consuming an edge or a pending chord. */
static unsigned landing_input(Word a){
    Word p=pad();
    return p&&!blocked()&&!((U(p,0x1d0)|U(p,0x1e0))&0x100)?H(a,0x1410):0;
}
static unsigned landing(Word a,float f,unsigned *entry,unsigned *blend){
    const struct Move *m=move(node);
    unsigned dest=m->land;
    *entry=m->land0;*blend=landing_blend[move_index[node]];
    switch(dest){
    case 4086:
        *entry=f>=59?70:f>=53?66:f>=42?60:52;
        *blend=f>=59?6:f>=42?4:2;return 4085;
    case 4089:*entry=70;*blend=6;return 4085;
    case 4098:
        *entry=f>=113?70:f>=108?66:f>=90?60:50;
        *blend=f>=113?6:f>=90?4:2;return 4099;
    case 4059:
        if(f<28){*entry=48;*blend=0;return 4058;}
        *blend=4;return 4075;
    case 540:
        /* The wire chase uses the same contact check, but has its own
           landing clips. Only natural falls use the 60f timer. */
        if(node!=535&&node!=536){*blend=6;return node>=4218?4219:4203;}
        /* fall through */
    case 562:{
        bool running=landing_input(a)>=110,large=air.age>=60.f;
        *blend=dest==562&&large?10:4;
        if(dest==562)return large?(running?572:574):(running?567:569);
        return large?(running?544:538):(running?549:547);
    }
    default:return dest?dest:4125;
    }
}
