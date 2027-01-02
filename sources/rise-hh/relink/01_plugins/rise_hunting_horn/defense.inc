#include "../rise_charge_blade/redirection_recovery.h"
static bool combat_kind(unsigned kind){
    return !(kind>=25&&kind<=29)&&kind!=58&&kind!=67&&kind!=68&&kind!=70;
}
static bool redirect_open(Word a){
    float f=F(a,0x500);
    return swap_pending&&swap_id(node)&&bound(a)&&f>=0&&f<17&&!B(a,0x2505)&&
           swap_area!=0xff&&B(a,0x1054)==swap_area&&(int16_t)H(a,0x13d6)>0&&!blocked();
}
static Word recent_enemy_contact(Word manager,Word a,unsigned before){
    if(!B(a,0x31e0)||before>=20||B(a,0x31e8)!=(before+1)%20||
       (int16_t)H(a,0x321c)<0||!combat_kind(B(a,0x3216)))return 0;
    unsigned id=H(a,0x31ea+2*before),tag=H(a,0x3214);
    Word h=U(manager,0x2020),source=0;
    for(unsigned i=0;h&&i<MAX_SHAPES;i++,h=U(h,0x2c)){
        if(h<0x200000||h>=0xff000000||(h&3))return 0;
        if(H(h,0x34)!=id||H(h,0x36)!=tag||B(h,7)!=swap_area)continue;
        Word from=U(h,12);
        if(!from||from==a||(B(h,0x10)!=1&&B(h,0x6e)!=1)||B(h,0x3a)==65||
           (source&&source!=from))return 0;
        source=from;
    }
    return h?0:source;
}
static Word contact_pass(Word manager,Word a){
    if(B(a,0x31e0)||action_locked(a)||!redirect_open(a))return native_collision(manager);
    const Word pool=bank,equip=U(a,0x13c4),anim=U(a,0xf18),hts=U(a,0x319c);
    const Word current=U(base,0x1857830),serial=active_serial;
    unsigned before=B(a,0x31e8),swap=node,book=page;
    Word result=native_collision(manager);
    /* The outgoing record may still contain a matching enemy hit while
       the incoming character already owns the swap and the bug clocks. */
    if(a!=owner||pool!=bank||swap!=node||serial!=active_serial||book!=page||U(base,0x1857830)!=current||
       U(a,0x13c4)!=equip||U(a,0xf18)!=anim||U(a,0x319c)!=hts||
       action_locked(a)||!redirect_open(a))return result;
    Word source=recent_enemy_contact(manager,a,before);
    if(!source)return result;
#ifdef HH_TRACE
    unsigned origin=node,frame=(unsigned)(F(a,0x500)*100.f);
#endif
    enter(a,2930,0,10,false);
    if(!bound(a)||node!=2930)return result;
    redirect_grip(a);
    redirect_audio(a);
    B(a,0x31e0)=0;
    apply_page(!page);
    book_stage=4;
    chest_light(a,FX_AIKI);
    chest_light(a,FX_AIKI_WAVE);
    unsigned slot=refund_redirection_bug(bug_left,bug_max,ARRAY_SIZE(bug_left));
    if(slot<ARRAY_SIZE(bug_left)&&bug_left[slot]<=0.f)recovery_bug[slot]=false;
    TRACE("[hh] redirect from=%u f100=%u source=%x slot=%u page=%u hp=%u",origin,frame,source,slot,page,H(a,0x13d6));
    return result;
}
/* Only the current dispatch owns these overrides. Preserve native status,
 * healing, chip damage outside the window, KO and the triggering packet. */
static Call native_damage,native_hp,native_flinch,native_armor;
static struct GuardWindow {
    Word actor,stage,equipment,animation,hts;
    struct MotionStamp motion;
    unsigned source,serial;
    bool strong,reduce,light,paused;
} guard_window;
/* GU consumes +31e0 during the normal dispatch. Its disappearance
   alone must not disable armor. Bind the scope to the actual actor
   and live motion instead, including after the flinch callback. */
static bool guard_current(Word a){
    return a&&a==guard_window.actor&&!guard_window.paused&&a==owner&&
           node==guard_window.source&&guard_window.serial==active_serial&&U(base,0x188ca48)==guard_window.stage&&
           U(a,0x13c4)==guard_window.equipment&&U(a,0xf18)==guard_window.animation&&
           U(a,0x319c)==guard_window.hts&&(int16_t)H(a,0x13d6)>0&&drawn(a)&&
           same_motion(a,guard_window.motion)&&!action_locked(a)&&bound(a);
}
static Word guarded_hp(Word a,Word value,Word c,Word kind){
    if(guard_window.reduce&&(int32_t)value<0&&(kind==1||kind==2)&&guard_current(a)){
        guard_window.reduce=false;
        int32_t half=(int32_t)value/2;
        value=half?(Word)half:~0u;
    }
    return native_hp(a,value,c,kind);
}
static Word guarded_flinch(Word a,Word b,Word c,Word d){
    Word result=native_flinch(a,b,c,d);
    if((!guard_window.strong&&!guard_window.light)||!guard_current(a))return result;
    if(guard_window.light)TRACE("[hh] light guard node=%u kind=%u prior=%u",node,B(a,0x3216),result);
    return 1;
}
static Word guarded_armor(Word a,Word kind,Word c,Word d){
    Word result=native_armor(a,kind,c,d);
    if(guard_window.strong&&guard_current(a))switch(kind){
    case 2:case 3:case 4:case 5:case 6:case 7:case 10:case 13:case 18:case 19:case 30:case 31:case 49:
        return 1;
    }
    return result;
}
static Word damage_dispatch(Word a,Word b,Word c,Word d){
    if(guard_window.actor){
        /* An inner dispatch never borrows the outer reduction or
           creates a second allowance for the same packet. */
        bool paused=guard_window.paused;
        guard_window.paused=true;
        Word result=native_damage(a,b,c,d);
        guard_window.paused=paused;
        return result;
    }
    if(!a||a!=owner||!B(a,0x31e0)||!bound(a)||!drawn(a)||action_locked(a)||
       (verified.equipment&&action_area!=B(a,0x1054))||
       (int16_t)H(a,0x321c)<0||(int16_t)H(a,0x13d6)<=0||!combat_kind(B(a,0x3216)))
        return native_damage(a,b,c,d);
    const struct Move *m=move(node);
    float f=F(a,0x500);
    bool reduced=f>=0&&f<m->half,armored=f>=0&&f<m->armor;
    bool light=f>=0&&f<=lengths[m->clip]-1&&super_armor[lookup[node]];
    if(!light&&!reduced&&!armored)return native_damage(a,b,c,d);
    if(armored&&B(a,0x3216)==43&&!H(a,0x321c))B(a,0x31e0)=0;
    guard_window=(struct GuardWindow){a,U(base,0x188ca48),U(a,0x13c4),U(a,0xf18),U(a,0x319c),
        motion_stamp(a),node,active_serial,armored,reduced,light&&!armored,false};
#ifdef HH_TRACE
    unsigned hp=H(a,0x13d6),n=node;
#endif
    Word result=native_damage(a,b,c,d);
    guard_window=(struct GuardWindow){0};
    if(reduced&&a==owner)TRACE("[hh] reduce node=%u f=%u armored=%u hp=%u->%u",n,(unsigned)f,armored,hp,H(a,0x13d6));
    return result;
}
static bool install_damage(void){
    static const struct {Word off,w0,w1;Call fn,*dest;} list[]={
        {0x2ee508,0xe92d4ff0,0xe28db01c,damage_dispatch,&native_damage},
        {0x2f0c9c,0xe92d47f0,0xe1a07002,guarded_hp,&native_hp},
        {0x2f4ee0,0xe92d4070,0xe1a04000,guarded_flinch,&native_flinch},
        {0x2f147c,0xe92d4070,0xe1a06001,guarded_armor,&native_armor},
    };
    for(unsigned i=0;i<ARRAY_SIZE(list);i++)
        if(!morph_weapon_entry(list[i].off,list[i].w0,list[i].w1))return false;
    for(unsigned i=0;i<ARRAY_SIZE(list);i++){
        forge_hook_create((void*)(base+list[i].off),(void*)list[i].fn,(void**)list[i].dest);
        if(!*list[i].dest)return false;
    }
    return true;
}
