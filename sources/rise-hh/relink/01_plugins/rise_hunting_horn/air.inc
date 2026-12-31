/* GU chooses the ledge and provides the floor. Launch only on entry.
 * Airborne loops keep their preceding velocities and landing clock. */
static struct {
    bool live;
    unsigned jump,yaw,guard;
    float original,used,age,drag,speed,fall_age;
} air;
static bool touched(Word a){
    return F(a,0x44)<=F(a,0x10f0)+1.f&&F(a,0x1014)<=0.f;
}
static void impulse(Word a,unsigned heading,float up,float ahead,float gravity,float drag){
    if(!air.live){
        air.jump=B(a,0x2505)?0:B(a,0x2ed3);
        air.original=F(a,0x1024);
    }
    air.live=true;air.age=0.f;
    air.guard=0;air.fall_age=0.f;
    air.yaw=heading;air.speed=ahead;air.drag=drag;
    B(a,0x2505)=2;B(a,0x2ed3)=1;
    F(a,0x1010)=hm_hud_sine(heading)*ahead;
    F(a,0x1014)=up;
    F(a,0x1018)=hm_hud_sine(heading+16384)*ahead;
    F(a,0x1024)=air.used=gravity;
    TRACE("[hh] launch node=%u up100=%d forward100=%d gravity1000=%d height=%d",node,
          (int)(up*100),(int)(ahead*100),(int)(gravity*1000),(int)F(a,0x44));
}
static void stop_air(Word a,bool land){
    if(!air.live)return;
    air.live=false;
    if(F(a,0x1024)==air.used)F(a,0x1024)=air.original;
    if(land||B(a,0x2505)==2){
        /* impulse() owns only the 1 it installed. A later floor
           callback may have supplied another jump state. */
        if(B(a,0x2ed3)==1)B(a,0x2ed3)=air.jump;
        if(land){
            B(a,0x2505)=0;
            F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        }
    }
}
/* GU asks for 4/1 through the actor's vtable, then sets DROP on the
   way out. Only that outer call owns the small ledge or jump handoff. */
static struct FloorQuery {
    Word actor;
    bool requested,dropped,kept,nested;
    Word scene,pool,equip,anim,hts;
    unsigned move;
    struct MotionStamp motion;
} floor_query;
static void begin_floor(Word a){
    floor_query=(struct FloorQuery){
        .actor=a,.requested=(U(a,0x2500)&1)!=0,.dropped=(U(a,0x2510)&0x08000000u)!=0,
        .scene=U(base,0x21270e0),.pool=bank,.equip=U(a,0x13c4),.anim=U(a,0xf18),
        .hts=U(a,0x319c),.move=node,.motion=motion_stamp(a)
    };
}
static bool same_floor(Word a){
    return a&&a==floor_query.actor&&a==owner&&node==floor_query.move&&bank==floor_query.pool&&
           U(base,0x21270e0)==floor_query.scene&&U(a,0x13c4)==floor_query.equip&&
           U(a,0xf18)==floor_query.anim&&U(a,0x319c)==floor_query.hts&&
           same_motion(a,floor_query.motion)&&!action_locked(a)&&bound(a);
}
static Word floor_check(Word a,Word b,Word c,Word d){
    if(floor_query.actor){
        bool nested=floor_query.nested;
        floor_query.nested=true;
        Word result=call(0x2e846c,a,b,c,d);
        floor_query.nested=nested;
        return result;
    }
    if(!a||a!=owner||!bound(a)||action_locked(a))return call(0x2e846c,a,b,c,d);
    lower_step(a);
    begin_floor(a);
    bool jump=air.live&&B(a,0x2505)==2;
    uint8_t old=B(a,0x2ed3);
    if(jump)B(a,0x2ed3)=0;
    Word result=call(0x2e846c,a,b,c,d);
    bool drop=floor_query.kept&&!floor_query.dropped;
    bool valid=same_floor(a);
    if(valid&&verified.equipment&&(jump||drop)){
        /* Check the current slot before asking the downstream roster.
           The roster call may itself dispatch another actor callback. */
        floor_query.nested=true;
        Word roster=U(base,0x1885b58);
        valid=hunter_index(U(base,0x188ca48),roster)<4&&
              call(0x2772c4,roster,0,0,0)==a&&same_floor(a);
    }
    floor_query.actor=0;
    if(!valid)return result;
    if(drop&&!air.live&&!B(a,0x2505))U(a,0x2510)&=~0x08000000u;
    if(jump&&air.live&&B(a,0x2505)==2&&!B(a,0x2ed3))B(a,0x2ed3)=old;
    raise_step(a);
    return result;
}
static bool keep_floor(Word a,Word g,Word n,Word p){
    /* Front Wiredash can cross a step during its grounded wind-up
       (501/505), before pull() owns the flight. Keep GU's ledge on
       a large drop, and on every displaced roll or airborne cast. */
    bool front=node==501||node==505;
    if(g!=4||n!=1||p||floor_query.nested||floor_query.kept||!same_floor(a)||
       air.live||B(a,0x2505)!=2||dodge_id(node)||(!front&&motid[move(node)->clip]>=1000))return false;
    float height=F(a,0x44)-F(a,0x10f0);
    if(!(height>30.f&&height<=120.f))return false;
    F(a,0x44)=F(a,0x10f0);F(a,0x1014)=0.f;B(a,0x2505)=0;
    floor_query.kept=true;
    if(!floor_query.requested)U(a,0x2500)&=~1u;
    TRACE("[hh] small drop=%d node=%u",(int)height,node);
    return true;
}
static void air_start(Word a,unsigned id){
    if(id==512||id==537||id==161||id==451||id==452||id==455){
        unsigned row=lookup[id];
        impulse(a,H(a,0xfec),impulses[row].up,impulses[row].forward,impulses[row].gravity,0);
    }else if(id==4116)impulse(a,H(a,0xfec),24,5,-.8f,.3f);
    else if(id==4070||id==4031||id==4034){
        float vy=F(a,0x1014),vx=F(a,0x1010),vz=F(a,0x1018);
        const struct MotionImpulse *m=&impulses[lookup[id]];
        impulse(a,H(a,0xfec),vy+m->up,m->forward,m->gravity,0);
        F(a,0x1010)+=vx;F(a,0x1018)+=vz;
    }
}
/* Switch PlayerFsm2ActionFallOverLoopCheck.start sets 0x45610000
   (3600 frames). The timer starts on the guarded state or its parent.
   A pull changes gates before the next motion, so use its effective
   state. GU's 4/1 handles an invalid floor or an unguarded stall. */
static bool fall_timeout(Word a,unsigned id,float dt,float cap){
    unsigned guard=id<ARRAY_SIZE(lookup)?fall_guards[lookup[id]]:0;
    if(guard!=air.guard){air.guard=guard;air.fall_age=0.f;}
    if(guard)air.fall_age+=dt;
    if(air.fall_age>=3600.f)return true;
    return air.age>cap&&(!guard||B(a,0x2505)!=2||!(F(a,0x44)>F(a,0x10f0)+1.f));
}
static bool air_tick(Word a,float dt){
    if(!air.live)return false;
    air.age+=dt;
    if(air.age>1.f&&(!B(a,0x2505)||touched(a))){
        TRACE("[hh] land node=%u age=%u floor=%d y=%d",node,(unsigned)air.age,(int)F(a,0x10f0),(int)F(a,0x44));
        stop_air(a,true);
        if(drawn_fall(node)){
            bool run=H(a,0x1410)>=50&&!blocked();
            unsigned dest=cliff_landing(node,run,air.age);
            unsigned blend=dest==548||dest==550?10:4;
            enter(a,dest,0,blend,false);
            if(node==dest&&bound(a)&&!blocked())take_edge(a,move(node),0,false);
        }
        else if(node==4116||node==4117)enter(a,4111,0,0,false);
        else if(node==4070||node==4072)enter(a,4071,58,0,false);
        else if(node==4031||node==4032)enter(a,4033,44,10,false);
        else if(node==4034||node==4037)enter(a,4033,58,node==4037?2:10,false);
        else finish(a,1,0);
        return true;
    }
    if(air.drag>0&&air.speed>0){
        air.speed-=air.drag*dt;
        if(air.speed<0)air.speed=0;
        F(a,0x1010)=hm_hud_sine(air.yaw)*air.speed;
        F(a,0x1018)=hm_hud_sine(air.yaw+16384)*air.speed;
    }
    if(fall_timeout(a,node,dt,420.f)){
        TRACE("[hh] fall timeout=%u guard=%u age=%u",node,air.guard,(unsigned)air.fall_age);
        finish(a,4,1);
        return true;
    }
    return false;
}
static void field_step(Word a,const struct Move *m,float f,float dt);
static struct {Word actor,area,kind,source,anim;} cliff;
static bool ledge_kind(unsigned n){return n==0||n==1||n==14;}
static void note_cliff(Word a,unsigned n){
    cliff.actor=a;cliff.area=B(a,0x1054);
    cliff.kind=n;cliff.source=bound(a)?node:0;cliff.anim=U(a,0xf18);
}
static Word ledge(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||blocked()||H(a,0x2506)!=4||!ledge_kind(H(a,0x250a))||B(a,0x31e0))
        return call(0x2c8110,a,b,c,d);
    unsigned n=H(a,0x250a),mode=B(a,0x2505);
    bool seen=cliff.actor==a&&cliff.kind==n&&cliff.area==B(a,0x1054)&&cliff.anim==U(a,0xf18);
    /* GU 4/0 can be selected one tick before setting the air flag.
       Follow a confirmed ground selection only, never a climbing state. */
    if(!(mode==2&&!touched(a))&&!(n==0&&!mode&&seen))return call(0x2c8110,a,b,c,d);
    unsigned src=seen?cliff.source:0;
    cliff.actor=0;
    if(active)clear(a);
    bool armed=drawn(a);
    /* A roll carried on private GU 16/0 receives the ordinary 4/1
       drop request. Distinguish it from a walk-off by the captured
       escape action, never by a late B press. H110 / H111. */
    bool roll=n==1&&seen&&H(a,0x2508)==16&&!H(a,0x250c)&&
        (armed?(src>=233&&src<=235)||src==238:src==5);
    /* checkFallAction dispatches Escape to escape_jump_start. The
       shoulder state is not a second dash check inside this branch. */
    unsigned id=roll?(armed?537:455):armed?(n==1?512:537):(n==1?161:n==0?451:455);
    TRACE("[hh] cliff kind=%u from=%u prev=%u/%u mode=%u drawn=%u into=%u",n,src,
          H(a,0x2508),H(a,0x250c),mode,armed,id);
    enter(a,id,0,10,false);
    if(!bound(a)||node!=id)return H(a,0x2506)==4?call(0x2c8110,a,b,c,d):0;
    /* Capture the first press without advancing the motion a second time. */
    if(armed)take_edge(a,move(id),0,false);
    else field_step(a,move(id),0,0);
    return 0;
}
