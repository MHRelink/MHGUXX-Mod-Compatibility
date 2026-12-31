#pragma once
/* Common Bank 0 and Bank 4 branches selected by the Horn graph.
 * A wire pull keeps its pose across release. Only the gates change
 * at release, then the next motion plays when the pose ends. */
enum {
    FIELD_UP=1,FIELD_FORWARD,FIELD_AIM,FIELD_DRAW,FIELD_PLAY,
    FIELD_ROLL,FIELD_HANG,FIELD_SWAP,FIELD_DROP
};
static bool casting(unsigned id){
    switch(id){
    case 486:case 488:case 501:case 505:case 811:case 1033:case 1071:case 1084:return true;
    default:return false;
    }
}
static bool recovering(unsigned id){return id==1057||id==1064;}
static bool sheathed_roll(unsigned id){return id==5||id==33||id==34;}
static bool sheathed_step(unsigned id){return id==222||id==470||id==751||id==752;}
static bool field_landing(unsigned id){return id>=1883&&id<=1914;}
/* These tests use the present camera-relative lever, not a buffered
   B press. Cmd15 is 135..225, 17/16 split at 40, 25 is 90..270. */
static unsigned field_turn(unsigned id,float prev,float f,int angle,bool fast){
    if(id==5&&f>=39.f&&f<=46.f&&reverse_gait(angle))return fast?34:33;
    if(id==1891&&f>=30.f&&prev<30.f){
        int side=gait_side(angle);
        return side<0?1906:side>0?1905:1910;
    }
    if(id==1912&&f>=30.f&&f<=34.f&&(angle>=16384||angle<=-16384))return 1911;
    return 0;
}
static unsigned cast_node(unsigned kind,bool high,bool still){
    if(kind==2)return high?1084:811;
    if(kind==1)return high?1071:still?505:501;
    return high?1033:still?488:486;
}
static unsigned pull_node(unsigned kind,bool high,bool released){
    static const uint16_t start[2][3]={{1149,1151,1106},{1049,1113,1100}};
    static const uint16_t end[2][3]={{1147,1154,1108},{1052,1111,1103}};
    return released?end[high][kind]:start[high][kind];
}
static unsigned field_gate_key(const struct Command *c){
    switch(c->key){
    case 37:return FIELD_UP;
    case 38:return FIELD_FORWARD;
    case 39:return FIELD_AIM;
    case 21:return FIELD_DRAW;
    case 2:return c->to==1081||c->to==162||c->to==459||c->to==399?FIELD_DRAW:0;
    case 22:return FIELD_PLAY;
    case 24:case 29:case 152:return FIELD_ROLL;
    case 32:return c->to==10?FIELD_ROLL:0;
    case 1:return c->to==31||c->to==479||c->to==495||c->to==833||c->to==1040||
                  c->to==1077||c->to==1087?FIELD_HANG:0;
    case 196:return FIELD_SWAP;
    case 40:return FIELD_DROP;
    default:return 0;
    }
}
static const struct Command *field_gate(unsigned id,unsigned key,float f,bool pulling){
    const struct Move *m=move(id);
    for(unsigned i=0;i<m->count;i++){
        const struct Command *c=commands+m->first+i;
        if(field_gate_key(c)!=key||!key)continue;
        unsigned pre=c->pre;
        if(pulling&&(key==FIELD_DRAW||key==FIELD_PLAY)&&pre<10)pre=10;
        if(f+pre>=c->begin&&(!c->end||f<=c->end))return c;
    }
    return 0;
}
static unsigned land_node(unsigned id,bool run,bool pulling,unsigned kind,bool high,float age,float released){
    bool skid=false,small=false,large=false;
    if(pulling){
        if(high){
            skid=kind==0&&released<40;
            large=released>=40;
        }else{
            skid=(kind==1&&released<40)||(kind==2&&released<24);
            large=(kind==0&&released>=60)||(kind==1&&released>=40);
        }
    }else if(id>=655&&id<=662){
        skid=age<50;large=age>=110;
    }else if(id==160||id==161){
        small=age<60;large=age>=120;
    }else if(cliff_jump(id)||id==462||id==463){
        small=age<FIELD_JUMP_MEDIUM;large=age>=FIELD_JUMP_HEAVY;
    }else if(id==437||(id>=2271&&id<=2272)||(id>=2753&&id<=2760)||(id>=2814&&id<=2815)){
        large=age>=120;
    }else large=age>=(high||id==443?80:70);
    return skid?1891:small?(run?1885:1883):large?(run?1912:1914):(run?1888:1887);
}
