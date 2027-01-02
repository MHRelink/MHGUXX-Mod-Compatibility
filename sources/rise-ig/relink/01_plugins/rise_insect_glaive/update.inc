/* A pre-update ownership gap invalidates pending input even if all
   actor fields are back by host.frame. Never edit the GU actor here. */
static void discard_local_input(void){
    sight.link.insect=0;
    after_hit.actor=0;
    abandon_input();
    buttons.valid=false;
    field.request=0;recovery.remaining=0.f;ig_dive.buffered=false;
    stride_edge.key=stride_edge.deny=0;
}
static bool try_passive(Word a){
    if(active||blocked()||!free_ground(a))return false;
    sample_pad(a,delta(a));
    if(!buttons.valid)return false;
    hit_resume(a);
    Word bits=buttons.edge|buttons.bits,k=weapon_key();
    if(bits&0x100){stride_edge.key=stride_edge.deny=0;return false;}
    bool moving=H(a,0x1410)>=50;
    if(!drawn(a)){
        if(buttons.spent)return false;
        bits=stride_keys(a,bits,moving);int held=stride_input(a,bits,moving);
        if(held)return held>0;
        if((bits&ZL)||buttons.pair)return begin_field(a);
        /* While GU is escaping, return the emergency roll decision to GU.
           A normal standing K+B still vaults. */
        if((bits&R)&&(buttons.edge&ROLL)&&!(bits&(X|A|ZR))&&moving&&
           H(a,0x2506)==2&&H(a,0x250a)==13)return false;
        if((split_keys&&(buttons.edge&ZR))||((bits&k)&&(buttons.edge&(X|ROLL)))){
            unsigned id=bits&ROLL?(extracts(a)&4?4122:4072):4146;
            return moving?play_facing(a,id,intent(a,false),10):play(a,id,0,10,true);
        }
        if((buttons.edge&ROLL)&&moving)return play_facing(a,5,intent(a,false),10);
        if((buttons.edge&X)&&moving)return play_facing(a,roundslash?4148:4050,intent(a,false),10);
        if(buttons.edge&X){finish(a,1,1);return true;}
        /* stride_keys masks long R only for weapon chords. The terrain
           gate still needs the live dash key, even after many steps. */
        if(moving&&(buttons.bits&R)&&downhill_walk(a))return true;
        return false;
    }
    if(split_keys&&(buttons.edge&R)&&!(bits&(ZL|ZR|X|A|ROLL))){
        buttons.spent=true;finish(a,1,moving?3:2);return true;
    }
    unsigned m=gait_mid(a);
    if(m&&m!=8&&(buttons.edge&Y)&&!(bits&(X|A|ROLL|ZL|ZR))){
        buttons.spent=true;finish(a,1,moving?3:2);return true;
    }
    if(command(a,m==8?248:m>=5&&m<=7?247:moving?232:231,0))return true;
    if(buttons.giveback)return false;
    if(m>=4&&m<=7&&moving&&stair_try(a,m==4?232:247))return true;
    return buttons.pair||((bits&k)&&(bits&(X|A|ROLL|(k==R?ZR:R))))||
           ((bits&ZL)&&(bits&(X|A|ROLL|R|ZR)))||
           ((buttons.edge&(X|A))&&buttons.spent);
}
/* Only a missing motion can give an otherwise committed edge back to
   GU. The chord delay, L, insufficient stamina and cooldown still use
   the ordinary reservation rules. Preserve both original headings. */
static bool passive(Word a){
    if(buttons.giveback)return false;
    uint16_t prior=H(a,0xfec);
    Word target=U(a,0x14a0);
    bool taken=try_passive(a);
    if(!buttons.giveback)return taken;
    H(a,0xfec)=prior;U(a,0x14a0)=target;
    return false;
}
static Word tick(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&!ig_locked(a)){
        if(bound(a)){advance(a,delta(a));return 0;}
        if(active&&release_lost_flight(a))return 0;
        if(active)clear(a);
        if(!B(a,0x2505)&&!B(a,5)&&!blocked()){
            unsigned n=H(a,0x250a);
            TRACE("[ig] GU weapon n=%u out=%u",n,drawn(a));
            if(n==9&&!drawn(a)&&play(a,roundslash?4148:4050,0,10,true))return 0;
        }
    }
    return call(0x2b8178,a,b,c,d);
}
static Word allow(Word a,Word g,Word n,Word p){
    if(!a||a!=owner||ig_locked(a))return select_action(a,g,n,p);
    if(buttons.giveback&&!active&&free_ground(a))return select_action(a,g,n,p);
    if(g==1&&n==42&&!p&&climb_reserve(a))return 0;
    if(stair_request(a,g,n,p))return 0;
    if(keep_floor(a,g,n,p))return 0;
    if(!n&&gait.actor&&gait_mid(a)&&!blocked()){
        float f=F(a,0x500);
        if(g==2&&H(a,0x2506)==1&&gait.mid==8&&f<10.f)return 0;
        if(g==1&&H(a,0x2506)==2&&H(a,0x1410)<50&&gait_early(gait.mid,f))return 0;
    }
    if(bound(a)&&(g==16||(g==1&&(n==1||n==2||n==3||n==6||n==13||n==14))))return 0;
    if(!active&&!blocked()&&free_ground(a)){
        if((g==16||(g==32&&!drawn(a))||(g==1&&(n==1||n==6)))&&passive(a))return 0;
        if(buttons.giveback)return select_action(a,g,n,p);
        if(stride_reserved(a,g,n))return 0;
        if(g==16&&n==9&&!drawn(a)&&!(buttons.bits&(ZL|0x100))){
            unsigned id=roundslash?4148:4050;
            if(H(a,0x1410)>=50?play_facing(a,id,intent(a,false),10):play(a,id,0,10,true))return 0;
        }
        if(g==1&&n==6&&drawn(a)&&!(buttons.bits&(ZL|0x100))){
            if(!play_facing(a,235,intent(a,false),10)&&buttons.giveback)return select_action(a,g,n,p);
            return 0;
        }
        /* +2ea66c proposes stock 16/40 on release even when R has
           been held only to sight the insect. The short tap and the
           mark-shot chord have already been offered to passive(). L
           cancels both; it must not expose the native release shot. */
        if(g==16&&n==40&&drawn(a))return 0;
        if(g==16&&drawn(a)&&((buttons.bits|buttons.edge)&(X|A|ZL|weapon_key())))return 0;
    }
    return select_action(a,g,n,p);
}
static Word __attribute__((pcs("aapcs-vfp"))) bind(Word a,Word layer,Word mot,Word flags,float blend,float start,float speed){
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    if(a&&a==owner&&!ig_locked(a)&&!layer&&!B(a,0x2505)&&!active){
        unsigned g=H(a,0x2506),n=H(a,0x250a),mid=0;
        Word value;
        if(!n&&drawn(a)&&gait_bind(a,g,mot,flags,&value))return value;
        if(g==2&&stride_bind(a,n,mot,flags,&value))return value;
        if(g==1||g==2){
            if(mot==5001&&drawn(a)&&n<=2)mid=1;
            if(g==1&&n==1&&mot==5002)mid=2;
            if(g==1&&n==2&&mot==5003)mid=H(a,0x1410)>=50?9:3;
            if(g==1&&n==3&&mot==5009)mid=9;
            if(g==2&&!n&&drawn(a)&&mot==5004)mid=4;
        }
        if(mid){
            unsigned idx=clip_id(mid)-1;
            if(clip_row(idx)){
                unsigned cell=bind_slot(slot[idx]);
                if(cell){
                    TRACE("[ig] GU bind %u/%u mot=%u -> %u",g,n,mot,mid);
                    mot=5000+cell;flags|=0x81;
                    if(start>=length[idx]-1)start=0;
                    if(g==2){
                        blend=6.f;
                        if(mid==4&&a==drawn_resume.actor&&bank==drawn_resume.pool&&
                           B(a,0x1054)==drawn_resume.area&&H(a,0x4b4)==drawn_resume.cell&&
                           drawn_resume.entry<length[idx]-1){
                            start=drawn_resume.entry;
                            blend=drawn_resume.blend>2?drawn_resume.blend-2.f:0.f;
                            drawn_resume.actor=0;
                        }
                    }
                }
            }
        }
    }
    return native(a,layer,mot,flags,blend,start,speed);
}
/* +27ca28 builds the logical keys immediately before W13's mapper.
   Only supply the missing dash bit when GU expects ZR and split uses
   physical R. GU rebuilds the word on every input tick. */
static Word ig_input(Word a,Word b,Word c,Word d){
    Word result=call(0x11cbd88,a,b,c,d);
    if(!a||a!=owner||!split_keys||active||drawn(a)||!free_ground(a)||
       !(H(a,0x13f4)&0x40)||(U(a,0x1414)&1)||blocked())return result;
    Word opts=U(base,0x1897f78),p=pad();
    if(opts&&B(opts,0x446e)&&p){
        Word keys=U(p,0x1d0);
        if((keys&R)&&!(keys&(0x100|ZL|ZR|X|A|Y)))U(a,0x1414)|=1;
    }
    return result;
}
static Word evade(Word a,Word b,Word c,Word d){
    Word wall;
    if(a&&a==owner&&climb_advance(a,b,c,d,&wall))return wall;
    if(a&&a==owner&&passive(a))return 0;
    bool check=a&&a==owner&&!active&&!ig_locked(a)&&!drawn(a)&&
               H(a,0x2506)==1&&H(a,0x250a)==36&&!B(a,5);
    Word result=call(0x2cbfcc,a,b,c,d);
    if(check)dive_from_native(a);
    return result;
}
static Word walk(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&passive(a))return 0;
    if(!a||a!=owner||ig_locked(a)||buttons.giveback)return call(0x2e5810,a,b,c,d);
    unsigned prev=stride_mid(a);
    uint16_t yaw=H(a,0xfec);
    Word result=stride_dispatch(a,b,c,d,base+0x2e5810);
    if(a==owner&&!ig_locked(a))stride_after(a,prev,yaw);
    return result;
}
#include "w13_cliff.inc"
#include "w13_gap.inc"
static void world_update(void){
    buttons.giveback=false;
    stride.paid=0;
    stride_edge.deny=0;
    unsigned old_page=page;
    bool enabled=choices();
    Word stage=U(base,0x188ca48);
    bool hunt=stage&&call(0x3f8634,stage,0,0,0)==1;
    if(stage&&!hunt)quest_ended=result_pending=false;
    /* A transient missing stage suspends W13. Only a confirmed exit
       resets the style selected on departure, even after a menu save. */
    enabled=stage&&use_quest_style(hunt,enabled);
    Word live=hunt?local_hunter(true):0;
    /* 512:2/5 can last only one host.frame, with no equipment, HP or
       motion resources on that tick. Observe the local W13 actor before
       the bank checks. A missing frame or a faint is not a quest exit. */
    bool closing=!quest_ended&&(result_pending||
        (live&&U(live,0)==base+VT&&!U(live,0x13c8)&&ending(live)));
    result_pending=false;
    if(closing)quest_ended=true;
    Word equip=live?U(live,0x13c4):0;
    if(!equip&&live==owner&&active)retire_detached(live);
    Word a=equip&&B(equip,1236)==13&&!B(equip,1241)&&U(live,0)==base+VT&&!U(live,0x13c8)?live:0;
    Word res=a?U(a,0xf18):0,cur=res?U(res,0x64):0;
    bool rejected=!enabled||(a&&(int16_t)H(a,0x13d6)<=0);
    bool stay=a&&a==owner&&cur==bank&&!rejected&&!quest_ended&&same_role(a);
    if(stay&&equip!=suspended.gear&&mounted_assets(a))refresh_equipment(a,equip);
    bool changed=a&&a==owner&&cur==bank&&!mounted_actor(a);
    if(suspended.pending||(owner&&(rejected||a!=owner||cur!=bank||changed)))
        suspend_hunt(stage,hunt,live,equip,old_page);
    /* A replacement binding owns its own work. On an incomplete
       original one, retire only what can still be identified. */
    if(a&&a==owner&&(changed?suspended.pending:(rejected||cur!=bank)))clear(a);
    else if(changed&&stay&&bound(a)&&defense_area==B(a,0x1054)&&!changing_area(a)){
        /* A new descriptor can point to the same playing bone track.
           Undo our temporary physics, not an attack in the new table. */
        release_speed(a);
        stop_air(a,false);
    }
    if(rejected)a=cur=0;
    if(changed||cur!=bank||a!=owner){
        Word outgoing=changed&&!stay?0:live;
        damage_clip.actor=0;
        after_hit.actor=0;
        stair_end(outgoing);stair.actor=0;
        gait.actor=runner.actor=released_vine=0;
        clear_kin_effects(true);
        quick_clear(outgoing==owner?outgoing:0);
        kin_finish(outgoing==owner?outgoing:0);
        ledge_origin.actor=0;
        if(outgoing==owner)allow_stamina(outgoing);
        else w13_held=0;
        stride_reset(outgoing);
        dive_stop(outgoing);
        ig_sound_reset();
        wrist_reset();
        ig_pad_active=0;
        igv_release();igv.observed=0;
        reset_view();
        bank=cur;
        owner=compatible(a,cur)?a:0;
        active=node=escape_at=bounce=0;mount.actor=back_pose.actor=0;
        area_paused=air.live=air.released=swap_pending=false;
        contacts[0].live=contacts[1].live=false;
        reset_jump();reset_field();forget_throw();stop_glide();stop_recall(0,true);abandon_input();
        bool retain=owner&&stay;
        if(!retain)wirefall_slots=0;
        for(unsigned i=0;i<3;i++){
            proxy[i]=owner?U(bank,8+4*(6+i)):0;
            if(!retain)bug_left[i]=bug_max[i]=0;
        }
        if(owner){
            resume_hunt(owner,stage,equip,res,retain?old_page:0);
            TRACE("[ig] probes node=%x wire=%x dance=%x page=%x",(Word)&node,(Word)bug_left,(Word)&dances,(Word)&page);
            forge_log(1,"[ig] ready %x slot=%u page=%u split=%u",owner,selected,page,split_keys);
        }
    }
    /* A missing W13 bank during an area change can outlive the full
       native audio queue. Only the original, still-live output qualifies. */
    if(!owner&&ig_se.retry)ig_sound_stop(live,false);
    if(art_owner&&(art_owner!=owner||art_record!=equip))release_quest_arts(live);
    static unsigned waiting;
    if(owner||!a||!cur)waiting=0;
    else if(waiting<60&&++waiting==60){
        Word ht=U(a,0x319c);
        forge_log(1,"[ig] GU fallback W13 bank=%u expected=%u HTS=%u expected=%u",H(cur,6),BANK_COUNT,
                  ht?U(ht,0x54):0,HTS_LEN);
    }
    float dt=0,effect_step=0;hud_visible=false;
    if(owner){
        sync_quest_arts(owner);
        remember_ledge(owner);
        if(active&&!bound(owner)&&!release_lost_flight(owner))clear(owner);
        unsigned g=H(owner,0x2506);
        if(closing){stride_reset(owner);stop_recall(owner,true);quick_clear(owner);clear_kin_effects(true);clear(owner);}
        bool pause=changing_area(owner);
        if(pause!=area_paused){
            ledge_origin.actor=0;
            air.released=false;
            if(pause&&!quest_ended){stride_reset(owner);stop_recall(owner,false);quick_clear(owner);clear_kin_effects(false);clear(owner);}
            area_paused=pause;
        }
        hud_visible=!ig_locked(owner)&&g<512;
        if(!hud_visible)gait.actor=runner.actor=released_vine=0;
        effect_step=hud_visible&&!blocked()?delta(owner):0.f;
        ig_sound_tick(owner,effect_step);
        igv_tick(owner,effect_step);
        if(effect_step>0)silk_sample(owner,effect_step);
        if(!hud_visible||blocked())reset_view();
        else view_advance(owner);
        if(hud_visible){
            dt=delta(owner);
            if(g==1&&damage_clip.actor==owner)hit_stand_idle(owner,dt);
            stride_tick(owner,dt);
            gait_tick(owner,dt);
            climb_frame(owner);
            buttons.read=buttons.spent=false;
            if(blocked())abandon_input();
            if(!active&&!free_ground(owner))buttons.pair=0;
            /* HunterWireNotRecover belongs to both hang clips. Damage
               reactions and other clocks continue without a weapon carrier. */
            if(!blocked()&&!(bound(owner)&&(situation(node)&16u)))
                tick_bugs(!B(owner,0x2505)&&!(U(owner,0x2514)&0x400u),dt);
            if(!blocked()){
                recall_step(owner,dt);
                pulse_tick(owner,dt);
                quick_tick(owner,dt);
                extract_tick(owner,dt);
                dust_tick(owner,dt);
            }
            if(g==64){
                if(dt>0.f)hit_motion(owner);
                try_recovery(owner,dt);
            }
            else recovery.remaining=0;
#ifdef IG_TRACE
            kin_trace(owner);
#ifdef IG_AIM_TRACE
            {
                Word a=owner,k=local_kinsect(a),mgr=U(base,0x184d750),cam=mgr?U(mgr,0x54):0;
                static unsigned seq;
                if(cam&&k&&pad()&&++seq%2==0){
#define XYZ(actor,ofs) (int)(F(actor,ofs)*10),(int)(F(actor,ofs+4)*10),(int)(F(actor,ofs+8)*10)
                    TRACE("[ig] ray %u %x %u %u %u %d %d %d %d %d %d %d %d %d",node,U(pad(),0x1d0),H(a,0x1410),intent(a,false),H(a,0xfec),XYZ(a,0x40),XYZ(cam,0x40),XYZ(cam,0x60));
                    TRACE("[ig] bug %u %u %d %d %d %d %d %d",H(k,0x15bc),H(k,0x15be),XYZ(k,0x40),XYZ(k,0x15c0));
                    TRACE("[ig] bearing %u %u %u",B(k,5),H(k,0xfe8),H(k,0xfec));
#undef XYZ
                }
            }
#endif
            if(node==4134||node==2947)contact_sample(owner,1);
#endif
        }
    }
    if(!hud_visible||H(owner,0x2506)!=64||active)damage_clip.actor=0;
    if(hud_visible&&(after_hit.actor||H(owner,0x2506)==64))hit_observe(owner,dt);
    else after_hit.actor=0;
    wrist_publish(hud_visible?owner:0,effect_step);
    update_hammer_hud(dt);
}
