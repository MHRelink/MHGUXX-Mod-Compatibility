/* Only host.frame inspects the hunter. Preview the gates without consuming
   edges or changing the reservations used by field and climb actions.
   Store the result, including its motion variant, in the normal HUD buffer. */
static bool hint_available(Word a,unsigned dest){
    return dest&&can_enter(a,dest)&&clip_row(clip_id(move(dest)->mid)-1);
}
static bool hint_window(const struct Gate *g,float f){
    return f+g->pre>=g->begin&&(!g->end||f<g->end);
}
static void hint_attack(struct HmGauge *v,unsigned i,Word a,const struct Move *m,
                        float f,struct Keys k,unsigned cmd){
    k.cmd=cmd;
    for(unsigned j=0;j<m->n;j++){
        const struct Gate *g=gates+m->first+j;
        if(!accepts(g,&k))continue;
        unsigned dst=choose(g->to,a,&k);
        if(i<2&&!v->follow[i])v->follow[i]=dst;
        if(!hint_window(g,f)||!hint_available(a,dst))continue;
        if(cmd==41&&(!air.live||B(a,0x2505)!=2||touched(a)||B(a,0x31e0)))continue;
        if(i<2)v->follow[i]=dst;
        v->lit|=1u<<i;
        return;
    }
}
static unsigned hint_field(unsigned cmd,float f,bool future){
    const struct Move *m=move(field_state());
    for(unsigned i=0;i<m->n;i++){
        const struct Gate *g=gates+m->first+i;
        if(g->cmd!=cmd&&!(cmd==21&&g->cmd==2)&&!(cmd==24&&g->cmd==152))continue;
        if(hint_window(g,f)||(future&&f<g->begin))return g->to;
    }
    return 0;
}
static void hint_stowed(struct HmGauge *v,Word a,float f){
    bool open=!active&&free_ground(a);
    bool swap=node==2943||node==2951;
    if(v->mod){
        bool dash=open&&H(a,0x2506)==2&&(H(a,0x250a)==2||H(a,0x250a)==12||
                  H(a,0x250a)==13||H(a,0x250a)==15);
        bool airborn=air.live||B(a,0x2505)==2;
        bool idle=open&&H(a,0x2506)==1&&H(a,0x1410)<50;
        unsigned target=active?hint_field(196,f,false):0;
        if(airborn){
            /* Ground uses the middle column for book swap. In the air
               the same space belongs to the reticle cast (Cmd 39). */
            v->layout=IG_AIR_WIRE;
            if(hint_field(39,f,false)&&ready_bugs()>=wire_cost[7].count&&hint_available(a,1106)){
                uint16_t yaw=H(a,0xfec);
                float dx,dy,dz;
                if(camera_ray(a,wire_trajectories[1][2].reach,true,&yaw,&dx,&dy,&dz))v->lit|=2;
            }
        }else if(open||target==2952||target==2953){
            dash=dash||target==2953;
            if(hint_available(a,dash?(page?2950:2949):(page?2951:2943)))v->lit|=2;
        }
        if((open||hint_field(37,f,false))&&ready_bugs()>=wire_cost[5].count&&
           hint_available(a,airborn?1055:idle?511:509))v->lit|=1;
        if((open||hint_field(38,f,false))&&ready_bugs()>=wire_cost[6].count&&
           hint_available(a,airborn?1093:idle?528:524))v->lit|=4;
        return;
    }
    if(!active)return;
    if(slide_floor_move(node)){
        if(!slide_link(a))return;
        v->layout=IG_SLIDE;v->guide=GUIDE_WEAPON;
        v->follow[0]=hint_field(21,f,true);
        unsigned b=hint_field(24,f,false);
        v->follow[1]=b?b:hint_field(24,f,true);
        bool moving=H(a,0x1410)>=50;
        bool turn=false;
        if((node==915||node==916||node==926)&&moving){
            int angle=(int16_t)(intent(a,false)-H(a,0xfec));
            turn=angle>=16384||angle<=-16384;
        }
        if(!(turn&&node==926)&&hint_field(21,f,false)&&
           (!moving||hint_available(a,roundslash?4148:4050)))v->lit|=1;
        if(!turn&&b&&hint_available(a,b)&&(b!=486||descent_floor(a)))v->lit|=2;
        if(hint_field(196,f,false)&&hint_available(a,sheathed_swap_id(true)))v->lit|=4;
    }else if(field.holding&&(node==677||node==678)){
        v->guide=GUIDE_WEAPON;v->layout=IG_HANG;
        if(hint_field(21,f,false)&&hint_available(a,extracts(a)&1?4055:4052))v->lit|=1;
        if(hint_field(29,f,false)&&hint_available(a,466))v->lit|=2;
        /* Neutral B, unlike directional B, may wait from frame zero. */
        if(((node==677&&f<30.f)||hint_field(40,f,false))&&hint_available(a,hang_drop(f)))v->lit|=4;
    }else if(swap){
        v->guide=GUIDE_WEAPON;v->layout=IG_SHEATH_SWITCH;
        if(hint_field(21,f,false)&&(H(a,0x1410)<50||hint_available(a,roundslash?4148:4050)))v->lit|=1;
        if(hint_field(24,f,false)&&hint_available(a,choose(2944,a,&(struct Keys){.side=direction(a)})))v->lit|=2;
        if(hint_field(38,f,false)&&ready_bugs()>=wire_cost[6].count&&hint_available(a,524))v->lit|=4;
    }else if(air.live&&!field_cast(node)&&!recovery_start(node)&&!dive_id(node)&&node!=460){
        bool hang=field.pulling||natural_fall(node)||kick_id(node);
        v->follow[0]=hint_field(21,f,true);
        v->follow[1]=hang?hint_field(1,f,true):0;
        if(hint_field(21,f,false)&&hint_available(a,extracts(a)&1?4055:4052))v->lit|=1;
        if(hang&&hint_field(1,f,false)&&hint_available(a,677))v->lit|=2;
        if(hint_field(24,f,false)&&hint_available(a,466))v->lit|=4;
        if(v->follow[0]||v->follow[1]||v->lit){
            v->guide=GUIDE_WEAPON;v->layout=IG_FLIGHT;
        }
    }
}
static void ig_guide_snapshot(struct HmGauge *v,Word a,Word p){
    v->follow[0]=v->follow[1]=v->lit=0;v->layout=IG_STANDARD;
    if(!p||!v->show_hints||((U(p,0x1d0)|U(p,0x1e0))&0x100)||
       (active&&!bound(a))){
        v->guide=GUIDE_HIDDEN;v->mod=v->aim=false;
        return;
    }
    float f=F(a,0x500);
    if(!active&&H(a,0x2506)==64){
        v->guide=GUIDE_HIDDEN;v->aim=false;
        if(valid_reaction(a)){
            v->guide=GUIDE_WEAPON;v->layout=IG_ESCAPE;
            if(ready_bugs()>=wire_cost[8].count&&hint_available(a,B(a,0x2505)==2?1079:1086))v->lit=2;
        }
        return;
    }
    if(climb_pose(a)){
        const struct ClimbPhase *phase=runner.phase;
        v->guide=GUIDE_WEAPON;v->layout=IG_RUN;v->aim=false;v->mod=false;
        if(B(a,5)==1&&climbable(a)&&F(a,0x13e0)>0.f){
            v->lit=5;
            if(phase->kick&&f+phase->pre>=phase->start&&!(U(p,0x1d0)&(ZL|ZR|X|A|Y)))v->lit|=2;
        }
        return;
    }
    if(!drawn(a)){hint_stowed(v,a,f);return;}
    if(!active&&!free_ground(a)){
        v->guide=GUIDE_HIDDEN;v->aim=false;
        return;
    }
    if(v->guide==GUIDE_HIDDEN)return;
    struct Keys k={.moving=H(a,0x1410)>=50,.k=v->aim};
    if(k.moving){
        uint16_t yaw=intent(a,false);
        int diff=(int16_t)(yaw-H(a,0xfec));
        k.world_back=diff>24576||diff< -24576;
        if(U(a,0x2540)==1)diff=(int16_t)(H(a,0x140c)-0x4000);
        k.side=diff>24576||diff< -24576?2:diff>8192?-1:diff< -8192?1:0;
    }
    unsigned gait_id=active?0:gait_mid(a);
    const struct Move *m=move(active?node:gait_id==8?248:gait_id>=5&&gait_id<=7?247:k.moving?232:231);
    if(!active)f=0;
    if(node==4155||node==4156){
        v->guide=GUIDE_WEAPON;v->layout=IG_WALL;v->aim=v->mod=false;
        if(U(p,0x1d0)&ZL)return;
        hint_attack(v,0,a,m,f,k,2);
        hint_attack(v,1,a,m,f,k,24);
        if(!(U(p,0x1d0)&ZR))hint_attack(v,2,a,m,f,k,256);
    }else if(v->guide==GUIDE_SILKBIND){
        if(node==535||node==536)v->layout=IG_CLIFF;
        hint_attack(v,0,a,m,f,k,37);
        hint_attack(v,1,a,m,f,k,v->layout==IG_CLIFF?41:196);
        hint_attack(v,2,a,m,f,k,38);
    }else if(v->aim&&v->ground){
        hint_attack(v,0,a,m,f,k,6);
        hint_attack(v,1,a,m,f,k,5);
        hint_attack(v,2,a,m,f,k,v->skill?7:167);
        v->send=v->send&&(v->lit&1);
    }else{
        bool swap=node==2954||node==2955;
        if(swap)v->layout=IG_SWITCH;
        hint_attack(v,0,a,m,f,k,2);
        hint_attack(v,1,a,m,f,k,1);
        hint_attack(v,2,a,m,f,k,swap||!v->ground?24:155);
    }
}
