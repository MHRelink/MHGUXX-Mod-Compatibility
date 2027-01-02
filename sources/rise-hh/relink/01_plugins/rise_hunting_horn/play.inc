static uint16_t turn_origin;
static Word raw_select(Word a,unsigned g,unsigned n,unsigned p){return call(0x2ab670,a,g,n,p);}
/* A GU state change snapshots attack, defense and element in +283090.
   Chained HH motions stay in 16/0, skipping that call. Run just the
   native equipment copy once on a successful new motion. A live jump
   work that merely crosses a landing keeps its existing snapshot. */
static void chain_equipment(Word a){
    if(!a||a!=owner||action_locked(a)||!bound(a)||group!=16||
       U(a,0)!=base+VT||(B(a,0x13cc)&9)!=1||!H(a,0x13d6))return;
    Word eq=U(a,0x13c4);
    if(!eq||B(eq,0x4d4)!=12)return;
#ifdef HH_TRACE
    unsigned old=H(eq,0x320);
#endif
    call(0x0e6890,eq+4,a,0,0);
#ifdef HH_TRACE
    if(old!=H(eq,0x320))TRACE("[hh] chain stats node=%u before=%u raw=%u pending=%u",node,old,H(eq,0x320),H(eq,0x33e));
#endif
}
/* Early Infernal may cash in the trio during the transition itself.
   At that time GU has not yet calculated the new equipment values.
   Delay just this snapshot until the first physical work opens. */
static unsigned recital_snapshot;
static void before_recital_hit(Word a,const struct Move *m,float f){
    if(!recital_snapshot||recital_snapshot!=node||node!=m->id||!bound(a)||
       !m->hits[0]||f<weapon_hits[m->hits[0]-1].start)return;
    recital_snapshot=0;
    chain_equipment(a);
}
static unsigned resting(Word a){
    if(!a||a!=owner||action_locked(a))return 0;
    unsigned g=H(a,0x2506);
    unsigned cell=H(a,0x4b4);
    /* GU can switch to a drop one pass before changing the pose,
       including during a recital. Keep the captured W12 grip on
       either side of clear() only while that exact low cell plays. */
    if(g==4&&H(a,0x250a)==1&&B(a,0x2505)==2&&drawn(a)&&cliff.actor==a&&
       cliff.kind==1&&cliff.anim==U(a,0xf18)&&cliff.area==B(a,0x1054)&&cliff.area!=0xff&&
       H(a,0x2508)==16&&!H(a,0x250c)&&cliff.source){
        const struct Move *r=move(cliff.source);
        if(r->id==cliff.source&&motid[r->clip]<1000&&slots[r->clip]<252&&
           cell==0x500+slots[r->clip]&&clip_ready(a,r->clip)&&
           (!active||node==cliff.source))return r->clip+1;
    }
    if(active)return 0;
    /* GU can start a drop in 4/1 one pass before replacing the old
       W12 motion. H123 also caught an idle drop from 1/0. Restrict
       this case to the old drawn idle / stop, never draw or stow. */
    bool ledge=g==4&&H(a,0x250a)==1&&B(a,0x2505)==2&&drawn(a)&&
        (drawn_gait(a)||(H(a,0x2508)==1&&!H(a,0x250c)&&B(a,0x1054)!=0xff&&
        !B(a,0x31e0)&&(body_cell(a,1)||body_cell(a,137)||body_cell(a,8))));
    if(!ledge&&(B(a,0x2505)||(g!=1&&g!=2)))return 0;
    for(unsigned i=0;i<19;i++)if(cell==0x500+slots[i]&&clip_ready(a,i))return i+1;
    for(unsigned j=0;j<ARRAY_SIZE(gait_extra);j++){
        unsigned i=gait_extra[j];
        if(cell==0x500+slots[i]&&clip_ready(a,i))return i+1;
    }
    return 0;
}
static void curve(Word a,const struct Move *m,float frame){
    unsigned clip=m->clip;
    if(!turn_map[clip])return;
    const int *t=turns+turn_map[clip]-1;
    unsigned last=lengths[clip]-1;
    unsigned i=frame>0?(frame>=last?last:(unsigned)frame):0;
    int yaw=t[i];
    if(i<last)yaw+=(int)((t[i+1]-t[i])*(frame-i));
    face(a,turn_origin+yaw);
}
static void restore_move_rate(Word a){
    slope_return(a);
    float rate=move(node)->rate;
    if(F(a,0x50c)==rate)F(a,0x50c)=1.f;
    if(F(a,0x14b0)==rate)F(a,0x14b0)=1.f;
}
static void clear(Word a){
    if(stair.actor==a)leave_step(a);
    held_stow=0;
    haptic.remaining=0;
    release_recovery(a);
    pace_press.key=0;
    end_dive(a);
    update_gait_rate(a,false);
    recital_snapshot=0;
    end_audio(a);
    release_view();
    extension.id=0;
    stop_air(a,false);
    reset_field();
    if(active){
        restore_move_rate(a);
        stop_hit(a);
    }
    node=active=active_high=active_anim=0;draw_attack=false;reserve.edge=reserve.fallback=0;chord.key=0;escape_pending=false;
    next_hit=next_event=0;applied=swap_pending=false;anchor.target=0;
}
static void finish_to(Word a,unsigned g,unsigned n,const struct PaceRoute *route){
    TRACE("[hh] finish=%u into=%u/%u f=%u",node,g,n,(unsigned)F(a,0x500));
    clear(a);
    struct PaceJoin prior=pace_join;
    pace_join=(struct PaceJoin){a,bank,B(a,0x1054),n,H(a,0x4b4),route};
    raw_select(a,g,n,0);
    if(!B(a,5)&&H(a,0x2506)==g&&H(a,0x250a)==n){
        if(g==1&&n<=3)call(0x2cbfcc,a,0,0,0);
        if(g==2&&(!n||route))call(0x2e5810,a,0,0,0);
    }
    pace_join=prior;
}
static void finish(Word a,unsigned g,unsigned n){
    finish_to(a,g,n,0);
}
static void missing_clip(Word a,bool selected){
    if(!a||a!=owner)return;
    TRACE("[hh] lost W12 row node=%u current=%u",node,H(a,0x4b4));
    reset_input();
    pad_state.giveback=true;
    if((selected||owns_pose(a))&&H(a,0x2506)==16&&!H(a,0x250a)&&!action_locked(a)){
        bool fall=B(a,0x2505)==2;
        finish(a,fall?4:1,fall?1:0);
    }else clear(a);
}
static void enter(Word a,unsigned id,float start,unsigned blend,bool cmd){
    enter_pose(a,id,start,blend,cmd,(struct EntryPose){0});
}
static bool same_entry(Word a,Word pool,Word eq,unsigned area,Word anim){
    return a&&a==owner&&!active&&bank==pool&&verified.equipment==eq&&
           B(a,0x1054)==area&&U(a,0xf18)==anim&&!action_locked(a);
}
static void enter_pose(Word a,unsigned id,float start,unsigned blend,bool cmd,struct EntryPose pose){
    const struct Move *m=move(id);
    if(!m->id||ready_bugs()<m->bugs)return;
    if(!clip_ready(a,m->clip)){missing_clip(a,false);return;}
    Word pool=bank,eq=verified.equipment,anim=U(a,0xf18);
    unsigned area=B(a,0x1054);
    unsigned prev=node;
    step_transition(a,id,cmd);
    bool opening=opening_attack(prev,id,cmd,drawn(a),draw_attack);
    bool automatic=id==2930&&!cmd&&swap_pending&&swap_id(prev);
    bool early=cmd&&prev==4030&&!applied&&(id==4074||id==4075);
    float outgoing=early?F(a,0x500):0.f;
    if(cmd)pad_state.spent=true;
    pace_press.key=0;
    reserve.edge=reserve.fallback=0;chord.key=0;
    if(id!=4059)anchor.target=0;
    bool carry=carries_jump(a,prev,id);
    bool chained=!carry&&group==16&&bound(a);
    bool blue=id==4033&&(prev==4031||prev==4032);
    if(!carry)stop_hit(a);
    slope_return(a);
    update_gait_rate(a,false);
    active=0;
    if(H(a,0x2506)!=16){
        raw_select(a,16,0,0);
        if(!same_entry(a,pool,eq,area,anim))return;
        if(H(a,0x2506)!=16){clear(a);return;}
    }
    unsigned clip=m->clip;
    if(H(a,0x250a))return;
    /* The GU selector itself may replace the mounted table. */
    if(!clip_ready(a,clip)){missing_clip(a,true);return;}
    bool sheathed=motid[clip]>=1000;
    if(drawn(a)==sheathed)call(0x2a2560,a,!sheathed,0,0);
    if(!same_entry(a,pool,eq,area,anim)||H(a,0x2506)!=16||H(a,0x250a))return;
    /* A native group change may have replaced the bank or its row. */
    if(!clip_ready(a,clip)){missing_clip(a,true);return;}
    unsigned cell=slots[clip];
    active_high=0;
#ifdef HH_SYNTHETIC_ACTOR
    if(verified.equipment)
#endif
    if(cell>=256){
        cell=pace_cell(a,motid[clip]);
        if(!cell){missing_clip(a,true);return;}
        active_high=pace_ptr(cell);
    }
    PlayMotion play=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    float first=start+(cmd?m->rate:0.f);
    play(a,0,5000+cell,blend?0x81:0,blend>2?blend-2.f:0.f,first,m->rate);
    if(!same_entry(a,pool,eq,area,anim)||H(a,0x2506)!=16||H(a,0x250a))return;
    group=H(a,0x2506);action=H(a,0x250a);action_area=B(a,0x1054);
    bind_action(a,id,cell);
    held_stow=0;
    draw_attack=opening;
    if(!bound(a)){
        TRACE("[hh] bind failed id=%u actual=%x expected=%x",id,H(a,0x4b4),0x500+active);
        finish(a,1,0);
        return;
    }
    if(pose.turn)face(a,pose.yaw);
    if(pose.field)commit_field(a,id,pose.yaw);
    /* Only a successfully bound Infernal consumes a pending trio. */
    if(early&&!execute_performance(a,prev,outgoing)){
        /* A recipient can leave during the first GU call. Do not
           replay it or skip initialization of an intact new motion. */
        if(a!=owner||bank!=pool||verified.equipment!=eq||B(a,0x1054)!=area||
           action_locked(a)||node!=id||active!=cell||!bound(a))return;
    }
    F(a,0x50c)=F(a,0x14b0)=m->rate;
    if(carry)carry_jump(a,prev,first);
    recital_snapshot=early&&chained?id:0;
    if(chained&&!recital_snapshot)chain_equipment(a);
    next_hit=next_event=0;applied=false;
    pad_begin(a);
    turn_origin=H(a,0xfec);
    if(turn_map[clip])turn_origin-=turns[turn_map[clip]-1];
    curve(a,m,first);
    air_start(a,id);
    spend(m);
    swap_pending=swap_id(id)&&!swap_id(prev);
    book_stage=0;
    if(swap_pending){swap_area=B(a,0x1054);side_glints(a,FX_READY);}
    start_audio(a,motid[clip],start,first,swap_pending);
    start_view(a,motid[clip],start,first);
    start_cost(a,m,first,automatic);
    begin_extension(a,id,cmd,first);
    if(id==4030&&!consume_staff(a))return;
    if(id==4111){shock_time=SHOCKWAVE_DURATION;chest_light(a,FX_LINK);}
    if(m->note&&cmd&&!add_note(a,m->note))return;
    /* 4035 is a zero-length action between the unspecialized aerial
     * draw and MOT105. It adds the first note and enables hit 16. */
    if(blue){
        if(!add_note(a,1))return;
        struct Move fallback=*m;
        fallback.hits[0]=17;
        if(!physical(a,&fallback,first))return;
    }
    TRACE("[hh] enter=%u prev=%u cmd=%u mid=%u cell=%u entry=%u rate100=%u page=%u",id,prev,cmd,
          motid[clip],active,(unsigned)first,(unsigned)(m->rate*100),page);
    before_recital_hit(a,m,first);
    events(a,m,first);
}
static bool run_after(Word a,float f){
    if(reserve.edge||chord.key||air.live||B(a,0x2505)||!drawn(a)||H(a,0x1410)<50)return false;
    const struct RunGate *r=run_gate(node,f);
    if(!r||blocked())return false;
    TRACE("[hh] run src=%u frame100=%d target=%u entry=%u",node,(int)(100*f),r->target,r->entry);
    uint16_t heading=intent(a,false);
    if(r->target==279)enter_pose(a,279,r->entry,r->blend,false,(struct EntryPose){heading,true,false});
    else{
        face(a,heading);
        run_from.actor=a;run_from.gate=r;
        finish(a,2,0);
        run_from.actor=0;run_from.gate=0;
    }
    return true;
}
static void update(Word a){
    const struct Move *m=move(node);
    float dt=delta(a);
    if(!dt)return;
    if(recoil_due(a)){enter(a,449,0,0,false);return;}
    float f=F(a,0x500)+dt*slope_rate(a,m);
    audio_frame(a,f);
    view_frame(f);
    escape_status(a,m,f);
    curve(a,m,f);
    if(swap_pending&&f>=30){
        swap_pending=false;se.committed=true;apply_page(!page);
        book_stage=1;
        chest_light(a,page?FX_SWAP_BLUE:FX_SWAP_RED);
        TRACE("[hh] swap=%u echo=%u swing=%u slap=%u silk=%u/%u",page,echo,double_swing,melodic_slap,silk_x,silk_a);
    }
    if(book_stage&&swap_id(node))book_layers(a,f);
    // Only an accepted collision sets stage 4, never a manual evade.
    if(book_stage==4&&node==2930&&f>=20){
        book_stage=0;
        if(B(a,0x1054)==swap_area)side_glints(a,FX_SHARD);
    }
    if(travelling(node)){field_step(a,m,f,dt);return;}
    if(air_tick(a,dt))return;
    before_recital_hit(a,m,f);
    if(!events(a,m,f))return;
    /* Keep the first contact through the end of the thrust. The
       wire_strike_hit condition also tests the incoming frame. */
    if(node==4058&&anchor.target&&quake_follow(f)){
        TRACE("[hh] quake follow f100=%u target=%x",(unsigned)(f*100),anchor.target);
        enter(a,4059,0,0,false);
        return;
    }
    if(!blocked()&&take_edge(a,m,f,false))return;
    if((dodge_id(node)||node==279)&&try_step(a,node,f))return;
    if(run_after(a,f))return;
    unsigned end=m->end?m->end:lengths[m->clip]-1;
    if(f<end)return;
    unsigned id=m->target;
    if(id==3997){
        int side=stick(a).side;
        if(side==-1)id=4251;
        if(side==1)id=4252;
    }
    if(air.live&&!id)return;
    if(id==782&&H(a,0x1410)>=50&&!blocked()){
        const struct RunGate landing={node,782,0,0,m->entry,m->blend};
        face(a,intent(a,false));
        run_from.actor=a;run_from.gate=&landing;
        finish(a,2,0);
        run_from.actor=0;run_from.gate=0;
        return;
    }
    if(id!=231&&id!=232&&id!=247&&move(id)->id){
        if(motid[m->clip]==463&&move(id)->clip==m->clip){
            /* The closing Angle action keeps MOT463 and its clock. */
            step_transition(a,id,false);
            node=id;
            TRACE("[hh] stair angle=%u f100=%u",id,(unsigned)(f*100));
            return;
        }
        enter(a,id,m->entry+(f-end)/m->rate*move(id)->rate,m->blend,false);
        return;
    }
    finish(a,!B(a,0x2505)&&H(a,0x1410)>=50&&!blocked()?2:1,0);
}
static bool free_ground(Word a){
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    bool gait=!drawn(a)&&(n<=5||n==9||n==11||n==12||n==13||n==15);
    return !active&&!B(a,0x2505)&&((g==1&&!n)||(g==2&&(!n||gait)));
}
static bool stand(Word a){
    if(!free_ground(a)||blocked())return false;
    if(!drawn(a))return field_ground(a);
    /* GU uses 2/0 for both the drawn start and its loop. W12's start
       parent 247 has its own order and NowLeverToTarget commands. */
    unsigned source=H(a,0x2506)!=2?231:starting_gait(a)?247:232;
    return take_edge(a,move(source),0,true);
}
static Word tick(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&!action_locked(a)){
        if(rock_tick(a))return 0;
        if(bound(a)){update(a);return 0;}
        if(owns_pose(a)){missing_clip(a,false);return 0;}
        if(active)clear(a);
    }
    return call(0x2b8178,a,b,c,d);
}
static Word allow(Word a,Word g,Word n,Word p){
    if(a&&a==owner&&action_locked(a))return raw_select(a,g,n,p);
#ifdef HH_TRACE
    if(a&&a==owner&&g==4&&bound(a))
        TRACE("[hh] air request=%u from=%u p=%u actor=%u mode=%u live=%u f100=%d age=%d y=%d floor=%d vy100=%d",
              n,node,p,floor_query.actor==a,B(a,0x2505),air.live,(int)(F(a,0x500)*100),
              (int)air.age,(int)F(a,0x44),(int)F(a,0x10f0),(int)(F(a,0x1014)*100));
#endif
    if(keep_floor(a,g,n,p))return 0;
    if(a&&a==owner&&wall_reserve(a,g,n,p))return 0;
    trace_axis(a);
    if(a&&a==owner){
        bool field_stair=g==1&&(n==4||n==5)&&!drawn(a)&&free_ground(a);
#ifdef HH_TRACE
        if(field_stair)TRACE("[hh] step field=%u p=%u gu=%u/%u busy=%u cell=%u stick=%u",n,p,H(a,0x2506),H(a,0x250a),B(a,5),H(a,0x4b4),H(a,0x1410));
#endif
        if(g==1&&(field_stair||n==137||n==138)&&p==12&&!blocked()){
            unsigned src=bound(a)?node:step_request_source(a);
            TRACE("[hh] step request=%u src=%u gu=%u/%u cell=%u busy=%u stick=%u",n,src,H(a,0x2506),H(a,0x250a),H(a,0x4b4),B(a,5),H(a,0x1410));
            if(try_step(a,src,F(a,0x500)))return 0;
        }
        if(g==4&&ledge_kind(n)&&(bound(a)||free_ground(a)))note_cliff(a,n);
        if(bound(a)&&(g==16||(g==1&&(n==1||n==2||n==3||n==6||n==13||n==14))))return 0;
        if(free_ground(a)&&!blocked()){
            if((g==16||g==32||(g==1&&(n==1||n==2||n==3||n==6)))&&stand(a))return 0;
            if(pace_defers(a,g,n))return 0;
            if(g==16&&drawn(a)&&!pad_state.giveback){
                Word key=pad();
                if(chord.key||(key&&((U(key,0x1d0)|U(key,0x1e0))&(X|A|ZL|R|ZR))))return 0;
            }
        }
    }
    return raw_select(a,g,n,p);
}
static Word evade(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&action_locked(a))return call(0x2cbfcc,a,b,c,d);
    trace_axis(a);
    Word result;
    if(a&&a==owner&&wall_advance(a,b,c,d,&result))return result;
    if(a&&a==owner&&stand(a))return 0;
    bool dive=a&&a==owner&&!active&&H(a,0x2506)==1&&H(a,0x250a)==36&&!B(a,5)&&!drawn(a);
    Word rc=call(0x2cbfcc,a,b,c,d);
    if(dive)adopt_dive(a);
    return rc;
}
static Word walk(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||action_locked(a))return call(0x2e5810,a,b,c,d);
    trace_axis(a);
    if(stand(a))return 0;
    if(pad_state.giveback||a!=owner||action_locked(a))return call(0x2e5810,a,b,c,d);
    if(try_step(a,gait_source(a),F(a,0x500)))return 0;
    if(slope_walk(a))return 0;
    uint16_t heading=H(a,0xfec);
    unsigned before=pace_current(a);
    struct WalkOrigin prior=walk_origin;
    walk_origin=(struct WalkOrigin){a,heading};
    Word result=dispatch_walk(a,b,c,d,base+0x2e5810);
    walk_origin=prior;
    if(a==owner&&!action_locked(a)){
        reverse_run(a,heading);
        pace_after(a,before,heading);
    }
    return result;
}
static Word __attribute__((pcs("aapcs-vfp"))) bind(Word a,Word layer,Word mot,Word flags,float blend,float start,float speed){
    if(a&&a==owner&&!action_locked(a)&&!layer&&!B(a,0x2505)&&!active){
        unsigned g=H(a,0x2506),n=H(a,0x250a),mid=passive_mid(a,g,n,mot);
        if(!mid&&g==2&&pace_owner(a)&&!blocked()){
            float first;
            unsigned selected_mid,mix,turn;
            Word rc;
            /* GU binds MOT4 once in 2/18 after the second half of 1/140.
               The next walking carrier inherits it without another bind. */
            if(n==18&&mot==4&&H(a,0x4b4)==71){
                Word key=pad();
                TRACE("[hh] crest stride prev=%u/%u axis=%u src=%u keys=%x",
                    H(a,0x2508),H(a,0x250c),H(a,0x1410),crest_source(a,1),key?U(key,0x1d0):0);
                if(key&&H(a,0x2508)==1&&H(a,0x250c)==140&&H(a,0x1410)>=50&&
                   crest_source(a,1)&&pace_play(a,(U(key,0x1d0)&R)?2038:2011,start,10,flags,&rc))
                    return rc;
            }
            if(pace_select(a,n,mot,&selected_mid,&first,&mix,&turn)&&
               pace_bind(a,selected_mid,first,mix,flags,&rc,turn))return rc;
        }
        if((mid==5||mid==139)&&!run_from.actor&&H(a,0x1410)>=50&&!blocked()){
            uint16_t dst=intent(a,false);
            int side=gait_side((int16_t)(dst-H(a,0xfec)));
            if(side&&clip_ready(a,clip_for[(mid==139?140u:6u)+(side>0)])){
                mid=(mid==139?140u:6u)+(side>0);
                face(a,dst);
                start=0;
            }
        }
        TRACE("[hh] passive mot=%u carrier=%u/%u use=%u last=%u f100=%d speed100=%d",mot,g,n,mid,
            H(a,0x4b4),(int)(start*100),(int)(speed*100));
        if(mid&&clip_ready(a,clip_for[mid])){
            unsigned clip=clip_for[mid];
            if(mot==5004&&run_from.actor==a&&run_from.gate){
                start=run_from.gate->entry;
                blend=run_from.gate->blend>2?run_from.gate->blend-2.f:0;
            }
            mot=5000+slots[clip];
            if(start>=lengths[clip]-1)start=0;
            if(n&&start==0)start=1;
            if(blend<6)blend=6;
            if(((mid>=138&&mid<=141)||(mid==8&&self_up(a)))&&speed==1.f)speed=1.2f;
        }
    }
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    return native(a,layer,mot,flags,blend,start,speed);
}
