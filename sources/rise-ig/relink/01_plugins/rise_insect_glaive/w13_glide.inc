/* Kinsect Glide. Keep the native shell as the sole source of a
   contact, a carried extract, and a later delivery at the arm. */
static bool glide_reticle;
static struct Glide {
    struct InsectRay ray;
    Word insect,gear;
    unsigned area,prior,work;
    bool out,launch,aim,marked,armed,back,wall,hit,adjusted;
    float x,y,z,ox,oy,oz,path;
    struct KinRegistration registration;
} glide;
static bool glide_starter(unsigned n){return n==4200||n==4201||n==4207||n==4209;}
static bool glide_loop(unsigned n){return n==4202||n==4210;}
static void stop_glide(void){glide.insect=0;glide_reticle=false;}
static bool glide_can(Word a,unsigned id){
    Word k=U(a,0x3338);
    if(!throw_owner(a,k)||B(a,0x1054)==255||B(a,0x31e0)||blocked())return false;
    if(id==4207||id==4209)return at_arm(a)&&can_fly(a);
    if(H(k,0x15bc)!=1||H(k,0x15be)==12)return false;
    float x=F(k,0x40)-F(a,0x40),y=F(k,0x44)-F(a,0x44),z=F(k,0x48)-F(a,0x48);
    return x*x+y*y+z*z<=GLIDE_RANGE*GLIDE_RANGE;
}
static bool glide_available(Word a){
    int state=arm_status(a);
    return state>=0&&glide_can(a,state?4209:4200);
}
static bool glide_owned(Word a){
    return glide.insect&&hit_actor(a,glide.gear)&&bound(a)&&!blocked()&&B(a,0x1054)==glide.area&&
           glide.insect==windup.insect&&same_kin_link(a,&windup)&&!B(a,0x31e0)&&(int16_t)H(a,0x13d6)>0;
}
static bool glide_focus(Word a,float x,float y,float z){
    float dx=x-F(a,0x40),dy=y-F(a,0x44),dz=z-F(a,0x48);
    if(!(dx*dx+dy*dy+dz*dz<=GLIDE_RANGE*GLIDE_RANGE))return false;
    flight_x=x;flight_y=y;flight_z=z;directed=true;
    return true;
}
static bool kin_mark(Word a,Word k){
    /* +48161c stores the part at +1634 (zero is a valid head).
       +47fc38 publishes the projected point's readiness one byte later.
       Only use the point after that update in this room. */
    return throw_owner(a,k)&&U(k,0x1610)&&B(k,0x1635)==1&&F(k,0x1630)>0.f;
}
static bool glide_marker(Word a,Word k){
    /* GU's own live mark cache. Do not follow or dereference a stale
       monster address, nor turn a reticle into a confirmed contact. */
    return kin_mark(a,k)&&
           glide_focus(a,F(k,0x15d0),F(k,0x15d4),F(k,0x15d8));
}
static void glide_start(Word a,unsigned id){
    Word k=windup.insect;
    dust_order(a,k,1);
    if(!same_kin_link(a,&windup)){directed=false;stop_glide();return;}
    bool out=id==4200||id==4201;
    glide.insect=k;glide.gear=U(a,0x13c4);glide.area=B(a,0x1054);
    glide.prior=H(k,0x13dc);glide.work=0;glide.out=out;
    glide.launch=glide.aim=glide.marked=glide.armed=false;
    glide.back=glide.wall=glide.hit=glide.adjusted=false;
    glide.x=glide.y=glide.z=glide.ox=glide.oy=glide.oz=glide.path=0.f;
    glide.registration=(struct KinRegistration){0,0};
    directed=false;
    uint16_t yaw=H(a,0xfec);
    float x=0,y=0,z=0;
    if(out){
        glide_focus(a,F(k,0x40),F(k,0x44),F(k,0x48));
    }else{
        if(glide_reticle&&insect_ray(a,&glide.ray,&x,&y,&z)){
            trace_aim(a,id);
            glide.aim=glide_focus(a,x+glide.ray.x*GLIDE_LENGTH,
                y+glide.ray.y*GLIDE_LENGTH,z+glide.ray.z*GLIDE_LENGTH);
        }else glide.marked=glide_marker(a,k);
        if(!directed){
            flight_x=F(a,0x40)+hm_hud_sine(yaw)*GLIDE_LENGTH;
            flight_y=F(a,0x44)+GLIDE_HEIGHT;
            flight_z=F(a,0x48)+hm_hud_sine(yaw+16384)*GLIDE_LENGTH;
        }
        glide.x=flight_x;glide.y=flight_y;glide.z=flight_z;
        if(!same_kin_link(a,&windup)){directed=false;stop_glide();return;}
        glide.launch=order(a,1);
        if(!glide.launch){directed=false;stop_glide();return;}
    }
    if(directed)face(a,wire_aim_heading(flight_x-F(a,0x40),flight_z-F(a,0x48),yaw));
    TRACE("[ig] glide start=%u out=%u aim=%u mark=%u launch=%u target=%d,%d,%d",id,
          out,glide.aim,glide.marked,glide.launch,(int)flight_x,(int)flight_y,(int)flight_z);
}
static void glide_launch(Word a,unsigned id){
    if(!glide_owned(a))directed=false;
    else if(glide.out){
        Word k=glide.insect;
        if(H(k,0x15bc)==1)glide_focus(a,F(k,0x40),F(k,0x44),F(k,0x48));
    }
    if(directed)face(a,wire_aim_heading(flight_x-F(a,0x40),flight_z-F(a,0x48),H(a,0xfec)));
    approach(a,id);
    glide.adjusted=glide.hit;
}
static bool glide_capture(Word a){
    if(!glide_owned(a)||!glide.launch||glide.hit||glide.wall||glide.back)return false;
    Word k=glide.insect,h=k+0x13a8;
    if(H(k,0x15bc)!=1||H(k,0x15be)>1||!throw_work(k,h)||!B(h,5)||H(h,0x34)==glide.prior)return false;
    if(!glide.armed){
        glide.work=H(h,0x34);glide.armed=true;glide.registration=kin_row(h);
        glide.ox=F(k,0x40);glide.oy=F(k,0x44);glide.oz=F(k,0x48);
    }
    return H(h,0x34)==glide.work&&same_kin_row(h,glide.registration);
}
static void glide_contact(Word a){
    if(!glide_owned(a)||!glide.armed||glide.hit||glide.back)return;
    Word k=glide.insect,h=k+0x13a8;
    if(throw_work(k,h)&&H(h,0x34)==glide.work&&B(h,0xb4)==1&&U(h,0xb0)&&U(h,0xac)){
        glide.hit=glide_focus(a,F(h,0x20),F(h,0x24),F(h,0x28));
        TRACE("[ig] glide hit id=%u part=%u carry=%u",glide.work,B(U(h,0xac),8),B(a,0x3350));
    }
}
static void glide_retarget(Word a,float f){
    if(!glide.hit||glide.adjusted||!air.live||f>=GLIDE_END)return;
    glide.adjusted=true;
    float rem=GLIDE_TARGET-f;
    if(rem<2.f)return;
    float x=(flight_x-F(a,0x40))/rem,z=(flight_z-F(a,0x48))/rem;
    float y=(flight_y-F(a,0x44))/rem+.5f*rem;
    /* Do not add an unbounded impulse to catch a very late contact. */
    float flat=wire_length(x,0,z),ratio=flat>80.f?80.f/flat:1.f;
    F(a,0x1010)=x*ratio;F(a,0x1018)=z*ratio;
    F(a,0x1014)=clampf(y,-45.f,70.f);F(a,0x1024)=air.used=-1.f;
    if(flat>.01f)face(a,wire_aim_heading(x,z,H(a,0xfec)));
    TRACE("[ig] glide adjust f100=%u dest=%d,%d,%d",(unsigned)(f*100),
          (int)flight_x,(int)flight_y,(int)flight_z);
}
static void glide_back(Word a){
    if(glide.back||!glide_owned(a))return;
    Word k=glide.insect;
    if(!H(k,0x15bc)&&(H(k,0x15be)==2||at_arm(a)))glide.back=true;
    else if(H(k,0x15bc)==1&&H(k,0x15be)!=12)glide.back=order(a,0);
    if(!same_kin_link(a,&windup)){stop_glide();return;}
    glide.ox=F(k,0x40);glide.oy=F(k,0x44);glide.oz=F(k,0x48);
    TRACE("[ig] glide back=%u hit=%u carry=%u path=%u wall=%u",glide.back,glide.hit,
          B(a,0x3350),(unsigned)glide.path,glide.wall);
}
static void supplement_reel(Word k,float dt,float speed,float *ox,float *oy,float *oz){
    /* Only supplement movement when GU 0/2 subphase 1 has actually
       started towards its own arm target. Let GU decide pickup. */
    if(H(k,0x15bc)||H(k,0x15be)!=2||B(k,5)!=1||B(k,0x13ad))return;
    float dx=F(k,0x40)-*ox,dy=F(k,0x44)-*oy,dz=F(k,0x48)-*oz;
    float x=F(k,0x15c0)-F(k,0x40),y=F(k,0x15c4)-F(k,0x44),z=F(k,0x15c8)-F(k,0x48);
    float dist=wire_length(x,y,z),moved=wire_length(dx,dy,dz),step=F(k,0x1c);
    if(dist>30.f&&dist<GLIDE_RANGE&&moved>.01f&&moved<500&&step>0&&step<=6&&
       dx*x+dy*y+dz*z>.9f*dist*moved){
        float add=clampf(speed*(dt<step?dt:step)-moved,0,dist-30.f);
        typedef void (__attribute__((pcs("aapcs-vfp"))) *Fly)(Word,float);
        if(add>0)((Fly)(uintptr_t)(base+0x48151c))(k,add/step);
    }
    *ox=F(k,0x40);*oy=F(k,0x44);*oz=F(k,0x48);
}
static void glide_reel(Word k,float dt){
    supplement_reel(k,dt,node==4204?GLIDE_FAST:GLIDE_BACK,&glide.ox,&glide.oy,&glide.oz);
}
/* Glide adds a long native step. Approach the ray before switching to
   the far point, using the same terrain sweep and flight budget. */
static void glide_bearing(Word k,float step){
    if(!glide.aim||glide.hit||glide.back||F(k,0x15c0)!=glide.x||
       F(k,0x15c4)!=glide.y||F(k,0x15c8)!=glide.z)return;
    float x=glide.x-F(k,0x40),y=glide.y-F(k,0x44),z=glide.z-F(k,0x48);
    struct InsectRay d=glide.ray;
    float along=x*d.x+y*d.y+z*d.z;
    if(!(along>0.f&&along<GLIDE_LENGTH+200.f))return;
    float back=clampf(along-step,0.f,GLIDE_LENGTH-80.f);
    x-=back*d.x;y-=back*d.y;z-=back*d.z;
    U(k,0xfe8)=wire_aim_heading(-y,wire_length(x,0,z),0);
    U(k,0xfec)=wire_aim_heading(x,z,H(k,0xfec));
}
static void glide_step(Word a,float f,float dt){
    if(!glide_owned(a))return;
    Word k=glide.insect,h=k+0x13a8;
    if(glide.back){glide_reel(k,dt);return;}
    unsigned group=H(k,0x15bc),state=H(k,0x15be);
    if(!group&&(state==2||state==3)){glide.back=true;return;}
    if(group!=1||state==12)return;
    if(glide.launch&&!glide.wall){
        if(state==0&&B(k,5)<2&&!glide.armed){
            /* The hand-off 0/4 -> 1/0 refreshes the native destination.
               Install an explicit aim after that hand-off only. */
            if(glide.aim){
                F(k,0x15c0)=glide.x;F(k,0x15c4)=glide.y;F(k,0x15c8)=glide.z;
            }
        }else if(throw_work(k,h)&&H(h,0x34)!=glide.prior){
            if(!glide.armed)glide_capture(a);
            if(glide.armed&&(H(h,0x34)!=glide.work||!same_kin_row(h,glide.registration))){stop_glide();return;}
            if(glide.armed&&!glide.hit&&state==0&&B(k,5)==2&&B(h,5)){
                float step=F(k,0x1c);
                float dist=wire_length(F(k,0x40)-glide.ox,F(k,0x44)-glide.oy,F(k,0x48)-glide.oz);
                if(!(dist>=0&&dist<500)){stop_glide();return;}
                if(!(step>0&&step<=6))return;
                glide.path+=dist;
                float left=GLIDE_LENGTH-glide.path;
                float add=clampf(GLIDE_SPEED*(dt<step?dt:step)-dist,0,left>0?left:0);
                if(dist>.01f&&add>0){
                    typedef void (__attribute__((pcs("aapcs-vfp"))) *Fly)(Word,float);
                    glide_bearing(k,add);
                    ((Fly)(uintptr_t)(base+0x48151c))(k,add/step);
                    glide.path+=add;
                    if(!glide_owned(a))return;
                    glide_bearing(k,GLIDE_LENGTH);
                    glide.wall=call(0x481a78,k,0,0,0)!=0;
                }
                glide.ox=F(k,0x40);glide.oy=F(k,0x44);glide.oz=F(k,0x48);
            }
        }
    }
    if(glide_loop(node)||node==4204){
        if(glide_loop(node))glide_retarget(a,f);
        float dist=wire_length(F(k,0x40)-F(a,0x40),F(k,0x44)-F(a,0x44)-GLIDE_HEIGHT,F(k,0x48)-F(a,0x48));
        if(dist<=(node==4204?GLIDE_LATE:GLIDE_NEAR)||f>=GLIDE_END||glide.wall||
           glide.path>=GLIDE_LENGTH)glide_back(a);
    }
}
