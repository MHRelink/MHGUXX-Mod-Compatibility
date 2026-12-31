/* GU's terrain pass writes climbability alongside the contact normal.
   A normal alone persists after leaving the wall. Never use it as a hit. */
static bool climbable(Word a){
    if(a!=owner||!(U(a,0x2770)&0x40)||(int16_t)H(a,0x13d6)<=0||B(a,0x31e0))return false;
    float x=F(a,0x2e90),y=F(a,0x2e94),z=F(a,0x2e98),sq=x*x+z*z;
    return sq>.90f&&sq<1.10f&&y>-.25f&&y<.25f;
}
static bool vine(Word a){
    return air.live&&B(a,0x2505)==2&&B(a,0x1054)==defense_area&&climbable(a)&&
           F(a,0x44)>F(a,0x10f0)+1.f;
}
static bool plant(Word a,float f,const struct Move *m){
    if(!air.live||blocked()||!buttons.valid||buttons.spent||queue.g||
       ((buttons.bits|buttons.edge)&0x100)||!vine(a))return false;
    for(unsigned i=m->first;i<m->first+m->n;i++){
        const struct Gate *g=&gates[i];
        if(g->to!=298||g->cmd||f<g->begin||(g->end&&f>=g->end))continue;
        float x=F(a,0x2e90),z=F(a,0x2e98);
        /* A deliberate steer away wins over a residual inward velocity.
           A neutral vault still has to travel into the climbable face. */
        if(H(a,0x1410)>=50){
            unsigned d=intent(a,false);
            if(!(x*hm_hud_sine(d)+z*hm_hud_sine(d+16384)<-.1f))return false;
        }else if(!(x*F(a,0x1010)+z*F(a,0x1018)<-.25f))return false;
        uint16_t yaw=wire_aim_heading(-x,-z,H(a,0xfec));
        if(turn_into(a,4155,yaw,g->entry,g->blend,false))return true;
        break;
    }
    return false;
}
static bool wall_step(Word a,float f){
    if(node<4155||node>4160||(node==4157&&f>=move(node)->start))return false;
    bool run=node>=4158;
    if(run&&drawn(a)){
        /* The source switches the weapon at distinct frames in each turn. */
        unsigned i=(unsigned)clampf(f,0,length[clip]-1);
        if(grip[grip_id[gripBase[clip]+i]].joint==2)call(0x2a2560,a,0,0,0);
    }
    if(!B(a,0x2505)||touched(a)){
        stop_air(a,true);
        if(!play(a,drawn(a)?4125:1899,0,10,false))idle(a);
        return true;
    }
    if(!vine(a)||(run&&!(F(a,0x13e0)>0.f))){
        if(!play(a,drawn(a)?536:162,0,10,false))finish(a,4,1);
        return true;
    }
    if(!run||f<length[clip]-1)return false;
    /* Preserve the three authored entry frames while GU attaches. */
    if(!drawn(a)){
        if(climb_enter(a,node))return true;
        clear(a);
        F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        select_action(a,1,8,12);
        if(H(a,0x2506)!=16)return true;
    }
    finish(a,4,1);return true;
}
