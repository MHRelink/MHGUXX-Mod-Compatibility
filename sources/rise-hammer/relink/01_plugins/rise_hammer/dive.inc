/* Root 94. GU +2d1dbc receives the actual 1:36 dive, initializes
   status effects and calls +2a5ebc once before the W02 handoff. */
static void protect_dive(Word a){
    if(F(a,0x2b40)<2.f){
        F(a,0x2b40)=2.f;
        dive_guard=a;
    }
}
static void adopt_dive(Word a){
    if(a!=owner||active||quest_ended||H(a,0x2506)!=1||H(a,0x250a)!=36||
       B(a,5)!=1||(B(a,0x2749)&1)||H(a,0x4b4)!=46||B(a,0x1054)==0xff)return;
    float first=F(a,0x500);
    Word p=pad();
    if(!p||(U(p,0x1d0)&0x100)||forge_graphics_isMenuOpen()||menu_open()||
       !(first>=0.f&&first<=2.f))return;
    /* +2d1e38 marks the grounded wind-up as physics mode 2. Never
       detach an already launched, airborne or interrupted actor. */
    if(B(a,0x2505)&&!(B(a,0x2505)==2&&ground_contact(a)&&F(a,0x1014)==0.f))return;
    field.holding=field.pulling=field.airborne=false;
    if(!field_stage(a,2455,first,2,false))return;
    B(a,0x2505)=0;
    protect_dive(a);
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] dive paid stamina100=%d",(int)(F(a,0x13e0)*100.f));
#endif
}
static bool dive_step(Word a,float f,float last,Word held,Word pressed,bool blocked){
    if(node!=2455&&node!=2461&&node!=2462&&node!=2463&&node!=2456)return false;
    protect_dive(a);
    if(node==2455){
        if(f>=last&&field_stage(a,longer_evade(a)?2463:2461,0,10,false))node_impulse(a,node);
        return true;
    }
    if(node!=2456){
        if(air.age>1.f&&(!B(a,0x2505)||ground_contact(a))){
            ground_reset(a,true);
            field_stage(a,2456,0,10,false);
        }else if(air.age>=360.f){
            finish(a,4,1);
        }else if(node!=2462&&f>=last)field_stage(a,2462,0,10,false);
        return true;
    }
    /* 2456 checks running before Cmd24. Keep the F92..95 buffer
       only for a legal B. Low stamina consumes it at the F96 gate. */
    bool go=!blocked&&H(a,0x1410)>=50;
    bool fast=go&&(held&R)&&F(a,0x13e0)>0.f;
    const struct FieldRoute *r=go?field_route(node,f,last,H(a,0x1410),fast):0;
    if(r&&r->to==1906){
        end_dive(a);
        run_join(a,r);
    }else if(!blocked&&field_open(5,f,pressed&ROLL)&&F(a,0x13e0)>=150.f){
        if(go)face(a,intent(a,false));
        finish(a,1,6);
    }else if(f>=last){
        if(r){end_dive(a);run_join(a,r);}
        else finish(a,1,0);
    }
    return true;
}
