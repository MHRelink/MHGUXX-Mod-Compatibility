/* Sheathed downhill slide. The local W13 tree provides every command
   gate. GU has no Rise surface tag. Use the walkable normal at the foot
   and a same-area check for walls ahead. No patch on either query. */
static bool grade_scan;
static bool slide_floor_move(unsigned id){
    return id==1872||(id>=914&&id<=916)||id==918||(id>=921&&id<=924)||id==926;
}
static bool descent_floor(Word a){
    return !B(a,0x2505)&&!(U(a,0x2514)&0x400)&&!B(a,0x2ed4)&&!B(a,0x1062)&&
           !(U(a,0x1068)&0x800006u)&&F(a,0x1084)>=.64f&&F(a,0x1084)<=1.001f;
}
static bool slope_angle(Word a,uint16_t yaw,float minimum){
    float normal=F(a,0x1080)*hm_hud_sine(yaw)+F(a,0x1088)*hm_hud_sine(yaw+16384);
    return normal>0.f&&normal>minimum*wire_length(normal,F(a,0x1084),0.f);
}
/* Return -1 when the caller's selection has gone stale. Even the
   fallback must not be issued to a new actor or motion in that case. */
static int slide_probe(Word a,uint16_t yaw,float reach,bool stride_source){
    Word map=U(base,0x21270e0),area=B(a,0x1054);
    if(grade_scan||!map||(map&3)||!area||area>=32||
       !morph_weapon_entry(0x1831cc,0xe92d4070,0xe24dd018))return 0;
    Word table=bank,equip=U(a,0x13c4),clipset=U(a,0xf18),leaf=node;
    Word mode=H(a,0x2506),sub=H(a,0x250a),tag=H(a,0x4b4);
    Word cell=stride_source?stride.cell:active;
    if(!cell||cell>=256||!table||tag!=0x500+cell)return 0;
    Word row=U(table,8+4*cell);
    if(!row)return 0;
    float dx=hm_hud_sine(yaw),dz=hm_hud_sine(yaw+16384);
    float from[4] __attribute__((aligned(16)))={F(a,0x40),F(a,0x44)+80.f,F(a,0x48),0.f};
    float to[4] __attribute__((aligned(16)))={from[0]+dx*reach,from[1],from[2]+dz*reach,0.f};
    float hit[4] __attribute__((aligned(16)))={0},axis[4] __attribute__((aligned(16)))={0};
    typedef Word (*Segment)(Word,Word,float*,float*,Word,float*,float*,Word,Word);
    grade_scan=true;
    Word result=((Segment)(uintptr_t)(base+0x1831cc))(map,a,from,to,area,hit,axis,0,2);
    grade_scan=false;
    if(a!=owner||table!=bank||leaf!=node||ig_locked(a)||area!=B(a,0x1054)||
       map!=U(base,0x21270e0)||equip!=U(a,0x13c4)||clipset!=U(a,0xf18)||
       mode!=H(a,0x2506)||sub!=H(a,0x250a)||tag!=H(a,0x4b4)||row!=U(table,8+4*cell)||
       B(a,0x31e0)||drawn(a)||B(a,0x2505)||
       (stride_source?stride_mid(a)!=2038:!bound(a)))return -1;
    if(result!=1)return result==0;
    float distance=(hit[0]-from[0])*dx+(hit[2]-from[2])*dz;
    if(!__builtin_isfinite(distance)||!__builtin_isfinite(axis[0]+axis[1]+axis[2]))return 0;
    return !(distance>=0.f&&distance<=reach+.01f&&axis[1]>-.64f&&axis[1]<.64f&&
             dx*axis[0]+dz*axis[2]<-.15f);
}
static void slide_rate(Word a){
    if((node!=915&&node!=916)||!slide_link(a)||ig_locked(a))return;
    float last=slide_state.applied;
    if(F(a,0x50c)!=last||F(a,0x14b0)!=last)return;
    F(a,0x50c)=F(a,0x14b0)=slide_state.applied=slide_state.speed;
}
static void slide_bind(Word a){
    slide_state.actor=a;slide_state.pool=bank;slide_state.area=B(a,0x1054);
    slide_state.gear=U(a,0x13c4);slide_state.resource=U(a,0xf18);
    slide_state.leaf=node;slide_state.cell=active;slide_state.row=U(bank,8+4*active);
    slide_state.applied=playback(node);
    if(node==918||(node>=921&&node<=924))slide_state.speed=1.f;
    slide_rate(a);
    TRACE("[ig] slope node=%u speed100=%d advance100=%d normal1000=%d/%d/%d yaw=%u",node,
          (int)(100*slide_state.speed),(int)(100*slide_state.distance),
          (int)(1000*F(a,0x1080)),(int)(1000*F(a,0x1084)),(int)(1000*F(a,0x1088)),H(a,0xfec));
}
static void slide_continue(Word a,unsigned next,unsigned mix){
    if(play(a,next,0,mix,false))slide_bind(a);
    else if(slide_link(a)&&!ig_locked(a))field_return(a);
}
static bool downhill_enter(Word a,unsigned src,float frame,float previous_speed){
    Word keys=buttons.bits|buttons.edge;
    bool early=src==33||src==34||src==918;
    if(!a||a!=owner||grade_scan||!buttons.valid||!(keys&R)||(keys&0x100)||
       (!early&&((keys&(X|A|ROLL|Y|ZL|ZR))||field.request))||
       buttons.pair||stride_edge.key||H(a,0x1410)<50||F(a,0x13e0)<=0.f||
       B(a,0x31e0)||!descent_floor(a)||air.live||drawn(a)||blocked())return false;
    unsigned id=0;
    for(unsigned i=0;i<ARRAY_SIZE(slides);i++){
        if(slides[i][0]==src&&frame>=slides[i][2]){id=slides[i][1];break;}
    }
    if(!id||!clip_row(clip_id(move(id)->mid)-1))return false;
    uint16_t heading=intent(a,false);
    if(!slope_angle(a,heading,slideSinStart))return false;
    int status=slide_probe(a,heading,80.f,src==1866||src==1873);
    if(status<=0)return status<0;
    if(!turn_into(a,id,heading,0,10,false))return false;
    slide_state.age=slide_state.level=slide_state.slow=slide_state.distance=0.f;
    slide_state.x=F(a,0x40);slide_state.z=F(a,0x48);
    slide_state.speed=src==5?slideEscapeStartSpeed:slideStartSpeed;
    if(previous_speed>slide_state.speed&&previous_speed<=slideMaxSpeed)slide_state.speed=previous_speed;
    slide_bind(a);
    TRACE("[ig] slope from=%u to=%u f=%u",src,id,(unsigned)frame);
    return true;
}
static bool downhill_walk(Word a){
    unsigned n=H(a,0x250a);
    return H(a,0x2506)==2&&(n==2||n==15)&&stride_mid(a)==2038&&
           downhill_enter(a,1866,F(a,0x500),0.f);
}
static bool downhill_jump(Word a){
    if(air.live||!slide_floor_move(node)||!slide_link(a)||!descent_floor(a))return false;
    /* The B gate can fire on the very first tick after the transition,
       before downhill_step has had a chance to record any displacement. */
    float dt=delta(a);
    if(!dt)return false;
    unsigned yaw=pose_heading(a,F(a,0x500)+dt*move_speed());
    float moved=wire_length(F(a,0x40)-slide_state.x,F(a,0x48)-slide_state.z,0.f);
    float advance=(moved>=0.f&&moved<=50.f*dt?moved/dt:0.f)+slideJumpAdvance;
    if(!turn_into(a,486,yaw,0,20,true))return false;
    if(slide_state.speed<slideStartSpeed)slide_state.speed=slideStartSpeed;
    impulse(a,yaw,slideJumpHeight,advance,slideJumpGravity);
    return true;
}
static bool slide_reverse(Word a,int angle){
    if((angle>-16384&&angle<16384)||!slide_link(a))return false;
    unsigned id=angle<=-24576?921:angle>=24576?922:angle<0?923:924;
    field.request=0;
    slide_continue(a,id,10);
    return true;
}
static bool downhill_priority(Word a,float frame,unsigned key){
    if(node==33||node==34||(node==918&&slide_state.slow<3.f&&key!=196))
        return downhill_enter(a,node,frame,0.f);
    if(!(node==915||node==916||node==926)||!key||key==196||
       (node!=926&&(key==21||key==22))||landing_input(a)<50)return false;
    return slide_reverse(a,(int16_t)(intent(a,false)-H(a,0xfec)));
}
static void slide_exit(Word a,bool moving,bool dash){
    bool go=moving&&landing_input(a)>=50;
    face(a,go?intent(a,false):pose_heading(a,F(a,0x500)));
    finish(a,go?2:1,go&&dash?2:0);
}
static void downhill_step(Word a,float f,float last,float dt){
    if(grade_scan||!slide_link(a)||ig_locked(a))return;
    bool run=landing_input(a)>=50;
    bool dash=run&&(buttons.bits&R)&&F(a,0x13e0)>0.f;
    float x=F(a,0x40),z=F(a,0x48);
    float moved=wire_length(x-slide_state.x,z-slide_state.z,0.f);
    slide_state.x=x;slide_state.z=z;slide_state.age+=dt;
    slide_state.distance=moved>=0.f&&moved<=50.f*dt?moved/dt:0.f;
    if(slide_state.age>2.f&&slide_state.distance<.6f)slide_state.slow+=dt;
    else slide_state.slow=0.f;
    if((field.request||buttons.pair)&&f<last)return;
    if(node==918||(node>=921&&node<=924)){
        if(dash)for(unsigned i=0;i<ARRAY_SIZE(slide_run);i++){
            if(slide_run[i][0]==node&&f>=slide_run[i][1]){
                slide_exit(a,true,true);return;
            }
        }
        if(f>=last)slide_exit(a,run,dash);
        return;
    }
    bool pre=node==1872||node==914;
    unsigned yaw=H(a,0xfec),heading=run?intent(a,false):yaw;
    int angle=(int16_t)(heading-yaw);
    if(!pre&&run&&slide_reverse(a,angle))return;
    if(dash&&!pre){
        int step=(int)(.025f*10430.378f*dt+.5f);
        yaw=(uint16_t)(yaw+(angle>step?step:angle<-step?-step:angle));
    }
    bool can=dash&&descent_floor(a)&&slide_state.slow<3.f;
    int free=can?slide_probe(a,pre?heading:yaw,50.f,false):0;
    if(free<0)return;
    if(pre){
        if(!free||!slope_angle(a,heading,slideSinEnd))slide_exit(a,run,dash);
        else if(f>=move(node)->cut)slide_continue(a,915,0);
        return;
    }
    bool down=free&&slope_angle(a,yaw,slideSinEnd);
    if(down)slide_state.level=0;else slide_state.level+=dt;
    if(free&&node!=926){
        float speed=slide_state.speed+dt*(down?slideAddSpeed:-slideSubSpeed)/60.f;
        slide_state.speed=speed>slideMaxSpeed?slideMaxSpeed:speed;
        if(speed<1.f)slide_state.level=60.f*slideKeepTime;
    }
    if(!free||slide_state.level>=60.f*slideKeepTime){slide_continue(a,918,10);return;}
    face(a,yaw);
    if(node!=926)slide_rate(a);
    if(f>=last&&node!=916)slide_continue(a,916,10);
}
