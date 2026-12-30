/* Bank 4 and Bank 0 are sheathed. Keep the drawn equipment and the
 * field carrier separate, including during the first frame after a hit. */
static struct {
    unsigned kind,requests;
    int roll_dir;
    bool roll_stick;
    uint16_t heading;
    bool airborne,holding,pulling;
    float anchor[3],age,release,partial;
} field;
static struct RiseWireRequest recovery;
static bool wirefall_start;
static bool recovering(unsigned id){return id==1079||id==1086;}
#include "hm_ray.inc"
#define valid_reaction original_reaction
#include "db_aim.h"
#undef valid_reaction
#include "reaction.inc"
static bool travelling(unsigned id){
    return id==2941||id==2949||dash_swap(id)||(id>0&&id<2000&&moves[id].mid>=1000);
}
static bool field_cast(unsigned id){
    return id==509||id==511||id==524||id==528||id==833||id==1055||id==1093||id==1106;
}
static bool field_landing(unsigned id){return id>=1898&&id<=1929;}
static bool ground_roll(unsigned id){return id==5||id==33||id==34||id==1850||id==1851;}
static unsigned pull_end(void){
    static const unsigned after[2][3]={{1169,1176,1130},{1074,1133,1125}};
    return after[field.airborne][field.kind];
}
static unsigned field_pre(const struct FieldGate *g,unsigned bit){
    if(field.pulling&&(bit==3||bit==4)&&g->pre<10)return 10;
    return g->pre;
}
static bool field_open(unsigned bit,float f,bool edge){
    /* Fall can begin in the middle of the take-off clip. The source keeps
       the pose and changes its command list immediately on line release. */
    unsigned lookup=field.pulling&&field.age>=field.release?pull_end():node;
    const struct FieldGate *g=&field_gate[lookup][bit];
    if(!g->valid)return false;
    unsigned pre=field_pre(g,bit);
    if(edge&&f+pre>=g->start)field.requests|=1u<<bit;
    if(!(field.requests&(1u<<bit))||f<g->start)return false;
    field.requests&=~(1u<<bit);
    return true;
}
static bool weapon_edge(Word held,Word edge){
    unsigned chord=split_keys?weapon_key():weapon_key()|X|A;
    return !(held&ZL)&&rise_recovery_edge(held,edge,chord);
}
static bool field_idle(Word a){
    if(active||B(a,0x2505)||drawn(a))return false;
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    return (g==1&&!n)||(g==2&&(n<=5||n==9||n==11||n==12||n==13||n==15));
}
static void reset_field(void){
    wirefall_start=false;
    field.age=field.partial=0;
    field.requests=0;
    field.roll_dir=0;field.roll_stick=false;
    field.holding=field.pulling=field.airborne=false;
}
static bool start_roll(Word a,unsigned heading){
    if(!db_can_spend(a,.2f*moves[5].stamina)||B(a,0x2505)||blocked())return false;
    reset_field();
    face(a,heading);
    play(a,5,0,6);
    return bound(a)&&node==5;
}
static bool field_running_swap(Word a);
static void swap_sheathed(Word a,bool moving){
    reset_field();
    play(a,moving?2947+page:page?2949:2941,0,10);
}
static bool start_cast(Word a,unsigned kind){
    if(!ready_bugs())return false;
    bool high=air.live||B(a,0x2505)==2;
    bool wait=!high&&!active&&H(a,0x2506)==1&&H(a,0x1410)<50;
    unsigned id=kind==0?(high?1055:wait?511:509):kind==1?(high?1093:wait?528:524):high?1106:833;
    uint16_t dst;
    if(!aim_cast(a,kind,high,&dst))return false;
    reset_field();
    field.kind=kind;field.airborne=high;
    face(a,dst);
    play(a,id,0,10);
    return bound(a)&&node==id;
}
static void pull(Word a){
    static const uint16_t starts[2][3]={{1171,1173,1128},{1071,1135,1122}};
    const struct WireTrajectory *v=&wire_trajectories[field.airborne][field.kind];
    float x=field.anchor[0]-F(a,0x40),y=field.anchor[1]-F(a,0x44),z=field.anchor[2]-F(a,0x48);
    float distance=wire_length(x,y,z);
    unsigned first=node==511?7:node==528?5:0;
    unsigned next=starts[field.airborne][field.kind];
    transition(a,next,first,first?0:field.kind==2?10:2,false);
    if(!bound(a)||node!=next)return;
    field.release=distance*v->lift_fraction/v->speed;
    field.pulling=true;field.age=field.partial=0;
    float factor=distance>.001f?v->speed/distance:0;
    impulse(a,H(a,0xfec),y*factor,0.f,0.f);
    F(a,0x1010)=x*factor;F(a,0x1018)=z*factor;
}
static bool begin_field(Word a,Word held,Word edge){
    if(held&0x100)return false;
    if(weapon_edge(held,edge)&&db_has_stamina(a)){
        face(a,intent(a,false));
        play(a,feral?4197:4195,0,10);
        return true;
    }
    if(!(held&ZL)||!(edge&(X|A|ZR|ZL)))return false;
    if(rise_recovery_edge(held,edge,X|A|ZL)){
        swap_sheathed(a,field_running_swap(a));return true;
    }
    unsigned kind=held&ZR?2:held&A?1:held&X?0:3;
    if(kind>=3)return false;
    start_cast(a,kind);
    return true;
}
static void field_update(Word a){
    Word held,pressed;
    if(!snapshot(&held,&pressed)||buttons.spent){recovery.remaining=0.f;return;}
    if(active||H(a,0x2506)!=64){
        recovery.remaining=0.f;
        if(field_idle(a)&&!chord_wait(a,&held,&pressed,true))begin_field(a,held,pressed);
        return;
    }
    unsigned n=H(a,0x250a);
    if(!rise_request_ready(&recovery,n,rise_recovery_edge(held,pressed,ZL|ROLL),delta(a))||
       !valid_reaction(a)||!ready_bugs())return;
    bool high=B(a,0x2505)==2;
    unsigned yaw=intent(a,false);
    if((n==2||n==4||n==25||n==119)&&H(a,0x1410)<50)yaw+=32768;
    recovery.remaining=0.f;
    reset_field();field.airborne=high;
    face(a,yaw);
    play(a,high?1079:1086,0,10);
    wirefall_start=bound(a)&&recovering(node);
    if(!wirefall_start)return;
    TRACE("[db] recovery from=64/%u air=%u",n,high);
}
static void field_land(Word a){
    bool run=H(a,0x1410)>=50,skid=false,large=false,small=false;
    if(field.pulling){
        float released=field.age-field.release;
        if(field.airborne){skid=field.kind==0&&released<40;large=released>=40;}
        else{
            skid=(field.kind==1&&released<40)||(field.kind==2&&released<24);
            large=(field.kind==0&&released>=60)||(field.kind==1&&released>=40);
        }
    }else if(node>=679&&node<=686){skid=air.age<50.f;large=air.age>=110.f;}
    else if(node==162||node==163||node==473||node==478){
        small=air.age<(node<200?60:62);large=air.age>=(node<200?120:100);
    }else large=air.age>=(field.airborne||node==465?80:70);
    unsigned id=skid?1906:small?(run?1900:1898):large?(run?1927:1929):(run?1903:1902);
    TRACE("[db] field land %u -> %u duration=%u y=%d floor=%d",node,id,(unsigned)air.age,(int)F(a,0x44),(int)F(a,0x10f0));
    stop_air(a,true);reset_field();
    transition(a,id,0,small?4:6,false);
}
static void draw_from_field(Word a,bool transform){
    unsigned id=air.live?(transform?(feral?4205:4200):4028):transform?(feral?4197:4195):4027;
    face(a,field.heading);
    if(air.live){
        if(field.holding)impulse(a,field.heading,10.f,5.f,-1.2f);
        else if(field.pulling||air.used==0.f){
            F(a,0x1014)+=field.partial;
            F(a,0x1024)=air.used=-1.5f;
        }
    }
    reset_field();
    play(a,id,0,10);
}
static void field_stride(Word a,unsigned entry,unsigned blend){
    if(H(a,0x1410)<50||blocked()){finish(a,1,0);return;}
    on_foot(a,2011,entry,blend);
}
static void roll_follow(Word a,float f,unsigned last,bool rolling){
    bool run=H(a,0x1410)>=50;
    if(node==5&&run){
        int r=(int16_t)(intent(a,false)-H(a,0xfec));
        if(f>=39.f&&f<=46.f&&(r>24576||r< -24576)){
            request_run_link(a,sprint_held(a)?34:33,0,6);
            return;
        }
        if(f>=40.f&&(sprint_held(a)||H(a,0x1410)>=110)){
            request_run_link(a,sprint_held(a)?1851:1850,0,10);
            if(rolling)field.requests|=32;
            return;
        }
        if(f>=54.f){on_foot(a,0,0,20);return;}
    }
    if(field_open(5,f,rolling)&&start_roll(a,field.heading))return;
    follow_run_lever(a,delta(a));
    if(f>=last){
        if(moves[node].exit==1)finish(a,1,0);
        else field_stride(a,moves[node].entry,moves[node].blend);
    }
}
static void landing_follow(Word a,float f,unsigned last,bool rolling){
    bool run=H(a,0x1410)>=50;
    if(field_open(5,f,rolling)&&start_roll(a,field.heading))return;
    if(run&&!blocked()&&!field.requests){
        if(node==1906&&f>=30.f&&F(a,0x500)<=30.f){
            int dir=side(a);
            transition(a,dir<0?1921:dir==1?1920:1925,0,4,false);
            return;
        }
        if(node==1927&&f>=30.f&&f<=34.f&&side(a)==2){
            transition(a,1926,0,6,false);return;
        }
        /* 1903 ends into the run at F16. The F10 input window
           and the dash entry must remain usable before that cut. */
        if((node==1903||node==1900||node==1927)&&sprint_held(a)&&
           f>=(node==1903?10:node==1900?8:50)){
            field_stride(a,26,20);return;
        }
        if((node==1920||node==1921||node==1925)&&sprint_held(a)&&f>=20){
            field_stride(a,26,20);return;
        }
        if((node==1898&&f>=8)||(node==1902&&f>=20)||(node==1906&&f>=60)||(node==1929&&f>=80)){
            field_stride(a,0,10);return;
        }
    }
    if(f>=last){
        if(run)field_stride(a,moves[node].entry,moves[node].blend);
        else finish(a,1,0);
    }
}
static void field_step(Word a,float f,float dt){
    Word held,edge;
    if(!snapshot(&held,&edge)){held=edge=field.requests=0;}
    field.age+=dt;
    if(air.live)air.age+=dt;
    /* An edge on the contact step belongs to the new landing list,
       including a legitimate F0 draw. Never replay the requests that
       belonged to the airborne node. A later gate still checks PreFrame. */
    if(air.live&&!field.holding&&!field_cast(node)&&!recovering(node)&&air.age>1.f&&touched(a)){
        field_land(a);
        if(!bound(a)||!field_landing(node))return;
        f=0.f;
    }else{
        /* The contact transition already played the landing's entry.
           Do not start and release a new wind loop on that same tick. */
        sound_tick(a,f);
    }
    if(!air.live&&(field_landing(node)||ground_roll(node))&&chord_wait(a,&held,&edge,true))edge=0;
    unsigned last=moves[node].cut?moves[node].cut:length[clip]-1;
    if(dash_swap(node)){
        /* Run/dash swap plays 251 first. Its exit already points to the
           correct scroll's 250 at F41. Keep that choice across F30. */
        if(f>=last)transition(a,moves[node].exit,moves[node].entry,moves[node].blend,false);
        return;
    }
    bool weapon=weapon_edge(held,edge);
    bool tap=(edge&X)&&!(held&ZL)&&!weapon;
    if((edge&(X|A|ROLL|R|ZR|ZL))&&!weapon&&!tap)field.requests&=~24u;
    if(field_cast(node)||node==1079||node==1086){
        if(f+10>=last&&(tap||weapon)){
            field.heading=intent(a,false);field.requests=weapon?16u:8u;
        }
        if(node==1079||node==1086){
            if(H(a,0x1410)>=50&&f<20.f)face(a,intent(a,false));
            if(f>=last)transition(a,node==1079?1076:1085,0,10,false);
            return;
        }
        if(node==511&&f>WIRE_WAIT_LIFT_START){
            float v=(wire_wait_height(f)-wire_wait_height(f-dt))/dt;
            if(!air.live)impulse(a,H(a,0xfec),v,0,0);
            else F(a,0x1014)=v;
        }
        if(node==833&&!air.live&&f>=6.f)impulse(a,H(a,0xfec),6.5f+.14f*dt,.6f,-.28f);
        if(f>=last)pull(a);
        return;
    }
    if(air.live&&!field.holding&&air.age>480.f){finish(a,1,0);return;}
    if(field.pulling)pull_physics(a,dt);
    bool mod=held&ZL,swap=swap_id(node);
    bool rolling=edge&ROLL;
    if((edge&(X|ROLL|weapon_key()))||!(field.requests&56))field.heading=intent(a,true);
    /* Like a drawn command, a pre-input B owns its direction. A quick
       flick may be neutral again by F70 (swap) or F10 (hang). */
    if(rolling){
        field.roll_dir=side(a);
        field.roll_stick=H(a,0x1410)>=50;
    }
    bool chord=mod&&(edge&(X|A|ZL))&&((held|edge)&(X|A))==(X|A);
    if(field_landing(node)&&chord)field.requests=0;
    if(field_open(7,f,chord)){
        swap_sheathed(a,node==1900||node==1903||node==1906||node==1927);return;
    }
    if(field_landing(node)&&(chord||(field.requests&128u)))edge&=~(X|A|ZR);
    if(field_open(2,f,mod&&(edge&ZR))&&start_cast(a,2))return;
    if(field_open(0,f,mod&&(edge&X))&&start_cast(a,0))return;
    if(field_open(1,f,mod&&(edge&A))&&start_cast(a,1))return;
    if(weapon||tap)field.requests&=~24u;
    if(field_open(4,f,weapon)&&db_has_stamina(a)){draw_from_field(a,true);return;}
    if(field_open(3,f,tap)){
        if(!air.live&&(field_landing(node)||ground_roll(node))&&H(a,0x1410)<50)
            finish(a,1,1);
        else draw_from_field(a,false);
        return;
    }
    if(ground_roll(node)){roll_follow(a,f,last,rolling);return;}
    if(swap){
        if(field_open(5,f,rolling)&&db_can_spend(a,150.f)){
            play(a,dodge(a,field.roll_stick?field.roll_dir:side(a),true),0,10);return;
        }
        if(f>=last||(f>=70.f&&H(a,0x1410)>=50)){
            if(H(a,0x1410)>=50&&!blocked())on_foot(a,0,0,10);
            else finish(a,1,0);
        }
        return;
    }
    if(field_landing(node)){
        landing_follow(a,f,last,rolling);return;
    }
    if(field.holding){
        if(rolling)field.requests|=32;
        bool timeout=field.age>=600;
        if((field.requests&32)&&field.age>=10&&(field.roll_stick||H(a,0x1410)>=50)&&db_can_spend(a,150)){
            if(!field.roll_stick)field.heading=intent(a,true);
            face(a,field.heading);
            reset_field();play(a,465,0,6);return;
        }
        /* A failed Wiredash (no Wirebug) still owns its A edge. It must
           not drop the hunter as though they had tapped A alone. */
        bool release=!mod&&!weapon&&(edge&A);
        if(timeout||(field.age>=30&&(release||(field.requests&32)))){
            bool reverse=side(a)==2;
            reset_field();play(a,timeout?686:reverse?682:680,0,6);return;
        }
    }else{
        if(field_open(5,f,rolling)&&(field.roll_stick||H(a,0x1410)>=50)&&db_can_spend(a,150.f)){
            if(!field.roll_stick)field.heading=intent(a,true);
            face(a,field.heading);reset_field();play(a,465,0,6);return;
        }
        if(field_open(6,f,!mod&&!weapon&&(edge&A))){
            reset_field();field.holding=true;play(a,677,0,6);
            impulse(a,H(a,0xfec),0,0,0);return;
        }
    }
    if(f>=last){
        unsigned id=field.pulling&&field.age>=field.release?pull_end():moves[node].exit;
        if(id==node)return;
        if(id&&id<2000&&moves[id].mid>=1000)transition(a,id,moves[node].entry,moves[node].blend,false);
    }
}
