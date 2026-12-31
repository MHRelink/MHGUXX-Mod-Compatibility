#include "field_rules.h"
static struct RiseWireRequest recovery;
static struct {
    bool airborne,pulling,holding;
    unsigned kind,pending;
    struct Aim aim;
    float age,release,partial,anchor[3];
} field;
/* The slide speed belongs to a single travel chain. The motion rate
   loan can end one step later (e.g. sheathed X returning to GU). */
static struct {
    Word actor;
    float speed,level,stuck,x,z,advance,age;
} slope;
static struct {
    Word actor,pool,row;
    unsigned id;
    struct MotionStamp stamp;
    float written;
} slope_loan;
#include "hm_ray.inc"
static void reset_field(void){
    slope.actor=0;
    recovery.remaining=0.f;
    field.pending=0;
    field.airborne=field.pulling=field.holding=false;
    field.age=field.release=field.partial=0.f;
}
static bool travelling(unsigned id){
    return id&&move(id)->id&&motid[move(id)->clip]>=1000;
}
static bool field_move(Word a,unsigned id,float frame,unsigned blend,bool command_edge){
    if(!move(id)->id||ready_bugs()<move(id)->bugs)return false;
    enter(a,id,frame,blend,command_edge);
    return node==id&&bound(a);
}
static bool start_field(Word a,unsigned id,unsigned blend,bool cmd,bool turn,uint16_t yaw){
    if(!move(id)->id||ready_bugs()<move(id)->bugs)return false;
    enter_pose(a,id,0,blend,cmd,(struct EntryPose){yaw,turn,true});
    return node==id&&bound(a);
}
static void commit_field(Word a,unsigned id,uint16_t yaw){
    /* Aerial draw inherits the preceding pull or hanging impulse.
       An absent target clip must not launch the outgoing hunter. */
    if(id==4031){
        if(field.holding)impulse(a,yaw,hang_draw.up,hang_draw.forward,hang_draw.gravity,0);
        else if(air.live&&(field.pulling||air.used==0.f)){
            F(a,0x1014)+=field.partial;
            F(a,0x1024)=air.used=-1.5f;
        }
    }
    reset_field();
}
static void motion_impulse(Word a){
    unsigned row=lookup[node];
    if(!row||!impulses[row].gravity)return;
    impulse(a,H(a,0xfec),impulses[row].up,impulses[row].forward,impulses[row].gravity,0);
}
static bool set_anchor(Word a,unsigned kind,bool high,unsigned *yaw,float pos[3]){
    const struct WireTrajectory *v=&wire_trajectories[high][kind];
    uint16_t heading=intent(a,false);
    float x=hm_hud_sine(heading),z=hm_hud_sine(heading+16384),y=0;
    if(kind==2){
        Word m=U(base,0x184d750),cam=m?U(m,0x54):0;
        if(!cam)return false;
        x=F(cam,0x60)-F(cam,0x40);
        y=F(cam,0x64)-F(cam,0x44);
        z=F(cam,0x68)-F(cam,0x48);
        float length=wire_length(x,y,z);
        if(!(length>.001f))return false;
        x/=length;y/=length;z/=length;
        heading=wire_aim_heading(x,z,heading);
        wire_reticle_direction(a,high,v->reach,heading,&x,&y,&z);
    }else{
        float elevation=v->elevation,ny=F(a,0x1084);
        if(!high&&ny>.01f){
            elevation+=field_atan(-(x*F(a,0x1080)+z*F(a,0x1088))/ny)*(180.f/3.14159265f);
            float low=kind?-45.f:0.f;
            if(elevation<low)elevation=low;
            if(elevation>45.f)elevation=45.f;
        }
        uint16_t angle=(int)(elevation*65536.f/360.f);
        float flat=hm_hud_sine(angle+16384);
        x*=flat;z*=flat;y=hm_hud_sine(angle);
    }
    float square=x*x+y*y+z*z;
    if(!(square>.95f&&square<1.05f))return false;
    pos[0]=F(a,0x40)+x*v->reach;
    pos[1]=F(a,0x44)+y*v->reach;
    pos[2]=F(a,0x48)+z*v->reach;
    *yaw=heading;
    return true;
}
static bool start_cast(Word a,unsigned kind){
    if(kind>2||!ready_bugs()||blocked())return false;
    bool high=air.live||B(a,0x2505)==2;
    bool still=!high&&!active&&H(a,0x2506)==1&&H(a,0x1410)<50;
    unsigned id=cast_node(kind,high,still),heading;
    float p[3];
    if(!set_anchor(a,kind,high,&heading,p))return false;
    if(!start_field(a,id,10,true,true,heading))return false;
    field.kind=kind;field.airborne=high;
    for(unsigned j=0;j<3;j++)field.anchor[j]=p[j];
    if(high)motion_impulse(a);
    TRACE("[hh] field cast=%u high=%u kind=%u anchor=%d,%d,%d",id,high,kind,(int)p[0],(int)p[1],(int)p[2]);
    return true;
}
static void pull(Word a){
    const struct WireTrajectory *v=&wire_trajectories[field.airborne][field.kind];
    float x=field.anchor[0]-F(a,0x40),y=field.anchor[1]-F(a,0x44),z=field.anchor[2]-F(a,0x48);
    float distance=wire_length(x,y,z);
    if(!(distance>.001f&&distance<2*v->reach)){
        finish(a,B(a,0x2505)?4:1,B(a,0x2505)?1:0);
        return;
    }
    unsigned entry=node==488?7:node==505?5:0;
    unsigned id=pull_node(field.kind,field.airborne,false);
    if(!field_move(a,id,entry,entry?0:field.kind==2?10:2,false))return;
    field.release=distance*v->lift_fraction/v->speed;
    field.pulling=true;field.age=field.partial=0;
    float factor=v->speed/distance;
    impulse(a,H(a,0xfec),y*factor,0,0,0);
    F(a,0x1010)=x*factor;F(a,0x1018)=z*factor;
    TRACE("[hh] field pull=%u distance=%d release100=%d",node,(int)distance,(int)(field.release*100));
}
static void pull_physics(Word a,float dt){
    float elapsed=field.age-field.release;
    if(elapsed>=0){
        F(a,0x1014)+=field.partial;
        field.partial=0;
        F(a,0x1024)=air.used=-1.5f;
    }else if(elapsed+dt>0){
        float fraction=(dt+elapsed)/dt;
        F(a,0x1024)=air.used=-1.5f*fraction*fraction;
        field.partial=-1.5f*(elapsed+dt)*(1.f-fraction);
    }
}
static bool reaction_ready(Word a){
    if(active||B(a,0x31e0)||H(a,0x2506)!=64||(int16_t)H(a,0x13d6)<=0)return false;
    unsigned n=H(a,0x250a),mode=B(a,0x2505),phase=B(a,5),clip=H(a,0x4b4);
    if(n==4||n==5){
        if(mode==2)return !touched(a)&&phase==1&&clip==(n==4?0x10e:0x114);
        return mode==4&&phase==2&&clip==(n==4?0x106:0x109);
    }
    if(n==25)return rise_tumble_window(mode,phase,clip);
    for(unsigned i=0;i<ARRAY_SIZE(wire_recovery_motions);i++){
        const struct WireRecoveryMotion *m=wire_recovery_motions+i;
        if(m->action==n&&m->motion==clip&&m->physics==mode&&m->phase==phase&&
           (!m->previous||(H(a,0x2508)==64&&H(a,0x250c)==m->previous))&&
           F(a,0x500)>=m->first_frame&&F(a,0x500)<m->end_frame)return true;
    }
    return false;
}
static bool launch_recovery(Word a,bool high,uint16_t yaw,unsigned blend){
    if(!start_field(a,high?1057:1064,blend,true,true,yaw))return false;
    field.airborne=high;
    motion_impulse(a);
    return true;
}
static bool fall_recovery(Word a,unsigned from){
    /* 512/511 -> 76 -> (78 if neutral) -> 49 -> 1057. These are
       drawn walk-off gates, not an extension to arbitrary hitstun. */
    if((from!=512&&from!=511)||node!=from||!bound(a)||!drawn(a)||
       !air.live||B(a,0x2505)!=2||touched(a)||B(a,0x31e0)||!ready_bugs())return false;
    if(!launch_recovery(a,true,intent(a,false),6))return false;
    TRACE("[hh] wirefall from=%u high=1 stamina=%d",from,(int)F(a,0x13e0));
    return true;
}
static void try_recovery(Word a,float dt){
    Word held,pressed;
    if(!dt||active||H(a,0x2506)!=64||!sample(&held,&pressed)||pad_state.spent){
        recovery.remaining=0;return;
    }
    unsigned n=H(a,0x250a);
    bool edge=rise_recovery_edge(held,pressed,ZL|ROLL);
    if(!rise_request_ready(&recovery,n,edge,dt)||!reaction_ready(a)||!ready_bugs())return;
    bool high=B(a,0x2505)==2;
    uint16_t yaw=intent(a,false);
    if((n==2||n==4||n==25||n==119)&&H(a,0x1410)<50)yaw+=32768;
    if(!launch_recovery(a,high,yaw,10))return;
    TRACE("[hh] wirefall from=64/%u high=%u stamina=%d",n,high,(int)F(a,0x13e0));
}
