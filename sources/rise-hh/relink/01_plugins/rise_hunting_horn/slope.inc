/* Sheathed common movement. GU has no Rise slide material bit. Accept
   only a walkable face with a downhill component along the movement,
   checking the actual wall segment in that same area. */
static bool slope_ground(unsigned id){
    return id==1850||id==892||id==893||id==894||id==896||
           (id>=899&&id<=902)||id==904;
}
static bool slope_owner(Word a){
    return a&&slope_loan.actor==a&&a==owner&&slope_loan.pool==bank&&
           slope_loan.id==node&&same_motion(a,slope_loan.stamp)&&
           active_high==slope_loan.row&&bound(a);
}
static void slope_return(Word a){
    if(!a||slope_loan.actor!=a)return;
    if(slope_owner(a)){
        float initial=move(node)->rate;
        if(F(a,0x50c)==slope_loan.written)F(a,0x50c)=initial;
        if(F(a,0x14b0)==slope_loan.written)F(a,0x14b0)=initial;
    }
    slope_loan.actor=0;
}
static float slope_rate(Word a,const struct Move *m){
    if((node==893||node==894)&&slope_owner(a)&&F(a,0x50c)==slope_loan.written)
        return slope_loan.written;
    return m->rate;
}
static void slope_apply(Word a){
    if((node!=893&&node!=894)||a!=slope.actor||!bound(a)||action_locked(a))return;
    float previous=move(node)->rate;
    if(slope_loan.actor){
        if(!slope_owner(a))return;
        previous=slope_loan.written;
    }
    if(F(a,0x50c)!=previous||F(a,0x14b0)!=previous)return;
    slope_loan.actor=a;slope_loan.pool=bank;slope_loan.row=active_high;
    slope_loan.id=node;slope_loan.stamp=motion_stamp(a);
    F(a,0x50c)=F(a,0x14b0)=slope_loan.written=slope.speed;
}
static bool slope_floor(Word a){
    return !B(a,0x2505)&&!(U(a,0x2514)&0x400u)&&!B(a,0x2ed4)&&!B(a,0x1062)&&
           !(U(a,0x1068)&0x800006u)&&F(a,0x1084)>=.64f&&F(a,0x1084)<=1.001f;
}
static bool downhill(Word a,uint16_t yaw,float limit){
    float along=F(a,0x1080)*hm_hud_sine(yaw)+F(a,0x1088)*hm_hud_sine(yaw+16384u);
    return along>0.f&&along>limit*wire_length(along,F(a,0x1084),0.f);
}
static bool slope_query;
/* A ray can dispatch another actor callback. Never advance the old
   motion if the caller, area, actor binding or bank changed inside it. */
static int slope_clear(Word a,uint16_t yaw,float reach,bool walk){
    Word terrain=U(base,0x21270e0),site=base+0x1831cc;
    struct MotionStamp stamp=motion_stamp(a);
    unsigned id=node;
    Word pool=bank,row=active_high;
    if(slope_query||!stamp.area||stamp.area>=32||!terrain||(terrain&3u))return 0;
    if(!((U(site,0)==0xe92d4070&&U(site,4)==0xe24dd018)||
         (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))return 0;
    typedef Word (*Ray)(Word,Word,float*,float*,Word,float*,float*,Word,Word);
    float dx=hm_hud_sine(yaw),dz=hm_hud_sine(yaw+16384u);
    float from[4] __attribute__((aligned(16)))={F(a,0x40),F(a,0x44)+80.f,F(a,0x48),0};
    float to[4] __attribute__((aligned(16)))={from[0]+dx*reach,from[1],from[2]+dz*reach,0};
    float hit[4] __attribute__((aligned(16)))={0},normal[4] __attribute__((aligned(16)))={0};
    slope_query=true;
    Word rc=((Ray)(uintptr_t)site)(terrain,a,from,to,stamp.area,hit,normal,0,2);
    slope_query=false;
    if(owner!=a||bank!=pool||row!=active_high||id!=node||action_locked(a)||
       !same_motion(a,stamp)||U(base,0x21270e0)!=terrain||
       (walk?pace_current(a)!=2038:!bound(a)))return -1;
    if(rc!=1)return rc==0;
    float at=(hit[0]-from[0])*dx+(hit[2]-from[2])*dz;
    return !(at>=0.f&&at<=reach+.01f&&normal[1]>-.64f&&normal[1]<.64f&&
             normal[0]*dx+normal[2]*dz<-.15f);
}
static bool slope_enter(Word a,unsigned id,unsigned blend){
    if(!field_move(a,id,0,blend,false))return false;
    if((id==893||id==894)&&slope.speed<slopeStartSpeed)slope.speed=slopeStartSpeed;
    if(id==896||(id>=899&&id<=902))slope.speed=1.f;
    slope_apply(a);
    TRACE("[hh] downhill=%u speed100=%d cm100=%d face=%u yaw=%u",id,
          (int)(100*slope.speed),(int)(100*slope.advance),U(a,0x1068),H(a,0xfec));
    return true;
}
static bool slope_jump(Word a,unsigned blend){
    if(slope.actor!=a||air.live||!slope_ground(node)||!bound(a)||!slope_floor(a))return false;
    uint16_t yaw=H(a,0xfec);
    float advance=slope.advance+slopeJumpForward;
    if(!field_move(a,463,0,blend,true))return false;
    if(slope.speed<slopeStartSpeed)slope.speed=slopeStartSpeed;
    impulse(a,yaw,slopeJumpUp,advance,slopeJumpGravity,0);
    return true;
}
static unsigned slope_landing_source(void){
    if(field.pulling){
        if(field.airborne)return field.kind==2?1097:466;
        return field.kind==0?487:field.kind==1?504:823;
    }
    return cliff_jump(node)||node==462||node==463||
           (node>=655&&node<=658)||node==662?466:0;
}
static bool slope_try(Word a,unsigned source,float f,Word held,float carry){
    bool ahead=source==33||source==34||source==896;
    if(slope_query||!(held&R)||(!ahead&&((held&(X|A|Y|ZL|ZR|ROLL))||field.pending))||
       chord.key||pace_press.key||H(a,0x1410)<50||!slope_floor(a)||
       a!=owner||drawn(a)||blocked()||F(a,0x13e0)<=0.f)return false;
    unsigned id=0;
    for(unsigned i=0;i<ARRAY_SIZE(slopeEntrances);i++){
        const unsigned short *e=slopeEntrances[i];
        if(source==e[0]&&f>=e[2]){id=e[1];break;}
    }
    if(!id)return false;
    uint16_t yaw=intent(a,false);
    if(!downhill(a,yaw,slopeSinStart)||!clip_ready(a,move(id)->clip))return false;
    int ok=slope_clear(a,yaw,80.f,source==1844);
    if(ok<0)return true;
    if(!ok)return false;
    if(!start_field(a,id,10,false,true,yaw))return true;
    slope.actor=a;slope.age=slope.level=slope.stuck=slope.advance=0.f;
    slope.x=F(a,0x40);slope.z=F(a,0x48);
    slope.speed=source==5?slopeEscapeStartSpeed:slopeStartSpeed;
    if(carry>slope.speed&&carry<=slopeMaxSpeed)slope.speed=carry;
    TRACE("[hh] downhill src=%u to=%u frame=%u",source,id,(unsigned)f);
    slope_apply(a);
    return true;
}
static bool slope_walk(Word a){
    unsigned n=H(a,0x250a);
    return !active&&(n==2||n==15)&&!pad_state.spent&&pace_current(a)==2038&&
           slope_try(a,1844,F(a,0x500),wall_buttons(),0.f);
}
static void slope_resume(Word a,bool run,bool dash){
    bool go=run&&!blocked();
    if(go)face(a,intent(a,false));
    finish(a,go?2:1,go&&dash&&F(a,0x13e0)>0.f?2:0);
}
static bool slope_turn(Word a,int angle){
    if((angle>-16384&&angle<16384)||slope.actor!=a||!bound(a))return false;
    /* 897 / 898 decide the side. The four turn clips already carry
       the root's yaw, so do not also align to the lever. */
    unsigned id=reverse_gait(angle)?(angle<0?899:900):(angle<0?901:902);
    field.pending=0;
    slope_enter(a,id,10);
    return true;
}
/* On 33/34 the down-slope check precedes draw and wire commands.
   On 896 it follows only the scroll swap. On 893/894 the turn gate
   follows X and ZR but precedes B. 904 turns before drawing. */
static bool slope_priority(Word a,float f,unsigned key){
    if(node==33||node==34||
       (node==896&&slope.actor==a&&slope.stuck<3.f&&key!=FIELD_SWAP))
        return slope_try(a,node,f,wall_buttons(),0.f);
    if((node!=893&&node!=894&&node!=904)||!key||key==FIELD_SWAP||
       (node!=904&&(key==FIELD_DRAW||key==FIELD_PLAY))||blocked()||H(a,0x1410)<50)
        return false;
    return slope_turn(a,(int16_t)(intent(a,false)-H(a,0xfec)));
}
static void slope_follow(Word a,float f,float last,float dt,Word held){
    if(slope_query||slope.actor!=a||action_locked(a)||!bound(a))return;
    bool run=H(a,0x1410)>=50&&!blocked();
    bool dash=run&&(held&R)&&F(a,0x13e0)>0.f;
    float x=F(a,0x40),z=F(a,0x48);
    float distance=wire_length(x-slope.x,z-slope.z,0.f);
    slope.x=x;slope.z=z;slope.age+=dt;
    if(distance>=0.f&&distance<=50.f*dt)slope.advance=distance/dt;
    else slope.advance=0.f;
    if(slope.age>2.f&&slope.advance<.6f)slope.stuck+=dt;
    else slope.stuck=0.f;
    if(node==896||(node>=899&&node<=902)){
        if(field.pending&&f<last)return;
        if(dash)for(unsigned i=0;i<ARRAY_SIZE(slopeRun);i++){
            if(node==slopeRun[i][0]&&f>=slopeRun[i][1]){
                slope_resume(a,true,true);return;
            }
        }
        if(f>=last)slope_resume(a,run,dash);
        return;
    }
    uint16_t yaw=H(a,0xfec),want=run?intent(a,false):yaw;
    int angle=(int16_t)(want-yaw);
    bool pre=node==892||node==1850;
    if(!pre&&run&&slope_turn(a,angle))return;
    if(!pre&&dash){
        /* AngleSpeed SlowL, 0.025 radians per motion tick. */
        int cap=(int)(260.75946f*dt+.5f);
        yaw+=angle>cap?cap:angle<-cap?-cap:angle;
    }
    bool usable=dash&&slope_floor(a)&&slope.stuck<3.f;
    int ok=usable?slope_clear(a,pre?want:yaw,50.f,false):0;
    if(ok<0)return;
    if(pre){
        if(!ok||!downhill(a,want,slopeSinEnd)){
            slope_resume(a,run,dash);return;
        }
        if(f>=last)slope_enter(a,893,0);
        return;
    }
    bool down=ok&&downhill(a,yaw,slopeSinEnd);
    if(down)slope.level=0;
    else slope.level+=dt;
    if(ok&&node!=904){
        /* SlidingAddSpeed starts at 1.2 but a level face can carry
           less. The first sub-1.0 tick exhausts the coast timer. */
        slope.speed+=dt*(down?slopeAddSpeed:-slopeSubSpeed)/60.f;
        if(slope.speed>slopeMaxSpeed)slope.speed=slopeMaxSpeed;
        if(slope.speed<1.f)slope.level=60.f*slopeKeepTime;
    }
    if(!ok||slope.level>=60.f*slopeKeepTime){
        slope_enter(a,896,10);return;
    }
    face(a,yaw);
    if(node!=904)slope_apply(a);
    if(f>=last&&node!=894)slope_enter(a,894,10);
}
