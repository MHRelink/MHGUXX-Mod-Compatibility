/* GU 4/1 is shared by a walk and a roll over the edge. Save the outgoing
   action before clear() drops the W13 carrier. This token lives only for
   the associated airborne GU 4/0 or 4/1 on the same hunter and map. */
static struct LedgeOrigin { Word actor,pool;unsigned area,roll,heading; } ledge_origin;
static bool native_fall(Word a){
    return H(a,0x2506)==4&&H(a,0x250a)<=1&&B(a,0x2505)==2&&!B(a,0x31e0);
}
static void remember_ledge(Word a){
    if(H(a,0x2506)!=4||H(a,0x250a)>1)air.released=false;
    if(!native_fall(a)||ig_locked(a)){
        ledge_origin.actor=0;return;
    }
    if(active&&!air.live&&roll_id(node)&&H(a,0x4b4)==0x500+active){
        unsigned yaw=H(a,0xfec);
        switch(node){
        case 233:yaw+=16384;break;
        case 234:yaw-=16384;break;
        case 238:case 2947:yaw+=32768;break;
        case 2946:yaw-=8192;break;
        case 2948:yaw+=8192;break;
        }
        ledge_origin=(struct LedgeOrigin){a,bank,B(a,0x1054),node,(uint16_t)yaw};
    }
}
static bool take_ledge(Word a){
    if(a!=owner||active||air.released||blocked()||!native_fall(a)||B(a,5)!=1||touched(a))return false;
    unsigned native=H(a,0x4b4),n=H(a,0x250a);
    bool out=drawn(a);
    if(out?(native!=1331&&native!=1330):(native!=15&&native!=14))return false;
    bool rolling=ledge_origin.actor==a&&ledge_origin.pool==bank&&ledge_origin.area==B(a,0x1054);
    unsigned id=out?(rolling?561:536):(rolling?478:n?162:474);
    if(!can_enter(a,id))return false;
    float vx=F(a,0x1010),vy=F(a,0x1014),vz=F(a,0x1018),g=F(a,0x1024);
    float age=F(a,0x500)-(n?(out?60.f:56.f):0.f);
    unsigned first=rolling?0:(unsigned)clampf(age,0,104);
    unsigned marker=B(a,0x2ed3);
    bool spent=buttons.spent;
    if(rolling){
        if(!turn_into(a,id,ledge_origin.heading,first,6,false))return false;
    }else if(!play(a,id,first,6,false))return false;
    air.jump=marker;
    /* The GU walk and dash already use the same velocities as the source.
       Preserve each component if the native action has advanced. Only a
       genuine roll-over starts a fresh arc instead of the GU walk-off. */
    if(!rolling&&g<0.f&&g>=-5.f&&__builtin_isfinite(vx)&&
       __builtin_isfinite(vy)&&__builtin_isfinite(vz)){
        F(a,0x1010)=vx;F(a,0x1014)=vy;F(a,0x1018)=vz;
        F(a,0x1024)=air.used=g;air.age=first;
    }
    TRACE("[ig] cliff %u/%u from=%u n=%u entry=%u height=%d vy100=%d",4,n,
          rolling?ledge_origin.roll:0,id,first,(int)(F(a,0x44)-F(a,0x10f0)),(int)(F(a,0x1014)*100));
    ledge_origin.actor=0;
    /* Entering a fall is not a button press. Process the edge on this
       same tick through the actual fall gates (dash X F6, roll B F30). */
    buttons.spent=spent;
    if(out)command(a,id,first);
    else field_advance(a,first,0);
    return true;
}
static Word ledge(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||blocked()||!native_fall(a))return call(0x2c8110,a,b,c,d);
    remember_ledge(a);
    if(active&&!bound(a))clear(a);
    if(!B(a,5)){
        /* GU initializes collision, the drop and its native airborne
           flags before W13 can take over. Never dispatch that twice. */
        Word rc=call(0x2c8110,a,b,c,d);
        if(take_ledge(a))return 0;
        return rc;
    }
    return take_ledge(a)?0:call(0x2c8110,a,b,c,d);
}
