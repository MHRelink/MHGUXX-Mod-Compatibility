/* Offline harness only. build.py never embeds this ELF in a Runtime Mod. */
#define HH_SYNTHETIC_ACTOR
#include "horn.c"
/* Fixture reset is a new hunt, never a resource refresh in the test. */
static void reset_hunt(void){
    quest_ended=result_pending=false;
    reset_actor();
}
#include "defense_replay.inc"
#include "terrain_replay.inc"
#include "input_replay.inc"

static Word count_draw,drawn_g;
static Word mock_draw(Word g,Word b,Word c,Word d){
    ++count_draw;drawn_g=g;
    return b==3&&c==5&&d==7?11:0;
}
static Word view_calls;
static Word tee_pace(Word a,Word n,Word tenths,Word d){
    return (n<<16)|tenths;
}
static Word forward_view(Word view,Word b,Word c,Word d){
    ++view_calls;
    return view&&b==42&&c==37&&d==61?17:0;
}

EXPORT Word replay(Word a,Word event,Word b,Word c){
    const struct Move *m;
    switch(event){
    case 0:
        reset_hunt();
        next_hit=next_event=0;
        base=0;owner=a;
        m=move(b);
        if(!m->id)return 0;
        bind_action(a,b,slots[m->clip]);
        group=16;action=0;
        H(a,0x2506)=group;H(a,0x250a)=action;
        H(a,0x4b4)=0x500+active;
        B(a,0x1054)=1;B(a,0x2749)=1;B(a,0x2505)=0;
        start_cost(a,m,0,c!=0);
        return bound(a);
    case 1:escape_status(a,move(node),.01f*b);return escape_pending;
    case 2:return wet_roll(a,b,0,0);
    case 3:return tie(a,b,c,(const float *)(uintptr_t)(a+0x3040));
    case 4:return tether_point(a,(float *)(uintptr_t)b);
    case 5:return (Word)(uintptr_t)wet_roll;
    case 6:configure(b,wave_hits+c,2,30);return 1;
    case 7:return enemy_here(a,b);
    case 8:owner=b;area_paused=c;return active;
    case 9:return node;
    case 10:{
        /* Synthetic contact work, real GU sharpness and affinity helpers. */
        Word h=(Word)(uintptr_t)waves[0].work;
        live_waves=1;
        waves[0].manager=U(base,0x1857830);
        for(unsigned i=0;i<HIT_BYTES;i+=4)U(h,i)=U(a+0x3020,i);
        waves[0].contact.index=b;
        waves[0].contact.id=H(h,0x34);
        B(h,7)=B(a,0x1054);
        configure(h,wave_hits+b,2,30);
        return h;
    }
    case 11:{
        Word h=U(b,0),m=U(b,4),part=U(b,8),out=U(b,12);
        native_melee=(Melee)(uintptr_t)0x178030;
        return melee(0,h,m,part,part,a,out,out+4);
    }
    case 12:{
        native_affinity=(Affinity)(uintptr_t)0x17885c;
        return affinity(0,U(b,0),U(b,4),U(b,8),a,U(b,12)+8);
    }
    case 13:return local_strike(a,b)!=0;
    case 14:{
        start_hit(a,16);
        configure(a+0x3020,weapon_hits+16,shape_for(move(node),16,12.f),999.f);
        U(a,0x3094)=call(0x53a058,a,0,0,0);
        return mark_contact(&impact,b)?U(a,0x3094):0;
    }
    case 15:{
        unsigned prev=node;
        bind_action(a,b,slots[move(b)->clip]);H(a,0x4b4)=0x500+active;
        if(c)carry_jump(a,prev,b==4033||b==4071?58:0);
        return U(a,0x3094);
    }
    case 16:physical(a,move(node),.01f*b);return B(a,0x3025);
    case 17:detached_wave(a,b,wave_hits+8,c);return U(b,0x30);
    case 18:return mark_contact(&impact,b);
    case 19:return carries_jump(a,b,c);
    case 20:return replay_damage(a,b,c);
    case 146:return replay_guard_return(a,b);
    case 147:return inner_damage;
    case 21:return replay_contact(a,b,c);
    case 22:return (unsigned)bug_left[b];
    case 23:return (unsigned)page;
    case 24:return redirect_open(a);
    case 25:
        reset_hunt();base=0;owner=a;selected=0;apply_page(0);
        pad_state.read=pad_state.spent=false;
        return ready_bugs();
    case 26:{
        pad_state.read=true;pad_state.spent=false;
        pad_state.held=b;pad_state.edge=c;
        if(bound(a))update(a);
        else if(H(a,0x2506)==4)ledge(a,0,0,0);
        else if(free_ground(a))stand(a);
        step_world(a,delta(a));
        return node;
    }
    case 27:return ready_bugs();
    case 28:return (field.holding?1:0)|(field.pulling?2:0)|(air.live?4:0)|(field.airborne?8:0);
    case 29:clear(a);return node;
    case 30:
        for(unsigned j=0;j<3;j++)bug_left[j]=bug_max[j]=j<b?600.f:0.f;
        return ready_bugs();
    case 31:return reaction_ready(a);
    case 32:return (unsigned)(field.age*100);
    case 33:return (unsigned)(field.release*100);
    case 34:begin_extension(a,node,b,c*.01f);return extension.id;
    case 35:extend_roll(a);return extension.id;
    case 36:
        original_thread=mock_draw;
        fx.bank=U(b,0);fx.line=U(b,4);fx.manager=U(b,8);
        fx.store=U(base,0x2126a64);fx.table=U(b,28);
        fx.archive=U(b,40);fx.rows=U(b,44);fx.table_row=0;fx.line_row=4;
        remember_pel(fx.manager,fx.table,fx.bank);
        cord.actor=a;cord.manager=fx.manager;cord.area=B(a,0x1054);
        cord.proof=U(b,12);cord.child=0;cord.kind=c;cord.age=16;
        for(int i=0;i<3;i++)cord.at[i]=F(b,16+4*i);
        return current_bank();
    case 37:{
        drawn_g=count_draw=0;
        Word r=draw_thread(b,3,5,7);
        return r+100*count_draw+1000*(drawn_g==b);
    }
    case 38:pel_ref.manager=0;fx.bank=fx.line=fx.manager=fx.store=fx.table=0;forget_contacts(false);return 1;
    case 39:return cord_window(b*.01f);
    case 40:
        forget_audio(false);
        se.requests=se.stop_hts=se.retry=0;se.store=U(base,0x2126a64);
        se.archive=b;
        return b&&load_audio();
    case 41:
        start_audio(a,b,c,c,swap_id(node));
        return se.loop;
    case 42:audio_frame(a,b*.01f);return se.loop;
    case 43:redirect_audio(a);return se.confirm;
    case 44:audio_step(a,b*.01f);return se.loop;
    case 45:se.committed=true;return 1;
    case 46:
        camera_update=camera_finish=forward_view;
        start_view(a,b,c,c);
        return lens.mid;
    case 47:
        view_frame(b*.01f);advance_view(a,c*.01f);return lens.changed;
    case 48:
        view_calls=0;
        b=view_after(b,42,37,61);
        return b+view_calls*100+view_write.fields*1000;
    case 49:
        view_calls=0;
        b=view_before(b,42,37,61);
        return b+view_calls*100;
    case 50:
        release_view();return lens.mid;
    case 51:{
        const float *p=(const float*)(uintptr_t)b;
        return (unsigned)(10000.f*hang_ratio(p,p+3,p+6,p+9,p[12],p[13],p[14]));
    }
    case 52:
        normal_raw=(Call)(uintptr_t)0xe23c8;
        infernal=(c&1)?1200.f:0.f;
        quest_ended=(c&2)!=0;
        area_paused=(c&4)!=0;
        owner=(c&8)?0:a;
        return calculate_raw(b,a,0,0);
    case 53:
        active=0;
        H(a,0x4b4)=0x500+slots[clip_for[b]];
        return passive_mid(a,H(a,0x2506),H(a,0x250a),c);
    case 54:
        active=0;
        H(a,0x4b4)=0x500+slots[clip_for[b]];
        return c?resting(a):passive_next(a,1.f);
    case 55:
        draw_attack=c&1;
        register_hit(a,(c>>1)&1,b);
        return B(a,0x3025+((c>>1)&1)*HIT_BYTES);
    case 56:
        echo=(c&1)!=0;
        if(!b){
            tones[0]=1;tones[1]=4;tones[2]=3;
            songs[0]=6;songs[1]=5;songs[2]=2;
            score.gauge=100;
        }else if(b<=3)add_note(a,b);
        else if(b==4)consume_staff(a);
        else{
            node=b;
            if(!(c&2))applied=false;
            execute_performance(a,node,F(a,0x500));
        }
        return score.count+(score.used<<4)+(score.trio<<8)+(score.gauge<<16);
    case 57:
        chain_equipment(a);
        return H(U(a,0x13c4),0x320);
    case 58:
        active=0;
        H(a,0x4b4)=0x500+slots[clip_for[b]];
        return gait_bonus(a,3,5,7);
    case 59:{
        air.age=F(a,0x500);
        if(c){air.guard=0;air.fall_age=0;}
        bool timeout=fall_timeout(a,b,delta(a),b>=4000?420.f:480.f);
        return (timeout<<16)|air.guard;
    }
    case 60:return (Word)(air.fall_age*2.f);
    case 61:
        pending_waves=0;
        songs[1]=9; /* A non-attack lane for pair and Echo. */
        bead.age=1;
        bead.area=B(a,0x1054);
        bead.remaining=BEAD_TIME;
        bead.pos[0]=F(a,0x40)+b;
        bead.pos[1]=F(a,0x44)+c;
        bead.pos[2]=F(a,0x48);
        return 1;
    case 62:
        for(unsigned i=0;i<pending_waves;i++){
            if(waiting[i].index!=9||waiting[i].life!=10||waiting[i].delay!=0)return ~0u;
            for(unsigned j=0;j<3;j++)if(waiting[i].pos[j]!=bead.pos[j])return ~0u;
        }
        return pending_waves;
    case 63:
        active=0;
        H(a,0x4b4)=0x500+slots[clip_for[b]];
        update_gait_rate(a,c==0);
        return gait_rate_owner==a;
    case 64:
        if(b){
            m=move(b);recital_snapshot=b;
            bind_action(a,b,slots[m->clip]);H(a,0x4b4)=0x500+active;
        }
        before_recital_hit(a,move(node),c*.01f);
        return H(U(a,0x13c4),0x320);
    case 65:{
        struct SongStatus s=song_status(c?0:a,b);
        return (s.ending?65536u:0u)|(Word)(s.fraction*10000.f+.5f);
    }
    case 66:{
        applied=false;
        const struct Command gate={.to=c,.blend=6};
        enter_command(a,b,&gate,(struct EntryPose){0});
        return (node<<16)+(score.trio<<8)+score.count;
    }
    case 67:return (score.count<<8)|score.note[0];
    case 68:
        reset_hunt();owner=active=bank=base=0;
        loaded=readonly=failed=draft.opened=draft.commit=false;
        quest_slot=style_hunter=selected=3;
        prefs=(struct Prefs)HH_DEFAULTS;
        return 1;
    case 69:{
        bool live=choices();
        if(selected>=3||!loaded)return 0;
        if(!c)style_hunter=selected;
        return (1u<<31)|(live<<30)|(readonly<<29)|(prefs.split[selected]<<16)|
               (prefs.blue[selected]<<8)|prefs.flags[selected];
    }
    case 70:
        if(b==255)return select_style(c!=0);
        edit_book=(c>>8)&1;
        return book_set(b,c&255);
    case 71:
        apply_page(b);
        return (page<<16)|(split_keys<<8)|(silk_x<<6)|(silk_a<<4)|(echo<<3)|
               (double_swing<<2)|(melodic_slap<<1);
    case 72:return use_quest_style(b,c);
    case 73:
        if(selected>=3||!loaded)return 0;
        reset_preview();
        draft.book[0]=b;draft.book[1]=c;
        draft.opened=true;
        return changed();
    case 74:return prefs.serial;
    case 75:adopt_dive(a);return node;
    case 76:clear(a);return dive_guard;
    case 77:
        if(!bound(a))return 0;
        note_cliff(a,1);
        H(a,0x2508)=b;H(a,0x250c)=0;
        H(a,0x2506)=4;H(a,0x250a)=1;
        B(a,0x2749)=c;B(a,0x2505)=2;
        return cliff.source;
    case 78:{
        if(b)clear(a);
        unsigned i=resting(a);
        return i?motid[i-1]:0;
    }
    case 79:
        if(b){pel_ref.bank=pel_ref.manager=0;fx.archive=fx.bank=fx.manager=fx.table=fx.store=fx.line=0;fx.retry=0;}
        if(c)return FX_PARTS;
        load_lights();
        return current_bank()?fx.bank:0;
    case 80:
        base=0;reset_hunt();owner=a;bank=b;
        H(bank,6)=BANK_COUNT;
        for(unsigned i=0;i<ARRAY_SIZE(slots);i++){
            Word ptr=c+16*i;
            U(bank,8+4*slots[i])=ptr;U(ptr,8)=lengths[i];
        }
        native_fee=native_push=tee_pace;
        return BANK_COUNT;
    case 81:
        H(a,0x250a)=b;
        bind(a,0,c,0,0,0,1);
        return pace_current(a);
    case 82:
        pace_step(a,delta(a));
        return pace_current(a);
    case 83:
        if(b)pace.paid=0;
        if(c)return pace_advance(a,0,0,0);
        return pace_charge(a,0,0,0);
    case 84:
        if(b)pace.dash=b;
        pace_root(a);
        return (unsigned)(pace.dash*100);
    case 85:
        pace_after(a,b,c);
        return pace_current(a);
    case 86:
        pace_leave(b);
        bank=0;
        return pace_current(a);
    case 87:
        return dispatch_walk(a,1,2,3,0x2e5810);
    case 88:return pace_current(a);
    case 89:{
        struct Aim aim={.moving=true};
        unsigned key=b;
        pace_input_tick(a,(float)c);
        if(pace_gated(a,&key,&aim))return 0x100|pace_press.key;
        return key;
    }
    case 90:{
        const struct PaceRoute *e=resume_route(b,(c&65535)*.01f,lengths[move(b)->clip]-1,H(a,0x1410),c>>16);
        return e?e->to:0;
    }
    case 91:
        draw_attack=b;
        moving_draw_grip(a);
        return U(U(a,0x23a0),0x13cc);
    case 92:{
        const struct PaceRoute *e=resume_route(b,40.f,100.f,H(a,0x1410),c&1);
        unsigned n=(c&1)?2:1;
        if(!e)return 0;
        H(a,0x250a)=n;
        pace_join=(struct PaceJoin){a,bank,B(a,0x1054),n,H(a,0x4b4),e};
        if(c&2)pace_join.actor++;
        if(c&4)pace_join.area++;
        if(c&8)pace_join.pool++;
        if(c&16)pace_join.cell++;
        if(c&32)pace_join.n++;
        bind(a,0,3,0,0,0,1);
        pace_join.route=0;
        return pace_current(a);
    }
    case 93:
        for(unsigned i=0;i<b&&i<180;i++)terrain_tick(a,pace_current(a),delta(a));
        F(c,0)=terrain.angle;F(c,4)=terrain.side;
        F(c,8)=ground_rate(a,pace.mid);
        U(c,12)=terrain.roots;U(c,16)=terrain.refused;
        return terrain_match(a);
    case 94:return simulate_pose(a,b,c);
    case 95:return actual_sample(b,c,F(a,0x514));
    case 96:
        H(a,0x250a)=b==2011?1:b==2122?13:2;
        pace.actor=a;pace.bank=bank;pace.area=B(a,0x1054);
        pace.mid=b;pace.cell=slots[clip_for[b]];pace.dash=0;
        pace.start_angle=c;
        H(a,0x4b4)=1280+pace.cell;
        U(a,0x590)=U(pace_ptr(pace.cell),0);
        terrain.actor=terrain.roots=terrain.refused=0;
        return pace_current(a);
    case 97:return pace.start_angle;
    case 98:{
        const struct Move *src=move(b);
        for(unsigned i=0;i<src->count;i++){
            const struct Command *edge=commands+src->first+i;
            if(edge->to!=(c&65535))continue;
            struct Aim held={.yaw=c>>16,.moving=true};
            struct EntryPose pose=direct(a,edge,held,b);
            return 65536+(pose.turn?pose.yaw:H(a,0xfec));
        }
        return 0;
    }
    case 99:{
        /* First the walk callback, then the selection that GU may ask
           for in the same controller sample. The latter must not start
           an ordinary action across the W12 lockout. */
        pad_state.rejected=0;
        pad_state.read=true;pad_state.spent=false;
        pad_state.held=b;pad_state.edge=b;
        if(stand(a))return 0x10000;
        Word rc=allow(a,c>>16,c&65535,0);
        return rc|(pad_state.spent?0x1000:0)|(pace_press.key<<16);
    }
    case 100:{
        m=move(node);
        if(!m->hits[0])return ~0u;
        start_hit(a,m->hits[0]-1);
        return struck(a,a+0x3020,b,c);
    }
    case 101:return recoil_due(a);
    case 102:{
        Word h=(Word)(uintptr_t)waves[0].work;
        live_waves=1;
        waves[0].manager=U(base,0x1857830);
        for(unsigned i=0;i<HIT_BYTES;i+=4)U(h,i)=U(a+0x3020,i);
        U(h,0x88)=2;
        waves[0].contact.id=H(h,0x34);waves[0].contact.index=0;waves[0].contact.count=0;
        return struck(a,h,b,c);
    }
    case 103:return (reserve.edge?reserve.edge->to:0)|((reserve.fallback?reserve.fallback->to:0)<<16);
    case 104:
        if(b){
            shock_time=infernal=1000.f;
            recovery_bug[1]=true;
        }
        if(c)step_world(a,c*.01f);
        return ((unsigned)shock_time<<16)|(unsigned)infernal;
    case 105:return b<3?(unsigned)(bug_left[b]*100.f+.5f):0;
    case 106:{
        if(c==2)return keep_floor(a,4,b,0);
        if(c)begin_floor(a);
        bool kept=keep_floor(a,4,b,0);
        floor_query.actor=0;
        return kept;
    }
    case 107:
        if(b==1)release_recovery(a);
        else if(b==2)release_recovery(c);
        else sync_recovery(a);
        return (recovery_hold.actor==a?256:0)|B(a,0x2749);
    case 108:{
        Word held,edge;
        if(!b)return field.pending;
        pad_state.read=b!=1;
        pad_state.spent=false;
        pad_state.held=b==2?0x100:0;
        pad_state.edge=0;
        bool paused=area_paused;
        area_paused=b==3;
        bool valid=sample(&held,&edge);
        area_paused=paused;
        return valid||field.pending||pace_press.key||recovery.remaining>0||
               chord.key||reserve.edge||reserve.fallback;
    }
    case 109:
        area_paused=b==1;quest_ended=b==2;
        if(b){clear(a);reset_input();forget_contacts(true);}
        return se.loop;
    case 110:
        if(se.loop&&(area_paused||quest_ended))close_hold(a,false);
        return se.loop;
    case 111:{
        Word h=(Word)(uintptr_t)waves[0].work;
        live_waves=1;shock_time=900.f;infernal=0.f;
        waves[0].manager=U(base,0x1857830);
        for(unsigned i=0;i<HIT_BYTES;i+=4)U(h,i)=U(a,0x3020+i);
        U(h,0x88)=2;
        H(h,0x34)=c;
        waves[0].contact.index=b;waves[0].contact.id=c;waves[0].contact.count=0;
        return h;
    }
    case 112:return struck(a,b,c,1);
    case 113:return score.gauge|(pending_waves<<8)|((swinging?impact.count:0)<<16)|
                     (((live_waves&1)?waves[0].contact.count:0)<<24);
    case 114:
        if(b>=pending_waves||c>4)return ~0u;
        if(c==3)return (Word)(waiting[b].delay*100.f);
        if(c==4)return waiting[b].index;
        return (Word)(int)waiting[b].pos[c];
    case 115:return install_status();
    case 116:
        installed=false;
        install_menu();
        return installed;
    case 117:{
        Word prior=base;
        base=4;
        hh_editor(b);
        base=prior;
        if(selected>=3||!loaded)return 0;
        return draft.opened|(draft.commit<<1)|(changed()<<2)|(draft.tab<<3)|
               ((unsigned)draft.book[0]<<8)|((unsigned)draft.book[1]<<16)|(preview_controls()<<24);
    }
    case 118:
        apply_page(c&1);
        return field_move(a,b,0,10,false);
    case 120:return seed_input(a,b,c);
    case 121:
        return (bound(a)?node:0)|(H(a,0x2506)<<16)|(H(a,0x250a)<<24);
    case 122:
        return (reserve.edge?1u+(unsigned)(reserve.edge-commands):0u)|
               ((unsigned)field.pending<<16)|(chord.key?1u<<24:0u);
    case 123:return score.count|(score.note[0]<<8)|(ready_bugs()<<16)|(draw_attack<<24);
    case 124:{
        const float p[]={.5f+(float)b,51.f,-33.f};
        return enqueue(a,12,p,.01f*(c>>16),.01f*(c&0xffff),120);
    }
    case 125:
        if(c<32)live_waves&=~(1u<<c);
        advance_waves(a,.01f*b);
        return live_waves|(pending_waves<<20);
    case 126:return b<WAVES?(Word)(uintptr_t)waves[b].work:0;
    case 144:{
        struct Recital r=recital(a);
        play_song(a,b,&r);
        return pending_waves;
    }
    case 145:
        if(b){
            bloom.area=B(a,0x1054);
            bloom.age=BLOOM_START;
            bloom.remaining=BLOOM_TIME;
            bloom.energy=0;
        }
        return bloom.energy;
    case 143:{
        Word (*previous)(Word)=native_collision;
        dispatch_count=0;replay_mode=c;
        native_collision=reenter_collision;
        Word result=process_collision(b);
        native_collision=previous;
        return dispatch_count==1?result:0xffffffff;
    }
    case 127:{
        Word (*previous)(Word)=native_collision;
        native_collision=(Word(*)(Word))(uintptr_t)c;
        Word result=process_collision(b);
        native_collision=previous;
        return result;
    }
    case 128:
        if(b>=WAVES||c>3)return ~0u;
        return c==3?waves[b].radius:(Word)(int)(waves[b].pos[c]*10.f);
    case 129:
        if(!repertoire(a))return 0;
        return 0x80000000u|songs[0]|(songs[1]<<8)|(songs[2]<<16);
    case 130:
        if(b&1)reset_hunt();
        area_paused=(b&2)!=0;
        quest_ended=(b&4)!=0;
        recover_drawn_idle(a);
        return U(U(a,0x23a0),0x13cc);
    case 131:
        /* Mirror world_update's loss-of-motion check. No synthetic
         * contact requests or vibration are needed to test a recital. */
        if(active&&!bound(a))clear(a);
        if(bound(a)){
            next_hit=next_event=4;
            F(a,0x500)=b*.01f;
            events(a,move(node),F(a,0x500));
        }
        return (score.gauge<<16)|(active?2048:0)|(infernal>0.f?1024:0)|
               (applied?512:0)|(score.trio?256:0)|(score.used<<4)|score.count;
    case 132:{
        Word detail=score.count|(score.used<<11)|(score.trio<<15)|(score.gauge<<16)|(page<<24);
        for(unsigned j=0;j<4;j++)detail|=score.note[j]<<(3+2*j);
        return detail;
    }
    case 133:{
        Word h=a+0x3020+(c?HIT_BYTES:0);
        if(c){
            if(b>=ARRAY_SIZE(wave_hits))return 0;
            detached_wave(a,h,wave_hits+b,20.f);
        }else{
            if(b>=ARRAY_SIZE(weapon_hits))return 0;
            configure(h,weapon_hits+b,1,20.f);
        }
        return h;
    }
    case 134:{
        /* Stub resources contain only the checks read by compatible().
         * Exercise the release world update, including loss/reload of
         * the owner and the bank. No actual save system is present. */
        reset_hunt();
        owner=bank=base=0;
        quest_ended=area_paused=false;
        loaded=true;readonly=failed=draft.opened=draft.commit=false;
        selected=0;quest_slot=3;
        prefs=(struct Prefs)HH_DEFAULTS;
        prefs.flags[0]=0;prefs.split[0]=c&1;
        Word anim=b+0x1000,hts=b+0x2000,body=b+0x3000,model=b+0x6000;
        U(a,0)=VT;U(a,0xf18)=anim;U(anim,0x64)=body;H(body,6)=BANK_COUNT;
        U(a,0x319c)=hts;U(hts,0x54)=HTS_LEN;U(hts,0x64)=model;
        U(model,0)=0x535448;U(model,8)=HTS_COUNT;
        U(model,20+2*8)=152+HTS_SHIFT;H(model,152+HTS_SHIFT)=255;
        U(model,20+8*(HTS_COUNT-1))=HTS_LEN-48;
        for(unsigned i=0;i<ARRAY_SIZE(slots);i++){
            Word clip=b+0x4000+i*16;
            U(body,8+4*slots[i])=clip;U(clip,8)=lengths[i];
        }
        return body;
    }
    case 135:
        world_update();
        return (owner==a)|(quest_ended<<1)|(area_paused<<2)|(hud_visible<<3)|(node<<16);
    case 136:
        pad_state.read=true;pad_state.spent=false;
        pad_state.edge=pad_state.held=b;
        if(c==1)return allow(a,16,0,0);
        if(c==2)return tick(a,11,12,13);
        if(c==3)return walk(a,11,12,13);
        if(c==4)return evade(a,11,12,13);
        if(c==5)return ledge(a,11,12,13);
        return stand(a)?node:0;
    case 137:{
        /* Simulate overlapping field objects and delayed pulses at
           departure. A paused area preserves the player's own score. */
        if(b){
            bead.remaining=bloom.remaining=180.f;
            live_waves=pending_waves=1;
            anchor.target=cord.actor=a;
            score=(struct Score){{1,2,3,0},3,0,67,true};
            apply_page(1);
            bug_left[0]=bug_max[0]=300.f;
            shock_time=420.f;
        }
        unsigned objects=(bead.remaining>0.f)|((bloom.remaining>0.f)<<1)|
            ((live_waves!=0)<<2)|((pending_waves!=0)<<3)|
            ((anchor.target!=0)<<4)|((cord.actor!=0)<<5);
        return objects|(page<<8)|(score.trio<<9)|(score.gauge<<10)|(note_set(&score)<<17)|
            ((bug_left[0]==300.f)<<20)|((shock_time==420.f)<<21);
    }
    case 138:return current_bank()?fx.bank:0;
    case 139:{
        const struct StairPath *s=step_path(step_entry(b&65535,(b>>16)*.01f),c*.01f);
        return s?s->node:0;
    }
    case 140:
        if(b==1)return floor_check(a,11,12,13);
        if(b==2)return allow(a,1,137,c);
        if(b==3)return allow(a,1,138,c);
        if(b==4||b==5)return allow(a,1,b,c);
        if(b==6){stop_air(a,true);return air.live;}
        return stair.actor==a?stair.path->node:0;
    case 141:
        /* The world fixture has a real W12 table and local roster.
           Supply a GU contact or initial flight, never a climb result. */
        if(b==1)wall_watch(a);
        if(b==2)return wall_bound(a)?wall.phase->node:0;
        if(b==3)return allow(a,1,42,c);
        if(b==4){sync_recovery(a);return recovery_hold.actor==a;}
        if(b==5){
            if(!field_move(a,c,0,0,false))return 0;
            impulse(a,H(a,0xfec),0.f,5.f,-.4f,0.f);
            return node;
        }
        if(b==6)return (wall.kick?1:0)|(wall.actor==a?2:0)|(air.live?4:0)|(bound(a)?8:0);
        if(b==7)return wall_intercept(a,node,(float)c,0);
        return wall.actor==a?wall.phase?wall.phase->node:wall.entry:0;
    case 142:
        if(b==1)return pace_play(a,c,0,0,0,0)?pace_current(a):0;
        if(b==2)return field_move(a,c,0,0,false)?node:0;
        if(b==3){
            pad_state.read=true;pad_state.spent=false;
            pad_state.held=U(pad(),0x1d0);pad_state.edge=c;
            tick(a,11,12,13);return node;
        }
        if(b==4)return (slope.actor==a)|((slope_loan.actor==a)<<1)|
                       (air.live<<2)|(bound(a)<<3);
        if(b==5){clear(a);return node;}
        return node;
    case 119:{
        /* Return the row actually selected by the release-side resolver.
         * Each input, timing and book comes from the independent reader. */
        unsigned src=b&8191,key=(b>>13)&255;
        int side=(int)((b>>21)&3)-1;
        struct Input in={key,{0,side,(b>>23)&1}};
        struct Choice p={(b>>24)&1,(b>>25)&1,(b>>26)&1,(b>>27)&1,(b>>28)&1,
                         (b>>29)&1,false,(b>>30)&1,(c>>16)&3,(c>>18)&3};
        float frame=(c&65535)*.25f;
        const struct Command *edge=travelling(src)?field_gate(src,key,frame,(c>>20)&1):
                                                  find_edge(move(src),frame,in,p);
        if(!edge)return 0;
        unsigned to=travelling(src)?edge->to:resolve(src,edge->to,side,p);
        return ((1u+(unsigned)(edge-commands))<<16)|to;
    }
    default:return 0;
    }
}
