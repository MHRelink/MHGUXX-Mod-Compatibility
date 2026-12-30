static struct {
    struct Anchor mark;
    float age,last,next;
    unsigned count;
    bool soft;
} drill;
static bool thrust(unsigned id){return id==4399||id==4406||id==4408||id==4409||id==4436||id==4437||id==4439||id==4446;}
static bool drilling(unsigned id){return id==4402||id==4414||id==4431||id==4443;}
typedef void (__attribute__((pcs("aapcs-vfp"))) *ZoneCheck)(Word,float);
static void __attribute__((pcs("aapcs-vfp"))) hitzone(Word a,float zone){
    if(a&&a==owner&&bound(a)&&thrust(node)){
        /* The zone query precedes this contact. A previous soft contact
           whose target could not be bound cannot qualify a different one. */
        bool soft=zone+.000001f>=DB_RasenzanSuccessPhysicalMeatAdjustRate;
        TRACE("[db] zone node=%u value=%d accept=%u",node,(int)(zone*1000+.5f),soft);
        if(!drill.mark.target)drill.soft=soft;
    }
    ((ZoneCheck)(uintptr_t)(base+0x11ba93c))(a,zone);
}
static void drill_contact(Word a,Word target,Word work){
    if(thrust(node)){
        if(drill.soft&&!drill.mark.target){
            bool ok=anchor_at(&drill.mark,a,target,work);
            TRACE("[db] spiral mark=%u joint=%u radius=%u",ok,drill.mark.joint,(unsigned)drill.mark.radius);
            drill.soft=ok;
        }
    }else if(drilling(node)&&target==drill.mark.target){
        drill.last=drill.age;
        drill.count++;
        TRACE("[db] drill count=%u age=%u",drill.count,(unsigned)drill.age);
    }
}
static void drill_start(Word a,unsigned id,unsigned prev){
    if(id==4400||id==4445||id==4405||id==4440){
        drill.mark.target=0;drill.count=0;drill.soft=false;
        drill.age=drill.last=0;drill.next=DB_RasenzanChargePeriodicUpdateHitIdFrame;
    }
    if(id==4408||id==4437)impulse(a,H(a,0xfec),400.f/27.f,0.f,.1f);
    if(id==4409||id==4436)impulse(a,H(a,0xfec),-900.f/18.f,1000.f/18.f,-.1f);
    if(id==4399||id==4446)impulse(a,H(a,0xfec),400.f/27.f,800.f/20.f,.1f);
    if(id==4403||id==4407||id==4438||id==4442)impulse(a,H(a,0xfec),0,25,-.9f);
    if(id==4414||id==4431)impulse(a,H(a,0xfec),0,0,0);
    if(moves[id].mid==219){
        F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=F(a,0x1024)=air.used=0;
    }else if(!drilling(id)&&!thrust(id)&&(drilling(prev)||thrust(prev)))drill.mark.target=0;
}
static bool drill_step(Word a,float f,float dt){
    if(moves[node].mid==219&&air.live&&air.used==0){
        float dst[3];
        if(f<40&&locate(a,&drill.mark,dst)&&follow_point(a,dst,-86.f,550.f,36.f))return true;
        drill.mark.target=0;
        impulse(a,H(a,0xfec),special[node].up,0,special[node].gravity);
    }
    if(thrust(node)){
        bool ki=demon(a);
        bool high=node==4436||node==4439||node==4409||node==4406;
        if(drill.soft&&drill.mark.target){
            play(a,ki?4431:4414,0,4);
            return true;
        }
        if(high&&touched(a)){
            stop_air(a,true);play(a,ki?4434:4411,0,6);return true;
        }
        if(moves[node].mid==213&&f>=6.f){
            play(a,ki?(high?4439:4446):(high?4406:4399),0,0);
            return true;
        }
        if(moves[node].mid==214&&air.age>=(high?18.f:20.f)){
            play(a,ki?(high?4438:4442):(high?4407:4403),0,10);
            return true;
        }
    }
    if(!drilling(node))return false;
    drill.age+=dt;
    float dst[3];
    bool locked=locate(a,&drill.mark,dst)&&follow_point(a,dst,-86.f,550.f,36.f);
    if(!locked||drill.age-drill.last>DB_Rasenzan_CheckEnemyHitFrame||drill.count>=DB_RasenzanMaxHitNum){
        bool full=drill.count>=DB_RasenzanMaxHitNum;
        play(a,demon(a)?(full?4449:4441):(full?4404:4417),full?0:18,4);
        return true;
    }
    if(drill.age>=drill.next){
        register_strike(a,moves[node].hit,DB_RasenzanChargePeriodicUpdateHitIdFrame);
        drill.next+=DB_RasenzanChargePeriodicUpdateHitIdFrame;
    }
    return true;
}
