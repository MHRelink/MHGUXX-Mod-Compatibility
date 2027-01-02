static unsigned escape_at;
static uint16_t roll_start;
static float roll_cursor;
static int gait_angle(unsigned idx,float f);
static void begin_roll(Word a,unsigned id,bool command,float entry);
/* The stamina bit belongs to the GU action, not its resource row.
   Revoke our own hold even when that row disappeared during playback.
   Native action changes and preexisting holds remain GU's responsibility. */
static Word w13_held;
static void allow_stamina(Word a){
    if(a&&a==w13_held&&carrier(a)&&U(a,0)==base+VT&&!U(a,0x13c8)&&(B(a,0x2749)&2))
        call(0x2a25f0,a,1,0,0);
    w13_held=0;
}
static void bind_stamina(Word a,unsigned id){
    if((situation(id)&8u)&&!(B(a,0x2749)&2)){
        call(0x2a25a8,a,1,0,0);
        if(B(a,0x2749)&2)w13_held=a;
    }
}
static bool free_ground(Word a){
    if(B(a,0x2505)||air.live)return false;
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    if(g==1)return !n;
    return g==2&&(!n||(!drawn(a)&&(n<=5||n==9||n==11||n==12||n==13||n==15)));
}
/* A carrier may survive a direct area transition or a forced draw/sheath
   for one more callback. Late cleansing belongs only to its original roll. */
static bool grounded_roll(Word a){
    return roll_id(node)&&defense_area==B(a,0x1054)&&defense_area!=255&&
           !B(a,0x2505)&&drawn(a)!=field_id(node);
}
static void begin_clock(Word a,unsigned id){
    float grant=move(id)->inv,prior=F(a,0x2b40);
    if(id==5||id==466||(id>=233&&id<=238)||id==4113){
        call(0x2a6844,a,0,0,0);
        float native=F(a,0x2b40);
        if(native>=12.f)grant+=native-12.f;
        else if(native>0&&native<grant)grant=native;
    }
    if(grant>0)F(a,0x2b40)=prior>grant?prior:grant;
    escape_at=0;
    if(roll_id(id)||id==4113||id==466){
        escape_at=(id==5||id==235)?22:id==238?26:id==233||id==234?16:0;
        if(!escape_at)call(0x2a645c,a,(id==4113||id==466)?3:0,0,0);
    }
}
static Word wet_roll(Word a,Word wet,Word c,Word d){
    if(a&&a==owner&&wet==1&&!ig_locked(a)&&bound(a)&&grounded_roll(a)&&
       (U(a,0x1068)&0x800006u))return 1;
    return call(0x2697c8,a,wet,c,d);
}
static void clear(Word a){
    sight.link.insect=0;
    stair_end(a);
    kin_finish(a);
    allow_stamina(a);
    dive_stop(a);
    ig_sound_end(a);
    ig_pad_active=0;
    igv_release();
    release_view();
    if(active){
        release_speed(a);
        end_hits(a,0);
        TRACE("[ig] clear n=%u state=%u/%u f=%u hp=%u",node,H(a,0x2506),H(a,0x250a),
              (unsigned)F(a,0x500),H(a,0x13d6));
    }
    untune(a);forget_throw();
    windup.actor=0;
    stop_glide();
    draw_owner=0;
    active=node=escape_at=0;swap_pending=false;
    stop_air(a,false);reset_jump();reset_field();abandon_input();
}
static void finish(Word a,unsigned g,unsigned n){
    /* A deliberate W13 -> stock fall is not the start of another cliff.
       GU 4/1 can be polled again before the next world update. */
    if(g==4&&n==1&&air.live&&B(a,0x2505)==2)air.released=true;
    clear(a);
    select_action(a,g,n,0);
    if(!B(a,5)&&H(a,0x2506)==g&&H(a,0x250a)==n){
        if(g==1&&n<=3)call(0x2cbfcc,a,0,0,0);
        if(g==2)call(0x2e5810,a,0,0,0);
    }
}
static bool play(Word a,unsigned id,unsigned entry,unsigned blend,bool command){
    if(!a||a!=owner||!bank||!can_enter(a,id))return false;
    bool insect=insect_command(id);
    bool manual=id==4146&&drawn(a);
    struct KinLink link;
    if(insect){
        Word k=local_kinsect(a);
        if(!k)return false;
        link=kin_link(a,k);
    }
    const struct Move *m=move(id);
    bool mark=id==4166||id==4165;
    uint16_t old_yaw=H(a,0xfec),old_goal=H(a,0x14a0),old_pitch=mark_pitch;
    unsigned mid=mark?mark_motion(a,id):m->mid;
    unsigned idx=clip_id(mid)-1;
    unsigned physical=clip_row(idx)?bind_slot(slot[idx]):0;
    if(!physical){
        if(!active&&free_ground(a))buttons.giveback=true;
        if(mark){H(a,0xfec)=old_yaw;H(a,0x14a0)=old_goal;mark_pitch=old_pitch;}
        return false;
    }
    unsigned prev=node;
    if(prev!=779||id!=780)stair_end(a);
    /* Check the sheathed state before selecting the new GU carrier.
       4050 has no contact. Its only completion edge leads to 4047. */
    bool opens_draw=(!drawn(a)&&(id==4050||id==4148||id==4052||id==4055))||
                    (draw_owner==a&&prev==4050&&id==4047);
    if(awake.thrown&&id!=4216)untune(a);
    if(entry>=length[idx]-1)entry=0;
    float speed=playback(id);
    float first=entry+(command?speed:0.f);
    allow_stamina(a);
    end_hits(a,id);
    abandon_input();
    if(H(a,0x2506)!=16){
        active=0;
        select_action(a,16,0,0);
        if(H(a,0x2506)!=16){clear(a);return false;}
    }
    bool sheathed=field_id(id);
    if(drawn(a)==sheathed)call(0x2a2560,a,!sheathed,0,0);
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+physical,blend?0x81:0,blend>2?blend-2.f:0.f,first,speed);
    group=H(a,0x2506);action=H(a,0x250a);
    active=physical;node=id;clip=idx;
    if(id==303||rim_backup(id)||rim_join(id)||rim_side(id)){
        roll_start=H(a,0xfec);roll_cursor=entry;
    }
    if(!bound(a)){
        TRACE("[ig] bind failed n=%u want=%x got=%x",node,0x500+active,H(a,0x4b4));
        finish(a,1,0);return false;
    }
    if(insect){
        if(!same_kin_link(a,&link)){finish(a,1,0);return false;}
        windup=link;
    }
    // The landing attacks keep the old count only while a late impact
    // can still bounce. A new ground command starts an independent chain.
    if((prev==4085||prev==4099||prev==4102)&&id!=4134&&id!=4105)reset_jump();
    if(id==4155||(id>=4069&&id<=4072)||(id>=4119&&id<=4122))reset_jump();
    F(a,0x50c)=F(a,0x14b0)=speed;
    draw_owner=opens_draw?a:0;
    elapsed=0;previous=entry;
    contact_sent[0]=contact_sent[1]=0;
    begin_view(a,mid,first);
    defense_area=B(a,0x1054);
    swap_pending=swap_id(id)&&entry<30;
    ig_sound_start(a,mid,entry,first,swap_pending);
    wrist_play(mid,automatic);
    ig_pad_start(a,entry,first,carry(prev,id));
    if(!automatic)fixed_cost(a,m->cost);
    int w=silk(id);
    if(w>=0)pay_wire(wire_cost[w].frames,false);
    bind_stamina(a,id);
    begin_clock(a,id);
    begin_roll(a,id,command,entry);
    field_started(prev,id);
    air_start(a,id,prev);
    if(id==4134&&aerial_count==1&&return_path.valid){
        Word p=pad();
        return_up=p&&!blocked()&&!((U(p,0x1d0)|U(p,0x1e0))&(A|X|Y|ROLL|ZL|ZR|R|0x100));
    }
    kin_transition(a,prev,id,first);
    start_kinsect(a,id,manual,buttons.hold>6.f);
    igv_start(a,mid,entry,first);
    if(id==4165&&prev==4166)shoot_mark(a);
    TRACE("[ig] play %u -> %u mid=%u slot=%u first=%u carrier=%u/%u lights=%u hp=%u stam=%u page=%u stage=%u",
        prev,id,mid,physical,(unsigned)first,group,action,extracts(a),H(a,0x13d6),(unsigned)F(a,0x13e0),page,dances);
    hits(a,first,true);
    return true;
}
static void idle(Word a){
    bool moving=H(a,0x1410)>=50&&!blocked();
    finish(a,moving?2:1,0);
}
static void missed_transition(Word a){
    if(air.live&&B(a,0x2505)==2){
        finish(a,4,1);
    }else idle(a);
}
/* A missing/truncated row on our still-bound airborne 16/0 may no
   longer be passed to GU's ground attack handler. A substituted motion
   pointer or a new actor/action is a transfer, not a missing row. */
static bool release_lost_flight(Word a){
    if(!air.live||!carrier(a)||group!=16||action||B(a,0x2505)!=2||
       clip>=CLIP_COUNT||defense_area!=B(a,0x1054)||ig_locked(a))return false;
    Word current=U(bank,8+4*slot[clip]),live=U(bank,8+4*active);
    if((current&&current!=mounted[clip])||(live&&live!=mounted[clip]))return false;
    if(current&&live&&U(current,8)==length[clip])return false;
    finish(a,4,1);
    return true;
}
#include "w13_wall.inc"
/* The W13 landing goes back into the middle of MOT4. The handoff is
   synchronous. No other walk or later action may consume this offset. */
static struct DrawnResume {Word actor,pool;unsigned area,cell,entry,blend,mid;} drawn_resume;
static unsigned drawn_start_id(Word a){
    int angle=(int16_t)(intent(a,false)-H(a,0xfec));
    return angle>8192?6:angle< -8192?7:5;
}
static void walk_from(Word a,unsigned mid,unsigned entry,unsigned blend){
    struct DrawnResume last=drawn_resume;
    drawn_resume=(struct DrawnResume){a,bank,B(a,0x1054),H(a,0x4b4),entry,blend,mid};
    idle(a);
    drawn_resume=last;
}
static void walk_after_landing(Word a,const struct Move *m){
    walk_from(a,4,m->entry,m->blend);
}
static void land(Word a,float f){
    unsigned entry,blend,dest=landing(a,f,&entry,&blend);
    TRACE("[ig] land from=%u to=%u f=%u entry=%u y=%d floor=%d stage=%u",node,dest,(unsigned)f,
        entry,(int)F(a,0x44),(int)F(a,0x10f0),dances);
    stop_air(a,true);
    if(node==4157)face(a,pose_heading(a,f));
    if(dest!=4085&&dest!=4099&&dest!=4102)reset_jump();
    if(!play(a,dest,entry,blend,false))idle(a);
}
static void advance(Word a,float dt){
    if(!dt)return;
    const struct Move *m=move(node);
    float f=F(a,0x500)+dt*move_speed();
    if(recoil_due(a)&&play(a,472,0,0,false))return;
    view_keys_until(f);
    ig_sound_cues(a,f);
    ig_pad_at(a,f);
    igv_advance(a,f);
    elapsed+=dt;
    if(blocked())abandon_input();
    if(bounce){
        unsigned jump=bounce;bounce=0;
        if(F(a,0x13e0)>0&&play(a,jump,0,10,false))return;
    }
    if(escape_at){
        if(!grounded_roll(a))escape_at=0;
        else if(f>=escape_at){escape_at=0;call(0x2a645c,a,0,0,0);}
    }
    if(swap_pending&&f>=30){
        ig_se.committed=true;
        swap_pending=false;
        apply_page(!page);
        scroll_light(a,false);
        TRACE("[ig] swap f=%u page=%u x=%u a=%u",(unsigned)f,page,silk_x,silk_a);
    }
    if(dive_id(node)){dive_advance(a,f,dt);return;}
    if(field_id(node)){field_advance(a,f,dt);return;}
    settle_impact(a,f,dt);
    impact_step(a,f,dt);
    fly(a,f,dt);
    insect_step(a,f,dt);
    if(wall_step(a,f))return;
    if(m->land&&landing_due(a,air.age)){land(a,f);return;}
    if(m->land&&air.live&&fall_timeout(a,node,dt,elapsed>360.f)){finish(a,4,1);return;}
    if((node==4107||node==4104)&&F(a,0x44)>=slash_ray.ceiling){
        if(F(a,0x1014)>0)F(a,0x1014)=0;
        F(a,0x1024)=air.used=-.86f;
        if(play(a,4124,0,10,false))return;
    }
    if((node==4213&&f>=70&&at_arm(a))||node==4214){
        if(at_arm(a)){if(!play(a,4215,0,10,false))missed_transition(a);return;}
        if(awake.time>300){idle(a);return;}
    }
    if(node==4216){
        if(!awake.thrown){idle(a);return;}
        if(awake.finished||B(a,0x3350)||elapsed>=12){
            if(!play(a,4218,0,10,false))missed_transition(a);
            return;
        }
    }
    if(node==4218){
        if(pursuit_touch(a,f)){
            if(!play(a,kin_slash?4222:4221,0,10,false))missed_transition(a);
            return;
        }
        if(f>=23){if(!play(a,4224,0,0,false))missed_transition(a);return;}
    }
    hits(a,f,false);
    if(rim_join(node)&&f>=m->cut){
        /* Same clip at F16: change the control state only. */
        node=m->exit;m=move(node);
        TRACE("[ig] step continuation=%u frame=%u",node,(unsigned)f);
    }
    if(rim_side(node)){
        /* The side recovery leaves four frames between TurningAround
           and the first authored running exit. */
        int q=(int)(4096.f*clampf(f-16.f,0.f,4.f));
        face(a,roll_start+rim_side(node)*q);
    }
    if(rim_backup(node))face(a,roll_start+gait_angle(clip,clampf(f,0.f,30.f)));
    if(node==303){
        if(f<=30.f||previous<30.f)face(a,roll_start+gait_angle(clip,clampf(f,0.f,30.f)));
        else if(H(a,0x1410)>=50&&!blocked())steer(a,intent(a,false),8);
    }
    if(!blocked()&&command(a,node,f))return;
    if((node==233||node==234||node==235||node==238||node==2945)&&stair_try(a,node))return;
    if(plant(a,f,m))return;
    /* Only the airborne loop has F26 continuations. The FSM lists
       those before the unconditional hop, including buffered input. */
    if((node==4202||node==4210)&&f>=26){
        if(!play(a,4211,0,0,false))missed_transition(a);
        return;
    }
    if(!blocked()&&buttons.valid&&!((buttons.bits|buttons.edge)&0x100)&&H(a,0x1410)>=50&&!air.live&&!queue.g&&!buttons.pair){
        for(unsigned i=0;i<m->n;i++){
            const struct Gate *g=gates+m->first+i;
            if(g->cmd!=255||f<g->begin||(g->end&&f>=g->end))continue;
            if(g->to==806){
                walk_from(a,4,g->entry,g->blend);return;
            }
            if(g->to==1897||g->to==1898){
                walk_from(a,5,g->entry,g->blend);return;
            }
            if((g->to==247&&node!=235)||g->to==1892){
                walk_from(a,drawn_start_id(a),g->entry,g->blend);return;
            }
            if(node==235){
                if(g->to==247){walk_from(a,5,g->entry,g->blend);return;}
                int d=(int16_t)(intent(a,false)-H(a,0xfec));
                if(g->to==303&&d<24576&&d> -24576)continue;
                if(g->to==302||g->to==303){
                    Word held=stow_held;
                    if(play(a,g->to,g->entry,g->blend,false)){
                        stow_held=held;return;
                    }
                    break;
                }
            }
            if(g->to==4169){
                int angle=(int16_t)(intent(a,false)-H(a,0xfec));
                int side=field_side(angle,false);
                unsigned n=side<0?4177:side>0?4176:4178;
                if(play(a,n,g->entry,g->blend,false))return;
            }else{finish(a,2,0);return;}
        }
    }
    float end=m->cut?m->cut:length[clip]-1;
    if(f>=end||elapsed>length[clip]+60){
        if(node==4156){
            if(!play(a,4156,0,0,false))finish(a,4,1);
            return;
        }
        if(m->exit){
            struct Keys key={0};
            unsigned dest=choose(m->exit,a,&key);
            if(node==4157)face(a,pose_heading(a,f));
            if(dest==232&&(node==302||node==303)){walk_after_landing(a,m);return;}
            if(dest==806&&(node==532||node==533||node==780||node==544||node==549||node==567||node==572||
                            node==4176||node==4177||node==4178)){
                if(H(a,0x1410)<50)face(a,pose_heading(a,f));
                walk_after_landing(a,m);return;
            }
            if(dest==1||dest==11||dest==231||dest==276||dest==4145||dest==4147||dest==4227||
               dest==806)idle(a);
            else if(!play(a,dest,m->entry,m->blend,false))missed_transition(a);
            return;
        }
        /* A fall can outlive its animation. It must keep the real gravity
           and the last pose until terrain or a foreign action takes over. */
        if(m->land&&air.live){
            previous=f;return;
        }
        if(node!=4214){idle(a);return;}
    }
    previous=f;
}
