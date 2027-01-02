/* The 16/0 carrier skips GU's native roll/step initialization. Keep
   Sunbreak's per-direction trigger frame, including true F0 events, and
   let GU apply the hunter's skill, active status and blast rules once. */
static const struct DbEscape *pending_escape;
static void escape_status(Word a,float frame){
    const struct DbEscape *e=pending_escape;
    if(!e||e->id!=node||!(frame>=e->frame))return;
    pending_escape=0;
    call(0x2a645c,a,e->mode,0,0);
}
static void enter_escape(Word a,bool cmd,float first){
    pending_escape=0;
    if(!cmd)return;
    for(unsigned i=0;i<ARRAY_SIZE(db_escapes);i++){
        if(db_escapes[i].id!=node)continue;
        pending_escape=db_escapes+i;
        escape_status(a,first);
        break;
    }
}
/* GU checks the terrain every tick, separately from the timed reduction.
   Only grounded EscapeType 0 actions (including Swap Evade) inherit
   1/6's water predicate. Step and Air do not pass this check. */
static Word wet_roll(Word a,Word wet,Word c,Word d){
    if(wet==1&&a&&a==owner&&!quest_ended&&!area_paused&&
       (node==5||(node>=236&&node<=238)||node==241||pioneer(node))&&bound(a)&&
       H(a,0x2506)==16&&!H(a,0x250a)&&!B(a,0x2505)&&(U(a,0x1068)&0x800006u))return 1;
    return call(0x2697c8,a,wet,c,d);
}
static void clear(Word a){
    pending_escape=0;
    db_extend.id=0;
    redirection.braced=false;
    redirection.automatic=redirection.confirm=redirection.align=false;
    if(active){
        /* Group 16 also carries attacks that can walk off a high ledge. */
        drop.evade=H(a,0x2506)==4&&(escape_id(node)||pioneer(node));
        if(F(a,0x50c)==rate())F(a,0x50c)=1.f;
        if(F(a,0x14b0)==rate())F(a,0x14b0)=1.f;
        stop_blades(a,true);
        stop_sound(a);release_camera();
    }
    node=active=0;queue.g=0;swap_pending=stow_pending=false;pair.key=0;
    command_turn.live=false;run_link.track=run_link.cell=0;
    leave_ride();
    stop_air(a,false);
    reset_field();
}
static void finish(Word a,unsigned g,unsigned n){
    struct Chord carry=pair;
    bool step=(g==1&&!n)||(g==2&&(!n||n==1||n==2||n==9));
    bool armed=drawn(a);
    bool keep=step&&carry.key&&carry.origin==node&&bound(a)&&!B(a,0x2505)&&!air.live&&!blocked()&&
              (armed?!travelling(node):field_landing(node)||ground_roll(node));
    clear(a);
    select_action(a,g,n,0);
    if(keep&&H(a,0x2506)==g&&H(a,0x250a)==n&&drawn(a)==armed){
        pair=carry;pair.origin=0;pair.first=0;
        TRACE("[db] pending on idle key=%x mod=%x",pair.key,pair.modifier);
    }
    if(g==1&&n<=3&&!B(a,5)&&H(a,0x2506)==1&&H(a,0x250a)==n)
        call(0x2cbfcc,a,0,0,0);
    if(g==2&&!B(a,5)&&H(a,0x2506)==2&&H(a,0x250a)==n){
        unsigned init_yaw=H(a,0xfec);
        call(0x2e5810,a,0,0,0);
        if(in_step(a))after_step(a,init_yaw);
    }
}
static void enter_move(Word a,unsigned id,float entry,unsigned blend,bool cmd,bool automatic){
    const struct Move *m=moves+id;
    if(!m->mid||!clip_for[m->mid]){finish(a,1,0);return;}
    if(ready_bugs()<special[id].cost)return;
    unsigned idx=clip_for[m->mid]-1,physical=bind_slot(slot[idx]);
    if(!physical){finish(a,1,0);return;}
    unsigned prev=node;
    command_turn.live=false;run_link.track=run_link.cell=0;
    if(cmd||automatic)buttons.spent=true;
    ride.launch_wait=false;
    if(id==4269)ride.launch_target=0;
    stride.cell=foot.cell=join_run.mid=0;
    queue.g=0;pair.key=0;stow_pending=false;
    stop_blades(a,prev!=4028||id!=4030);
    if(H(a,0x2506)!=16){
        active=0;
        select_action(a,16,0,0);
        if(H(a,0x2506)!=16){clear(a);return;}
    }
    bool sheathed=travelling(id);
    if(drawn(a)==sheathed)call(0x2a2560,a,!sheathed,0,0);
    if(sheathed&&demon(a))toggle(a,false);
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    float first=entry+(cmd?1.f:0.f);
    native(a,0,5000+physical,blend?0x81:0,blend>2?blend-2.f:0.f,first,m->speed);
    group=H(a,0x2506);action=H(a,0x250a);
    active=physical;node=id;clip=idx;
    if(!bound(a)){
        TRACE("[db] failed node=%u actual=%x expected=%x",node,H(a,0x4b4),0x500+active);
        clear(a);return;
    }
    F(a,0x50c)=F(a,0x14b0)=m->speed;
    db_extend.id=0;
    if(cmd)db_begin_extend(a,id,entry);
    if(escape_id(id)||id==5)db_bleed_action(a,5);
    else if(m->count)db_bleed_action(a,1);
    if(cmd&&(escape_id(id)||id==5))start_roll_sample(a,entry);
    if(has_turn(m->mid)){
        /* Feral turns have an internal transition at frame 15 or 16.
           The second half keeps the start angle of the same motion. */
        if(cmd||!prev||moves[prev].mid!=m->mid||entry<=0.f)
            turn_origin=H(a,0xfec)-rootYaw[rootBase[clip]];
        slash_yaw(a,first);
    }
    /* A loop crosses frame zero even when its first visible sample
       includes a fractional tick left over from the preceding turn. */
    float key_entry=id==4316&&prev==id?0.f:entry;
    sound_start(a,m->mid,key_entry,first);
    fx_start(a,m->mid,key_entry,first,prev);
    camera_start(a,m->mid,key_entry,first);
    if(id==4236||id==4242){rumble(a,13,4);silk_note(a,SND_vault);}
    if((m->mid==188&&moves[prev].mid==182)||(m->mid==189&&moves[prev].mid==183))
        silk_note(a,SND_lift);
    if(m->mid==217&&thrust(prev)&&drill.mark.target)silk_note(a,SND_bore);
    spend(id);
    inv_set=buffed=healed=countered=evaded=false;
    db_perks.dodged=false;
    if(!((prev==4269&&id==4270)||(prev==4264&&id==4265)))honed_hit.work=0;
    if(defense[id].time){
        light_left=defense[id].time;
        light_area=B(a,0x1054);
    }
    special_timers(a,first);
    air_start(a,id);
    drill_start(a,id,prev);
    pin_entry(a,id);
    if(id==4195||id==4197)toggle(a,true);
    if(id==4198||id==4268)toggle(a,false);
    swap_pending=swap_id(id)&&!dash_swap(prev);
    redirection.braced=false;
    redirection.automatic=redirection.confirm=redirection.align=automatic;
    if(swap_pending){
        redirection.area=B(a,0x1054);
        swap_input(a);
    }
    if(m->cost&&arch(a))gauge(a,-(int)m->cost);
    db_fixed_cost(a,m->stamina,automatic);
    if(escape_id(id)||pioneer(id)||id==465||id==5)roll_clock(a,id);
    enter_escape(a,cmd||automatic,first);
    TRACE("[db] play %u -> %u mid=%u slot=%u first=%u carrier=%u/%u flags=%u hp=%u stam=%u page=%u",prev,id,m->mid,
        physical,(unsigned)first,group,action,B(a,0x3370)&3,H(a,0x13d6),(unsigned)F(a,0x13e0),page);
    cuts(a,first);
}
static void transition(Word a,unsigned id,float entry,unsigned blend,bool cmd){
    enter_move(a,id,entry,blend,cmd,false);
}
static void redirect_hit(Word a,Word hit){
    unsigned backstep=dodge(a,2,true),next=!page;
#ifdef DB_TRACE
    unsigned incoming=node,frame=(unsigned)(F(a,0x500)*100.f+.5f);
    float prior[4]={bug_left[0],bug_left[1],bug_left[2],bug_left[3]};
#endif
    /* Bind the actual backward Swap Evade at F0 first. An unavailable
       motion must leave the native packet and both gauges untouched. */
    enter_move(a,backstep,0,10,false,true);
    if(node!=backstep||!bound(a)||!redirection.automatic)return;
    B(a,0x31e0)=0;
    apply_page(next);
    db_berserk_step(a,0.f);db_scroll_step(a,0.f);
    ++redirection.serial;
    unsigned slot=refund_redirection_bug(bug_left,bug_max,db_wire_count());
    if(slot<db_wire_count()){
        fx.out.inbound[slot]=0;
        if(bug_left[slot]==0.f)fx_at(a,FX_RETURN,0,.39f);
        TRACE("[db] redirection refund slot=%u before100=%u max100=%u left100=%u",slot,
            (unsigned)(prior[slot]*100+.5f),(unsigned)(bug_max[slot]*100+.5f),(unsigned)(bug_left[slot]*100+.5f));
    }
    fx_at(a,FX_AIKI,0,.78f);
    audible(a,SND_aiki);
    audible(a,SND_bug16+voice_choice(SND_bug16_count));
    rumble(a,14,1);
    TRACE("[db] redirection serial=%u from=%u f100=%u source=%x req=%u to=%u page=%u inv100=%u hp=%u",
        redirection.serial,incoming,frame,U(hit,0xc),H(hit,0x34),backstep,page,
        (unsigned)(F(a,0x2b40)*100.f+.5f),H(a,0x13d6));
    (void)hit;
}
static void play(Word a,unsigned id,float entry,unsigned blend){
    transition(a,id,entry,blend,true);
}
static void update(Word a){
    float dt=delta(a);
    if(!dt)return;
    const struct Move *m=moves+node;
    float f=F(a,0x500)+dt*m->speed;
    if(redirection.confirm&&f>=1.f){
        redirection.confirm=false;
        if(!blocked())audible(a,SND_confirm);
    }
    escape_status(a,f);
    turn_command(a,dt);
    slash_yaw(a,f);
    bool field_move=travelling(node);
    if(!field_move)sound_tick(a,f);
    fx_range(a,f);
    camera_keys(f);
    if(swap_pending&&f>=30.f){
        swap_pending=false;apply_page(!page);db_berserk_step(a,0.f);db_scroll_step(a,0.f);audible(a,SND_swap);
        fx_at(a,FX_GLINT,0,.85f);
        TRACE("[db] changed page=%u feral=%u flight=%u slide=%u x=%u a=%u",page,feral,flight,slide,silk_x,silk_a);
    }
    if(field_move){field_step(a,f,dt);return;}
    flight_steer(a,f,dt);
    /* On F18 the landing branch owns the hit. Registering both 71 and
       113 in one step would spend a second GU hit ID before collision. */
    if(node!=4028||f>JUMP_LAND_LIMIT||!landing_due(a,air.age+dt))cuts(a,f);
    if(special_step(a,f,dt))return;
    if(read_command(a,node,f))return;
    follow_run_lever(a,dt);
    if(continue_run(a,f))return;
    unsigned stop=m->cut?m->cut:length[clip]-1;
    if(f<stop)return;
    if(air.live&&m->exit==4221){
        transition(a,4223,0,10,false);return;
    }
    if(m->exit==4136||m->exit==806){
        resume_walk(a,moves[m->exit].mid,m->entry,m->blend);
        return;
    }
    if(m->exit==4225&&!air.live&&H(a,0x13d6)){
        if(H(a,0x1410)>=50&&!blocked())resume_walk(a,4,0,0);
        else transition(a,1889,0,10,false);
        return;
    }
    if(!air.live&&drawn(a)&&walk_exit(m->exit)&&H(a,0x1410)>=50&&!blocked()){
        resume_walk(a,m->exit==4199?4:0,0,m->blend);
        return;
    }
    if(m->exit&&m->exit<ARRAY_SIZE(moves)&&moves[m->exit].mid){
        transition(a,m->exit,m->entry+(f-stop)/m->speed*moves[m->exit].speed,m->blend,false);
        return;
    }
    if(air.live)return;
    if(demon(a)&&!db_has_stamina(a)){play(a,4198,0,10);return;}
    bool beast_idle=m->exit==4275&&feral&&demon(a);
    finish(a,1,0);
    if(beast_idle&&H(a,0x2506)==1&&!H(a,0x250a)&&drawn(a)&&demon(a))idle_pose(a,170,6);
}
static bool stand_input(Word a,Word held,Word pressed){
    Word pending=pair.key;
    if(chord_wait(a,&held,&pressed,false))return true;
    unsigned cmd=command(held,pressed);
    if(!drawn(a)){
        if(begin_field(a,held,pressed))return true;
        if(cmd==24&&H(a,0x1410)>=50&&!sprint_held(a))return start_roll(a,intent(a,false));
        if(cmd==2){
            if(H(a,0x1410)>=50){face(a,intent(a,false));play(a,4027,0,10);}
            else finish(a,1,1);
            return true;
        }
        return false;
    }
    if(demon(a)&&!db_has_stamina(a)){play(a,4198,0,10);return true;}
    if(!cmd)return false;
    if(cmd==8&&demon(a)){play(a,4198,0,10);return true;}
    if(cmd==23&&H(a,0x2506)==2){
        if(demon(a))toggle(a,false);
        finish(a,1,3);return true;
    }
    return use_command(a,ground_table(a),0.f,held,pressed,pending&&pending==pressed);
}
static bool stand(Word a){
    Word held,pressed;
    return ground_free(a)&&snapshot(&held,&pressed)&&!buttons.spent&&stand_input(a,held,pressed);
}
static void resume_after_hit(Word a,unsigned from,Word carry){
    Word held,edge;
    if(!ground_free(a)||!foot_bound(a)||B(a,0x31e0)||buttons.spent||
       !snapshot(&held,&edge))return;
    /* ZL owns its own wirefall / skill edges. For ordinary commands,
       merge the fresh exit sample with still-live keys. An older held
       attack cannot complete a new XA after its own edge has expired. */
    if(held&ZL){if(edge)stand(a);return;}
    Word keys=(carry|edge)&held&HIT_KEYS;
    TRACE("[db] free after hit src=%u edge=%x stick=%u carry=%x fresh=%x",from,keys,H(a,0x1410),carry,edge);
    if(keys&&stand_input(a,(held&~(X|A))|(keys&(X|A)),keys)){
        buttons.spent=true;
        return;
    }
    if(!keys&&!(held&(Y|A))&&H(a,0x1410)>=50)on_foot(a,0,0,10);
}
static Word tick(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&!quest_ended&&!area_paused){
        if(bound(a)){update(a);return 0;}
        if(active)clear(a);
        if(!B(a,0x2505)&&!B(a,5)&&!blocked()){
            unsigned n=H(a,0x250a);
            TRACE("[db] native weapon action=%u drawn=%u",n,drawn(a));
            if(n==8&&!drawn(a)){play(a,4027,0,10);return 0;}
            if(n==68){play(a,feral?4197:4195,0,10);return 0;}
            if(n==15&&demon(a)){play(a,4198,0,10);return 0;}
        }
    }
    return call(0x2b8178,a,b,c,d);
}
static void test_scale(Word a);
static Word allow(Word a,Word g,Word n,Word p){
    if((quest_ended||area_paused)&&a==owner)return select_action(a,g,n,p);
    if(keep_floor(a,g,n,p))return 0;
    if(g==16&&n&&a&&a==owner&&!active&&H(a,0x2506)==4&&B(a,0x2505)==2&&!blocked()){
        Word key=pad();
        if(key&&(U(key,0x1d0)&ZL)&&!(U(key,0x1d0)&0x100))return 0;
    }
    if(a&&a==owner&&bound(a)&&(g==16||(g==1&&(n==1||n==2||n==3||n==6||n==13||n==14))))return 0;
    if(a&&a==owner&&!active&&!B(a,0x2505)&&!blocked()){
        test_scale(a);
        unsigned old=H(a,0x2506),last=H(a,0x250a);
        bool free=(old==1&&!last)||(old==2&&(!last||!drawn(a)));
        if(old==1&&!last&&g==2&&n<=2&&H(a,0x1410)<50&&foot_bound(a))return 0;
        if(free&&!drawn(a)&&(g==16||g==32||(g==1&&n==1))){
            Word key=pad();
            if(key&&(U(key,0x1d0)&ZL)&&!(U(key,0x1d0)&0x100)&&
                ((U(key,0x1d0)|U(key,0x1e0))&(X|A|ZR)))return 0;
        }
        Word pkey=pad();
        bool roll_edge=pkey&&!(U(pkey,0x1d0)&0x100)&&((U(pkey,0x1d0)|U(pkey,0x1e0))&ROLL);
        if(free&&!drawn(a)&&g==1&&n==6&&roll_edge&&H(a,0x1410)>=50&&
           start_roll(a,intent(a,false)))return 0;
        if(free&&drawn(a)&&g==1&&(n==6||(roll_edge&&n>=64&&n<=67))){
            unsigned id=dodge(a,0,false);
            if(db_can_spend(a,moves[id].stamina*.2f)){
                face(a,intent(a,false));
                play(a,id,0,10);
            }
            TRACE("[db] native evade request=%u chosen=%u",n,node);
            return 0;
        }
        if(free&&g==16&&n==8&&!drawn(a)){play(a,4027,0,10);return 0;}
        if(free&&g==16&&drawn(a)){
            if(stand(a))return 0;
            Word key=pad();
            if(key&&((U(key,0x1d0)|U(key,0x1e0))&(X|A|ZL|R|ZR)))return 0;
        }
        if(g==1&&(n==2||n==3)&&demon(a))toggle(a,false);
    }
    return select_action(a,g,n,p);
}
static Word __attribute__((pcs("aapcs-vfp"))) bind(Word a,Word layer,Word mot,Word flags,float blend,float start,float speed){
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    if(a&&a==owner&&!quest_ended&&!area_paused&&!layer&&!B(a,0x2505)&&!active){
        unsigned g=H(a,0x2506),n=H(a,0x250a),mid=0;
        /* GU polls for bank 0 idle every tick. Once the matching source
           idle owns this carrier, let its loop and blend advance. */
        if(g==1&&!n&&!drawn(a)&&(mot==1||mot==63||mot==65)&&foot.state==334&&foot_bound(a))return 1;
        TRACE("[db] GU bind=%u group=%u/%u flags=%u",mot,g,n,B(a,0x3370)&3);
        if(g==1||g==2){
            if((mot==5001||mot==5017||mot==5016)&&drawn(a)&&n<=2)mid=rest_mid(a);
            if(g==1&&!n&&!drawn(a)&&(mot==1||mot==63||mot==65)&&backs_ready(a))mid=2001;
            if(g==1&&n==1&&mot==5002)mid=2;
            if(g==1&&n==2&&mot==5003)mid=H(a,0x1410)>=50?9:3;
            if(g==1&&n==3&&mot==5009)mid=9;
            /* A climb requests the continuing stride on 2/30. Once the
               GU clip is replaced, 2/0 requests it again one tick later.
               Keep the same foot and blend through that second request. */
            if(g==2&&!n&&drawn(a)&&mot==5004&&H(a,0x2508)==2&&H(a,0x250c)==30&&
               in_step(a)&&stride.mid==(demon(a)?118:4)&&F(a,0x500)<=6.f&&
               H(a,0x1410)>=50&&!join_run.mid&&!blocked())return 1;
            if(g==2&&!n&&drawn(a)&&(mot==5004||mot==5018))mid=join_run.mid?join_run.mid:step_start(a);
            if(g==2&&n==30&&drawn(a)&&mot==5004&&H(a,0x2508)==1&&H(a,0x250c)==137&&
               H(a,0x1410)>=50&&!blocked())mid=demon(a)?118:4;
            if(g==2&&field_idle(a))mid=join_run.mid&&join_run.carrier==n?join_run.mid:field_gait(a,n,mot);
        }
        if(mid){
            unsigned cell=gait_slot(a,mid);
            if(!cell)return native(a,layer,mot,flags,blend,start,speed);
            mot=5000+cell;flags|=0x81;
            if(g==2&&mid!=1&&mid!=117&&mid!=170){
                blend=6;
                if(mid==join_run.mid&&join_run.carrier==n){
                    start=join_run.entry;blend=join_run.blend;join_run.mid=0;
                }else if(steady_gait(mid)&&in_step(a)&&steady_gait(stride.mid)){
                    /* The first 2/2 sprint can become 2/13 one step later.
                       GU requests the start of a new loop then, even for
                       a running entry that already planted the other foot. */
                    start=gait_phase(stride.mid,mid,F(a,0x500)+delta(a)*F(a,0x50c));
                }else if(field_start(mid))start=5;
                else if(drawn_start(mid))start=step_entry(mid);
                else if(field_stop(mid))start=10;
                else if(start>=length[clip_for[mid]-1]-1)start=0;
                speed=gait_speed(mid);
                mark_step(a,mid,cell,start);
                TRACE("[db] bind step=%u cell=%u",mid,cell);
            }else {
                set_footing(a,mid,cell);
                foot.sound_entry=start;
            }
            if(!n&&blend<8)blend=8;
            if(n&&start==0)start=1;
        }
    }
    return native(a,layer,mot,flags,blend,start,speed);
}
#ifdef DB_TRACE
/* Isolated analog fixture. MHGU_CONTROL only emits full-scale axes. */
static volatile unsigned test_tilt;
static void test_scale(Word a){
    if(a&&a==owner&&test_tilt&&test_tilt<128&&H(a,0x1410)>test_tilt)
        H(a,0x1410)=test_tilt;
}
#else
static void test_scale(Word a){(void)a;}
#endif
static Word evade(Word a,Word b,Word c,Word d){
    test_scale(a);
    if(a&&a==owner&&!quest_ended&&(H(a,0x250a)?equipment_exit(a):stand(a)))return 0;
    /* GU also has a direct 1/0 -> 2 entry. Keep a sub-threshold
       stick from repeatedly starting and braking while stationary.
       Buttons and other native handlers retain priority. */
    if(a&&a==owner&&!H(a,0x250a)&&H(a,0x2506)==1&&foot_bound(a)&&
       H(a,0x1410)>0&&H(a,0x1410)<50&&!blocked()){
        Word held,edge;
        if(snapshot(&held,&edge)&&!((held|edge)&65535u))return 0;
    }
    return call(0x2cbfcc,a,b,c,d);
}
static Word walk(Word a,Word b,Word c,Word d){
    test_scale(a);
    if(!a||a!=owner||B(a,0x2505)||blocked())return call(0x2e5810,a,b,c,d);
    if(stand(a))return 0;
    unsigned yaw=H(a,0xfec);
    if(before_step(a,H(a,0x1410)))return 0;
    unsigned carrier=H(a,0x250a);
    bool dash=stride.mid==2041&&stride.first==0.f&&(carrier==2||carrier==13)&&
              in_step(a)&&can_step(a);
    float wx=F(a,0x40),wz=F(a,0x48);
    Word result=call(0x2e5810,a,b,c,d);
    after_step(a,yaw);
    if(stride.mid==2041){
        stride.advance_x=stride.advance_z=0;
        if(dash&&H(a,0x250a)==carrier&&in_step(a)){
            float x=F(a,0x40)-wx,z=F(a,0x48)-wz,dt=delta(a);
            if(x*x+z*z<=9.f*dt*dt){
                stride.advance_x=x;stride.advance_z=z;
            }
        }
    }
    return result;
}
#include "drop.inc"
static void abandon_input(void){
    queue.g=0;pair.key=0;stow_pending=false;
    command_turn.live=false;run_link.track=run_link.cell=0;
    field.requests=0;foot.roll=false;reaction.keys.edge=0;
    native_end.n=0;
    recovery.remaining=0.f;
    buttons.spent=true;
}
/* A loading transition can leave the previous area's actor alive for
   several ticks. Discard its contacts, camera and late inputs together.
   Book, gauges, buff and wire regeneration belong to the same quest. */
static void leave_area(Word a){
    db_perks_reset();db_offense_reset();
    if(quest_ended){db_berserk_reset();db_scroll_reset();db_vital_reset();db_mantle_reset();db_life_reset();}
    abandon_input();
    clear(a);
    forget_wires();reset_evades();reset_focus();
    sound.pluck_gap=sound.snap_gap=0;
    stop_sound(a);
    lens.mid=0;lens.enabled=false;lens.pulse.span=0;
    for(unsigned i=0;i<3;i++)ramp(lens.lanes+i,0,0,0,0,0,0);
    motor.sent=motor.priority=0;motor.hold=0;
    drop.src=reaction.src=stride.cell=foot.cell=join_run.mid=0;
}
static void world_update(void){
    run_link.cell=0;
    bool local=choices();
    Word stage=U(base,0x188ca48),m=U(base,0x1885b58);
    bool in_quest=stage&&call(0x3f8634,stage,0,0,0)==1;
    Word a=m&&in_quest?call(0x2772c4,m,0,0,0):0;
    Word live=a,equip=a?U(a,0x13c4):0;
    Word record=equip;
    if(!record&&m&&loaded&&selected<3&&(!in_quest||quest_slot>=3))
        record=call(0x275a30,m,0,0,0);
    bool options_ok=use_quest_style(in_quest,local,record);
    db_gear.actor=db_gear.raw&&in_quest&&selected==quest_slot&&equip&&B(equip,1236)==11&&
                  !U(live,0x13c8)&&U(live,0)==base+VT?live:0;
    if(!equip||B(equip,1236)!=11||B(equip,1241)||U(a,0)!=base+VT||U(a,0x13c8))a=0;
    Word res=a?U(a,0xf18):0,cur=res?U(res,0x64):0;
    if(a&&a==owner&&(!options_ok||!H(a,0x13d6)||cur!=bank))clear(a);
    if(!options_ok||(a&&!H(a,0x13d6)))a=cur=0;
    if(cur!=bank||a!=owner){
        db_perks_reset();db_offense_reset();db_berserk_reset();db_scroll_reset();db_vital_reset();db_mantle_reset();db_life_reset();
        /* A scene may free the previous actor before the next update. */
        if(live!=owner)owner=0;
        else if(owner)stop_sound(owner);
        reset_silk(true);
        fx_reset();
        quest_ended=area_paused=false;air.live=false;reset_field();recovery.remaining=0.f;reaction.src=drop.src=native_end.n=0;
        forget_wires();leave_ride();reset_evades();spin_edge=50;
        sound.sharpening=sound.hanging=sound.hang_window=sound.missing=false;
        sound.window=0;sound.wind=0;
        sound.mid=sound.archive=sound.requests=sound.x_requests=0;sound.swap=false;
        sound.count=0;sound.bore=sound.polish=sound.spiral=sound.part=false;
        sound.pluck_gap=sound.snap_gap=0;
        sound.area=a?B(a,0x1054):0;sound.mode=a&&demon(a);
        lens.mid=0;lens.enabled=false;lens.pulse.span=0;published.logged=false;
        reset_focus();
        motor.sent=motor.priority=0;motor.hold=0;
        for(unsigned i=0;i<3;i++)ramp(lens.lanes+i,0,0,0,0,0,0);
        bank=cur;owner=compatible(a,cur)?a:0;
        for(unsigned j=0;j<2;j++){
            mount[j].actor=back[j].actor=0;contacts[j].live=false;
        }
        contacts[2].live=false;
        for(unsigned j=0;j<3;j++){
            proxy[j]=owner?U(bank,8+4*(6+j)):0;
            bug_left[j]=bug_max[j]=0;recovery_bug[j]=false;
        }
        active=node=next_strike=stride.cell=join_run.mid=foot.cell=0;queue.g=0;pair.key=0;
        pending_escape=0;
        redirection.serial=0;redirection.braced=false;
        redirection.automatic=redirection.confirm=redirection.align=false;
        command_turn.live=false;run_link.track=run_link.cell=0;
        connected=swap_pending=stow_pending=false;burst_left=gain_remainder=drain_clock=light_left=0.f;
        if(owner){
            apply_page(0);
            TRACE("[db] probe %x %x %x %x",(Word)&node,(Word)bug_left,(Word)&page,(Word)&burst_left);
            TRACE("[db] test tilt %x",(Word)&test_tilt);
            db_log(1,"[db] ready %x slot=%u page=%u split=%u",owner,selected,page,split_keys);
        }
    }
    fx_present(owner);
    if(art_owner&&(art_owner!=owner||art_record!=equip))release_quest_arts(live);
    if(in_quest)db_report_owner(equip,local,options_ok);
    /* The actor may arrive a few frames before its resources. Keep
       retrying without hiding the GU arts, and report a persistent
       mismatch once. The two sizes help distinguish a missing merge
       from a conflict with another weapon bank. */
    static unsigned waiting;
    if(owner||!a||!cur)waiting=0;
    else if(waiting<60&&++waiting==60){
        Word shapes=U(a,0x319c);
        db_log(1,"[db] GU fallback: w11 resource mismatch, slots=%u expected=%u HTS=%u expected=%u. Check RiseDualBlades and ARC merge.",
                  H(cur,6),BANK_COUNT,shapes?U(shapes,0x54):0,HTS_LEN);
    }
    hud_visible=false;
    if(owner){
        sync_quest_arts(owner);
        if(active&&!bound(owner))clear(owner);
        unsigned g=H(owner,0x2506),n=H(owner,0x250a);
        if(g!=2||n!=join_run.carrier)join_run.mid=0;
        if(foot.cell&&!foot_bound(owner))foot.cell=0;
        /* GU returns to 1/0 between the end pose and the reward screen.
           Retain the owner for art bookkeeping. Do not reopen moves or
           replay buffered input when the pose finishes. */
        if(!quest_ended&&g==512&&(n==2||n==5)){
            quest_ended=true;
            leave_area(owner);
        }
        /* The actor's area stays unchanged through the loading map. The
           manager's next area can be zero even in normal play before the
           first transfer. Require both a pending area and an inactive
           hunter. The character's area number alone is insufficient. */
        bool changing_area=stage&&B(stage,0x4a)!=0xff&&!(U(owner,0xc)&0x800u);
        bool pause=changing_area||B(owner,0x1054)==0xff||(g==1&&(n==112||n==113));
        if(pause!=area_paused){
            TRACE("[db] transfer=%u area=%u carrier=%u/%u page=%u",pause,B(owner,0x1054),g,n,page);
            if(pause&&!quest_ended){db_mantle_reset();leave_area(owner);}
            area_paused=pause;
        }
        hud_visible=!area_paused&&!quest_ended&&g<512;
        if(!quest_ended){
            float dt=delta(owner);
            if(blocked())abandon_input();
            if(pair.key){
                /* A free X/A chord may follow idle into a valid gait, but
                   must not survive a forced sheathe or another GU action. */
                if(blocked()||H(owner,0x2506)==64||B(owner,0x2505)||
                   (!active&&!ground_free(owner)))pair.key=0;
                else pair.remaining-=dt;
            }
            db_berserk_step(owner,dt);
            db_scroll_step(owner,dt);
            db_mantle_step(owner,dt);
            db_life_step(owner,dt,g==2&&n==2);
            db_vital_step(owner,dt);
            db_perks_step(owner,dt);
            db_offense_step(owner,dt);
            resource_step(owner,dt);
            if(!area_paused&&(int16_t)H(owner,0x13d6)>0){
                pin_step(owner,dt);late_idle(owner);
                drop_update(owner,dt);react_update(owner);field_update(owner);
                feedback_tick(owner,dt);sound_update(owner);draw_sound(owner);
            }
        }else {forget_wires();stop_sound(owner);lens.enabled=false;}
    }
    silk_step(owner,owner?delta(owner):0.f);
    fx_step(owner,owner?delta(owner):0.f);
#ifdef DB_TRACE
    if(owner)trace_grips(owner);
#endif
    update_hammer_hud(owner?delta(owner):0.f);
    buttons.read=buttons.spent=buttons.hit_sampled=false;
}
