/* W13 keeps GU in 1/30 on actual vines. Use the existing +318
   action slot, leaving unrelated wall, weapon and lip callers to GU. */
#include "ig_climb.h"
static struct WallRun {
    Word actor,bank,ptr;
    unsigned area,cell,idx,join,setup_cell;
    const struct ClimbPhase *phase;
    float prior,x,z,want_x,want_z,stuck;
    bool kick;
} runner;
static Word released_vine;
static bool left_vine;
static bool climb_action(Word a,unsigned n){
    return H(a,0x2506)==1&&H(a,0x250a)==n;
}
static bool climb_valid(Word a){
    return a&&a==owner&&a==runner.actor&&bank&&runner.bank==bank&&
           B(a,0x1054)==runner.area&&!drawn(a)&&!B(a,0x31e0)&&!active;
}
static unsigned climb_pose(Word a){
    if(!climb_valid(a)||!runner.phase||!climb_action(a,30)||runner.idx>=CLIP_COUNT||
       H(a,0x4b4)!=0x500+runner.cell||!runner.ptr||
       U(bank,8+4*runner.cell)!=runner.ptr||U(bank,8+4*slot[runner.idx])!=runner.ptr||
       U(runner.ptr,8)!=length[runner.idx])return 0;
    return runner.idx+1;
}
/* A callback can finish a native operation after 1/30 or the local
   hunter has changed. Keep the native result. Do not drop or advance
   the replacement, including when it is still climbing another wall. */
static bool climb_attached(Word a){
    return climb_valid(a)&&climb_action(a,30)&&B(a,5)==1&&climbable(a)&&!ig_locked(a);
}
static bool climb_returned(Word a,float frame){
    if(climb_attached(a)&&climb_pose(a)&&F(a,0x500)==frame)return true;
    if(runner.actor==a)runner.actor=0;
    return false;
}
static Word climb_keys(void){
    Word p=pad();
    if(!p||blocked())return 0;
    Word bits=U(p,0x1d0)|U(p,0x1e0);
    return bits&0x100?0:bits;
}
static bool climb_gu(void){
    return U(base+VT,0x260)==base+0x2a302c&&
           morph_weapon_entry(0x2a8384,0xe92d4070,0xed2d8b04)&&
           morph_weapon_entry(0x2d0ab8,0xe92d48f0,0xe1a04000)&&
           U(base,0x2cc700)==0xea0010ec;
}
static bool climb_motion(Word a,unsigned n,unsigned entry,unsigned blend){
    const struct ClimbPhase *phase=0;
    for(unsigned i=0;i<ARRAY_SIZE(climb_phases);i++)
        if(climb_phases[i].id==n){phase=climb_phases+i;break;}
    if(!phase||!climb_valid(a)||!climb_action(a,30))return false;
    unsigned idx=clip_id(phase->mid)-1;
    if(idx>=CLIP_COUNT||entry>=length[idx]-1)return false;
    Word ptr=clip_row(idx);
    if(!ptr)return false;
    unsigned cell=bind_slot(slot[idx]);
    if(!cell)return false;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+cell,blend?0x81:0,blend>2?blend-2.f:0.f,(float)entry,1.f);
    /* The same slot may have been restarted at another frame by GU. */
    if(!climb_attached(a)||H(a,0x4b4)!=0x500+cell||F(a,0x500)!=(float)entry||
       U(bank,8+4*cell)!=ptr||clip_row(idx)!=ptr){
        if(runner.actor==a)runner.actor=0;
        return true;
    }
    runner.cell=cell;runner.ptr=ptr;runner.idx=idx;
    runner.phase=phase;runner.prior=entry;runner.kick=false;
    F(a,0x14b0)=F(a,0x14b4)=F(a,0x50c)=1.f;
    TRACE("[ig] wall n=%u mid=%u entry=%u cell=%u stamina=%u",n,phase->mid,entry,cell,(unsigned)F(a,0x13e0));
    return true;
}
static bool climb_selected(Word a,unsigned area){
    /* Contact can disappear during the stock 1/8 setup. It is checked
       again before 1/30. Position and velocity still need the caller. */
    return a==owner&&B(a,0x1054)==area&&!drawn(a)&&!B(a,0x31e0)&&
           (climb_action(a,8)||climb_action(a,30))&&!ig_locked(a);
}
static bool climb_enter(Word a,unsigned join){
    if(!climbable(a)||!climb_gu()||blocked()||drawn(a)||!(F(a,0x13e0)>0.f))return false;
    if(active&&!bound(a))return false;
    unsigned old=H(a,0x2506),n=H(a,0x250a),source_cell=H(a,0x4b4);
    if(!climb_action(a,8)&&!climb_action(a,30)){
        /* Rejecting the native transition must not silently drop the
           current W13 motion or the original gravity. */
        unsigned area=B(a,0x1054);
        select_action(a,1,8,12);
        if(a!=owner)return true;
        if(!climb_action(a,8)&&!climb_action(a,30))
            return old!=H(a,0x2506)||n!=H(a,0x250a);
        if(!climb_selected(a,area))return true;
        if(active){
            clear(a);
            if(!climb_selected(a,area))return true;
            F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        }
    }
    runner.actor=a;runner.bank=bank;runner.area=B(a,0x1054);runner.join=join;
    runner.setup_cell=join?source_cell:0;
    runner.phase=0;runner.ptr=0;runner.kick=false;
    runner.want_x=runner.want_z=runner.stuck=0.f;
    released_vine=0;
    TRACE("[ig] vine join=%u from=%u/%u height=%d",join,old,n,(int)F(a,0x44));
    return true;
}
static bool climb_member(const unsigned short *v,unsigned count,unsigned n){
    for(unsigned i=0;i<count;i++)if(v[i]==n)return true;
    return false;
}
static bool climb_from_air(Word a,unsigned state,float f){
    if(kick_id(node)){
        if(!(U(a,0x2770)&0x40))left_vine=true;
        if(!left_vine)return false;
        state=node<=2288?(node==460?460:409):node>=2831?462:node>=2773?413:415;
    }
    if(!vine(a)||drawn(a)||!buttons.valid||((buttons.edge|buttons.bits)&0x100))return false;
    bool wire=climb_member(climb_wire,ARRAY_SIZE(climb_wire),state);
    if(!wire&&!climb_member(climb_fall,ARRAY_SIZE(climb_fall),state))return false;
    float nx=F(a,0x2e90),nz=F(a,0x2e98);
    bool moving=H(a,0x1410)>=50;
    unsigned heading=moving?intent(a,false):H(a,0xfec);
    float inward=nx*hm_hud_sine(heading)+nz*hm_hud_sine(heading+16384);
    /* A real vine also has IsWallTsuta, independent of the approach
       cone. Sliding jumps have it from frame 0, air evades from 30. */
    bool catch_vine=slope_air(state)||(state==466&&f>=30.f);
    if(!wire&&!catch_vine&&inward>-.5f)return false;
    if(wire&&moving&&inward>.1f)return false;
    return climb_enter(a,0);
}
static void climb_drop(Word a){
    runner.actor=0;
    released_vine=a;
    if(climb_action(a,30))select_action(a,1,9,0);
}
static void climb_frame(Word a){
    if(ig_locked(a)||B(a,0x31e0)||drawn(a)){
        runner.actor=released_vine=0;return;
    }
    if(runner.actor&&(!climb_valid(a)||(!climb_action(a,8)&&!climb_action(a,30))))
        runner.actor=0;
    if(active)return;
    if(!climbable(a)){
        /* GU clears the contact bit for the one 1/8 setup tick still
           displaying the previous stow clip. Keep the entry offset
           only. No wall motion until the next true contact and MOT36. */
        if(runner.actor==a&&runner.setup_cell&&climb_action(a,8)&&!runner.phase&&
           runner.setup_cell==H(a,0x4b4)&&!(U(a,0x2770)&0x40)&&(climb_keys()&R)){
            runner.setup_cell=0;
            return;
        }
        released_vine=0;runner.actor=0;return;
    }
    Word bits=climb_keys();
    if(!(bits&R))released_vine=0;
    if(!runner.actor){
        if(released_vine==a||!(bits&R)||H(a,0x1410)<50||
           (bits&(ZL|ZR|X|A|ROLL|Y)))return;
        bool dash=H(a,0x2506)==2&&H(a,0x250a)==2;
        if(!dash&&!climb_action(a,8)&&!climb_action(a,30))return;
        if(dash){
            unsigned d=intent(a,false);
            if(F(a,0x2e90)*hm_hud_sine(d)+F(a,0x2e98)*hm_hud_sine(d+16384)>.1f)return;
        }
        if(!climb_enter(a,0))return;
    }
    if(climb_action(a,8)&&H(a,0x4b4)==36)select_action(a,1,30,0);
}

/* The surface supplies the normal. A camera-relative stick ahead runs
   upward. W13's positive local X is left on the contacted surface. */
static unsigned climb_direction(Word a){
    int angle=(int16_t)(intent(a,false)-H(a,0xfec));
    return angle>12288?54:angle<-12288?53:angle>4096?52:angle<-4096?51:50;
}
static float climb_curve(unsigned base_idx,unsigned last,float frame,const short *curve){
    unsigned i=(unsigned)clampf(frame,0.f,last);
    float x=curve[base_idx+i];
    if(i<last)x+=clampf(frame-i,0.f,1.f)*(curve[base_idx+i+1]-x);
    return x*.1f;
}
static float climb_height(unsigned idx,float frame){
    unsigned last=length[idx]-1,i=(unsigned)clampf(frame,0.f,last),k=rootBase[idx]+i;
    float y=rootY[k];
    if(i<last)y+=clampf(frame-i,0.f,1.f)*(rootY[k+1]-y);
    return y*.1f;
}
static bool climb_travel(Word a,float frame){
    float x=F(a,0x40),z=F(a,0x48),dx=runner.want_x,dz=runner.want_z;
    float wanted=dx*dx+dz*dz;
    if(wanted>1.f&&(x-runner.x)*dx+(z-runner.z)*dz<.15f*wanted)runner.stuck+=delta(a);
    else runner.stuck=0.f;
    if(runner.stuck>=5.f)return false;
    unsigned idx=runner.idx,last=length[idx]-1,offset=runner.phase->root;
    float old=runner.prior;
    if(!(frame>=0.f&&frame<=last+6.f)||!(old>=0.f))return false;
    float along=climb_curve(offset,last,frame,climb_x)-climb_curve(offset,last,old,climb_x);
    float rise=climb_height(idx,frame)-climb_height(idx,old);
    if(frame<old){
        if(!runner.phase->loop||old<last-6.f||frame>6.f)return false;
        along+=climb_curve(offset,last,last,climb_x);
        rise+=climb_height(idx,last);
    }
    runner.x=x;runner.z=z;runner.prior=frame;
    runner.want_x=-F(a,0x2e98)*along;runner.want_z=F(a,0x2e90)*along;
    F(a,0x40)=x+runner.want_x;F(a,0x48)=z+runner.want_z;
    F(a,0x44)+=rise;
    return true;
}
static void climb_kick(Word a,unsigned request){
    bool neutral=H(a,0x1410)<50;
    unsigned n=request==441?460:request==443?(neutral?2775:2773):(neutral?2770:2769);
    uint16_t heading=H(a,0xfec);
    uint16_t launch=heading+(request==441?32768:request==443?24576:40960);
    if(!can_enter(a,n)){climb_drop(a);return;}
    runner.actor=0;
    left_vine=false;
    if(!turn_into(a,n,launch,0,10,false)){
        if(a==owner&&climb_action(a,30))climb_drop(a);
        return;
    }
    if(n==460)impulse(a,launch,0,0,0);
}
static bool kick_step(Word a,float f,float dt){
    if(landing_due(a,air.age)){field_land(a);return true;}
    float end=move(node)->cut;
    if(!(dt>0.f&&f>=0.f&&previous>=0.f&&previous<=end)){
        finish(a,4,1);return true;
    }
    unsigned last=length[clip]-1;
    float t=clampf(f,0,end),x=climb_curve(0,last,t,climb_z)-climb_curve(0,last,previous,climb_z);
    unsigned yaw=H(a,0xfec);
    if(f<end){
        F(a,0x1010)=hm_hud_sine(yaw)*x/dt;
        F(a,0x1018)=hm_hud_sine(yaw+16384)*x/dt;
        F(a,0x1014)=(root_at(t)-root_at(previous))/dt;
        air.age+=dt;
        if(!(U(a,0x2770)&0x40))left_vine=true;
        previous=t;
        return true;
    }
    /* 460 and 2287 both reference MOT34. Only the neutral path switches
       clips. Use the live launch velocity from this tick onwards. */
    float age=air.age+dt;
    if(H(a,0x1410)<50){
        if(!play(a,2831,0,10,false)){finish(a,4,1);return true;}
    }else{
        node=2287;
        launch(a,move(node)->accel);
        previous=f;
        TRACE("[ig] wall kick continue n=2287 f100=%u",(unsigned)(f*100));
    }
    air.age=age;
    return true;
}
static unsigned climb_after(unsigned next,unsigned desired){
    if(next==447)return desired==51?446:410;
    if(next==450)return desired==52?451:412;
    return next;
}
static bool wants_turn(unsigned cmd,unsigned desired){
    return cmd==desired||(cmd==16&&desired==53)||(cmd==17&&desired==54);
}
/* The GU common action table proposes its vine hop (1/42) before
   dispatching the current 1/30 action. Keep an eligible B for the
   W13 phase. Lip, drop, damage and ordinary GU climbing stay native. */
static bool climb_reserve(Word a){
    if(runner.actor!=a||!climb_pose(a)||!climbable(a)||
       B(a,5)!=1||!climb_gu()||!(F(a,0x13e0)>0.f))return false;
    Word keys=climb_keys(),device=pad();
    const struct ClimbPhase *phase=runner.phase;
    if(!keys||!device||!phase->kick||!(U(device,0x1e0)&ROLL)||
       (keys&(ZL|ZR|X|A|Y))||F(a,0x500)+phase->pre<phase->start)return false;
    runner.kick=true;
    TRACE("[ig] wall reserve n=%u at=%u",phase->id,(unsigned)F(a,0x500));
    return true;
}

/* f_2cbfcc dispatches 1/30 exclusively to f_2d0ab8(a,0,1).
   GU retains control of initial setup, over-the-lip travel and detach. */
static bool climb_advance(Word a,Word b,Word c,Word d,Word *result){
    if(runner.actor!=a||!climb_action(a,30))return false;
    if(!climb_valid(a)||ig_locked(a)||!climbable(a)||!climb_gu()){
        runner.actor=0;
        return false;
    }
    if(!runner.phase){
        *result=call(0x2cbfcc,a,b,c,d);
        if(!climb_attached(a)){
            if(runner.actor==a)runner.actor=0;
            return true;
        }
        if(runner.join>=4158&&runner.join<=4160){
            const struct ClimbJoin *j=climb_joins+runner.join-4158;
            if(!climb_motion(a,j->to,j->entry,j->blend))runner.actor=0;
        }else{
            unsigned dir=H(a,0x1410)>=50?climb_direction(a):50;
            if(!climb_motion(a,dir==50?405:(dir==52||dir==54)?408:407,0,6))
                runner.actor=0;
        }
        /* 4158..4160 join an open loop at F37/F35/F169. An edge on
           its first frame can arrive after the selector has returned. */
        if(runner.actor==a&&runner.join)climb_reserve(a);
        return true;
    }
    if(!climb_pose(a)||B(a,5)!=1){runner.actor=0;return false;}
    float f=F(a,0x500);
    *result=0;
    call(0x2a302c,a,0x20000000,0,0);
    if(!climb_returned(a,f))return true;
    typedef Word (__attribute__((pcs("aapcs-vfp"))) *Lip)(Word,Word,Word,float,float);
    Word lip=((Lip)(uintptr_t)(base+0x2a8384))(a,0,0,180.f,60.f);
    if(!climb_returned(a,f))return true;
    if(lip){
        TRACE("[ig] wall lip n=%u",runner.phase->id);
        runner.actor=0;released_vine=a;
        return false;
    }
    const struct ClimbPhase *p=runner.phase;
    float end=p->cut?p->cut:length[runner.idx]-1;
    Word keys=climb_keys(),device=pad();
    bool moving=H(a,0x1410)>=50;
    if(!keys||!(F(a,0x13e0)>0.f)){climb_drop(a);return true;}
    if(p->kick&&device&&(U(device,0x1e0)&ROLL)&&f+p->pre>=p->start&&
       !(keys&(ZL|ZR|X|A|Y)))runner.kick=true;
    if(runner.kick&&f>=p->start){climb_kick(a,p->kick);return true;}
    if((!(keys&R)||!moving)&&!runner.kick){climb_drop(a);return true;}
    if(!climb_travel(a,f)){climb_drop(a);return true;}
    if(p->charge&&delta(a)>0.f){
        /* The stock continuous debit applies GU skills, Dash Juice
           and simulation step once. Its normal run hook filters by LR. */
        typedef void (__attribute__((pcs("aapcs-vfp"))) *RunDebit)(Word,float);
        ((RunDebit)(uintptr_t)(base+0x2a5ce4))(a,-6.4f);
        if(!climb_returned(a,f))return true;
        if(!(F(a,0x13e0)>0.f)){climb_drop(a);return true;}
    }
    unsigned desired=moving?climb_direction(a):50;
    if(!p->loop&&f>=end&&p->next){
        if(!climb_motion(a,climb_after(p->next,desired),p->entry,p->blend))climb_drop(a);
        return true;
    }
    if(!runner.kick&&moving){
        for(unsigned i=p->first;i<p->first+p->count;i++){
            const struct ClimbTurn *t=climb_turns+i;
            if(f>=t->start&&wants_turn(t->cmd,desired)){
                if(!climb_motion(a,t->to,t->entry,t->blend))climb_drop(a);
                break;
            }
        }
    }
    return true;
}
