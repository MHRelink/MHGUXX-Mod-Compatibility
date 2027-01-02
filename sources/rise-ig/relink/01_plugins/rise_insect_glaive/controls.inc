/* Inputs survive only the pre-input interval of an eligible FSM gate.
   Keep both the direction class and the angle of this particular edge. */
struct Keys {
    unsigned cmd,yaw;
    int side;
    bool moving,k,world_back;
};
static struct {const struct Gate *g;struct Keys keys;struct KinLink link;} queue;
static struct KinLink pair_link,mark_link;
static bool stow_pending,dance_hold;
static float return_press;
static bool return_up;
static Word stow_held;
static Word mark_chord;
static bool mark_release;
static struct {Word bits,edge,mod,pair;float delay,hold;bool spent,tap,valid,read,giveback;} buttons;
static void abandon_input(void){
    queue.g=0;stow_pending=false;stow_held=0;dance_hold=return_up=false;
    mark_chord=0;mark_release=false;
    buttons.pair=0;buttons.tap=false;buttons.spent=true;
}
static void sample_pad(Word a,float dt){
    /* Relink's host.frame can run before GU publishes this tick's pressed
       mask. Read the pad lazily at the first action callback, as W11 does. */
    if(buttons.read)return;
    buttons.read=true;
    Word p=pad(),k=weapon_key();
    buttons.valid=p&&!blocked();
    Word bits=p?U(p,0x1d0):0,edge=p?U(p,0x1e0):0;
    buttons.edge=edge;buttons.bits=bits;
    if(!buttons.valid||((bits|edge)&0x100)){
        abandon_input();return;
    }
    /* AtkZRZLRelease is a separate W13 gate from the ordinary shoulder
       shot. Never turn a held aim alone, a silk command or a dismissed
       item bar into a delayed shot. */
    Word chord=k|ZL;
    mark_release=false;
    if(!drawn(a)||air.live||buttons.spent||buttons.pair||
       ((bits|edge)&(X|A|ROLL|Y|(k==R?ZR:R))))mark_chord=0;
    else if((bits&chord)==chord){
        if(edge&chord){
            mark_chord=chord;
            mark_link=kin_link(a,local_kinsect(a));
        }else if(mark_chord&&!same_kin_link(a,&mark_link))mark_chord=0;
    }else{
        mark_release=mark_chord==chord&&same_kin_link(a,&mark_link);
        mark_chord=0;
    }
    if(buttons.pair){
        buttons.delay-=dt;
        if(pair_link.actor&&!same_kin_link(a,&pair_link))pair_link.actor=0;
    }
    if(edge&k){buttons.hold=0;buttons.tap=true;}
    if(bits&k)buttons.hold+=dt;
    if(((edge|bits)&(X|A|ROLL|ZL|Y))||buttons.hold>14)buttons.tap=false;
    if((bits&k)&&(edge&(k==R?ZR:R)))buttons.tap=false;
}
static struct Keys read_input(Word a){
    struct Keys key={0};
    sample_pad(a,delta(a));
    if(buttons.spent||!buttons.valid||blocked())return key;
    Word k=weapon_key(),h=buttons.bits|buttons.edge,e=buttons.edge;
    key.yaw=intent(a,false);key.side=direction(a);key.moving=H(a,0x1410)>=50;
    int yaw_delta=(int16_t)(key.yaw-H(a,0xfec));
    key.world_back=key.moving&&(yaw_delta>24576||yaw_delta< -24576);
    key.k=(h&k)!=0;
    /* The only two-button attacks with a multi-frame chord are swap
       and the Kinsect skill. Ordinary ground X/A are never delayed. */
    if(buttons.pair){
        if((h&buttons.mod)&&(h&buttons.pair)&&(e&(buttons.pair==X?A:X))){
            key.cmd=buttons.mod==ZL?196:7;
            buttons.pair=0;
        }else if(buttons.delay<=0||!(h&buttons.mod)){
            key.cmd=buttons.mod==ZL?(buttons.pair==X?37:38):(buttons.pair==X?6:5);
            buttons.pair=0;
        }else if(e&(ROLL|Y))buttons.pair=0;
        else return key;
        /* The grace period for a possible chord must not retarget a
           previous Kinsect order. A completed book swap is independent. */
        if((key.cmd==5||key.cmd==6||key.cmd==7||
           (drawn(a)&&((key.cmd==37&&silk_x)||(key.cmd==38&&silk_a!=1))))&&
           !same_kin_link(a,&pair_link))return (struct Keys){0};
    }
    if(key.cmd)return key;
    if(!(h&(X|A))&&rise_recovery_edge(h,e,ZL|ROLL)){
        // Only a drawn walk-off has a WireEscape command. On a roll-off
        // the same chord must not fall through to a normal air dodge.
        if(node==535||node==536)key.cmd=41;
        return key;
    }
    Word mod=h&ZL?ZL:key.k&&!air.live?k:0;
    if(mod&&(e&(X|A|mod))&&(h&(X|A))){
        if((h&(X|A))==(X|A))key.cmd=mod==ZL?196:7;
        else if(air.live)key.cmd=h&X?37:38;
        else{
            buttons.pair=h&(X|A);buttons.mod=mod;buttons.delay=2.f;
            pair_link=kin_link(a,drawn(a)?local_kinsect(a):0);
            buttons.spent=true;
        }
    }else if((h&k)&&(e&ROLL)&&!air.live)key.cmd=155;
    else if((h&k)&&(e&(k==R?ZR:R))&&!air.live)key.cmd=167;
    else if(e&ROLL)key.cmd=24;
    else if(e&Y)key.cmd=23;
    else if(e&X)key.cmd=2;
    else if(e&A)key.cmd=1;
    else if((node==4155||node==4156)&&(e&R)&&!(h&(ZL|ZR)))key.cmd=256;
    else if(split_keys&&drawn(a)&&!air.live&&(e&R)&&!(h&(ZL|ZR|X|A|ROLL)))key.cmd=23;
    else if(mark_release){mark_release=false;key.cmd=257;}
    else if(!(h&k)&&buttons.tap){
        buttons.tap=false;
        if(!air.live)key.cmd=12;
    }
    return key;
}
static unsigned choose(unsigned dest,Word a,const struct Keys *key){
    unsigned lights=extracts(a);
    bool red=lights&1,white=lights&4;
    switch(dest){
    case 314:return key->moving?(red?4022:4020):(red?4016:4014);
    case 315:return key->moving?(roundslash?4148:4047):(red?4036:4033);
    case 268:case 304:return red?4016:4014;
    case 269:case 305:return red?4022:4020;
    case 270:return red?4025:4023;
    case 271:return red?4028:4026;
    case 272:case 306:case 4046:return red?4036:4033;
    case 273:return 4047;
    case 274:return 4048;
    case 275:return red?4171:4170;
    case 289:case 307:return roundslash?4148:4047;
    case 290:return 4148;
    case 291:return 4152;
    case 292:return 4154;
    case 293:return red?(tetraseal?4154:4152):4048;
    case 294:return tetraseal?4154:4152;
    case 4018:return red?4019:4017;
    case 4031:return tetraseal?4154:4030;
    case 4042:return red?4043:4034;
    case 4039:return red?(tetraseal?4045:4041):4035;
    case 4150:return red?4149:4151;
    case 4161:return key->side==-1?4158:key->side==1?4159:4160;
    case 4162:return key->moving?4157:536;
    case 286:return 4143;
    case 287:case 312:return 4144;
    case 288:case 311:return 4146;
    case 319:case 320:return 4226;
    case 299:return 4166;
    case 235:case 308:return 235;
    case 76:return 1079;
    case 236:case 2958:return key->side==2?238:key->side==1?234:key->side==-1?233:235;
    case 2944:case 2960:return key->side==2?2947:key->side==1?2946:key->side==-1?2948:2945;
    case 280:return air_evaded?0:4113;
    case 4082:return white?4122:4072;
    case 282:case 309:
        if(key->side==2)return white?4119:4069;
        if(key->side==1)return white?4120:4070;
        if(key->side==-1)return white?4121:4071;
        return white?4122:4072;
    case 295:return red?4055:4052;
    case 4060:return red?4061:4052;
    case 4063:return red?4064:4052;
    case 296:
        if(kin_slash)return key->k?4106:4108;
        return red?4091:4083;
    case 117:return page?2955:2954;
    case 267:case 300:case 316:return 4010;
    case 4013:return 4012;
    case 317:case 4205:{
        int state=arm_status(a);
        if(state<0)return 0;
        bool out=!state;
        return air.live?(out?4201:4207):(out?4200:4209);
    }
    case 284:return 4140;
    case 313:case 285:
        if(silk_a==1)return air.live?4140:4135;
        if(silk_a==2)return 4213;
        return key->side==1?3993:key->side==-1?3994:3991;
    case 318:return 4213;
    case 3999:return 4005;
    case 4000:return 4007;
    case 4001:return 4009;
    default:return dest;
    }
}
static int silk(unsigned id){
    switch(id){
    case 4010:case 4012:return 0;
    case 4200:case 4201:case 4209:case 4207:return 1;
    case 3991:case 3993:case 3994:return 2;
    case 4135:case 4140:return 3;
    case 4213:return 4;
    default:return -1;
    }
}
static bool can_enter(Word a,unsigned id){
    const struct Move *m=move(id);
    if(!m->mid||!clip_id(m->mid))return false;
    if(!automatic&&m->cost&&F(a,0x13e0)<m->cost)return false;
    int w=silk(id);
    if(w>=0&&ready_bugs()<wire_cost[w].count)return false;
    if(w==1&&!glide_can(a,id))return false;
    if(id==4146&&!can_fly(a))return false;
    if(id>=4158&&id<=4160&&!(F(a,0x13e0)>0.f))return false;
    if(id==4226&&!insect_skill_ready(a))return false;
    if(id==4144&&arm_status(a)!=0)return false;
    if((id==4106||id==4108)&&F(a,0x13e0)<(id==4106?300:200))return false;
    if((id==4213||id==3991||id==3993||id==3994)&&!local_kinsect(a))return false;
    if((id==4166||id==4165)&&!mark_ready(a))return false;
    return true;
}
/* GU tracks the current and requested yaw separately. A rejected gate
   must preserve both, including on a follow-up with no turn of its own.
   Only undo our turn while the same action and equipment still own it. */
struct TurnOrigin {
    Word gear;
    uint16_t actual,goal,prev,group,action;
    uint8_t area;
};
static struct TurnOrigin turn_origin(Word a){
    return (struct TurnOrigin){U(a,0x13c4),H(a,0xfec),H(a,0x14a0),node,
        H(a,0x2506),H(a,0x250a),B(a,0x1054)};
}
static bool play_turned(Word a,unsigned id,unsigned entry,unsigned blend,bool command,
                        const struct TurnOrigin *prior){
    uint16_t yaw=H(a,0xfec);
    if(play(a,id,entry,blend,command))return true;
    if(a==owner&&U(a,0)==base+VT&&node==prior->prev&&B(a,0x1054)==prior->area&&
       U(a,0x13c4)==prior->gear&&H(a,0x2506)==prior->group&&H(a,0x250a)==prior->action&&
       H(a,0xfec)==yaw&&H(a,0x14a0)==yaw){
        H(a,0xfec)=prior->actual;H(a,0x14a0)=prior->goal;
    }
    return false;
}
static bool turn_into(Word a,unsigned id,uint16_t yaw,unsigned entry,unsigned blend,bool command){
    if(!can_enter(a,id))return false;
    struct TurnOrigin prior=turn_origin(a);
    face(a,yaw);
    return play_turned(a,id,entry,blend,command,&prior);
}
static bool play_facing(Word a,unsigned id,uint16_t yaw,unsigned blend){
    return turn_into(a,id,yaw,0,blend,true);
}
static bool accepts(const struct Gate *g,const struct Keys *key){
    if(g->cond==5&&aerial_count>=AERIAL_LIMIT)return false;
    if(g->cond==7&&(!owner||key->cmd!=7||!insect_skill_ready(owner)))return false;
    switch(g->cmd){
    case 0:case 255:return false;
    case 3:return key->cmd==1||key->cmd==2;
    case 61:return key->cmd==2&&key->moving&&!key->side;
    /* AtkAxislBackX has _IsOptionDirectionType off. It is neither
       AtkNeutralX nor the player's optional relative back direction. */
    case 62:return key->cmd==2&&key->world_back;
    case 80:return key->cmd==1&&key->moving&&!key->side;
    case 81:return key->cmd==1&&key->side==2;
    case 138:return key->cmd==1&&key->moving;
    case 139:return key->cmd==2&&key->moving;
    case 142:return key->cmd==1&&!key->moving;
    case 143:return key->cmd==2&&!key->moving;
    case 37:return key->cmd==37&&silk_x==g->replace;
    case 38:return key->cmd==38&&(g->cond!=2||silk_a==1)&&
                   (g->to==318?silk_a==2:silk_a!=2||g->to==285||g->to==313);
    case 41:return key->cmd==41&&g->to==76&&(node==535||node==536)&&ready_bugs()>=wire_cost[8].count;
    default:return key->cmd==g->cmd;
    }
}
static bool fall_recovery(Word a,unsigned from);
static bool commit(Word a,const struct Gate *g,const struct Keys *key){
    if(g->cmd==41)return g->to==76&&fall_recovery(a,node);
    if(g->cmd==23){
        buttons.spent=true;
        finish(a,1,key->moving?3:2);return true;
    }
    unsigned dest=choose(g->to,a,key);
    if(!can_enter(a,dest))return false;
    struct TurnOrigin prior=turn_origin(a);
    unsigned limit=g->angle;
    if(node==4157)face(a,pose_heading(a,F(a,0x500)));
    if(g->to==4082||g->to==280||g->to==4013||g->to==4205||g->to==317||
       (g->to==296&&key->k))limit=180;
    if(g->to==275||g->to==236||g->to==2960||g->to==2944)limit=0;
    /* Finish the turn at takeoff. A last-frame reversal can outlast the
       dance interpolation. Retain the current yaw if the stick is neutral. */
    if(node==4134&&(dest==4083||dest==4091||dest==4140)){
        if(H(a,0x1410)>=50&&!(buttons.bits&0x100))face(a,intent(a,false));
    }else if(g->to==235&&(node==4176||node==4177||node==4178))
        face(a,key->moving?key->yaw:pose_heading(a,F(a,0x500)));
    else if(limit&&g->angle){
        /* Command direction is captured on the edge. A NowLever event
           samples the stick when its transition actually runs. Type 18
           (RoundNotOption) always uses the camera-relative heading. */
        if(H(a,0x1410)>=50)steer(a,intent(a,gate_turn[g-gates]!=18),limit);
    }else if(limit&&key->moving)steer(a,key->yaw,limit);
    glide_reticle=g->cond==6&&key->k;
    bool entered=play_turned(a,dest,g->entry,g->blend,true,&prior);
    glide_reticle=false;
    return entered;
}
static bool command(Word a,unsigned source,float f){
    const struct Move *m=move(source);
    struct Keys key=read_input(a);
    /* A press during the rise can overlap F20 even though the edge
       arrived early. Require a fresh press in this dance and continued
       hold through the pre-input boundary. Never repeat a prior A. */
    if(source==4134&&node==4134){
        bool rear=aerial_count==1&&return_path.valid&&H(a,0x1410)>=50&&
            (uint16_t)(H(a,0x140c)-0xc000+4096)<=8192;
        /* A stop can swallow the pressed bit. Infer a rising edge only
           from an observed release in this bounce, never inherited A. */
        bool held=(buttons.bits&A)!=0;
        bool clear=buttons.valid&&!buttons.spent&&!buttons.pair&&!queue.g&&
            !((buttons.bits|buttons.edge)&(0x100|X|Y|ROLL|R|ZR|ZL));
        bool rising=return_up&&held&&rear&&f<10.f&&!key.cmd;
        return_up=clear&&!held;
        if(!clear||!held)dance_hold=false;
        else if((buttons.edge&A)||rising){
            return_press=f;
            dance_hold=(key.cmd==1||rising)&&f>0.f&&(rear||f>=10.f)&&f<20.f;
        }
        else if(dance_hold&&f>=20.f){
            dance_hold=false;
            if(!key.cmd&&return_press>=10.f)key.cmd=1;
        }
    }
    if(queue.g&&queue.link.actor&&!same_kin_link(a,&queue.link))queue.g=0;
    if(buttons.edge)stow_pending=false;
    /* A held control remains eligible only after an unclaimed edge in
       this action. A menu, L, or a competing command cancels that edge.
       Do not extend a short press past the gate's actual PreFrame. */
    Word mask=Y|(split_keys?R:0);
    stow_held&=buttons.bits&mask;
    if(buttons.spent||buttons.pair||key.cmd||buttons.edge||
       (buttons.bits&(0x100|ZL|ZR|X|A|ROLL)))stow_held=0;
    if(node&&source==node&&!air.live&&key.cmd==23&&drawn(a))
        stow_held=buttons.edge&mask;
    if(node&&source==node&&!air.live&&(key.cmd==23||stow_pending||stow_held)){
        bool explicit_gate=false,step=false;
        for(unsigned i=0;i<m->n;i++){
            const struct Gate *g=gates+m->first+i;
            if(g->cmd==23){
                explicit_gate=true;
                if(stow_held&&!queue.g&&!key.cmd&&f>=g->begin&&(!g->end||f<g->end))key.cmd=23;
            }
            if(g->cmd==255&&f>=g->begin&&H(a,0x1410)>=50)step=true;
        }
        float end=m->cut?m->cut:length[clip]-1;
        bool return_idle=m->exit==231||m->exit==276||m->exit==4145||m->exit==4147||m->exit==4227;
        if(!explicit_gate&&(step||(return_idle&&f+6.f>=end))){
            if(!step&&f<end){stow_pending=true;queue.g=0;buttons.spent=true;return false;}
            finish(a,1,H(a,0x1410)>=50?3:2);return true;
        }
    }
    /* A late finisher can leave only 1-12 dance frames before the
       deliberate rear+A return. Confirm a short hold in this bounce.
       Reserve the normal gate, never start the attack ahead of F30. */
    bool early_return=source==4134&&node==4134&&aerial_count==1&&
        return_path.valid&&dance_hold&&f<20.f&&f>=return_press+(return_press<6.f?3.f:6.f)&&
        H(a,0x1410)>=50&&(uint16_t)(H(a,0x140c)-0xc000+4096)<=8192;
    if(early_return&&!key.cmd){key.cmd=1;dance_hold=false;}
    if(key.cmd){
        buttons.spent=true;
        for(unsigned i=0;i<m->n;i++){
            const struct Gate *g=gates+m->first+i;
            if(!accepts(g,&key)||(f+g->pre<g->begin&&!(early_return&&g->cmd==1&&g->begin==30))||(g->end&&f>=g->end))continue;
            unsigned target=g->cmd==23?0:choose(g->to,a,&key);
            if(g->cmd!=23&&!can_enter(a,target))continue;
            if(f>=g->begin)return commit(a,g,&key);
            queue.g=g;queue.keys=key;
            queue.link=kin_link(a,insect_command(target)?local_kinsect(a):0);
            TRACE("[ig] reserve n=%u f=%u cmd=%u gate=%u target=%u",source,(unsigned)f,key.cmd,g->begin,g->to);
            break;
        }
    }
    if(queue.g&&f>=queue.g->begin){
        const struct Gate *g=queue.g;
        queue.g=0;
        return (!g->end||f<g->end)&&commit(a,g,&queue.keys);
    }
    return false;
}
