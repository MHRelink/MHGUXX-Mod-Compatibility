/* GU +2CBFCC, g1/36 → +2D1DBC owns the fixed debit and the
 * native escape request. Adopt only its first confirmed MOT46. */
static Word dive_guard;
static void end_dive(Word a){
    if(a&&dive_guard==a){
        if(F(a,0x2b40)<=2.f)F(a,0x2b40)=0.f;
        dive_guard=0;
    }
}
static void guard_dive(Word a){
    if(F(a,0x2b40)<2.f){
        F(a,0x2b40)=2.f;
        dive_guard=a;
    }
}
static void adopt_dive(Word a){
    if(!a||a!=owner||active||blocked()||drawn(a)||B(a,5)!=1||
       H(a,0x2506)!=1||H(a,0x250a)!=36||H(a,0x4b4)!=46||
       !(F(a,0x500)>=0&&F(a,0x500)<=2.f))return;
    /* +2D1E38 sets physics 2 during MOT46 while feet are still on
       the floor. Only retire that prelaunch marker at zero lift. */
    if(B(a,0x2505)&&!(B(a,0x2505)==2&&touched(a)&&F(a,0x1014)==0.f))return;
    reset_field();
    if(field_move(a,2401,F(a,0x500),2,false)){
        B(a,0x2505)=0;
        guard_dive(a);
        TRACE("[hh] dive from=1/36 stamina=%u",(unsigned)F(a,0x13e0));
    }
}
static bool dive_step(Word a,const struct Move *m,float f,float dt){
    if(node!=2401&&node!=2407&&node!=2408&&node!=2409&&node!=2402)return false;
    guard_dive(a);
    float last=m->end?m->end:lengths[m->clip]-1;
    if(node==2401){
        if(f>=last){
            unsigned id=has_evade_extender(a)?2409:2407;
            if(field_move(a,id,0,m->blend,false))motion_impulse(a);
        }
        return true;
    }
    if(node!=2402){
        if(air.age>1&&(!B(a,0x2505)||touched(a))){
            stop_air(a,true);
            if(!field_move(a,2402,0,10,false))return true;
        }else if(fall_timeout(a,node,dt,360)){
            finish(a,4,1);
        }else if(node!=2408&&f>=last)field_move(a,2408,0,m->blend,false);
        return true;
    }
    Word held=0,edge=0;
    bool live=!blocked()&&sample(&held,&edge);
    if(!live)field.pending=0;
    bool run=live&&H(a,0x1410)>=50;
    if(live&&!pad_state.spent&&f>=DIVE_ROLL-DIVE_PRE&&(edge&ROLL))field.pending=FIELD_ROLL;
    if(run&&f>=DIVE_DASH&&(held&R)&&F(a,0x13e0)>0){
        field_join(a,f,last,true);
        return true;
    }
    if(live&&field.pending==FIELD_ROLL&&f>=DIVE_ROLL){
        field.pending=0;
        if(can_pay(a,5)){
            end_dive(a);
            if(field_roll(a,5,stick(a)))return true;
        }
    }
    if(f>=last&&!(run&&field_join(a,f,last,false)))field_resume(a,run);
    return true;
}
