/* A field action owns the W13 carrier only for its actual duration.
   Reuse the CB/LS camera projection and the verified GU damage windows.
   All motions and command gates are from the Insect Glaive FSM. */
static struct RiseWireRequest recovery;
static struct KinLink field_order;
static struct {
    unsigned kind,request,heading;
    int side;
    bool airborne,pulling,holding,stowed,directed;
    float anchor[3],age,release,partial;
} field;
#include "hm_ray.inc"
static bool kick_id(unsigned id){
    return id==460||id==2287||id==2288||(id>=2769&&id<=2776)||id==2831||id==2832;
}
static bool climb_from_air(Word a,unsigned state,float f);
static bool climb_enter(Word a,unsigned join);
static bool kick_step(Word a,float f,float dt);
static bool field_id(unsigned id){
    /* W13 steps and drawn cliff exits are interspersed with field
       moves in the FSM. Use the registered leaves, not a range. */
    return dive_id(id)||(id<ARRAY_SIZE(move_index)&&field_leaf[move_index[id]])||
           (field.stowed&&id>=2945&&id<=2948);
}
static bool field_cast(unsigned id){
    return id==509||id==511||id==524||id==528||id==833||id==1055||id==1093||id==1106;
}
static bool field_landing(unsigned id){return id>=1899&&id<=1930;}
static bool recovery_start(unsigned id){return id==1079||id==1086;}
static bool slope_air(unsigned id){return id==485||id==486;}
static bool natural_fall(unsigned id){return (id>=161&&id<=165)||(id>=474&&id<=480)||slope_air(id);}
static unsigned field_state(void){
    return field.pulling&&field.age>=field.release?pull_fall[field.airborne][field.kind]:node;
}
static void reset_field(void){
    slide_state.actor=0;slide_state.leaf=0;
    recovery.remaining=0.f;field.request=0;field.age=0;
    field.holding=field.pulling=field.airborne=field.stowed=field.directed=false;
    field.side=0;
}
static void field_started(unsigned prev,unsigned id){
    bool on=field_id(id);field.stowed=on;
    if(!on){reset_field();return;}
    if(!slide_floor_move(id)&&!slope_air(id)){slide_state.actor=0;slide_state.leaf=0;}
    if(!((field_cast(prev)||recovery_start(prev))&&field.request==21))field.request=0;
    bool same_pull=field.pulling&&(move(prev)->exit==id||pull_fall[field.airborne][field.kind]==id);
    if(!(prev==677&&id==678)&&!same_pull)field.age=0;
    if(id!=677&&id!=678)field.holding=false;
    if(field_cast(id)||field_landing(id)||slide_floor_move(id)||id==466||swap_id(id)||recovery_start(id))
        field.pulling=false;
}
static bool camera_ray(Word a,float reach,bool airborne,uint16_t *heading,float *x,float *y,float *z){
    Word m=U(base,0x184d750),cam=m?U(m,0x54):0;
    if(!cam)return false;
    *x=F(cam,0x60)-F(cam,0x40);*y=F(cam,0x64)-F(cam,0x44);*z=F(cam,0x68)-F(cam,0x48);
    float r=wire_length(*x,*y,*z);
    if(!(r>.001f)||!__builtin_isfinite(r))return false;
    *x/=r;*y/=r;*z/=r;
    *heading=wire_aim_heading(*x,*z,*heading);
    wire_reticle_direction(a,airborne,reach,*heading,x,y,z);
    float norm=(*x)*(*x)+(*y)*(*y)+(*z)*(*z);
    return norm>.98f&&norm<1.02f;
}
static bool begin_cast(Word a,unsigned kind){
    if(kind>2||ready_bugs()<wire_cost[5+kind].count)return false;
    bool jumping=air.live||B(a,0x2505)==2;
    bool wait=!jumping&&!active&&H(a,0x2506)==1&&H(a,0x1410)<50;
    unsigned id=kind==2?(jumping?1106:833):kind==1?(jumping?1093:wait?528:524):(jumping?1055:wait?511:509);
    const struct WireTrajectory *v=&wire_trajectories[jumping][kind];
    uint16_t heading=intent(a,false);
    float x=hm_hud_sine(heading),z=hm_hud_sine(heading+16384),y=0;
    if(kind==2){
        if(!camera_ray(a,v->reach,jumping,&heading,&x,&y,&z))return false;
    }else{
        float elev=v->elevation,ny=F(a,0x1084);
        if(!jumping&&ny>.01f){
            elev+=field_atan(-(x*F(a,0x1080)+z*F(a,0x1088))/ny)*(180.f/3.14159265f);
            elev=clampf(elev,kind?-45.f:0.f,45.f);
        }
        uint16_t angle=(int)(elev*65536.f/360.f);
        float flat=hm_hud_sine(angle+16384);
        x*=flat;z*=flat;y=hm_hud_sine(angle);
    }
    /* igv_start needs the new endpoint on the first frame. A rejected
       recast must leave the current strand pointing to its own anchor. */
    float before[3]={field.anchor[0],field.anchor[1],field.anchor[2]};
    unsigned prior=node;
    field.anchor[0]=F(a,0x40)+x*v->reach;
    field.anchor[1]=F(a,0x44)+y*v->reach;
    field.anchor[2]=F(a,0x48)+z*v->reach;
    if(!play_facing(a,id,heading,10)){
        if(a==owner&&node==prior)for(unsigned i=0;i<3;i++)field.anchor[i]=before[i];
        return false;
    }
    field.kind=kind;field.airborne=jumping;
    field.heading=heading;
    pay_wire(wire_cost[5+kind].frames,false);
    return true;
}
static void pull(Word a){
    static const unsigned starts[2][3]={{1171,1173,1128},{1071,1135,1122}};
    const struct WireTrajectory *v=&wire_trajectories[field.airborne][field.kind];
    float x=field.anchor[0]-F(a,0x40),y=field.anchor[1]-F(a,0x44),z=field.anchor[2]-F(a,0x48);
    float distance=wire_length(x,y,z);
    unsigned entry=node==511?7:node==528?5:0;
    if(!play(a,starts[field.airborne][field.kind],entry,entry?0:field.kind==2?10:2,false)){
        if(air.live&&B(a,0x2505)==2)finish(a,4,1);
        else finish(a,1,0);
        return;
    }
    field.release=distance*v->lift_fraction/v->speed;
    field.pulling=true;field.partial=0;
    float factor=distance>.001f?v->speed/distance:0.f;
    impulse(a,H(a,0xfec),y*factor,0.f,0.f);
    F(a,0x1010)=x*factor;F(a,0x1018)=z*factor;
}
static void pull_physics(Word a,float dt){
    float t=field.age-field.release;
    if(t>=0.f){
        F(a,0x1014)+=field.partial;field.partial=0.f;
        F(a,0x1024)=air.used=-1.5f;
    }else if(dt>0&&t+dt>0){
        float fraction=(dt+t)/dt;
        F(a,0x1024)=air.used=-1.5f*fraction*fraction;
        field.partial=-1.5f*(t+dt)*(1.f-fraction);
    }
}
#include "w13_hit_poses.inc"
static bool valid_reaction(Word a){
    if(hit_clip_valid(a))return hit_escape(a);
    unsigned n=H(a,0x250a),mode=B(a,0x2505),phase=B(a,5),motion_id=H(a,0x4b4);
    if(n==4||n==5){
        if(mode==2)return !touched(a)&&phase==1&&motion_id==(n==4?0x10e:0x114);
        return mode==4&&phase==2&&motion_id==(n==4?0x106:0x109);
    }
    if(n==25)return rise_tumble_window(mode,phase,motion_id);
    for(unsigned i=0;i<ARRAY_SIZE(wire_recovery_motions);i++){
        const struct WireRecoveryMotion *m=wire_recovery_motions+i;
        if(m->action==n&&m->motion==motion_id&&m->physics==mode&&m->phase==phase&&
           (!m->previous||(H(a,0x2508)==64&&H(a,0x250c)==m->previous))&&
           F(a,0x500)>=m->first_frame&&F(a,0x500)<m->end_frame)return true;
    }
    return false;
}
static bool recover_air(Word a,unsigned dest,uint16_t heading,unsigned blend){
    if(ready_bugs()<wire_cost[8].count||!play_facing(a,dest,heading,blend))return false;
    recovery.remaining=0;field.airborne=dest==1079;
    field.heading=heading;
    pay_wire(wire_cost[8].frames,true);
    return true;
}
static bool fall_recovery(Word a,unsigned from){
    /* 536/535 -> 76 -> (78) -> 49 -> 1079, with the stick sampled at
       execution. Never broaden GU's separate damage reaction window. */
    if((from!=536&&from!=535)||node!=from||!bound(a)||!drawn(a)||!air.live||
       B(a,0x2505)!=2||touched(a)||B(a,0x31e0)||blocked()||!buttons.valid||
       ((buttons.bits|buttons.edge)&0x100))return false;
    if(!recover_air(a,1079,intent(a,false),6))return false;
    TRACE("[ig] wirefall from=%u to=1079 yaw=%u stamina=%u",from,field.heading,(unsigned)F(a,0x13e0));
    return true;
}
static void try_recovery(Word a,float dt){
    if(active||H(a,0x2506)!=64||blocked()){recovery.remaining=0;return;}
    Word p=pad();
    if(!p||U(p,0x1d0)&0x100){recovery.remaining=0;return;}
    unsigned n=H(a,0x250a);
    bool edge=rise_recovery_edge(U(p,0x1d0),U(p,0x1e0),ZL|ROLL);
    if(!rise_request_ready(&recovery,n,edge,dt)||!valid_reaction(a)||
       ready_bugs()<wire_cost[8].count)return;
    unsigned dest=B(a,0x2505)==2?1079:1086;
    unsigned heading=intent(a,false);
    if((n==2||n==4||n==25||n==119)&&H(a,0x1410)<50)heading+=32768;
    if(!recover_air(a,dest,heading,10))return;
    TRACE("[ig] wirefall from=64/%u to=%u stamina=%u",n,dest,(unsigned)F(a,0x13e0));
}
static unsigned slide_start(Word a){
    /* 1906 evaluates Stick 15,12,11 in camera space, before changing
       heading. The following wire clips already start at the full turn. */
    int d=(int16_t)(intent(a,false)-H(a,0xfec));
    if(d<=-24576||d>=24576)return 1925;
    return d>=8192?1924:d<=-8192?1923:1907;
}
static void field_land(Word a){
    bool large=false,small=false,slide=false;
    unsigned source=move(node)->land==489?489:0;
    if(field.pulling){
        unsigned kind=field.kind;
        float age=field.age-field.release;
        if(!field.airborne){
            source=kind==0?510:kind==1?527:845;
            large=(kind==0&&age>=60.f)||(kind==1&&age>=40.f);
            slide=(kind==1&&age<40.f)||(kind==2&&age<24.f);
        }else{
            if(kind==2)source=1119;
            slide=kind==0&&age<40.f;
            large=age>=40.f;
        }
    }else if(node>=679&&node<=686){
        /* A drop out of a wire hang selects 489, never slide selector 1906. */
        large=air.age>=110.f;small=air.age<50.f;
    }else large=air.age>=((field.airborne||node==466)?80.f:70.f);
    unsigned mag=landing_input(a);
    bool moving=mag>=110;
    unsigned dest=slide?(mag>=50?slide_start(a):1907):
                  large?(moving?1928:1930):small?(moving?1901:1899):(moving?1904:1903);
    if(kick_id(node)){
        /* CountJumpTimer starts on 460/413/415. 409 and 462 inherit it. */
        dest=air.age>=120.f?(moving?1928:1930):(moving?1904:1903);
    }
    if(natural_fall(node)){
        /* CountJumpTimer is initialized on the start, preserved by the loop. */
        bool walk=node==161||node==162||node==165;
        if(air.age<(walk?60.f:62.f))dest=moving?1901:1899;
        else if(air.age<(walk?120.f:100.f))dest=moving?1904:1903;
        else dest=moving?1928:1930;
    }
    float carry=slope_air(node)&&slide_state.actor==a?slide_state.speed:0.f;
    stop_air(a,true);reset_jump();
    if(source&&downhill_enter(a,source,0.f,carry))return;
    TRACE("[ig] field land from=%u age=%u y=%d floor=%d to=%u",node,(unsigned)air.age,(int)F(a,0x44),(int)F(a,0x10f0),dest);
    if(!play(a,dest,0,slide?10:4,false))finish(a,1,0);
}

/* Common input commands have a distinct meaning from the W13 commands.
   Resolve the chord before reading X, so an early switch never pays for a dash. */
static unsigned field_key(Word a){
    sample_pad(a,delta(a));
    if(!buttons.valid||buttons.spent||blocked())return 0;
    Word h=buttons.edge|buttons.bits,e=buttons.edge;
    if((h&(ZL|ZR))==(ZL|ZR)&&(e&(ZL|ZR))){
        buttons.pair=0;buttons.spent=true;return 39;
    }
    if((h&ZL)||buttons.pair){
        struct Keys key=read_input(a);
        if(key.cmd==196||key.cmd==37||key.cmd==38){
            buttons.spent=true;return key.cmd;
        }
        return 0;
    }
    if(!air.live&&((split_keys&&(e&ZR))||
        ((h&weapon_key())&&(h&(X|A))==(X|A)&&(e&(weapon_key()|X|A))))){
        buttons.spent=true;return 22;
    }
    if(e&(X|A|ROLL)){
        buttons.spent=true;
        return e&ROLL?24:e&X?21:1;
    }
    return 0;
}
static unsigned sheathed_swap_id(bool dash){
    return dash?(page?2950:2949):(page?2951:2943);
}
static bool begin_field(Word a){
    unsigned k=field_key(a);
    unsigned n=H(a,0x250a);
    if(k==196){
        bool dash=H(a,0x2506)==2&&(n==2||n==12||n==13||n==15);
        return play(a,sheathed_swap_id(dash),0,10,true);
    }
    if(k>=37&&k<=39)begin_cast(a,k-37);
    return k||buttons.pair;
}
static unsigned field_target(unsigned k,float f,unsigned *reserve){
    if(field.holding&&k==40&&node==677&&f<30.f){
        *reserve=k;return 0;
    }
    const struct Move *m=move(field_state());
    bool pioneer=node>=2945&&node<=2948;
    if(pioneer&&(k==21||k==22||k==39)){
        if(f<36.f)return false;
        if(f<56.f){*reserve=k;return 0;}
        return 1; // The pioneer exit has a shared draw/cast bridge.
    }
    for(unsigned i=0;i<m->n;i++){
        const struct Gate *g=gates+m->first+i;
        if(g->cmd!=k&&!(k==21&&g->cmd==2)&&!(k==24&&g->cmd==152))continue;
        if(f+g->pre<g->begin||(g->end&&f>=g->end))continue;
        if(f<g->begin){*reserve=k;return 0;}
        return g->to;
    }
    return false;
}
static bool field_draw(Word a,bool special,float f){
    unsigned heading=field.heading;
    if(air.live){
        bool hang=field.holding,natural=natural_fall(node);
        if(!play(a,extracts(a)&1?4055:4052,0,10,true))return false;
        if(hang)impulse(a,heading,10,5,-1.2f);
        else if(!natural)F(a,0x1024)=air.used=-1.5f;
        return true;
    }
    if(H(a,0x1410)>=50)return play_facing(a,special?4146:roundslash?4148:4050,heading,10);
    if(special)return play_facing(a,4146,pose_heading(a,f),10);
    face(a,pose_heading(a,f));
    finish(a,1,1);
    return true;
}
static bool field_hang(Word a,unsigned blend){
    if(!play(a,677,0,blend,true))return false;
    field.holding=true;field.pulling=false;field.partial=0;
    impulse(a,H(a,0xfec),0,0,0);
    return true;
}
static void field_return(Word a){
    bool move=H(a,0x1410)>=50&&!blocked();
    if(move)face(a,intent(a,false));
    else face(a,pose_heading(a,F(a,0x500)));
    finish(a,move?2:1,0);
}
/* Stick 17 and 16 split the two sides at ±40 degrees. The exact reverse
   is claimed by 17 first on slide, 16 first on the marking exit. */
static int field_side(int angle,bool left_first){
    if(angle>=-7281&&angle<=7281)return 0;
    if(angle==-32768)return left_first?-1:1;
    return angle>0?-1:1;
}
static bool field_turn(Word a,float f){
    if(!buttons.valid||((buttons.bits|buttons.edge)&0x100)||B(a,0x31e0)||
       B(a,0x2505)||drawn(a)||!bound(a))return false;
    unsigned dest=0,blend=10;
    unsigned aim=intent(a,false);
    int angle=(int16_t)(aim-H(a,0xfec));
    if(node==5&&f>=39&&f<=46&&(angle>=24576||angle<=-24576)){
        dest=(buttons.bits&R)&&F(a,0x13e0)>0.f?34:33;
    }else if(node==1907||(node>=1923&&node<=1925)){
        /* One crossing of Stick RUN. 1911/1912/1919 choose another
           clip relative to the new pose, not the pre-slide facing. */
        float edge=node==1907?30.f:32.f;
        if(H(a,0x1410)<110||F(a,0x500)>=edge||f<edge)return false;
        int side=field_side((int16_t)(aim-pose_heading(a,f)),true);
        if(node==1923)dest=side<0?1909:side>0?1910:1908;
        else if(node==1924)dest=side<0?1914:side>0?1913:1915;
        else if(node==1925)dest=side<0?1917:side>0?1918:1916;
        else dest=side<0?1922:side>0?1921:1926;
        blend=side?4:10;
    }else if(node==1928&&f>=30&&f<=34&&(angle>=16384||angle<=-16384)){
        dest=1927;blend=0;
    }
    if(!dest)return false;
    TRACE("[ig] field turn=%u from=%u f100=%u angle=%d",dest,node,(unsigned)(100*f),angle);
    return play(a,dest,0,blend,false);
}
#include "w13_items.inc"
static void field_advance(Word a,float f,float dt){
    const struct Move *m=move(node);
    float end=length[clip]-1;
    if(node==460&&kick_step(a,f,dt))return;
    fly(a,f,dt);previous=f;field.age+=dt;
    if(slope_air(node)&&slide_state.actor==a){
        slide_state.speed-=dt*slideFlySubSpeed/60.f;
        if(slide_state.speed<1.f)slide_state.speed=1.f;
    }
    bool moving=H(a,0x1410)>=50&&!blocked();
    if(node==2949||node==2950){
        if(f>=end&&!play(a,m->exit,41,0,false))field_return(a);
        return;
    }
    unsigned k=field_key(a);
    if(!buttons.valid||blocked()||((buttons.bits|buttons.edge)&0x100))field.request=0;
    if(field.request==22&&!air.live&&!same_kin_link(a,&field_order))field.request=0;
    /* Resolve the command before testing whether it can replace an
       earlier edge. Only neutral B can reserve the F30 release early. */
    if(field.holding&&k==24)k=moving?29:40;
    if(field.holding&&k==1)k=(node==678||f>=30.f)?40:0;
    if(node==5&&k==24&&!moving)k=32;
    bool casting=field_cast(node)||recovery_start(node);
    if(k&&field.request){
        unsigned reserve=0;
        bool eligible=casting?(k==21&&f+10.f>=end):
                      (field_target(k,f,&reserve)||reserve);
        if(!eligible)k=0;
    }
    if(k){
        if(k==22&&!air.live)field_order=kin_link(a,local_kinsect(a));
        field.heading=moving?intent(a,false):pose_heading(a,f);
        field.side=direction(a);
        field.directed=moving;
        field.request=0;
    }
    if(casting){
        if(k==21&&f+10.f>=end)field.request=k;
        if(recovery_start(node)){
            if(f<20&&moving)face(a,intent(a,false));
            if(f>=end&&!play(a,m->exit,0,node==1086?10:0,false))finish(a,4,1);
            return;
        }
        if(node==511&&f>WIRE_WAIT_LIFT_START){
            float step=(wire_wait_height(f)-wire_wait_height(f-dt))/dt;
            if(!air.live)impulse(a,H(a,0xfec),step,0,0);
            else F(a,0x1014)=step;
        }
        if(f>=end)pull(a);
        return;
    }
    if(!field.holding&&landing_due(a,air.age)){field_land(a);return;}
    if(field.pulling)pull_physics(a,dt);
    /* HunterWireJumpUpEnd switches the input table immediately. The
       current motion may finish before entering the common loop. */
    unsigned state=field_state();
    if(!field.holding&&air.live&&fall_timeout(a,state,dt,air.age>480.f)){finish(a,4,1);return;}
    if(!k)k=field.request;
    field.request=0;
    if(!air.live&&downhill_priority(a,f,k))return;
    bool swap=node==2943||node==2951;
    unsigned target=k?field_target(k,f,&field.request):0;
    if(target){
        if(k==24&&target==486&&downhill_jump(a))return;
        if(field.holding&&k==29&&can_enter(a,466)){
            if(play_facing(a,466,field.heading,6))return;
        }
        if(field.holding&&k==40){
            /* W13 683 reads the frame within MOT1062 or MOT1063. The
               total hang clock drives the lower-priority timeout only. */
            if(!play(a,hang_drop(f),0,6,true))finish(a,4,1);
            return;
        }
        if(k>=37&&k<=39&&begin_cast(a,k-37))return;
        if(k==196&&(target==2952||target==2953)&&
           play_facing(a,sheathed_swap_id(target==2953),pose_heading(a,f),10))return;
        if((k==21||k==22)&&field_draw(a,k==22,f))return;
        if(k==1&&(natural_fall(node)||field.pulling||kick_id(node))&&field_hang(a,field.pulling?0:10))return;
        if((k==24||k==32)&&target==10){
            // root.sit must leave the GU actor in charge of crouching
            // and its Bleeding timer. No roll cost on this transition.
            if(!air.live&&!drawn(a)&&!B(a,0x2505)&&(k==24||!field.directed)){
                finish(a,1,23);
                return;
            }
        }else if(k==24&&target!=486){
            if(swap){
                struct Keys key={.side=field.side};
                if(play(a,choose(2944,a,&key),0,10,true))return;
            }else if(field.directed||(!air.live&&target==5)){
                unsigned dest=air.live?466:5;
                if(play_facing(a,dest,field.heading,6))return;
            }
        }
    }
    if(field.holding){
        if(field.age>=600.f){
            if(!play(a,686,0,6,false))finish(a,4,1);
        }else if(node==677&&f>=end&&!play(a,678,0,0,false))finish(a,4,1);
        return;
    }
    if(!air.live){
        bool ready=moving&&!field.request&&!buttons.pair;
        /* In a sheathed switch ItemUse precedes Stick. Moving landings
           check the running exit first. Never steal a higher reservation. */
        bool item=!k&&!field.request;
        if(item&&swap&&field_item(a,f))return;
        if(slide_floor_move(node)){
            if(item&&field_item(a,f))return;
            downhill_step(a,f,end,dt);return;
        }
        if(ready){
            /* Roll checks the reverse turn, slide, then dash. The moving
               landing rows instead prefer dash or a running recovery. */
            if(field_turn(a,f))return;
            if(node==5&&downhill_enter(a,node,f,0.f))return;
            if(stride_join(a,f,end))return;
            if((node==1901||node==1904||node==1928)&&downhill_enter(a,node,f,0.f))return;
        }
        if(item&&!swap&&field_item(a,f))return;
        bool turn_end=(node==33||node==34||node==1927)&&f>=40;
        if(f>=end||turn_end||(ready&&node>=2945&&node<=2948&&f>=64))field_return(a);
        return;
    }
    if(!field.request&&!buttons.pair&&climb_from_air(a,state,f))return;
    unsigned next=state!=node?state:m->exit;
    if(f>=end&&next&&next!=node&&field_id(next)){
        if(!play(a,next,m->entry,m->blend,false))finish(a,4,1);
    }
}
