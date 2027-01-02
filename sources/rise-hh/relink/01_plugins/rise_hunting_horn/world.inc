static bool compatible(Word a,Word b){
    if(!a||!b||H(b,6)!=BANK_COUNT)return false;
    Word res=U(a,0x319c),obj=res?U(res,0x64):0;
    if(!obj||U(res,0x54)!=HTS_LEN||U(obj,0)!=0x535448||U(obj,8)!=HTS_COUNT||
       U(obj,20+2*8)!=152+HTS_SHIFT||H(obj,152+HTS_SHIFT)!=255||
       U(obj,20+8*(HTS_COUNT-1))!=HTS_LEN-48)return false;
    for(unsigned i=0;i<ARRAY_SIZE(slots);i++){
        Word clip=U(b,8+4*slots[i]);
        if(!clip||(clip&3u)||U(clip,8)!=lengths[i])return false;
        mounted[i]=clip;
    }
    return repertoire(a);
}
static void forget_contacts(bool keep_stop){
    reset_wall();
    forget_audio(keep_stop);
    view_clear();
    departing.actor=0;
    book_stage=0;
    cord.actor=cord.child=cord.proof=0;
    fx.seed[0]=fx.seed[1]=0;
    /* Retire our detached copies only. GU's second embedded work may
       have been borrowed again by another attack since the copy. */
    for(unsigned i=0;live_waves&&i<WAVES;i++)if((live_waves&~dispatch_slots)&(1u<<i)){
        Word h=(Word)(uintptr_t)waves[i].work;
        if(same_owner(owner,h)&&H(h,0x34)==waves[i].contact.id)B(h,5)=0;
    }
    live_waves=pending_waves=0;swinging=false;recoil.actor=0;
    bead.remaining=bloom.remaining=0;
    mount.actor=back_pose.actor=0;
    cliff.actor=0;
    anchor.target=0;
}
static void reset_actor(void){
    stair.actor=0;stair.path=0;
    verified.equipment=verified.hts=verified.model=0;
    haptic.remaining=0;
    recovery_hold.actor=0;
    pace_press.key=0;
    pace.actor=pace.mid=pace.paid=pace.start_angle=0;pace.dash=0;
    terrain.actor=0;terrain.angle=terrain.side=0;
    dive_guard=0;
    extension.id=0;
    gait_rate_owner=0;
    slope_loan.actor=0;
    recital_snapshot=0;
    reset_field();
    air.live=false;
    node=active=active_high=active_anim=0;draw_attack=false;swap_pending=escape_pending=false;
    shock_time=infernal=0.f;
    erase_notes(&score);score.gauge=0;score.trio=false;
    for(unsigned j=0;j<3;j++){
        bug_left[j]=bug_max[j]=0;recovery_bug[j]=false;
    }
    reset_input();
    forget_contacts(false);
    area_paused=false;
}
static void recover_drawn_idle(Word a){
    if(!a||a!=owner||!needs_drawn_idle(a))return;
    TRACE("[hh] recover idle from=%u/%u",H(a,0x2508),H(a,0x250c));
    bind(a,0,5001,0x81,8.f,0.f,1.f);
    /* A zone crossing during 16/0 can restore GU's back parent before
       we rebind the drawn idle. Correct only the successful F0 bind,
       after the zone becomes live, never the frozen outgoing motion. */
    if(a!=owner||active||area_paused||quest_ended||!drawn(a)||
       H(a,0x2508)!=16||H(a,0x250c)||H(a,0x2506)!=1||H(a,0x250a)||
       !(U(a,0xc)&0x800u)||B(a,0x1054)==0xff||B(a,0x2505)||
       !H(a,0x13d6)||F(a,0x500)!=0.f)return;
    Word model=U(a,0x23a0);
    unsigned clip=clip_for[idle_mid(a)];
    if(!model||U(model,0x30)!=a||U(model,0x13cc)!=2||resting(a)!=clip+1||
       grip[grip_id[gripBase[clip]]].joint!=8)return;
    late_grip(a,8);
}
static void step_world(Word a,float dt){
    bool locked=blocked();
    if(locked)reset_input();
    pace_input_tick(a,dt);
    if(chord.key){
        if(node!=chord.origin||(!active&&!free_ground(a)))chord.key=0;
        else chord.remaining-=dt;
    }
    if(dt<=0)return;
    /* HunterWireNotRecover is local to Horn 653 and 654. Other
       independent timers, reactions and releases still advance. */
    bool hang=field.holding&&(node==653||node==654)&&bound(a);
    bool grounded=!B(a,0x2505)&&!(U(a,0x2514)&0x400u);
    if(!locked&&!hang)for(unsigned j=0;j<3;j++)if(bug_left[j]>0){
        bug_left[j]-=dt*rise_wire_speed(grounded,recovery_bug[j]);
        if(bug_left[j]<=0.f){
            bug_left[j]=0;
            TRACE("[hh] wire return=%u",j);
        }
    }
    if(shock_time>0.f&&(shock_time-=dt)<=0.f){
        shock_time=0.f;
        TRACE("[hh] shock=0");
    }
    if(infernal>0.f&&(infernal-=dt)<=0.f){
        infernal=0.f;
        TRACE("[hh] infernal=0");
    }
    if(!area_paused){
        audio_step(a,dt);
        advance_view(a,dt);
        cocoon_step(a,dt);
        advance_waves(a,dt);
        try_recovery(a,dt);
        recover_drawn_idle(a);
        continue_passive(a,dt);
        wall_watch(a);
        pace_step(a,dt);
        if(!active&&!drawn(a)&&!blocked()&&free_ground(a))field_ground(a);
    }
#ifdef HH_TRACE
    static unsigned timers;
    unsigned now=(F(a,0x29fc)>0)|((F(a,0x2a00)>0)<<1)|((F(a,0x2a04)>0)<<2);
    if(timers!=now){
        forge_log(1,"[hh] buffs=%x self=%u atk=%u def=%u",now,(unsigned)F(a,0x29fc),
                    (unsigned)F(a,0x2a00),(unsigned)F(a,0x2a04));
        timers=now;
    }
#endif
}
static void world_update(void){
    pace.paid=0;
    bool on=choices();
    Word stage=U(base,0x188ca48),roster=U(base,0x1885b58);
    bool hunt=stage&&call(0x3f8634,stage,0,0,0)==1;
    /* The result outlives a temporary loss of the W12 actor, its
       equipment record, HP or animation bank. A cart (512/0 or 1)
       is not a result. Observe the roster before weapon filtering. */
    if(stage&&!hunt)quest_ended=result_pending=false;
    on=stage&&use_quest_style(hunt,on);
    /* +2773cc counts four hunters at +1c..+28. +2772c4 indexes the
       table with stage+30 without checking for a missing local slot. */
    unsigned local=hunt?hunter_index(stage,roster):4;
    Word live=local<4?call(0x2772c4,roster,0,0,0):0;
    bool finishing=!quest_ended&&(result_pending||(live&&result_motion(live)));
    result_pending=false;
    if(finishing)quest_ended=true;
    Word a=live,record=a?U(a,0x13c4):0;
    pending_stop(live);
    /* A temporarily detached record cannot safely go through clear():
       the equipment, sound and other borrowed resources may be gone. */
    if(!record&&lost_equipment(live)){
        if(!active&&gait_rate_owner==live&&same_motion(live,gait_stamp))
            update_gait_rate(live,false);
        if(owns_pose(live)&&action_area!=0xff&&B(live,0x1054)==action_area){
            lower_step(live);
            if(action_area==strike_origin.area)stop_hit(live);
            if(air.live&&B(live,0x2505)==2&&B(live,0x2ed3)==1&&F(live,0x1024)==air.used)
                stop_air(live,false);
            if(dive_guard==live&&F(live,0x2b40)==2.f)end_dive(live);
            restore_move_rate(live);
        }
    }
    if(!record||B(record,1236)!=12||B(record,1241)||U(a,0)!=base+VT||U(a,0x13c8))a=0;
    Word res=a?U(a,0xf18):0,cur=res?U(res,0x64):0;
    bool changed=a&&a==owner&&binding_changed(a);
    if(!record||(a&&a==owner&&(!on||changed)))retire_hang(live);
    if(a&&a==owner&&(!on||changed))clear(a);
    if(!on||(a&&(int16_t)H(a,0x13d6)<=0))a=cur=0;
    if(changed||cur!=bank||a!=owner){
        release_recovery(live);
        pace_leave(live);
        reset_actor();
        owner=0;bank=cur;
        if(compatible(a,cur))owner=a;
        if(owner){
            verified.equipment=record;
            verified.hts=U(owner,0x319c);
            verified.model=U(verified.hts,0x64);
            context.area=B(owner,0x1054);
            apply_page(0);
            forge_log(1,"[hh] ready actor=%x slot=%u tones=%u,%u,%u songs=%u,%u,%u",owner,selected,
              tones[0],tones[1],tones[2],songs[0],songs[1],songs[2]);
            TRACE("[hh] probe node=%x score=%x page=%x wire=%x shock=%x infernal=%x",
                  (Word)&node,(Word)&score,(Word)&page,(Word)bug_left,(Word)&shock_time,(Word)&infernal);
#ifdef HH_TRACE
            TRACE("[hh] placement serial=%x",(Word)&place_serial);
#endif
            TRACE("[hh] locomotion=%x",(Word)&pace);
            TRACE("[hh] ground mix=%x starts=1",(Word)&terrain);
            TRACE("[hh] isolated axis fixture [db] test tilt %x",(Word)&pace_tilt);
        }
    }
    if(art_owner&&(art_owner!=owner||art_record!=record))release_quest_arts(live);
    static unsigned waiting;
    if(owner||!a||!cur)waiting=0;
    else if(waiting<60&&++waiting==60){
        Word r=U(a,0x319c);
        forge_log(2,"[hh] GU fallback w12 slots=%u HTS=%u expected=%u tones=%u,%u,%u",
                  H(cur,6),r?U(r,0x54):0,HTS_LEN,tones[0],tones[1],tones[2]);
    }
    hud_visible=false;
    if(owner){
        /* A live-to-live area change can skip both the 0xff sentinel
           and the GU transition animation between world updates. */
        Word area=B(owner,0x1054);
        bool crossed=!area_paused&&area!=context.area;
        context.area=area;
        context.stage=stage;context.mode=U(stage,0x1c);
        context.roster=roster;context.index=local;
        context.row=U(roster,0x1c+4*context.index);
        context.profile=U(base,0x188c76c);context.slot=selected;
        sync_quest_arts(owner);
        if(active&&!bound(owner)){
            if(owns_pose(owner)&&!finishing&&action_area==B(owner,0x1054))missing_clip(owner,false);
            else clear(owner);
        }
        unsigned g=H(owner,0x2506),n=H(owner,0x250a);
        if(g!=4||n!=cliff.kind)cliff.actor=0;
        if(finishing){
            pace_leave(owner);
            clear(owner);reset_input();forget_contacts(true);
        }
        bool pause=transferring(owner);
        if(pause!=area_paused||crossed){
            if((pause||crossed)&&!quest_ended){pace_leave(owner);clear(owner);reset_input();forget_contacts(true);}
            area_paused=pause;
            TRACE("[hh] transfer=%u area=%u crossed=%u",pause,area,crossed);
        }
        hud_visible=!area_paused&&!quest_ended&&g<512;
        if(se.loop&&(area_paused||quest_ended))close_hold(owner,false);
        if(!quest_ended){
            float dt=delta(owner);
            step_world(owner,dt);
            sync_recovery(owner);
            lights_tick(owner,dt);
#ifdef HH_TRACE
            check_pose_boundary(owner,2);
#endif
        }
    }
    update_horn_hud(owner?delta(owner):0.f);
    pad_state.giveback=pad_state.read=pad_state.spent=false;
}
