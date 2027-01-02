/* A gate remembers one physical edge until its opening sample. The
 * command is discarded on hit reaction, transition or menu entry. */
static struct Input {
    const struct Gate *g;
    unsigned id,yaw;
    int dir;
} queue;
/* GU's action checker, locomotion callback and post-update can all
   observe the same edge. Read it once per simulation step. Only the
   owning branch may spend it, including across an action transition. */
static struct {
    Word held,edge;
    bool read,spent,hit_sampled;
} buttons;
static bool swap_pending,stow_pending;
/* Redirection lives on one bound swap and its automatic recoil. Only a
   confirmed hit advances serial. Manual Swap Evade never does. */
static struct {
    unsigned area,serial,ring,tag,request;
    bool braced;
    bool automatic,confirm,align;
} redirection;
/* Only defer a single attack when there is a competing two-button
 * command in this state. Time is simulation time, never render frames.
 * One-shots are kept until release even if the input was a short tap. */
static struct Chord {
    Word key,modifier;
    float remaining,first;
    unsigned origin,yaw;
    int dir;
} pair;
static bool snapshot(Word *held,Word *edge){
    if(!buttons.read){
        Word p=pad();
        if(!p){pair.key=0;return false;}
        buttons.held=U(p,0x1d0);buttons.edge=U(p,0x1e0);buttons.read=true;
    }
    /* Masked input is not a release of the waiting X/A key. */
    if((buttons.held&0x100)||blocked()){pair.key=0;return false;}
    *held=buttons.held;
    *edge=buttons.spent?0:buttons.edge;
    return true;
}
static bool chord_wait(Word a,Word *held,Word *edge,bool swap_only){
    Word h=*held,e=*edge;
    if(pair.key&&(pair.origin!=node||(h&0x100)||(e&(Y|ROLL|R|ZR))))pair.key=0;
    if(pair.key){
        Word other=pair.key==X?A:X;
        if((e&other)&&((h|e)&pair.key)){
            *held=h|X|A|pair.modifier;
            pair.key=0;return false;
        }
        if(pair.remaining>0&&(h&pair.key))return true;
        /* A release followed by the other attack is two singles. Never
           add a released key to the new sample to manufacture XA / ZLXA. */
        /* A stale partner that was already held on recovery never
           supplied a second edge. Only the overlap above can add it. */
        *held=((h&pair.key)?h&~other:pair.key)|pair.modifier;*edge=pair.key;
        pair.key=0;return false;
    }
    Word single=(h|e)&(X|A);
    if((single!=A&&single!=X)||!(e&(X|A|ZL))||(h&0x100)||(e&(ROLL|Y|R|ZR)))return false;
    if(!((h&ZL)&&((e&single)||(e&ZL)))&&!(drawn(a)&&!swap_only&&(demon(a)||arch(a))&&(e&single)))
        return false;
    pair.key=single;pair.modifier=h&ZL;pair.origin=node;
    pair.yaw=intent(a,false);pair.dir=side(a);
    pair.first=active?F(a,0x500)+delta(a)*rate():0.f;
    pair.remaining=(h&ZL)?3.f:2.f;
    return true;
}
static bool dash_swap(unsigned id){return id==2947||id==2948;}
static bool swap_id(unsigned id){
    return id==2941||id==2949||dash_swap(id)||id==2952||id==2953||id==2962||id==2963;
}
static bool escape_id(unsigned id){
    return (id>=236&&id<=238)||id==241||id==293||(id>=295&&id<=297)||
           (id>=4036&&id<=4038)||id==4041||(id>=4090&&id<=4092)||id==4094;
}
static bool pioneer(unsigned id){return (id>=2943&&id<=2946)||(id>=2974&&id<=2977);}
static bool free_evade(unsigned t){return t==298||t==307||t==4108;}
static unsigned dodge(Word a,int dir,bool follow){
    static const unsigned pick[6][4]={
        {238,236,237,241},{295,297,296,293},{4092,4090,4091,4094},{4038,4036,4037,4041},
        {2943,2946,2944,2945},{2977,2974,2976,2975}
    };
    unsigned row=follow?4+demon(a):demon(a)?2+feral:arch(a);
    return pick[row][dir==2?3:dir==1?2:dir<0?1:0];
}
static unsigned silk_route(Word a,unsigned target);
static unsigned route(Word a,unsigned t,int dir){
    switch(t){
    case 269:return 4009;case 270:return 4012;case 271:return 4015;
    case 4010:case 4013:case 4016:case 4033:return slide?4425:4020;
    case 4011:case 4014:case 4017:case 4032:return slide?4423:4018;
    case 317:return slide?4430:4021;
    case 316:return slide?(dir==1?4425:4423):(dir==1?4020:4018);
    case 274:return 4022;
    case 303:case 280:return arch(a)?(flight?4264:4023):t==303?4191:dir==1?4194:dir<0?4193:4191;
    case 277:return arch(a)?4024:0;
    case 289:case 4025:return 4261;
    case 290:case 4262:return 4263;
    case 4057:return demon(a)||!db_has_stamina(a)?0:feral?4197:4195;
    case 281:return demon(a)?4198:0;
    case 292:return demon(a)?4268:0;
    case 4049:return 4174;case 4050:return 4177;case 4051:return 4180;
    case 4054:return flight?4269:4189;
    case 4056:return 4190;
    case 4053:return 4188;
    case 4179:return slide?4458:4183;
    case 4178:return slide?4460:4181;
    case 4127:return slide?(dir==1?4458:4460):(dir==1?4183:4181);
    case 4060:return 4233;
    case 4061:return 4234;
    case 117:return !drawn(a)?(page?2949:2941):demon(a)?2962+page:2952+page;
    case 298:case 307:case 4108:return dodge(a,0,false);
    case 299:case 4089:case 306:case 4093:case 4096:case 2970:return dodge(a,dir,false);
    case 2942:case 2978:return dodge(a,dir,true);
    case 247:case 248:case 4047:case 4048:case 2957:return 1;
    case 282:return 4220;
    case 4058:return db_has_stamina(a)?(feral?4205:4200):0;
    case 4068:case 4272:case 4161:return 4214;
    case 4172:return 4171;
    case 4228:return arch(a)?4286:4028;
    case 302:case 4247:return 4028;
    case 4229:case 4267:case 4246:case 4250:return arch(a)?4287:4028;
    case 284:case 4062:case 318:case 4130:case 287:case 4066:case 313:case 4125:case 286:case 4063:
        return silk_route(a,t);
    default:return t<ARRAY_SIZE(moves)&&moves[t].mid?t:0;
    }
}
static unsigned command(Word held,Word pressed){
    if(held&0x100)return 0;
    if(held&ZL){
        if(rise_recovery_edge(held,pressed,X|A|ZL))return 196;
        if(rise_recovery_edge(held,pressed,X|ZL))return 37;
        if(rise_recovery_edge(held,pressed,A|ZL))return 38;
        return 0;
    }
    if(pressed&weapon_key())return 8;
    if(pressed&ROLL)return 24;
    if((held&(A|X))==(A|X)&&(pressed&(A|X)))return 4;
    if(pressed&X)return 2;
    if(pressed&A)return 1;
    if(pressed&(Y|(split_keys?R:0)))return 23;
    return 0;
}
static bool matches_key(Word a,unsigned want,unsigned cmd,int dir){
    if(want==cmd)return true;
    if(want==3&&(cmd==1||cmd==2||cmd==4))return true;
    if(cmd!=2)return false;
    switch(want){
    case 56:return true; /* CommandFsm.AtkXwithoutA. XA was decoded as 4. */
    case 59:case 64:return dir==1;
    case 60:case 65:return dir<0;
    case 62:return dir==2;
    case 63:return dir==0;
    case 139:return H(a,0x1410)>=50;
    default:return false;
    }
}
static bool gate_mode(Word a,const struct Gate *g){
    if(g->cond==1&&!arch(a)&&!(g->to==4056&&demon(a)))return false;
    if((g->cond==3||g->cond==5)&&!demon(a))return false;
    if((g->cond==4||g->cond==6)&&demon(a))return false;
    return true;
}
/* The table keeps source priority, including overlapping F46 exits.
   The straight alternative must not win over a valid reverse turn. */
static const struct Jog *run_gate(unsigned from,float frame,int dir){
    for(unsigned i=0;i<ARRAY_SIZE(jog);i++){
        const struct Jog *j=jog+i;
        if(from!=j->from||frame<j->start||frame>j->end)continue;
        if(((j->key==11||j->key==16)&&dir!=1)||((j->key==12||j->key==17)&&dir!=-1)||
           (j->key==15&&dir!=2))continue;
        return j;
    }
    return 0;
}
/* The Switch angle controller uses radians. At 60 Hz the drawn run
   rate is .12, the base is .20 and speed types 8/10 are 2x/4x base.
   Use the same wrapped 16-bit space for all limits, even at +/-180. */
static unsigned turn_step(float radians,float dt){
    float value=radians*10430.37835f*dt;
    return value>=32768.f?32768:(unsigned)(value+.5f);
}
static struct {uint16_t goal;bool live;} command_turn;
static void turn_command(Word a,float dt){
    if(!command_turn.live||blocked())return;
    if(B(a,0x2505)){command_turn.live=false;return;}
    steer(a,command_turn.goal,turn_step(.2f,dt));
    if(H(a,0xfec)==command_turn.goal)command_turn.live=false;
}
/* Keep independent edges until the source node has filtered them by
   mode, direction, time and stamina. For example 4195 checks B before
   release, 4174 checks XA before B, and 4190 does the opposite of 4195.
   ZL combinations remain exclusive. Don't turn a failed chord into a
   different attack just because both attack buttons are down. */
static unsigned gate_input(Word a,unsigned want,Word held,Word edge,int dir){
    if(held&ZL){
        unsigned cmd=command(held,edge);
        return cmd&&matches_key(a,want,cmd,dir)?cmd:0;
    }
    if(want==8)return edge&weapon_key()?8:0;
    if(want==24)return edge&ROLL?24:0;
    if(want==23)return edge&(Y|(split_keys?R:0))?23:0;
    if(!(edge&(X|A)))return 0;
    unsigned atk=(held&(X|A))==(X|A)?4:(edge&X)?2:1;
    return matches_key(a,want,atk,dir)?atk:0;
}
static bool reserve_input(Word a,unsigned from,float f,Word held,Word edge,bool delayed);
static bool use_command(Word a,unsigned from,float f,Word held,Word edge,bool delayed){
    bool enhanced=arch(a)&&!demon(a);
    /* If the first tap preceded the window, the non-overlapping second
       edge still has its own time and direction. Never spend both. */
    if(edge&&!reserve_input(a,from,f,held,edge,delayed)&&delayed&&
       !(buttons.held&edge)&&(buttons.edge&(X|A)))
        reserve_input(a,from,f,buttons.held,buttons.edge,false);
    const struct Gate *g=queue.g;
    if(g&&H(a,0x1410)>=50&&(queue.id==4171||queue.id==4189||queue.id==4023||
            queue.id==4264||queue.id==4269||queue.id==4028||queue.id==4214||queue.id==4287))
        queue.yaw=intent(a,false);
    if(!g||f<(enhanced?g->kbegin:g->begin))return false;
    unsigned id=queue.id,dst=queue.yaw;
    queue.g=0;
    if(!gate_mode(a,g)||route(a,g->to,queue.dir)!=id)return false;
    if(id==1){
        if(demon(a))toggle(a,false);
        finish(a,1,H(a,0x1410)>=50?3:2);
        return true;
    }
    if(ready_bugs()<special[id].cost||
       ((escape_id(id)||pioneer(id))&&!db_can_spend(a,.2f*moves[id].stamina)))return false;
    /* Target angles turn during startup. Lever-to-angle changes the
       heading before root translation. A lateral attack-cancel evade
       already moves sideways and must not rotate its displacement twice. */
    bool air_drill=id==4405||id==4440;
    unsigned mode=g->turn;
    /* NowLeverToAngleRound / NowLeverToLimitAngle sample the lever on
       entry. Keep the tap heading on release and the original route. */
    if((air_drill||mode==4||mode==5)&&H(a,0x1410)>=50)dst=intent(a,false);
    bool selector=id==4189||id==4023||id==4264||id==4269;
    if((selector&&!mode)||free_evade(g->to)||air_drill)mode=3;
    if(!mode&&(from==235||from==4035||id==4028||id==4214||id==4286||id==4287))mode=1;
    /* A direct 301/304 -> 238 or heavy run -> 4038 is a forward
       roll with its own event. 299/4089/4093 choose a directional
       root instead. NowAngleToTarget (16) keeps that current heading. */
    bool directional=escape_id(id)&&!free_evade(g->to)&&g->to!=id;
    if(id==4193||id==4194||directional||pioneer(id))mode=0;
    if(mode==18)mode=2; /* NowLeverToTargetRoundNotOption: camera-relative */
    if(g->limit&&(mode==2||mode==4||mode==5)){
        int d=(int16_t)(dst-H(a,0xfec)),limit=g->limit;
        dst=(uint16_t)(H(a,0xfec)+(d>limit?limit:d< -limit?-limit:d));
    }
    /* Rush and Flight go through 275/4054. Use the last live lever
       direction at release, respecting a limit on the incoming edge. */
    bool aim=mode>=1&&mode<=5;
    bool smooth=(mode==1||mode==2)&&!selector&&!B(a,0x2505)&&!has_turn(moves[id].mid);
    if(aim&&!smooth)face(a,dst);
    if(aim)TRACE("[db] angle from=%u to=%u type=%u cap=%u goal=%u now=%u",from,id,mode,g->limit,dst,H(a,0xfec));
    play(a,id,g->entry,g->blend);
    if(smooth&&node==id&&bound(a)){
        command_turn.goal=dst;command_turn.live=true;
        turn_command(a,delta(a));
    }
    return true;
}
static bool reserve_input(Word a,unsigned from,float f,Word held,Word edge,bool delayed){
    const struct Move *m=moves+from;
    bool enhanced=arch(a)&&!demon(a);
    int dir=delayed?pair.dir:side(a);
    float pressed=delayed?pair.first:f;
    for(unsigned j=0;j<m->n;j++){
        const struct Gate *g=gates+m->first+j;
        unsigned cmd=gate_input(a,g->cmd,held,edge,dir);
        if(!cmd||!gate_mode(a,g))continue;
        float begin=enhanced?g->kbegin:g->begin,end=enhanced?g->kend:g->end,pre=enhanced?g->kpre:g->pre;
        if(pressed+pre<begin||(end>0&&pressed>end))continue;
        unsigned id=route(a,g->to,dir);
        if(!id||((escape_id(id)||pioneer(id))&&!db_can_spend(a,.2f*moves[id].stamina)))continue;
        queue=(struct Input){g,id,delayed?pair.yaw:intent(a,false),dir};
        buttons.spent=true;
        TRACE("[db] input from=%u cmd=%u to=%u frame100=%u at=%u dir=%d",from,cmd,id,(unsigned)(f*100),(unsigned)begin,dir);
        return true;
    }
    return false;
}
static bool read_command(Word a,unsigned from,float f){
    Word h,e;
    if(!snapshot(&h,&e)){queue.g=0;pair.key=0;stow_pending=false;return false;}
    if(e)stow_pending=false;
    Word pending=pair.key;
    if(!B(a,0x2505)&&(e&(X|A|ZL)||pair.key)){
        bool only=true;
        const struct Move *m=moves+from;
        for(unsigned i=0;i<m->n;i++){
            const struct Gate *g=gates+m->first+i;
            if(g->cmd==4&&gate_mode(a,g)){only=false;break;}
        }
        if(chord_wait(a,&h,&e,only)){
            if(!pending)pair.first=f; /* landing dispatch can start at F0 */
            return false;
        }
    }
    unsigned cmd=command(h,e);
    if((cmd==23||stow_pending)&&!B(a,0x2505)){
        const struct Move *m=moves+from;
        /* A movement transition does not also open the sheath gate.
           In particular roll 238 can turn at F38 but sheath at F54.
           Use the actual command list where one exists. */
        for(unsigned i=0;i<m->n;i++)
            if(gates[m->first+i].cmd==23)return use_command(a,from,f,h,e,false);
        unsigned end=m->cut?m->cut:length[clip]-1;
        bool near_end=(m->exit==234||m->exit==4034||m->exit==4136||m->exit==4275)&&f+6.f>=end;
        bool step=H(a,0x1410)>=50&&run_gate(from,f,side(a));
        if(near_end||step){
            if(!step&&f<end){
                stow_pending=true;queue.g=0;buttons.spent=true;
                return false;
            }
            if(demon(a))toggle(a,false);
            finish(a,1,H(a,0x1410)>=50?3:2);
            return true;
        }
    }
    /* Resolving a single press costs two or three frames. Its closing
       boundary belongs to the original press, not to that delay. */
    return use_command(a,from,f,h,e,pending&&e==pending);
}
