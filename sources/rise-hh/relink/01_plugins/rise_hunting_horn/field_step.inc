static bool can_pay(Word a,unsigned id){
    return F(a,0x13e0)>=.2f*move(id)->cost;
}
static bool play_edge(Word held,Word edge){
    Word combo=split_keys?shoulder():(shoulder()|X|A);
    return !(held&ZL)&&rise_recovery_edge(held|edge,edge,combo);
}
static unsigned field_input(Word a,Word held,Word edge,float *frame,struct Aim *aim){
    if((held&ZL)||chord.key){
        struct Input in={0};
        if(!command(a,frame,&in))return 0;
        *aim=in.aim;
        switch(in.key){
        case KEY_WIRE_X:return FIELD_UP;
        case KEY_WIRE_A:return FIELD_FORWARD;
        case KEY_AIM:return FIELD_AIM;
        case KEY_SWAP:return FIELD_SWAP;
        default:return 0;
        }
    }
    if(!edge)return 0;
    *aim=stick(a);
    if(play_edge(held,edge))return FIELD_PLAY;
    if(edge&X)return FIELD_DRAW;
    if(edge&ROLL)return FIELD_ROLL;
    if(edge&A)return field.holding?FIELD_DROP:FIELD_HANG;
    return 0;
}
static bool field_swap(Word a,bool running){
    unsigned id=running?2932+page:page?2934:2926;
    return start_field(a,id,10,true,false,0);
}
static bool field_draw(Word a,unsigned kind,struct Aim aim,unsigned branch){
    unsigned id;
    if(air.live||B(a,0x2505)==2){
        id=4031;
    }else if(kind==FIELD_PLAY)id=echo?4029:4028;
    /* Step and sliding X go straight to atk_start (4 -> 4005).
       Only a draw with a Stick condition can choose wp_on (2). */
    else if(!aim.moving&&branch!=223&&branch!=471&&branch!=753&&branch!=905){
        pad_state.spent=true;finish(a,1,1);return true;
    }else id=4005;
    if(!start_field(a,id,10,true,aim.moving,aim.yaw))return false;
    if(id==4005)moving_draw_grip(a);
    return true;
}
static bool field_roll(Word a,unsigned id,struct Aim aim){
    if(!can_pay(a,id))return false;
    if(!start_field(a,id,6,true,aim.moving&&(id==5||id==443),aim.yaw))return false;
    if(id==443)motion_impulse(a);
    return true;
}
/* In the common locomotion graph, a run's drawing attack has a
   lead-in. Preserve just its pending edge through an immediate stop.
   A pivot uses independent windows for the drawing attack and roll. */
static struct {
    Word actor;
    unsigned area,origin,key,index;
    struct Aim aim;
    float left;
} pace_press;
/* Invalidate the request only. L or a lost controller must not end
   an ongoing wire pull, hang, dive or ordinary animation. */
static void discard_field_input(void){
    pace_press.key=field.pending=0;
    recovery.remaining=0.f;
}
static unsigned pace_wait_index(unsigned mid,unsigned key){
    if(key==FIELD_DRAW){
        if(pace_family(mid)<2)return 0;
        if(mid==2016||mid==2041||pace_roll_exit(mid))return 1;
    }
    if(key==FIELD_ROLL&&(mid==2016||mid==2041||pace_roll_exit(mid)))return mid==2016?2:3;
    return ARRAY_SIZE(pace_edges);
}
static bool pace_waiting(Word a){
    if(!pace_press.key||pace_press.actor!=a||!a||blocked())return false;
    unsigned mid=pace_current(a);
    if(!mid||B(a,0x1054)!=pace_press.area)return false;
    return mid==pace_press.origin||(!pace_press.index&&
           (mid==2014||pace_family(mid)<2||pace_run(mid)||pace_dash(mid)));
}
static bool pace_defers(Word a,unsigned g,unsigned n){
    unsigned key=pace_waiting(a)?pace_press.key:0;
    if(!key&&pad_state.spent&&pad_state.rejected&&pad_state.origin&&
       pace_current(a)==pad_state.origin)key=pad_state.rejected;
    return (key==FIELD_DRAW&&(g==16||(g==1&&n>=1&&n<=3)))||
           (key==FIELD_ROLL&&g==1&&n==6);
}
static void pace_input_tick(Word a,float dt){
    if(!pace_press.key)return;
    if(!pace_waiting(a))pace_press.key=0;
    else if(dt>0.f)pace_press.left-=dt;
}
static bool pace_gated(Word a,unsigned *key,struct Aim *aim){
    if(*key||chord.key)pace_press.key=0;
    if(!*key&&!pace_press.key)return false;
    unsigned mid=pace_current(a);
    float f=F(a,0x500);
    if(pace_press.key){
        if(!pace_waiting(a)){pace_press.key=0;return false;}
        if(mid==pace_press.origin?f<pace_edges[pace_press.index].begin:pace_press.left>0.f)
            return true;
        *key=pace_press.key;*aim=pace_press.aim;pace_press.key=0;
        if(*key==FIELD_DRAW&&mid==2014&&H(a,0x1410)<50)aim->moving=false;
        TRACE("[hh] pace input=%u mid=%u fire100=%d",*key,mid,(int)(f*100));
        return false;
    }
    unsigned index=pace_wait_index(mid,*key);
    if(index>=ARRAY_SIZE(pace_edges)||!aim->moving)return false;
    float remaining=pace_edges[index].begin-f;
    if(remaining<=0)return false;
    if(remaining<=pace_edges[index].pre){
        pace_press.actor=a;pace_press.key=*key;pace_press.aim=*aim;
        pace_press.origin=mid;pace_press.area=B(a,0x1054);pace_press.index=index;
        pace_press.left=remaining;
    }
    TRACE("[hh] pace input=%u mid=%u sample100=%d buffer=%u",*key,mid,(int)(f*100),pace_press.key);
    return true;
}
static bool field_ground(Word a){
    Word held,edge;
    if(!sample(&held,&edge)||pad_state.spent||B(a,0x31e0))return false;
    float f=0;
    struct Aim aim={0};
    unsigned key=field_input(a,held,edge,&f,&aim);
    if(pace_gated(a,&key,&aim)){
        /* W12 walk and GU's requested action may observe one pad edge
           more than once. Let the walk keep advancing, but never retry
           a too-early X or B as a GU draw/roll in this sample. */
        if(key){
            pad_state.spent=true;
            pad_state.origin=pace_current(a);
            pad_state.rejected=pace_press.key?0:key;
        }
        return false;
    }
    if(!key)return chord.key!=0;
    if(key==FIELD_SWAP)return field_swap(a,H(a,0x2506)==2&&H(a,0x1410)>=50);
    if(key<=FIELD_AIM){
        return start_cast(a,key-FIELD_UP)||!pad_state.giveback;
    }
    if(key==FIELD_DRAW||key==FIELD_PLAY)return field_draw(a,key,aim,0);
    if(key==FIELD_ROLL&&aim.moving){
        /* GU must judge the emergency evade. Request 1/36 keeps its
           native initializer, including endurance and status effects. */
        if(H(a,0x2506)==2&&H(a,0x250a)==13)return false;
        return field_roll(a,5,aim);
    }
    return false;
}
static bool field_hang(Word a){
    if(!start_field(a,653,6,true,false,0))return false;
    field.holding=true;
    impulse(a,H(a,0xfec),0,0,0,0);
    TRACE("[hh] hold start=%u floor=%d y=%d",node,(int)F(a,0x10f0),(int)F(a,0x44));
    return true;
}
#include "slope.inc"
static bool land_field(Word a){
    bool run=H(a,0x1410)>=50;
    unsigned id=land_node(node,run,field.pulling,field.kind,field.airborne,air.age,field.age-field.release);
    unsigned source=slope_landing_source();
    float carry=slope.actor==a?slope.speed:0.f;
    TRACE("[hh] field land=%u to=%u duration=%u floor=%d y=%d",node,id,(unsigned)air.age,
          (int)F(a,0x10f0),(int)F(a,0x44));
    stop_air(a,true);reset_field();
    if(source&&slope_try(a,source,0.f,wall_buttons(),carry))return node==904&&bound(a);
    return field_move(a,id,0,(id==1883||id==1885)?4:6,false);
}
static void field_resume(Word a,bool run){
    if(run&&!blocked())face(a,intent(a,false));
    finish(a,run&&!blocked()?2:1,0);
}
static const struct PaceRoute *resume_route(unsigned id,float f,float last,unsigned mag,bool fast){
    if(mag<50)return 0;
    for(unsigned i=0;i<ARRAY_SIZE(pace_routes);i++){
        const struct PaceRoute *e=pace_routes+i;
        if(e->from!=id)continue;
        if(e->key){
            if(f<e->begin||(e->key==1&&!fast)||(e->key==2&&mag<110)||
               ((e->key==3||e->key==6)&&mag>=110))continue;
        }else if(f<(e->cut?e->cut:last))continue;
        return e;
    }
    return 0;
}
static bool field_join(Word a,float f,float last,bool fast){
    const struct PaceRoute *e=resume_route(node,f,last,H(a,0x1410),fast&&F(a,0x13e0)>0.f);
    if(!e)return false;
    unsigned n=e->to==67?9:e->to==1828||e->to==1844?2:1;
    if(e->to!=67&&e->to!=68)face(a,intent(a,false));
    TRACE("[hh] join=%u src=%u f100=%d first=%u mix=%u",e->to,node,(int)(f*100),e->entry,e->mix);
    finish_to(a,2,n,e);
    return true;
}
static void field_follow(Word a,float f,float last,Word held){
    bool run=H(a,0x1410)>=50&&!blocked();
    bool fast=run&&(held&R);
    /* Keep a buffered action ahead of a competing Stick transition,
       without extending the underlying motion. */
    if((field.pending||(chord.key&&chord.origin==node))&&f<lengths[move(node)->clip]-1)return;
    if(run&&((node==5&&f>=39&&f<=46)||(node==1891&&f>=30&&F(a,0x500)<30)||
                             (node==1912&&f>=30&&f<=34))){
        int angle=(int16_t)(intent(a,false)-H(a,0xfec));
        unsigned id=field_turn(node,F(a,0x500),f,angle,fast);
        if(id){
            unsigned blend=id==1911?0:(id==1905||id==1906)?4:10;
            TRACE("[hh] field turn=%u from=%u f100=%u angle=%d",id,node,(unsigned)(100*f),angle);
            field_move(a,id,0,blend,false);return;
        }
    }
    if(fast&&node!=33&&node!=34&&slope_try(a,node,f,held,0.f))return;
    if(run&&field_join(a,f,last,fast))return;
    if(f>=last)field_resume(a,run);
}
static bool field_request(Word a,unsigned key,struct Aim aim,const struct Command *gate){
    unsigned id=node;
    if(key>=FIELD_UP&&key<=FIELD_AIM)return start_cast(a,key-FIELD_UP);
    /* Post-slide turns share the running bridge even after releasing
       the stick. Use the accepted FSM edge, including buffered input. */
    if(key==FIELD_SWAP)return (gate->to==2935||gate->to==2936)&&field_swap(a,gate->to==2936);
    if(key==FIELD_DRAW||key==FIELD_PLAY){
        /* These intermediate states inspect the lever when they
           actually run. The parent command may have been buffered. */
        if(!gate->turn){
            /* On landing, 1889 checks Neutral and 1915 always draws
               into recital. Neither supplies a turn. Running landing
               1891 has its own angle event on the command instead. */
            if(gate->to==1889||gate->to==1915){
                aim.moving=H(a,0x1410)>=50;
                aim.yaw=H(a,0xfec);
            }else{
                /* 283 -> 281 (air) and 905/906 (slide) request
                   NowLeverToTarget. 125 -> 4 limits it to 90 deg. */
                aim=stick(a);
                if(gate->to==125&&aim.moving)
                    aim.yaw=turn_heading(H(a,0xfec),aim.yaw,2,90);
            }
        }
        return field_draw(a,key,aim,gate->to);
    }
    if(key==FIELD_HANG&&air.live)return field_hang(a);
    if(key!=FIELD_ROLL)return false;
    if(gate->key==152)return gate->to==463&&slope_jump(a,gate->blend);
    if(gate->to==10){
        /* The two stationary landings branch to root.sit. On the
           sheathed roll its separate Cmd32 requires a neutral stick.
           Let GU start crouching and handle the Bleeding timer. */
        if(air.live||drawn(a)||B(a,0x2505)||(gate->key==32&&aim.moving))return false;
        pad_state.spent=true;
        finish(a,1,23);
        return true;
    }
    if(swap_id(id)){
        int side=aim.moving?aim.side:stick(a).side;
        return field_roll(a,resolve(id,2927,side,skill_set(a)),aim);
    }
    if(!air.live)return field_roll(a,5,aim);
    if(!aim.moving&&H(a,0x1410)>=50)aim=stick(a);
    return aim.moving&&field_roll(a,443,aim);
}
#include "dive.inc"
static void field_step(Word a,const struct Move *m,float f,float dt){
    field.age+=dt;
    if(air.live)air.age+=dt;
    if(slope.actor==a&&(node==463||node==462)){
        slope.speed-=dt*slopeFlySubSpeed/60.f;
        if(slope.speed<1.f)slope.speed=1.f;
    }
    if(dive_step(a,m,f,dt))return;
    if(air.live&&!field.holding&&!casting(node)&&!recovering(node)&&air.age>1&&touched(a)){
        if(!land_field(a))return;
        m=move(node);f=0;
    }
    if(node==437){wall_plant(a,f,dt);return;}
    unsigned last=m->end?m->end:lengths[m->clip]-1;
    if(node==2932||node==2933){
        if(f>=last)field_move(a,m->target,m->entry,m->blend,false);
        return;
    }
    Word held=0,edge=0;
    if(!sample(&held,&edge)||pad_state.spent)held=edge=0;
    struct Aim aim={0};
    float start=f;
    unsigned key=field_input(a,held,edge,&start,&aim);
    if(casting(node)||recovering(node)){
        if(f+10>=last&&key==FIELD_DRAW){
            field.pending=key;field.aim=aim;
        }
        if(recovering(node)){
            if(f<20&&H(a,0x1410)>=50)face(a,intent(a,false));
            if(f>=last&&field_move(a,m->target,0,m->blend,false))motion_impulse(a);
            return;
        }
        if(node==488&&f>WIRE_WAIT_LIFT_START){
            float rise=(wire_wait_height(f)-wire_wait_height(f-dt))/dt;
            if(!air.live)impulse(a,H(a,0xfec),rise,0,0,0);
            else F(a,0x1014)=rise;
        }
        if(node==811&&!air.live&&f>=6)impulse(a,H(a,0xfec),6.5f+.14f*dt,.6f,-.28f,0);
        if(f>=last)pull(a);
        return;
    }
    if(field.pulling)pull_physics(a,dt);
    unsigned lookup=field.pulling&&field.age>=field.release?
                    pull_node(field.kind,field.airborne,true):node;
    if(air.live&&!field.holding&&fall_timeout(a,lookup,dt,480.f)){
        TRACE("[hh] field timeout=%u guard=%u age=%u",lookup,air.guard,(unsigned)air.fall_age);
        finish(a,4,1);return;
    }
    if(key){
        field.pending=0;
        if(field_gate(lookup,key,start,field.pulling)){
            field.aim=aim;field.pending=key;
        }
    }
    if(slope_priority(a,f,field.pending))return;
    bool drop=false;
    if(field.pending){
        const struct Command *c=field_gate(lookup,field.pending,f,field.pulling);
        unsigned want=field.pending;
        if(!c)field.pending=0;
        else if(f>=c->begin&&!awaiting_shelf(a,m,f)){
            /* A buffered dodge is consumed on its first eligible
               tick. A failed debit cannot turn into a later dodge. */
            field.pending=0;
            struct Aim current=field.aim;
            if(c->turn&&(want==FIELD_DRAW||want==FIELD_PLAY||want==FIELD_ROLL))
                current=transition_aim(a,c,current,node);
            TRACE("[hh] field input=%u src=%u gate=%u f100=%u to=%u start=%u",want,node,lookup,
                  (unsigned)(f*100),c->to,c->begin);
            if(field_request(a,want,current,c)||!bound(a))return;
            if(field.holding&&want==FIELD_DROP)drop=true;
            if(field.holding&&want==FIELD_ROLL&&!current.moving&&H(a,0x1410)<50){
                /* A neutral B follows the same release gate as A. The
                   directional dodge is eligible earlier than the drop. */
                const struct Command *release=field_gate(lookup,FIELD_DROP,f,false);
                drop=release&&f>=release->begin;
            }
        }
    }
    if(air.live&&!field.holding&&wall_intercept(a,lookup,f,held|edge))return;
    if(field.holding){
        /* Cmd40 tests animation F30. MOT1062 starts at F1, so the
           elapsed timer is only 29 then. The separate timeout follows
           the manual exits in both the start and loop states. */
        bool timeout=!drop&&field.age>=600;
        if(timeout||drop){
            /* 659 tests the swing frame, including a fresh motion
               clock on loop 654. Stick direction belongs to 443. */
            unsigned next=timeout?662:hang_release_node(f);
            TRACE("[hh] hold end=%u age=%u timeout=%u f100=%u",next,(unsigned)field.age,timeout,(unsigned)(f*100));
            if(start_field(a,next,6,!timeout,false,0))motion_impulse(a);
            return;
        }
        if(node==653&&f>=last)field_move(a,654,0,10,false);
        return;
    }
    if(slope_ground(node)){
        /* Releasing sprint to form a wire chord must not consume the
           first edge as a slide exit. Never extend the motion itself. */
        if((field.pending||(chord.key&&chord.origin==node))&&f<last)return;
        slope_follow(a,f,last,dt,wall_buttons());return;
    }
    if(sheathed_step(node)&&node!=751){
        field_follow(a,f,last,held);return;
    }
    if(field_landing(node)||sheathed_roll(node)||swap_id(node)){
        if(try_step(a,node,f))return;
        field_follow(a,f,last,held);return;
    }
    if(f<last)return;
    unsigned next=lookup!=node?lookup:m->target;
    if(next&&next!=node&&travelling(next)){
        unsigned start=m->entry;
        /* 452 -> 453 carries F104, two complete periods of MOT80. */
        if(next==453)start%=lengths[move(453)->clip]-1;
        if(field_move(a,next,start,m->blend,false)&&next==462&&slope.actor==a&&slope.speed<slopeStartSpeed)
            slope.speed=slopeStartSpeed;
    }
}
