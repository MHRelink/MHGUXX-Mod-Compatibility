/* Recall Kinsect: a sweep on exit, then a real return. A failed or
   interrupted launch must not grant the heal or the stamina discount. */
static struct {
    Word insect;
    unsigned area,before,id,power,ko,exhaust,heading;
    bool waiting,departed,back,tuned;
    float x,y,z,age,buff;
    int stamina,half;
    struct KinLink link;
    struct KinRegistration tuned_row;
} recall;
#include "w13_sweep.inc"
static void stop_recall(Word a,bool reset){
    Word k=recall.insect;
    if(a&&recall.tuned&&same_kin_link(a,&recall.link)){
        Word h=k+0x13a8;
        if(throw_work(k,h)&&same_kin_row(h,recall.tuned_row)&&H(h,0x34)==recall.id&&H(h,0x38)==ig_sw.power&&
           B(h,0x56)==ig_sw.stun&&B(h,0x59)==ig_sw.drain){
            H(h,0x38)=recall.power;B(h,0x56)=recall.ko;B(h,0x59)=recall.exhaust;
        }
    }
    ig_sweep_finish(a,k);
    recall.tuned=recall.waiting=recall.departed=recall.back=false;
    if(reset){recall.insect=0;recall.buff=0;recall.half=0;}
}
static void call_back(Word a){
    if(!same_kin_link(a,&windup))return;
    Word k=windup.insect;
    dust_order(a,k,0);
    if(!same_kin_link(a,&windup))return;
    stop_recall(a,false);
    if(!same_kin_link(a,&windup))return;
    recall.link=windup;
    recall.area=B(a,0x1054);recall.insect=k;
    recall.heading=H(a,0xfec);recall.age=0;recall.before=H(k,0x13dc);
    recall.x=F(a,0x40);recall.y=F(a,0x44)+145.f;recall.z=F(a,0x48);
    recall.waiting=true;
    if(H(k,0x15bc)==0&&H(k,0x15be)==2){
        /* Already on the way home with a real part result. */
        recall.departed=recall.back=true;
    }else{
        call(0x4824dc,k,2,0,0);
        if(!same_kin_link(a,&recall.link)){stop_recall(0,true);return;}
        int arm=arm_status(a);
        if(arm<0){stop_recall(0,true);return;}
        recall.departed=!arm;
    }
    TRACE("[ig] recall begin k=%x state=%u/%u out=%u",k,H(k,0x15bc),H(k,0x15be),recall.departed);
}
static void tune_recall(Word a){
    if(!recall.waiting||recall.tuned||recall.back||!bound(a)||!same_kin_link(a,&recall.link))return;
    Word k=recall.insect,h=k+0x13a8;
    if(recall.area!=B(a,0x1054)||!throw_work(k,h)||!B(h,5)||H(h,0x34)==recall.before)return;
    if(ig_sw.requested&&!ig_sweep_has(a,k))return;
    unsigned power=H(h,0x38);
    if(power==0||power>4096)return;
    recall.power=power;recall.id=H(h,0x34);recall.tuned_row=kin_row(h);
    recall.ko=B(h,0x56);recall.exhaust=B(h,0x59);
    bool blunt=(U(h,0x40)&3)==1;
    H(h,0x38)=(power*RETURN_MV+GU_KIN_BASE/2)/GU_KIN_BASE;
    B(h,0x56)=blunt?RETURN_KO:0;B(h,0x59)=blunt?RETURN_DRAIN:0;
    ig_sw.power=H(h,0x38);ig_sw.stun=B(h,0x56);ig_sw.drain=B(h,0x59);
    recall.tuned=true;
    TRACE("[ig] recall sweep id=%u base=%u mv=%u",recall.id,power,H(h,0x38));
}
static void recall_step(Word a,float dt){
    if(!(dt>0.f)||(!recall.waiting&&recall.buff<=0.f))return;
    Word k=recall.insect;
    if(!throw_owner(a,k)||H(a,0x2506)>=512||(int16_t)H(a,0x13d6)<=0){
        stop_recall(a,true);return;
    }
    if(recall.link.gear!=U(a,0x13c4)||recall.link.descriptor!=U(k,0x136c)){
        stop_recall(0,true);return;
    }
    if(recall.buff>0){
        int now=(int16_t)H(a,0x3340),cost=recall.stamina-now;
        if(cost>0&&now>=0){
            /* Refund half of actual GU costs, including the one-point
               flight drain after native stamina skills have applied. */
            recall.half+=cost;
            if(recall.half>=2){
                call(0x11d2698,a,recall.half/2,0,0);
                recall.half&=1;
            }
        }
        recall.stamina=(int16_t)H(a,0x3340);
        recall.buff-=dt;
    }
    if(!recall.waiting)return;
    if(!same_kin_link(a,&recall.link)){stop_recall(0,true);return;}
    if(B(a,0x1054)!=recall.area||H(a,0x2506)==64||recall.age>480){
        stop_recall(a,false);return;
    }
    recall.age+=dt;
    int arm=arm_status(a);
    if(arm<0){stop_recall(0,true);return;}
    if(!arm){
        recall.departed=true;
        if(!recall.back&&recall.age<RETURN_SWEEP&&H(k,0x15bc)==1&&!ig_sw.wall){
            if(!bound(a)||(node!=4005&&node!=4007&&node!=4009)){
                stop_recall(a,false);
                return;
            }
            ig_sweep_arm(a,k);
            if(!same_kin_link(a,&recall.link)||(ig_sw.allocated!=~0u&&!ig_sweep_has(a,k))){
                stop_recall(0,true);return;
            }
            unsigned turn=(unsigned)(recall.age*(65536.f/RETURN_SWEEP));
            float side=hm_hud_sine(turn)*RETURN_RADIUS;
            float front=RETURN_REACH-hm_hud_sine(turn+16384)*RETURN_RADIUS;
            float sn=hm_hud_sine(recall.heading),cs=hm_hud_sine(recall.heading+16384);
            F(k,0x15c0)=recall.x+front*sn+side*cs;
            F(k,0x15c4)=recall.y;
            F(k,0x15c8)=recall.z+front*cs-side*sn;
            ig_sweep_flight(a,k,dt);
        }
        if(!recall.back&&recall.age>=RETURN_SWEEP){
            bool flying=recall.departed;
            stop_recall(a,false);
            if(!same_kin_link(a,&recall.link))return;
            recall.waiting=recall.back=true;recall.departed=flying;
            order(a,0);
        }
        return;
    }
    if(!recall.departed){
        if(recall.age>6.f)stop_recall(a,false);
        return;
    }
    if(!recall.back&&recall.age<RETURN_SWEEP)return;
    stop_recall(a,false);
    if(!same_kin_link(a,&recall.link)||ig_locked(a))return;
    int cap=(int16_t)call(0x27c708,a,32,0,0);
    if(!same_kin_link(a,&recall.link)||ig_locked(a))return;
    int left=(int16_t)H(a,0x3340);
    if(cap>left&&cap<32768){
        call(0x11d2698,a,cap-left,0,0);
        if(!same_kin_link(a,&recall.link)||ig_locked(a))return;
    }
    call(0x2a451c,a,RETURN_HEAL,0,0);
    if(!same_kin_link(a,&recall.link)||ig_locked(a))return;
    recall.buff=RETURN_TIME;recall.stamina=(int16_t)H(a,0x3340);recall.half=0;
    TRACE("[ig] recall delivered health=%u stamina=%u timer=%u",H(a,0x13d6),H(a,0x3340),RETURN_TIME);
}
