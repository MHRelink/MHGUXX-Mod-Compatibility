/* Common Bank 4 travel, using GU's floor, velocity and camera. The
   field command table comes from Hammer, including sheathed swap gates. */
static struct {
    unsigned kind,requests;
    bool airborne,pulling,holding;
    float anchor[3],age,release,partial;
    uint16_t heading;
} field;
static struct {
    Word actor,pool,key;
    unsigned area,source;
    float left,frame;
} field_pair;
/* A disconnected pad, item bar or open menu ends pre-input even if the
   action handler does not run this tick. Don't undo a paid wire skill. */
static void cancel_pending_input(void){
    field.requests=0;
    field_pair.key=0;
    recovery.remaining=0.f;
    buffer=wire_buffer=face_lead.key=roll_store=0;
    spinInput=false;
}
#include "hm_ray.inc"
static void node_impulse(Word a,unsigned id){
    const float *v=impulses[index_of[id]];
    float correction=(id==1094||id==1132||id==1145)?-.5f*v[2]*F(a,0x1c):0.f;
    impulse(a,H(a,0xfec),v[0]+correction,v[1],v[2]);
}
static bool field_cast(unsigned id);
static bool field_stage(Word a,unsigned id,float frame,unsigned blend,bool cmd){
    /* Carry only a weapon request across an automatic cast -> flight
       transition. Never forward the original ZL chord or an air evade. */
    bool flight=!cmd&&(field_cast(node)||node==1125||node==1118);
    field.requests=flight?field.requests&(8u|16u):0;
    field.age=0.f;
    transition(a,id,frame,blend,cmd);
    if(!bound(a)||node!=id)return false;
    if(B(a,0x2749)&1)call(0x2a2560,a,0,0,0);
    return true;
}
static bool field_cast(unsigned id){
    return id==542||id==544||id==557||id==561||id==870||id==1094||id==1132||id==1145;
}
static bool field_landing(unsigned id){
    return id==1937||id==1939||id==1941||id==1942||id==1966||id==1968||id==1945||
           id==1959||id==1960||id==1964||id==1965;
}
static bool field_roll(unsigned id){return id==5||id==33||id==34;}
static bool begin_cast(Word a,unsigned kind){
    bool air_cast=air.flying;
    if(!enough(HIGH+kind)){
        forge_log(1,"[hammer] field=%u insufficient",kind);
        return false;
    }
    bool wait=!air_cast&&!active&&(H(a,0x2506)==1||B(a,0x2505)==1)&&H(a,0x1410)<50;
    unsigned id=kind==2?(air_cast?1145:870):kind==1?(air_cast?1132:wait?561:557):(air_cast?1094:wait?544:542);
    const struct WireTrajectory *v=&wire_trajectories[air_cast][kind];
    uint16_t heading=intent(a,false);
    float x=hm_hud_sine(heading),z=hm_hud_sine(heading+16384),y=0.f;
    if(kind==2){
        Word m=U(base,0x184d750),cam=m?U(m,0x54):0;
        if(!cam)return false;
        x=F(cam,0x60)-F(cam,0x40);y=F(cam,0x64)-F(cam,0x44);z=F(cam,0x68)-F(cam,0x48);
        float length=wire_length(x,y,z);
        if(!(length>.001f)||!__builtin_isfinite(length))return false;
        x/=length;y/=length;z/=length;
        heading=wire_aim_heading(x,z,heading);
        wire_reticle_direction(a,air_cast,v->reach,heading,&x,&y,&z);
        /* A chained air cast also uses the previous frame's velocity.
           Never commit a non-finite target or pay for an invalid ray. */
        float ray2=x*x+y*y+z*z;
        if(!(ray2>0.f)||!__builtin_isfinite(ray2))return false;
    }else{
        float elevation=v->elevation,ny=F(a,0x1084);
        if(!air_cast&&ny>.01f){
            elevation+=field_atan(-(x*F(a,0x1080)+z*F(a,0x1088))/ny)*(180.f/3.14159265f);
            float low=kind?-45.f:0.f;
            if(elevation<low)elevation=low;
            if(elevation>45.f)elevation=45.f;
        }
        uint16_t angle=(int)(elevation*65536.f/360.f);
        float flat=hm_hud_sine(angle+16384);
        x*=flat;z*=flat;y=hm_hud_sine(angle);
    }
    field.anchor[0]=F(a,0x40)+x*v->reach;
    field.anchor[1]=F(a,0x44)+y*v->reach;
    field.anchor[2]=F(a,0x48)+z*v->reach;
    if(!field_stage(a,id,0,10,true))return false;
    field.kind=kind;field.airborne=air_cast;field.pulling=field.holding=false;
    face(a,heading);
    if(air_cast)node_impulse(a,id);
    spend(HIGH+kind);
    return true;
}
static void pull(Word a){
    static const unsigned starts[2][3]={{1210,1212,1161},{1110,1174,1167}};
    const struct WireTrajectory *v=&wire_trajectories[field.airborne][field.kind];
    float x=field.anchor[0]-F(a,0x40),y=field.anchor[1]-F(a,0x44),z=field.anchor[2]-F(a,0x48);
    float distance=wire_length(x,y,z);
    unsigned entry=node==544?7:node==561?5:0;
    if(!field_stage(a,starts[field.airborne][field.kind],entry,entry?0:field.kind==2?10:2,false))return;
    field.release=distance*v->lift_fraction/v->speed;
    field.pulling=true;field.partial=0;
    float factor=distance>.001f?v->speed/distance:0.f;
    impulse(a,H(a,0xfec),y*factor,0.f,0.f);
    F(a,0x1010)=x*factor;F(a,0x1018)=z*factor;
}
static void pull_physics(Word a,float dt){
    float elapsed=field.age-field.release;
    if(elapsed>=0.f){
        F(a,0x1014)+=field.partial;
        field.partial=0.f;
        F(a,0x1024)=air.applied=-1.5f;
    }else if(dt>0.f&&elapsed+dt>0.f){
        float fraction=(dt+elapsed)/dt;
        F(a,0x1024)=air.applied=-1.5f*fraction*fraction;
        field.partial=-1.5f*(elapsed+dt)*(1.f-fraction);
    }
}
static bool valid_reaction(Word a){
    unsigned n=H(a,0x250a),mode=B(a,0x2505),phase=B(a,5),clip=H(a,0x4b4);
    if(n==4||n==5){
        if(mode==2)return !ground_contact(a)&&phase==1&&clip==(n==4?0x10e:0x114);
        return mode==4&&phase==2&&clip==(n==4?0x106:0x109);
    }
    if(n==25)return rise_tumble_window(mode,phase,clip);
    for(unsigned i=0;i<sizeof wire_recovery_motions/sizeof *wire_recovery_motions;i++){
        const struct WireRecoveryMotion *m=wire_recovery_motions+i;
        if(m->action==n&&m->motion==clip&&m->physics==mode&&m->phase==phase&&
           (!m->previous||(H(a,0x2508)==64&&H(a,0x250c)==m->previous))&&
           F(a,0x500)>=m->first_frame&&F(a,0x500)<m->end_frame)return true;
    }
    return false;
}
static void try_recovery(Word a,Word held,Word pressed){
    unsigned n=H(a,0x250a);
    bool edge=rise_recovery_edge(held,pressed,ZL|ROLL);
    if(!rise_request_ready(&recovery,n,edge,F(a,0x1c))||!valid_reaction(a)||!enough(FALL))return;
    bool ground=B(a,0x2505)!=2;
    bool front=n==2||n==4||n==25||n==119;
    uint16_t heading=intent(a,false);
    if(front&&H(a,0x1410)<50)heading+=32768;
    unsigned id=ground?1125:1118;
    if(!field_stage(a,id,0,10,true))return;
    recovery.remaining=0.f;
    field.pulling=field.holding=false;field.airborne=!ground;
    face(a,heading);node_impulse(a,id);stamina_cost(a);
    spend(FALL);
    forge_log(1,"[hammer] wirefall ground=%u from=%u",ground,n);
}
/* The original sheathed weapon command is X+A+R. As in LS and CB,
   a single sprint key cannot arm a draw, even in a buffered F30 window.
   With split controls ZR is the weapon button on either scroll. */
static bool field_charge_press(Word held,Word pressed,unsigned key){
    unsigned chord=split_keys?key:(key|X|A);
    return !(held&ZL)&&(held&chord)==chord&&(pressed&chord);
}
static void sheathed_swap(Word a,bool running){
    field.requests=0;
    unsigned id=running?(page?2986:2987):(page?2980:2988);
    if(!switch_page(a,id,10))return;
    if(B(a,0x2749)&1)call(0x2a2560,a,0,0,0);
}
/* Match rise_common scroll_idle on the sheathed ground path, including
   GU's flee sprint and the transitions on either side of it. */
static bool field_ready(Word a){
    if(active||(B(a,0x2749)&1))return false;
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    unsigned mode=B(a,0x2505),mot=H(a,0x4b4);
    /* +2d334c holds the crouch. +2e6e8c uses 2:6 / 2:7 while
       moving, then 2:8 before handing back the idle crouch. */
    if(mode==1)return (g==1&&((n==24&&mot==8)||(n==25&&mot==9)))||
                     (g==2&&((n==6&&mot==37)||(n==7&&mot==10)||(n==8&&mot==8)));
    if(mode)return false;
    return (g==1&&(!n||n==23))||(g==2&&(n<=5||n==9||n==11||n==12||n==13||n==15));
}
static void leave_crouch(Word a,bool seated){
    /* Use the same native reset as +2d3534, only after the new
       action actually bound. An invalid aim or empty gauge keeps GU. */
    if(seated&&bound(a)&&H(a,0x2506)==16&&B(a,0x2505)==1)
        call(0x282fd8,a,0,0,0);
}
#include "field_run.inc"
#include "pace_input.inc"
/* Let the other face complete a sheathed ZL chord, as on the other
   Relink weapons. A tap falls through on release. Never move a solo
   input across a closed gate, or borrow a stale press from another
   landing, interrupted action, area, control menu or character. */
static bool field_chord(Word a,unsigned src,float f,float last,float dt,Word *held,Word *pressed){
    Word face=(*held|*pressed)&(X|A);
    if((*held&0x100)||(*pressed&(Y|ROLL|ZR))){
        field_pair.key=0;
        return false;
    }
    if(field_pair.key&&(field_pair.actor!=a||field_pair.pool!=bank||
       field_pair.area!=B(a,0x1054)||field_pair.source!=src))field_pair.key=0;
    if(field_pair.key){
        Word key=field_pair.key,other=key==X?A:X;
        field_pair.left-=dt;
        if((*pressed&other)&&(*held&key)&&field_pair.left>=-.01f){
            *held|=ZL;
            field_pair.key=0;
            return false;
        }
        if(field_pair.left>.01f&&(*held&key)&&(*held&ZL)&&f<last)return true;
        field_pair.key=0;
        if(src){
            const struct FieldGate *g=&field_gates[index_of[src]][key==X?0:1];
            if(!g->cmd||field_pair.frame+g->pre<g->start){
                *pressed&=~(X|A);
                return false;
            }
        }
        *held=(*held&~(X|A))|ZL|key;
        *pressed=(*pressed&~(X|A))|key;
        return false;
    }
    if(!(*held&ZL)||!(*pressed&face)||(*held&face)!=face||face==(X|A)||f>=last||
       (src&&!field_gates[index_of[src]][7].cmd))return false;
    field_pair.actor=a;field_pair.pool=bank;field_pair.area=B(a,0x1054);
    field_pair.source=src;field_pair.key=face;field_pair.left=3.f;field_pair.frame=f;
    return true;
}
static bool field_owns_chord(Word a){
    if(!field_ready(a))return false;
    Word p=pad(),held=p?U(p,0x1d0):0;
    return p&&!(held&0x100)&&((!field_pair.source&&field_pair.key)||
           ((held&ZL)&&((held|U(p,0x1e0))&(X|A|ZR))))&&
           !forge_graphics_isMenuOpen()&&!menu_open();
}
static __attribute__((noinline)) void field_command(Word a){
    Word p=pad();
    if(!p||forge_graphics_isMenuOpen()||menu_open()||(U(p,0x1d0)&0x100)){
        cancel_pending_input();
        pace_press.key=0;
        return;
    }
    Word held=U(p,0x1d0),pressed=U(p,0x1e0);
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    if(field_pair.key&&(field_pair.source?(!bound(a)||field_pair.source!=node):!field_ready(a)))
        field_pair.key=0;
    if(pace_press.key&&!pace_waiting(a))pace_press.key=0;
    if(!active&&g==64){try_recovery(a,held,pressed);return;}
    recovery.remaining=0.f;
    if(!field_ready(a))return;
    bool seated=B(a,0x2505)==1;
    if(field_chord(a,0,0.f,1.f,pace_delta(a),&held,&pressed))return;
    if(g==2&&(pace_press.key||(pressed&(ROLL|X)))&&pace_command(a,held,pressed))return;
    if(!(g==1&&n==23)&&field_charge_press(held,pressed,charge_key())&&F(a,0x13e0)>0.f){
        unsigned id=draw_charge_motion(a);
        if(!id||!draw_available(a,id))return;
        bool turn=H(a,0x1410)>=50;
        uint16_t heading=turn?intent(a,false):0;
        init_charge(a);
        play(a,id,0,10);
        if(!draw_bound(a,id))return;
        if(turn)face(a,heading);
        leave_crouch(a,seated);
        begin_draw(a);
        return;
    }
    if(!(held&ZL)||!(pressed&(X|A|ZR)))return;
    if(((held|pressed)&(X|A))==(X|A)){
        sheathed_swap(a,g==2&&(n==2||n==12||n==13||n==15));
    }else begin_cast(a,(pressed&ZR)?2:(pressed&A)?1:0);
    leave_crouch(a,seated);
}
#ifdef HM_TRACE_CLOCKS
static unsigned accepted_field_command;
#endif
static bool field_open(unsigned key,float f,bool edge){
    const struct FieldGate *g=&field_gates[index_of[node]][key];
    if(!g->cmd)return false;
    unsigned pre=g->pre;
    if(field.pulling&&(key==3||key==4)&&pre<10)pre=10;
    if(edge&&f+pre>=g->start)field.requests|=1u<<key;
    if(!(field.requests&(1u<<key))||f<g->start)return false;
    field.requests&=~(1u<<key);
#ifdef HM_TRACE_CLOCKS
    accepted_field_command=g->cmd;
#endif
    return true;
}
static void field_draw(Word a,bool charging){
    bool jump=air.flying,fast=field.pulling;
    bool from_sheath=!(B(a,0x2749)&1);
    unsigned id=!jump?(charging?draw_charge_motion(a):4034):charging?(fast?4342:4322):(fast?4055:4053);
    if(!id||!draw_available(a,id))return;
    uint16_t heading=!jump||H(a,0x1410)>=50?intent(a,false):field.heading;
    unsigned from=node;
    if(charging)init_charge(a);
    play(a,id,0,10);
    if(!draw_bound(a,id))return;
    face(a,heading);
    field.pulling=field.holding=false;
    if(jump&&!charging){
        /* Never strand the hunter in the pull's zero-gravity part.
           Also terminate a fractional release before switching carriers. */
        if(fast||air.applied==0.f){
            if(fast)F(a,0x1014)+=field.partial;
            field.partial=0.f;
            F(a,0x1024)=air.applied=-1.5f;
        }
        if(from==714||from==715)impulse(a,heading,10.f,5.f,-1.2f);
    }
    if(from_sheath)begin_draw(a);
    if(jump&&charging)node_impulse(a,id);
}
static bool free_fall(unsigned id){return id==161||id==160||id==507||id==508||id==509||id==511||id==512||id==513;}
static void field_land(Word a){
    bool large=false,slide=false;
    if(field.pulling){
        unsigned kind=field.kind;
        float age=field.age-field.release;
        if(!field.airborne){
            large=(kind==0&&age>=60.f)||(kind==1&&age>=40.f);
            slide=(kind==1&&age<40.f)||(kind==2&&age<24.f);
        }else{
            slide=kind==0&&age<40.f;
            large=age>=40.f;
        }
    }else if(node==717||node==718||node==719||node==723||node==716){
        large=air.age>=110.f;slide=air.age<50.f;
    }else large=air.age>=((field.airborne||node==497)?80.f:70.f);
    bool move=H(a,0x1410)>=50;
    unsigned dest=slide?1945:large?(move?1966:1968):(move?1942:1941);
    if(free_fall(node)){
        bool walk=node==161||node==160;
        if(air.age>=(walk?FALL161_BIG:FALL507_BIG))dest=move?1966:1968;
        else if(air.age>=(walk?FALL161_MID:FALL507_MID))dest=move?1942:1941;
        else dest=move?1939:1937;
    }
    forge_log(1,"[hammer] land from=%u age=%u y=%d floor=%d to=%u",node,(unsigned)air.age,(int)F(a,0x44),(int)F(a,0x10f0),dest);
    ground_reset(a,true);
    field.holding=field.pulling=false;
    field_stage(a,dest,0,dest==1937||dest==1939?4:6,false);
}
#include "dive.inc"
static void travel_step(Word a,float f,Word held,Word pressed,unsigned key,float dt,bool blocked){
    view_keys_until(f);
    motion_sound(a,motid[move(node)->clip],f);
    float last=lengths[move(node)->clip]-1;
    field.age+=dt;
    if(air.flying)air.age+=dt;
    if(dive_step(a,f,last,held,pressed,blocked))return;
    if(node==2986||node==2987){
        if(f>=last)field_stage(a,node==2986?2980:2988,41,0,false);
        return;
    }
    bool ground=field_landing(node)||field_roll(node);
    if(ground&&!blocked&&!(field.requests&128u)&&field_chord(a,node,f,last,dt,&held,&pressed))return;
    bool weapon=field_charge_press(held,pressed,key);
    bool tap=!(held&(ZL|0x100))&&(pressed&X)&&!weapon;
    if((pressed&(X|A|ROLL|key|ZL))&&!weapon&&!tap)field.requests&=~(8u|16u);
    if(field_cast(node)||node==1125||node==1118){
        if(f+10>=last&&(tap||weapon)){
            field.heading=intent(a,false);
            field.requests=weapon?16u:8u;
        }
    }
    if(node==1125||node==1118){
        if(H(a,0x1410)>=50&&f<20.f)face(a,intent(a,false));
        if(f>=last){
            bool ground=node==1125;
            if(field_stage(a,ground?1124:1115,0,ground?10:0,false))node_impulse(a,node);
        }
        return;
    }
    if(field_cast(node)){
        if(node==544&&f>WIRE_WAIT_LIFT_START&&dt>0.f){
            float step=(wire_wait_height(f)-wire_wait_height(f-dt))/dt;
            if(!air.flying)impulse(a,H(a,0xfec),step,0.f,0.f);
            else F(a,0x1014)=step;
        }
        if(node==870&&!air.flying&&f>=6.f)impulse(a,H(a,0xfec),6.5f+.14f*dt,.6f,-.28f);
        if(f>=last)pull(a);
        return;
    }
    if(air.flying&&!field.holding&&air.age>1.f&&ground_contact(a)){field_land(a);return;}
    /* The 600-frame hang has its own timeout. On every normal exit,
       impulse resets air.age for the subsequent falling motion. */
    if(air.flying&&!field.holding&&air.age>480.f){ground_reset(a,false);finish(a,1,0);return;}
    if(field.pulling)pull_physics(a,dt);
    bool mod=held&ZL,swap=node==2980||node==2988;
    bool rolling=(pressed&ROLL)!=0;
    if((pressed&(X|key|ROLL))||!(field.requests&(8|16|32)))field.heading=intent(a,true);
    /* 2989 and 2990 are separate sheathed Utsusemi branches. A chord
       awaiting its own opening or pressed too early must not spend a bug. */
    bool chord=mod&&(pressed&(X|A))&&((held|pressed)&(X|A))==(X|A);
    if(ground&&chord)field.requests=0;
    if(field_open(7,f,chord)){
        unsigned source=node;
        sheathed_swap(a,field_gates[index_of[source]][7].to==2990);
        forge_log(1,"[hammer] land swap=%u to=%u f100=%u",source,node,(unsigned)(f*100+.5f));
        return;
    }
    if(ground&&(chord||(field.requests&128u)))pressed&=~(X|A|ZR);
    if(field_open(2,f,mod&&(pressed&ZR))&&begin_cast(a,2))return;
    if(field_open(0,f,mod&&(pressed&X))&&begin_cast(a,0))return;
    if(field_open(1,f,mod&&(pressed&A))&&begin_cast(a,1))return;
    if(swap&&field_open(5,f,rolling)&&advance(a,field.heading,10))return;
    if(ground&&field_open(5,f,rolling)){
        const struct FieldGate *b=&field_gates[index_of[node]][5];
        if(b->to==10){
            /* GU's crouch owns the bleed relief. Only Cmd32 on the roll
               needs a neutral stick. The two Cmd24 landings do not. */
            if(!air.flying&&!B(a,0x2505)&&!(B(a,0x2749)&1)&&
               (b->cmd!=32||H(a,0x1410)<50)){
                finish(a,1,23);
                return;
            }
#ifdef HM_TRACE_CLOCKS
            accepted_field_command=0;
#endif
        }else if(b->to==5&&F(a,0x13e0)>=150.f){
            face(a,field.heading);
            finish(a,1,6);
            return;
        }
    }
    if(weapon||tap)field.requests&=~(8u|16u);
    if(field_open(4,f,weapon)&&F(a,0x13e0)>0.f){field_draw(a,true);return;}
    if(field_open(3,f,tap)){field_draw(a,false);return;}
    if(free_fall(node)){
        /* The walk-off and jump leaves each have their own A -> 31
           (start 714, blend 10), even without a preceding wire pull. */
        if(field_open(6,f,!mod&&!weapon&&(pressed&A))){
            unsigned from=node;
            if(field_stage(a,714,0,10,true)){
                field.holding=true;field.pulling=false;field.partial=0.f;
                impulse(a,H(a,0xfec),0.f,0.f,0.f);
                forge_log(1,"[hammer] fall hang=%u f100=%u",from,(unsigned)(100.f*f+.5f));
            }
            return;
        }
        if(f>=last&&move(node)->end){
            const struct Move *m=move(node);
            field_stage(a,m->end,m->entry,m->blend,false);
        }
        return;
    }
    if(ground){
        field_follow(a,f,last,held,blocked);
        return;
    }
    if(swap){
        if(f>=last||(f>=76&&H(a,0x1410)>=50))finish(a,1,0);
        return;
    }
    if(field.holding){
        /* Command 29 consumes one directed request at the first opening.
           Command 40 is the separate, neutral release. A later stick
           movement or stamina tick cannot turn that release into a roll. */
        enum { EVADE_REQUEST=1u<<5, RELEASE_REQUEST=1u<<8 };
        if(rolling){
            field.requests&=~(EVADE_REQUEST|RELEASE_REQUEST);
            field.requests|=H(a,0x1410)>=50?EVADE_REQUEST:RELEASE_REQUEST;
        }
        if((field.requests&EVADE_REQUEST)&&field.age>=10.f){
            field.requests&=~EVADE_REQUEST;
            if(F(a,0x13e0)>=150.f){
                face(a,field.heading);
                if(field_stage(a,497,0,6,true)){field.holding=false;node_impulse(a,node);stamina_cost(a);}
                return;
            }
        }
        /* Same ten-second hold as CB. 62 ends at 404 and continues
           into 63. Both clips share the same time budget. */
        /* Test release before the 714 -> 715 MotionEnd edge. Rebinding
           the loop clears requests, including a B first pressed on F404. */
        bool release=field.age>=30.f&&((pressed&A)||(field.requests&RELEASE_REQUEST));
        bool timeout=!release&&field.age>=600.f;
        if(timeout||release){
            bool reverse=H(a,0x1410)>=50&&back((int16_t)(intent(a,false)-H(a,0xfec)));
            if(field_stage(a,timeout?723:reverse?719:717,0,6,true)){
                field.holding=false;
                node_impulse(a,node);
            }
            return;
        }
        if(node==714&&f>=last){
            float elapsed=field.age;
            if(field_stage(a,715,0,0,false))field.age=elapsed;
            return;
        }
    }
    if(field.pulling){
        if(field_open(5,f,rolling)&&H(a,0x1410)>=50&&F(a,0x13e0)>=150.f){
            face(a,field.heading);
            if(field_stage(a,497,0,6,true)){
                field.pulling=false;node_impulse(a,node);stamina_cost(a);
            }
            return;
        }
        if(field_open(6,f,!mod&&!weapon&&(pressed&A))&&field_stage(a,714,0,0,true)){
            field.holding=true;field.pulling=false;
            impulse(a,H(a,0xfec),0.f,0.f,0.f);
            return;
        }
    }
    if(f>=last){
        unsigned dest=node==1115?1119:node==1124?1126:node==723?716:(node==717||node==719)?718:
                      node==1210?1211:node==1212?1213:node==1161?1162:node==1110?1111:
                      node==1174?1175:node==1167?1166:0;
        if(dest)field_stage(a,dest,0,0,false);
    }
}
