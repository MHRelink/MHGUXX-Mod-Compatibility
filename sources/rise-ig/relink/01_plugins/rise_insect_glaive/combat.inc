/* GU has two independent hunter work records. The 2nd one matters even
   with a single weapon, in the overlapping sweeps of Advancing Roundslash. */
static struct Contact {
    unsigned id,index,pose,count,area;
    Word gear,table,shape,resource,motion;
    Word seen[12];
    bool live;
} contacts[2];
static unsigned next_strike,bounce;
static struct GlaiveRecoil {Word actor,target;unsigned move,row,id,area;} w13_recoil;
static float playback(unsigned id){
    return move_rates[id<ARRAY_SIZE(move_index)?move_index[id]:0];
}
static struct SlideState {
    Word actor,pool,gear,resource,row;
    unsigned area,leaf,cell;
    float speed,applied,distance,age,level,slow,x,z;
} slide_state;
static bool slide_link(Word a){
    return a&&a==owner&&a==slide_state.actor&&node==slide_state.leaf&&
           active==slide_state.cell&&bank==slide_state.pool&&B(a,0x1054)==slide_state.area&&
           U(a,0x13c4)==slide_state.gear&&U(a,0xf18)==slide_state.resource&&
           bound(a)&&slide_state.row==U(bank,8+4*active);
}
static float move_speed(void){
    if((node==915||node==916)&&slide_state.leaf==node&&slide_state.applied>0.f)
        return slide_state.applied;
    return playback(node);
}
static void release_speed(Word a){
    if(!active||a!=owner||!a||U(a,0)!=base+VT||U(a,0x13c8)||H(a,0x4b4)!=0x500+active)return;
    if((node==915||node==916)&&!slide_link(a))return;
    float rate=move_speed();
    if(rate==1.f)return;
    if(F(a,0x14b0)==rate)F(a,0x14b0)=1.f;
    if(F(a,0x50c)==rate)F(a,0x50c)=1.f;
}
static Word work_at(Word a,unsigned i){return a+0x3020+0xb8*i;}
static bool weapon_work(Word a,Word h){
    return U(h,0xc)==a&&U(h,0x70)==a&&!B(h,0x10)&&B(h,0x6d)==1&&
           B(h,7)==B(a,0x1054)&&U(h,0x84)&&U(h,0x84)==U(a,0x319c);
}
static bool registered_hit(Word a,Word h,const struct Contact *c){
    return c->live&&c->id==H(h,0x34)&&c->area==B(a,0x1054)&&
           c->table==U(h,0x84)&&c->shape==U(h,0x88)&&weapon_work(a,h);
}
static bool ours(Word a,Word h,const struct Contact *c){
    return c->gear==U(a,0x13c4)&&registered_hit(a,h,c);
}
static void disable_work(Word h){
    B(h,5)=0;U(h,0x30)&=~0x100u;F(h,0x60)=0;
}
static void retire(Word a,unsigned ch){
    Word h=work_at(a,ch);
    if(ours(a,h,contacts+ch)&&B(h,5))disable_work(h);
    contacts[ch].live=false;
}
/* One host.frame can observe only the equipment pointer detached. This
   is a close-only path. Never credit a contact or run the normal motion
   cleanup on an actor without gear, and never touch a replacement work. */
static void retire_detached(Word a){
    if(!a||a!=owner||U(a,0)!=base+VT||U(a,0x13c8)||U(a,0x13c4)||!bound(a))return;
    Word motion=U(a,0xf18);
    if(!motion||!bank||U(motion,0x64)!=bank||H(bank,6)!=BANK_COUNT)return;
    release_speed(a);
    for(unsigned ch=0;ch<2;ch++){
        const struct Contact *c=contacts+ch;
        Word h=work_at(a,ch);
        if(c->gear&&c->motion==motion&&B(h,5)&&registered_hit(a,h,c)&&
           c->resource&&U(c->table,0x64)==c->resource)disable_work(h);
    }
}
static bool carry(unsigned prev,unsigned dest){
    return (prev==4052&&(dest==4053||dest==4058))||
        (prev==4083&&(dest==4084||dest==4085))||
        (prev==4094&&(dest==4092||dest==4085))||
        ((prev==4084||prev==4092)&&dest==4085)||
        (prev==4137&&dest==4138)||(prev==4065&&dest==4067);
}
static void end_hits(Word a,unsigned dest){
    if(!carry(node,dest))for(unsigned i=0;i<2;i++)retire(a,i);
    w13_recoil.actor=0;
    next_strike=bounce=0;
}
static unsigned shape_at(const struct Contact *c,float f){
    const struct Strike *s=strikes+c->index;
    unsigned index=(unsigned)clampf(f,0.f,length[clip]-1);
    if(c->pose==clip)return shape_frame[s->shape+index];
    for(unsigned i=0;i<ARRAY_SIZE(carry_pose);i++){
        const struct CarryPose *e=carry_pose+i;
        if(e->target==node&&e->request==s->req)
            return e->close&&f>=e->close?0:shape_frame[e->offset+index];
    }
    return 0;
}
static void move_hits(Word a,float f,bool changed){
    for(unsigned i=0;i<2;i++){
        struct Contact *c=contacts+i;
        Word h=work_at(a,i);
        if(!c->live)continue;
        if(!B(h,5)||!ours(a,h,c)){c->live=false;continue;}
        const struct Strike *s=strikes+c->index;
        unsigned shape=shape_at(c,f);
        if(!shape){retire(a,i);continue;}
        if(changed&&(U(h,0x30)&0x100u))U(h,0x74)=call(0x53a058,a,0,0,0);
        if(!changed&&c->pose==clip&&f>=s->start+s->len){retire(a,i);continue;}
        U(h,0x88)=c->shape=shape;
    }
}
#include "../rise_common/draw_work.h"
static Word draw_owner;
/* PlayerAttackAttr.Batto on the four draw starters. The other requests
   of the same roundslash and enhanced airborne loop are not draw hits. */
static bool draw_cut(Word a,unsigned req){
    if(a!=draw_owner||a!=owner||!bound(a))return false;
    return (node==4047&&req==3)||(node==4148&&req==15)||
           (node==4052&&req==5)||(node==4055&&req==36);
}
static void register_hit(Word a,unsigned index,float f,float left){
    const struct Strike *s=strikes+index;
    if(s->req==52)return; /* sensor only, never a zero-MV damaging packet */
    unsigned ch=node==4148&&s->work==1;
    bool mark=s->req==6||s->req==33;
    bool jump=air.live&&B(a,0x2505)==2&&!mark;
    bool slash=s->req==49||s->req==50;
    Word h=work_at(a,ch);
    struct Contact *c=contacts+ch;
    retire(a,ch);
    bool batto=!ch&&draw_cut(a,s->req);
    /* GU W13 rows 2 (draw) and 6 (jump) have the native negative stun
       field for Punishing Draw. Keep row 3 for ordinary ground slashes. */
    rise_build_weapon_work(a,ch,mark?5:jump?6:batto?2:3,batto);
    if(!B(h,5)||!weapon_work(a,h)||!hit_actor(a,U(a,0x13c4)))return;
    c->id=H(h,0x34);c->index=index;c->pose=clip;c->live=true;c->count=0;
    c->gear=U(a,0x13c4);c->area=B(a,0x1054);c->table=U(h,0x84);
    c->resource=U(c->table,0x64);c->motion=U(a,0xf18);
    U(h,0x88)=c->shape=shape_at(c,f);
    unsigned stage=jump?dances:0;
    float rate=s->req==19?dive_mv[stage]:air_mv[stage];
    H(h,0x38)=(uint16_t)(s->mv*rate+.5f);
    /* These four physical requests have zero base KO and exhaust.
       Preserve GU's skill-dependent contribution for draw hits. */
    if(!batto){B(h,0x56)=s->ko;B(h,0x59)=s->exhaust;}
    B(h,0x57)=0;
    if(!s->sharp)U(h,0x30)|=0x08000000u;
    else U(h,0x30)&=~0x08000000u;
    bool elem=(U(h,0x48)&0x2f0u)!=0;
    float bonus=elem?air_element[stage]:air_status[stage];
    F(h,0x94)*=.01f*(elem?s->element:s->status)*bonus;
    if(!s->status){U(h,0x48)&=~0x3000fu;U(h,0x4c)&=~8u;}
    F(h,0x98)*=.01f*s->part;
    B(h,0x6c)=s->stop>1?s->stop:0;
    if(slash||s->len<=6)U(h,0x30)&=~8u;
    F(h,0x5c)=0;
    float step=delta(a);
    if(U(h,0x30)&0x200)step*=move_speed();
    else left/=move_speed();
    F(h,0x60)=left+step;B(h,5)=1;
    TRACE("[ig] cut n=%u req=%u ch=%u id=%u mv=%u shape=%u f100=%u stage=%u",node,
        s->req,ch,c->id,H(h,0x38),U(h,0x88),(unsigned)(f*100),stage);
}
static void hits(Word a,float f,bool changed){
    const struct Move *m=move(node);
    move_hits(a,f,changed);
    while(next_strike<m->count){
        unsigned index=m->hit+next_strike;
        const struct Strike *s=strikes+index;
        if(f<s->start)break;
        next_strike++;
        float left=s->start+s->len-f;
        if(left>0)register_hit(a,index,f,left);
    }
}
/* GU +16b15c admits live records first (+169328). The callback can
   follow a close inside that same pass. Preserve only that registration
   and require a new result from +169d44, never an old +b4 left at rest. */
struct HitStamp {
    Word source,gear,table,shape,target,part;
    unsigned id,area,kind;
};
static const struct HitStamp *weapon_pass;
/* Native +94 can re-enter us while a downstream handler is running.
   The current hunter may still be valid after a roster, stage, equipment
   or archive handoff. Only the pass that observed this binding owns the
   result. A zero manager forwards the whole call, including nested +94. */
static const struct PassOrigin {
    Word manager,actor,stage,roster,index,world,gear,motion,table,shape;
} *collision_world;
static bool same_pass(Word a){
    const struct PassOrigin *s=collision_world;
    if(!s||!s->manager||s->actor!=a||U(base,0x1857830)!=s->manager||
       U(base,0x188ca48)!=s->stage||U(base,0x1885b58)!=s->roster||
       U(s->stage,0x30)!=s->index||U(base,0x21270e0)!=s->world)return false;
    return U(a,0x13c4)==s->gear&&U(a,0xf18)==s->motion&&
           U(a,0x319c)==s->table&&U(s->table,0x64)==s->shape;
}
static void capture_hit(struct HitStamp *s,Word a,Word source,Word h){
    s->source=0;
    if(!B(h,5)||F(h,0x5c)>0.f)return;
    s->source=source;s->gear=U(a,0x13c4);s->area=B(a,0x1054);
    s->table=U(h,0x84);s->shape=U(h,0x88);s->id=H(h,0x34);
    s->kind=B(h,0xb4);s->part=U(h,0xac);s->target=U(h,0xb0);
}
static bool new_result(const struct HitStamp *s,Word a,Word source,Word h){
    return s->source==source&&s->id==H(h,0x34)&&s->area==B(a,0x1054)&&
           s->gear==U(a,0x13c4)&&s->table==U(h,0x84)&&s->shape==U(h,0x88)&&
           B(h,0xb4)==1&&U(h,0xac)&&U(h,0xb0)&&
           (s->kind!=1||s->target!=U(h,0xb0)||s->part!=U(h,0xac));
}
static void igv_mark_contact(Word a,Word h);
static Word struck(Word a,Word h,Word target,Word kind){
    if(!a||a!=owner||kind!=1||!target||!h||
       (collision_world&&!same_pass(a))||
       !bound(a)||B(h,0xb4)!=1||
       !U(h,0xac)||U(h,0xb0)!=target)return call(0x6bbd8,a,h,target,kind);
    unsigned ch=h==work_at(a,0)?0:h==work_at(a,1)?1:2;
    if(ch<2&&ours(a,h,contacts+ch)&&hit_actor(a,contacts[ch].gear)&&
       (weapon_pass?new_result(weapon_pass+ch,a,a,h):B(h,5)!=0)){
        struct Contact *c=contacts+ch;
        unsigned i=0;
        while(i<c->count&&c->seen[i]!=target)i++;
        if(i==c->count&&i<ARRAY_SIZE(c->seen)){
            c->seen[c->count++]=target;
            if(!ch)w13_recoil=(struct GlaiveRecoil){a,target,node,c->index,c->id,B(a,0x1054)};
            unsigned req=strikes[c->index].req;
            if(node==4154&&req==33)igv_mark_contact(a,h);
            if(extract_stock.actor==a){
                const struct KinAct *assist=kin_action(node);
                if(assist)extract_progress(a,h,assist->mot);
            }
            if(c->count==1){
                glaive_contact_view(a,req);
                ig_pad_contact(a,c->index,req);
            }
            TRACE("[ig] hit n=%u req=%u id=%u target=%x part=%u zone=%u hp=%d stage=%u pos=%d,%d,%d",
                node,req,c->id,target,B(U(h,0xac),8),B(U(h,0xac),6),(int)U(target,0x17b0),dances,
                (int)F(h,0x20),(int)F(h,0x24),(int)F(h,0x28));
            if(c->count==1)follow_contact(a,target,req,h);
            if((req==12||req==43||req==47)&&aerial_count<AERIAL_LIMIT){
                bounce=4134;
                if(req==43&&enhanced_finish(node)&&!aerial_count&&c->count==1){
                    return_path.target=target;return_path.uid=U(target,0x1428);
                    return_path.pose=U(target,0x494);return_path.map=U(target,0x498);
                    return_path.reverse=H(a,0xfec)+32768;
                    return_path.valid=true;
                }
            }
            if(req==49||req==50){
                kin_harvest(a,target,U(h,0xac));
                if(aerial_count<AERIAL_LIMIT&&slashes<=SLASH_LAST_INDEX)bounce=4105;
            }
        }
    }
    return call(0x6bbd8,a,h,target,kind);
}
#include "../rise_charge_blade/redirection_recovery.h"
typedef Word (*ContactPass)(Word);
static ContactPass native_collision;
#include "w13_pulses.inc"
#include "w13_powder_touch.inc"
static void scroll_light(Word a,bool counter);
static bool automatic,swap_pending;
static unsigned defense_area;
static bool swap_id(unsigned id){return id==2954||id==2955||id==2943||id==2951||id==2949||id==2950;}
static bool counter_open(Word a){
    if(!bound(a)||defense_area!=B(a,0x1054)||defense_area==255||B(a,0x2505)||
       blocked()||(int16_t)H(a,0x13d6)<=0)return false;
    float f=F(a,0x500);
    return (swap_pending&&swap_id(node)&&f>=0&&f<17)||(node==4148&&f>=40&&f<66);
}
static Word incoming(Word m,Word a,unsigned old){
    if(old>=20||!B(a,0x31e0)||B(a,0x31e8)!=(old+1)%20||(int16_t)H(a,0x321c)<0)return 0;
    unsigned kind=B(a,0x3216);
    if((kind>=25&&kind<=29)||kind==58||kind==67||kind==68||kind==70)return 0;
    unsigned req=H(a,0x31ea + old*2),tag=H(a,0x3214);
    Word h=U(m,0x2020),match=0;
    for(unsigned i=0;h&&i<512;i++,h=U(h,0x2c)){
        if(h<0x200000||h>=0xff000000||(h&3))return 0;
        if(H(h,0x34)!=req||H(h,0x36)!=tag||B(h,7)!=defense_area)continue;
        if(!U(h,0xc)||U(h,0xc)==a||(B(h,0x10)!=1&&B(h,0x6e)!=1)||B(h,0x3a)==65)return 0;
        if(match&&U(match,0xc)!=U(h,0xc))return 0;
        match=h;
    }
    return h?0:match;
}
static Word local_collision(Word manager,Word a){
    if(recall.waiting)tune_recall(a);
    bool sliding=glide.insect&&glide_capture(a);
    bool casting=!sliding&&awake.thrown&&ready_throw_work(a);
    bool joint=!sliding&&!casting&&pair.active&&kin_current(a)&&kin_our_hit(a);
    bool charged=!sliding&&!casting&&!joint&&quick.mode&&quick_prepare(a);
    bool powder=!joint&&!sliding&&!charged&&dust.actor==a&&manager==U(base,0x1857830)&&
        dust_source(a,dust.kin,casting);
    if(dust.actor==a)dust_touch(a,manager);
    bool counter=counter_open(a)&&!B(a,0x31e0);
    if(!joint&&!sliding&&!casting&&!charged&&!powder&&!counter&&!contacts[0].live&&!contacts[1].live)
        return pulse_pass(manager);
    struct HitStamp pass[2],shell;
    for(unsigned i=0;i<2;i++){
        Word h=work_at(a,i);
        pass[i].source=0;
        if(ours(a,h,contacts+i))capture_hit(pass+i,a,a,h);
    }
    Word k=joint?pair.kin:sliding?glide.insect:casting?awake.insect:charged?quick.kin:powder?dust.kin:0;
    Word h=k+0x13a8;
    unsigned phase=k?U(k,0x15bc):0;
    if(k)capture_hit(&shell,a,k,h);
    unsigned before=B(a,0x31e8),prev=node;
    const struct HitStamp *outer=weapon_pass;
    weapon_pass=pass;
    Word out=pulse_pass(manager);
    weapon_pass=outer;
    if(a!=owner||prev!=node||!same_pass(a)||ig_locked(a))return out;
    if(k&&shell.source&&hit_actor(a,shell.gear)&&throw_owner(a,k)&&phase==U(k,0x15bc)&&
       throw_work(k,h)&&new_result(&shell,a,k,h)){
        if(powder)dust_contact(a,k,casting);
        if(joint)kin_contact(a);
        else if(sliding)glide_contact(a);
        else if(casting)throw_contact(a);
        else if(charged)quick_contact(a,k);
    }
    if(!counter||!counter_open(a)||!incoming(manager,a,before))return out;
    unsigned dest=prev==4148?4134:2947;
    automatic=true;
    bool entered=play(a,dest,0,10,false);
    automatic=false;
    if(entered&&bound(a)&&node==dest){
        B(a,0x31e0)=0;
        contact_pose(a);
        if(dest==2947){
            ig_sound_counter(a);
            apply_page(!page);
            scroll_light(a,true);
            unsigned i=refund_redirection_bug(bug_left,bug_max,3);
            if(i<3){
                ig_wrist.inbound[i]=0.f;
                if(bug_left[i]<=0){
                    wirefall_slots&=~(1u<<i);
                    /* ig_sound_counter already owns this one-shot. */
                    wrist_ready|=1u<<i;
                }
            }
        }
        TRACE("[ig] counter from=%u to=%u page=%u hp=%u",prev,dest,page,H(a,0x13d6));
    }
    return out;
}
static Word collision(Word manager){
    Word a=owner;
    struct PassOrigin local={0};
    /* Guard the whole pass. Re-entry is possible in GU's sphere or ID
       allocator before the first private work reaches the list head. */
    const struct PassOrigin *prior=collision_world;
    collision_world=&local;
    bool current=!prior&&manager&&manager==U(base,0x1857830);
    if(current&&pulse_resume(manager)&&a&&!ig_locked(a)){
        Word stage=U(base,0x188ca48),table=U(a,0x319c);
        if(stage&&table)local=(struct PassOrigin){manager,a,stage,U(base,0x1885b58),
            U(stage,0x30),U(base,0x21270e0),U(a,0x13c4),U(a,0xf18),table,U(table,0x64)};
    }
    Word out=local.manager?local_collision(manager,a):native_collision(manager);
    collision_world=prior;
    return out;
}
