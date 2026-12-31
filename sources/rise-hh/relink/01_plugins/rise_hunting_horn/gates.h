#pragma once
/* Pure command selection, also exercised on the build host. All windows
 * are from the current Horn FSM. A chord must include a fresh edge. */
struct Aim {uint16_t yaw;int side;bool moving;};
/* Stick 26/27 split at the fore-aft axis. The state graph, not the
   order of our key checks, breaks a tie at 0 or 180 degrees. */
static bool swing_split(unsigned dst){
    switch(dst){
    case 274:case 292:case 293:case 3988:case 3989:case 3994:
    case 4009:case 4015:case 4018:case 4036:return true;
    default:return false;
    }
}
static int swing_side(unsigned dst,int angle,bool moving){
    if(!moving)return 0;
    if(angle==0||angle==-32768)return (dst==293||dst==4015||dst==4018)?-1:1;
    return angle>0?-1:1;
}
static int roll_side(int angle){
    return angle>24576||angle< -24576?2:angle>=8192?-1:angle<= -8192?1:0;
}
/* PlayerFsm2EventStateInitOption.execute (Switch 16.0.1, 0x4247dc8).
   The two ...Round modes and NowLeverToTargetRoundNotOption (18,
   +0x42482e4, clamp +0x4248400) read _LimitAngle at +0x28.
   Directional roll branches use SuccessCommandStick separately. */
static uint16_t turn_heading(uint16_t yaw,uint16_t target,unsigned type,unsigned limit){
    int angle=(int16_t)(target-yaw);
    if(type==2||type==4||type==18){
        int cap=(int)(limit*65536u/360u);
        if(angle>cap)angle=cap;
        if(angle< -cap)angle=-cap;
    }
    return (uint16_t)(yaw+angle);
}
static int gait_side(int angle){
    /* Stick 18 accepts 320..40 first. 17 then accepts 40..180. */
    if(angle>=-7281&&angle<=7281)return 0;
    return angle>0||angle==-32768?-1:1;
}
static bool reverse_gait(int angle){return angle<=-24576||angle>=24576;}
static bool drawn_fall(unsigned id){return id==512||id==511||id==537||id==539;}
static bool cliff_jump(unsigned id){return id==451||id==452||id==453||id==455||id==456||id==457;}
static unsigned cliff_note(unsigned to){
    switch(to){
        case 518:case 542:return 1;
        case 519:case 541:return 2;
        case 517:case 540:return 3;
        default:return 0;
    }
}
static unsigned cliff_landing(unsigned id,bool moving,float age){
    bool heavy=age>=ARMED_HEAVY;
    if(id==537||id==539)return heavy?(moving?548:550):(moving?543:545);
    return heavy?(moving?520:514):(moving?525:523);
}
struct Input {unsigned key;struct Aim aim;};
struct Reservation {const struct Command *edge,*fallback;struct Aim aim;};
static const struct RunGate *run_gate(unsigned id,float frame){
    for(unsigned i=0;i<sizeof run_gates/sizeof *run_gates;i++){
        const struct RunGate *r=run_gates+i;
        if(r->src==id&&frame>=r->first&&frame<=r->last)return r;
    }
    return 0;
}
enum {KEY_NONE=255,KEY_PERFORM=0,KEY_A=1,KEY_X=2,KEY_BOTH=4,KEY_TRIO=6,
      KEY_INFERNAL=8,KEY_STOW=23,KEY_DODGE=24,KEY_WIRE_X=37,KEY_WIRE_A=38,KEY_AIM=39,
      KEY_WIRE_ESCAPE=41,KEY_SWAP=196};
struct Choice {bool echo,slap,combo,trio,full,blue,sheathed;unsigned silk_x,silk_a,ready;};
/* GU draw bonuses belong to the initial weapon work. 4005 itself is a
   moving draw with no contact. Only its immediate attack choices, plus
   the short 3991 lead-in, inherit the pending draw. */
static bool opening_attack(unsigned prev,unsigned id,bool command,bool drawn,bool pending){
    if(command&&!drawn)return id==4005||id==4028||id==4029||id==4031;
    if(!pending)return false;
    if(prev==4005&&command)
        return id==3973||id==3977||id==3981||id==3982||id==3991||
               id==3998||id==3999||id==4028||id==4029;
    if(prev==3991)return !command&&id==3990;
    return (prev==4031||prev==4032)&&(id==4032||id==4033||id==4034);
}
static bool match_key(unsigned cmd,struct Input in){
    if(cmd==in.key)return true;
    if(cmd==KEY_INFERNAL&&in.key==KEY_PERFORM)return true;
    if(cmd>=137&&cmd<=139)return in.aim.moving&&in.key==(cmd==137?KEY_BOTH:cmd==138?KEY_A:KEY_X);
    if(cmd>=141&&cmd<=143)return !in.aim.moving&&in.key==(cmd==141?KEY_BOTH:cmd==142?KEY_A:KEY_X);
    return false;
}
static unsigned resolve(unsigned src,unsigned dst,int side,struct Choice p){
    bool left=side==-1,right=side==1,back=side==2;
    switch(dst){
    case 117:return p.sheathed?(p.blue?2934:2926):(p.blue?2938:2937);
    case 2927:return left?2931:right?2929:back?2930:2928;
    /* 2941 is an unconditional bridge to 236. The new B input on a
       swap evade uses its own directional roll and a separate cost. */
    case 2941:case 236:return left?233:right?234:back?238:235;
    case 266:return src==3990?3974:src==3981?3975:src==3982?3976:3973;
    /* Only the contact reaction's parent 237 sets HornActionType 15. */
    case 267:return src==449?3978:3977;
    case 268:return p.slap?3982:3981;
    case 269:return 3990;
    case 270:return 3998;
    case 271:return 3999;
    case 272:return 4001;
    case 273:return 4006;
    case 274:return right?4012:4011;
    case 275:return 4024;
    case 276:return 4027;
    case 277:case 282:case 296:return p.echo?4029:4028;
    case 278:return p.trio?4030:0;
    case 284:return 4058;
    case 285:return p.silk_a==1?4027:p.silk_a==2?4113:4058;
    case 289:return src==4024?4076:4075;
    case 292:return right?4105:4104;
    case 293:return left?4107:4108;
    case 294:return 4110;
    case 295:return 4113;
    case 517:case 518:case 519:case 540:case 541:case 542:return 4070;
    case 3987:return p.slap?3986:3985;
    case 3988:return right?4014:4013;
    case 3989:return right?4017:4016;
    case 3994:case 4036:return right?4020:4013;
    case 4009:return right?4021:4019;
    case 4015:return left?4012:right?4011:4022;
    case 4018:return left?4013:4014;
    case 4099:case 4100:case 4101:return 4034;
    case 27:return 486;
    case 28:return 501;
    case 38:return 811;
    case 46:return 1033;
    case 47:return 1084;
    case 48:return 1071;
    case 76:return 1057;
    default:return dst;
    }
}
static bool enabled_edge(const struct Command *c,struct Choice p){
    if((c->skill==4&&p.combo!=c->select)||(c->skill==5&&(p.silk_a==2)!=c->select)||
       (c->skill==6&&p.silk_x!=c->select))return false;
    if((c->horn==1&&!p.trio)||(c->horn==2&&!p.full))return false;
    if(c->common==2&&p.ready<1)return false;
    if(c->common==3&&p.ready<2)return false;
    return true;
}
static const struct Command *find_edge(const struct Move *m,float f,struct Input in,struct Choice p){
    for(unsigned j=0;j<m->count;j++){
        const struct Command *c=commands+m->first+j;
        if(c->begin>f+c->pre||(c->end&&f>c->end)||!match_key(c->key,in)||!enabled_edge(c,p))continue;
        unsigned id=resolve(m->id,c->to,in.aim.side,p);
        if(id==244||id==245||id==2942||id==7)return c;
        const struct Move *dest=move(id);
        if(!dest->id||p.ready<dest->bugs)continue;
        return c;
    }
    return 0;
}
