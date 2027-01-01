static unsigned ready_bugs(void){
    unsigned n=0;
    for(unsigned j=0;j<3;j++)n+=bug_left[j]<=0;
    return n;
}
static bool recovery_bug[3];
static void spend(const struct Move *m){
    unsigned n=0;
    for(unsigned i=0;i<3&&n<m->bugs;i++)if(bug_left[i]<=0){
        recovery_bug[i]=m->id==1057||m->id==1064;
        bug_max[i]=m->cool;
        bug_left[i]=m->cool*++n;
        TRACE("[hh] wire node=%u slot=%u raw=%u ready=%u",m->id,i,(unsigned)bug_left[i],ready_bugs());
    }
}
static struct Choice skill_set(Word a){
    return (struct Choice){echo,melodic_slap,double_swing,score.trio,score.gauge==100,
                     page,!drawn(a),silk_x,silk_a,ready_bugs()};
}
static struct Aim read_stick(Word a,bool relative){
    uint16_t dst=intent(a,relative);
    int angle=(int16_t)(dst-H(a,0xfec));
    return (struct Aim){dst,roll_side(angle),H(a,0x1410)>=50};
}
static struct Aim stick(Word a){return read_stick(a,true);}
static struct Reservation reserve;
static struct {
    struct Aim aim;
    Word key,modifier,origin,single;
    float remaining,start;
} chord;
static struct {Word held,edge;unsigned rejected,origin;bool spent,read,giveback;} pad_state;
static Word held_stow;
static void discard_field_input(void);
static void reset_input(void){
    held_stow=0;
    reserve.edge=reserve.fallback=0;chord.key=0;pad_state.spent=true;pad_state.rejected=0;
    discard_field_input();
}
static bool sample(Word *held,Word *edge){
    if(!pad_state.read){
        Word p=pad();
        if(!p){reset_input();return false;}
        pad_state.held=U(p,0x1d0);
        pad_state.edge=U(p,0x1e0);
        pad_state.rejected=0;
        pad_state.read=true;
    }
    if((pad_state.held&0x100)||blocked()){reset_input();return false;}
    *held=pad_state.held;
    *edge=pad_state.spent?0:pad_state.edge;
    return true;
}
/* Never wait for a partner beyond the current action or the last
 * frame of an eligible single. In particular 514/523/545/550 open
 * their attacks on the same frame that enters the stop animation. */
static bool can_wait_for_chord(Word a,float now,float pressed,unsigned single,struct Aim aim){
    if(!active||!node)return true;
    const struct Move *m=move(node);
    unsigned end=m->end?m->end:lengths[m->clip]-1;
    if(now>=end)return false;
    if(motid[m->clip]>=1000)return true;
    const struct Command *edge=find_edge(m,pressed,(struct Input){single,aim},skill_set(a));
    return !edge||!edge->end||now<edge->end;
}
static bool command(Word a,float *f,struct Input *in){
    Word h,e;
    in->key=KEY_NONE;
    if(!sample(&h,&e)||pad_state.spent)return false;
    if(chord.key&&(node!=chord.origin||(e&(ROLL|Y))||
                  (split_keys&&(e&R)&&drawn(a))))chord.key=0;
    if(chord.key){
        unsigned other=chord.key==X?A:X;
        if((e&other)&&(h&chord.key)){
            h|=chord.modifier;chord.key=0;
        }else if((e&ZL)&&(h&chord.key)&&(chord.single==KEY_X||chord.single==KEY_A)){
            /* X/A can lead just as ZL can. Re-read this pad edge as
               a wire command only while the plain note is undecided.
               A second attack button can still complete Switch Swap. */
            chord.key=0;
        }else if((e&shoulder())&&chord.key==X&&(h&X)){
            chord.key=0;
        }else{
            if(chord.remaining>0&&(h&chord.key)&&
               can_wait_for_chord(a,*f,chord.start,chord.single,chord.aim))return true;
            in->aim=chord.aim;
            in->key=chord.single;
            *f=chord.start;
            chord.key=0;pad_state.spent=true;
            return true;
        }
    }
    Word keys=h|e,attack=keys&(X|A);
    if(!(e&(X|A|Y|ROLL|R|ZR|ZL)))return false;
    in->aim=stick(a);
    if(keys&ZL){
        if(attack==(X|A)&&(e&(X|A|ZL)))in->key=KEY_SWAP;
        else if(!attack&&(node==512||node==511)&&rise_recovery_edge(keys,e,ZL|ROLL))
            in->key=KEY_WIRE_ESCAPE;
        else if((e&(ZL|ZR))&&(keys&ZR))in->key=KEY_AIM;
        else if(attack&&(e&(X|A|ZL)))in->key=attack==X?KEY_WIRE_X:KEY_WIRE_A;
    }else if(e&ROLL)in->key=KEY_DODGE;
    else if(e&Y)in->key=KEY_STOW;
    else if((keys&shoulder())&&(keys&X)&&(e&(shoulder()|X))&&score.trio)in->key=KEY_TRIO;
    else if(e&shoulder())in->key=KEY_PERFORM;
    else if(split_keys&&(e&R)&&drawn(a))in->key=KEY_STOW;
    else if(attack==(X|A)&&(e&(X|A)))in->key=KEY_BOTH;
    else if(e&X)in->key=KEY_X;
    else if(e&A)in->key=KEY_A;
    if(in->key==KEY_NONE)return false;
    if((in->key==KEY_X||in->key==KEY_A||in->key==KEY_WIRE_X||in->key==KEY_WIRE_A)&&attack&&(h&attack)&&
       can_wait_for_chord(a,*f,*f,in->key,in->aim)){
        chord.key=attack;chord.single=in->key;chord.origin=node;chord.start=*f;
        chord.remaining=(h&ZL)?3.f:2.f;chord.modifier=h&ZL;
        chord.aim=in->aim;in->key=KEY_NONE;
    }else if(in->key==KEY_PERFORM&&score.trio&&!attack&&(h&shoulder())&&drawn(a)&&
             node!=4024&&node!=4030&&node!=4111&&can_wait_for_chord(a,*f,*f,in->key,in->aim)){
        /* Either button may lead Trio. Never delay a short Infernal
         * cancel. Playback keeps the original input frame and aim. */
        chord.key=shoulder();chord.single=KEY_PERFORM;chord.origin=node;chord.start=*f;
        chord.remaining=2.f;chord.modifier=0;
        chord.aim=in->aim;in->key=KEY_NONE;
    }
    pad_state.spent=true;
    return true;
}
static bool dodge_id(unsigned id){
    return (id>=233&&id<=235)||id==238||(id>=2928&&id<=2931);
}
static bool swap_id(unsigned id){return id==2937||id==2938||id==2926||id==2934||id==2932||id==2933;}
static void enter(Word a,unsigned id,float start,unsigned blend,bool cmd);
static void missing_clip(Word a,bool selected);
/* Only commit facing and inherited motion after the requested clip
   survives the GU selector and binds to this actor. */
struct EntryPose {uint16_t yaw;bool turn,field;};
static void enter_pose(Word a,unsigned id,float start,unsigned blend,bool cmd,struct EntryPose pose);
static struct Aim transition_aim(Word a,const struct Command *c,struct Aim aim,unsigned src){
    /* The command and motion can be separated by a pre-input window.
       Keep the original command choice. A NowLever event has to use
       the lever at transition time, even when it has returned to rest. */
    struct Aim live=c->turn?read_stick(a,c->turn!=18):aim;
    uint16_t yaw=H(a,0xfec);
    uint16_t dest=live.moving?turn_heading(yaw,live.yaw,c->turn,c->limit):yaw;
    TRACE("[hh] steer src=%u to=%u type=%u limit=%u saved=%u now=%u from=%u end=%u mag=%u",
          src,c->to,c->turn,c->limit,aim.yaw,live.yaw,yaw,dest,H(a,0x1410));
    live.yaw=dest;
    return live;
}
static struct EntryPose direct(Word a,const struct Command *c,struct Aim aim,unsigned src){
    if(c->to==236||c->to==2941||c->to==2927)return (struct EntryPose){0};
    /* GU interpolates walk turns after the action change as well.
       The start parent has no NowLever for Recital or Trio. */
    if(src==247&&!c->turn)return (struct EntryPose){H(a,0xfec),true,false};
    if(!c->turn&&src!=231&&src!=232)return (struct EntryPose){0};
    struct Aim live=transition_aim(a,c,aim,src);
    return (struct EntryPose){live.yaw,live.moving,false};
}
static void enter_command(Word a,unsigned id,const struct Command *edge,struct EntryPose pose){
    enter_pose(a,id,edge->entry,edge->blend,true,pose);
    if(id==4034&&node==id&&bound(a))add_note(a,edge->to-4098);
    if(id==4070&&node==id&&bound(a))add_note(a,cliff_note(edge->to));
}
static bool fall_recovery(Word a,unsigned from);
static bool take_edge(Word a,const struct Move *m,float f,bool idle){
    struct Input input;
    float start=f;
    bool read=command(a,&start,&input);
    struct Choice skills=skill_set(a);
    /* Cmd23 also accepts a maintained stow key during its real window.
       A hold never creates an early reservation. A fresh action, a
       pending chord or an existing reservation always has priority. */
    Word key=Y|(split_keys?R:0);
    if(read||idle||!pad_state.read||pad_state.spent||reserve.edge||
       (pad_state.held&(0x100|ZL))||!(pad_state.held&held_stow&key)||
       !drawn(a)||B(a,0x31e0))held_stow=0;
    if(held_stow){
        const struct Command *stow=find_edge(m,f,(struct Input){KEY_STOW,{0}},skills);
        if(stow&&stow->key==KEY_STOW&&f>=stow->begin){
            input=(struct Input){KEY_STOW,stick(a)};
            held_stow=0;
            pad_state.spent=read=true;
        }
    }
    if(read&&input.key!=KEY_NONE){
        /* GU can select group 2 before it replaces the W12 idle clip.
           Resolve the attack against the visible parent, including a
           delayed single note. Keep walk stow and wire priority intact. */
        if(idle&&m->id==232&&input.aim.moving&&
           (input.key==KEY_X||input.key==KEY_A||input.key==KEY_BOTH)&&
           (body_cell(a,1)||body_cell(a,137)))m=move(231);
        const struct Command *c=find_edge(m,start,input,skills);
        if(!c&&input.key==KEY_STOW&&!idle&&!reserve.edge&&drawn(a)&&!B(a,0x31e0))
            held_stow=pad_state.held&pad_state.edge&key;
        const struct Command *fallback=0;
        /* 449 tests B first. The attacks have an earlier window and
           remain legal after a failed stamina check. Keep only the
           other fresh edge from that same pad sample. */
        if(m->id==449&&input.key==KEY_DODGE&&(pad_state.edge&(X|A))){
            Word attack=(pad_state.held|pad_state.edge)&(X|A);
            struct Input alt=input;
            alt.key=attack==(X|A)?KEY_BOTH:attack==X?KEY_X:KEY_A;
            fallback=find_edge(m,start,alt,skills);
            if(!c){c=fallback;fallback=0;}
        }
        if(c)reserve=(struct Reservation){c,fallback,input.aim};
        TRACE("[hh] input=%u src=%u f100=%u to=%u start=%u",input.key,m->id,(unsigned)(start*100),
              c?c->to:0,c?c->begin:0);
    }
    const struct Command *edge=reserve.edge;
    if(!edge||f<edge->begin)return idle&&read;
    if(!idle&&awaiting_shelf(a,m,f))return true;
    /* Cmd8 can cash the trio in before its usual song frame. Keep
       the original reservation only inside that command window. */
    if(m->id==4030&&!applied&&edge->key==KEY_INFERNAL&&!recital_ready(a)){
        if(edge->end&&f>=edge->end)reserve.edge=reserve.fallback=0;
        return false;
    }
    if(m->id==449&&edge->to==236&&reserve.fallback&&
       F(a,0x13e0)<.2f*move(resolve(449,236,reserve.aim.side,skills))->cost)
        edge=reserve.fallback;
    reserve.edge=reserve.fallback=0;
    if(blocked()||!enabled_edge(edge,skills)||(edge->end&&f>edge->end+delta(a)))return false;
    int direction=reserve.aim.side;
    if(swing_split(edge->to)){
        /* A live Stick check is different from SuccessCommandStick
           on 236, which uses the direction saved with the B press. */
        bool relative=edge->to==292||edge->to==293;
        int angle=(int16_t)(intent(a,relative)-H(a,0xfec));
        direction=swing_side(edge->to,angle,H(a,0x1410)>=50);
        TRACE("[hh] swing dir target=%u angle=%d side=%d",edge->to,angle,direction);
    }
    unsigned id=resolve(m->id,edge->to,direction,skills);
    if(id==244||id==245||id==2942||id==7){
        finish(a,1,reserve.aim.moving?3:2);
        return true;
    }
    if(!move(id)->id||ready_bugs()<move(id)->bugs)return false;
    if(!clip_ready(a,move(id)->clip)){
        missing_clip(a,false);
        return !idle;
    }
    if(id==1057&&edge->to==76)return fall_recovery(a,m->id);
    if(move(id)->cost&&F(a,0x13e0)<.2f*move(id)->cost)return idle;
    struct EntryPose pose=direct(a,edge,reserve.aim,m->id);
    enter_command(a,id,edge,pose);
    return true;
}
