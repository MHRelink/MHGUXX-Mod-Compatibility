/* W13 situation tags are inherited from the actual quest FSM. Observe
   the same four GU entries as W02/W12. No permanent hunter flag. */
#include "w13_traits.h"
_Static_assert(ARRAY_SIZE(situations)==ARRAY_SIZE(moves),"W13 inherited tags");
static Call ig_damage_next,ig_debit_next,ig_flare_next,ig_armor_next;
static struct GuardScope {
    Word actor;
    unsigned light,strong,reduce;
    Word stage,gear,resource,source;
    unsigned area;
} guarding;

/* Both glide loops run with the glaive out. Other inherited protection
   (including sheathed moves) has its own state and must remain eligible. */
static bool guard_stance(Word a){
    return (node!=4202&&node!=4210)||drawn(a);
}
/* +31e0 can be consumed before GU dispatches flinch or debits HP.
   Recheck the owner and the original carrier, not the pending flag. */
static bool guard_current(Word a){
    if(!a||a!=guarding.actor||a!=owner||guarding.stage!=U(base,0x188ca48)||
       guarding.source!=node||U(a,0)!=base+VT||guarding.area!=B(a,0x1054)||
       guarding.gear!=U(a,0x13c4)||guarding.resource!=U(a,0xf18))return false;
    return guard_stance(a)&&!ig_locked(a)&&bound(a);
}
static bool guard_packet(Word a){
    if(!a||a!=owner||!B(a,0x31e0)||!bank||ig_locked(a)||!bound(a)||!guard_stance(a)||
       defense_area==255||B(a,0x1054)!=defense_area||(int16_t)H(a,0x13d6)<=0||
       U(a,0)!=base+VT||U(a,0x13c8)||clip>=CLIP_COUNT||
       (int16_t)H(a,0x321c)<0||B(a,0x31e8)>=20)return false;
    unsigned kind=B(a,0x3216);
    if((kind>=25&&kind<=29)||kind==58||kind==67||kind==68||kind==70)return false;
    Word eq=U(a,0x13c4),res=U(a,0xf18);
    return eq&&B(eq,0x4d4)==13&&!B(eq,0x4d9)&&res&&U(res,0x64)==bank&&H(bank,6)==BANK_COUNT;
}
static Word ig_guard_debit(Word a,Word value,Word c,Word kind){
    if(guarding.reduce&&(int32_t)value<0&&(kind==1||kind==2)&&guard_current(a)){
        guarding.reduce=0;
        int32_t half=(int32_t)value/2;
        value=half?(Word)half:~0u;
    }
    return ig_debit_next(a,value,c,kind);
}
static Word ig_guard_flinch(Word a,Word b,Word c,Word d){
    Word rc=ig_flare_next(a,b,c,d);
    return (guarding.light||guarding.strong)&&guard_current(a)?1:rc;
}
static Word ig_guard_armor(Word a,Word kind,Word c,Word d){
    Word rc=ig_armor_next(a,kind,c,d);
    if(guarding.strong&&guard_current(a))switch(kind){
    case 2:case 3:case 4:case 5:case 6:case 7:case 10:case 13:case 18:case 19:case 30:case 31:case 49:
        return 1;
    }
    return rc;
}
static Word ig_guard_dispatch(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&air.live&&B(a,0x31e0))TRACE("[ig] incoming n=%u f=%u dance=%u kind=%u react=%u debit=%d packet=%u",node,(unsigned)F(a,0x500),aerial_count,B(a,0x3216),B(a,0x31e8),(int16_t)H(a,0x321c),guard_packet(a));
    if(guarding.actor){
        /* An inner hit must not use the outer hit's reduction token.
           Preserve the single benefit for the call that acquired it. */
        struct GuardScope outer=guarding;
        guarding=(struct GuardScope){0};
        Word result=ig_damage_next(a,b,c,d);
        guarding=outer;
        return result;
    }
    if(!guard_packet(a))return ig_damage_next(a,b,c,d);
    float f=F(a,0x500);
    if(!(f>=0.f&&f<=length[clip]-1))return ig_damage_next(a,b,c,d);
    unsigned tag=situation(node);
    bool reduced=(node==4202||node==4210)&&f>=5.f&&f<25.f;
    bool strong=reduced||(tag&2u);
    bool light=(tag&1u)||(node==4148&&f>=66.f&&f<118.f);
    if(!light&&!strong)return ig_damage_next(a,b,c,d);
    guarding=(struct GuardScope){a,light&&!strong,strong,reduced,U(base,0x188ca48),
                               U(a,0x13c4),U(a,0xf18),node,B(a,0x1054)};
#ifdef IG_FX_TRACE
    unsigned hp=H(a,0x13d6),n=node,kind=B(a,0x3216);
#endif
    /* As on W02 and W12, only a zero-damage roar is suppressed in
       heavy armor. A damaging contact still enters GU's normal path. */
    if(strong&&B(a,0x3216)==43&&!H(a,0x321c))B(a,0x31e0)=0;
    Word result=ig_damage_next(a,b,c,d);
    guarding=(struct GuardScope){0};
#ifdef IG_FX_TRACE
    forge_log(1,"[ig] guard n=%u f100=%u kind=%u heavy=%u half=%u hp=%u->%u",
              n,(unsigned)(f*100),kind,strong,reduced,hp,a==owner&&U(a,0)==base+VT?H(a,0x13d6):0);
#endif
    return result;
}
static bool install_ig_guard(void){
    static const struct {Word off,w0,w1;Call fn,*dest;} list[]={
        {0x2ee508,0xe92d4ff0,0xe28db01c,ig_guard_dispatch,&ig_damage_next},
        {0x2f0c9c,0xe92d47f0,0xe1a07002,ig_guard_debit,&ig_debit_next},
        {0x2f4ee0,0xe92d4070,0xe1a04000,ig_guard_flinch,&ig_flare_next},
        {0x2f147c,0xe92d4070,0xe1a06001,ig_guard_armor,&ig_armor_next}
    };
    for(unsigned i=0;i<ARRAY_SIZE(list);i++)
        if(!morph_weapon_entry(list[i].off,list[i].w0,list[i].w1))return false;
    for(unsigned i=0;i<ARRAY_SIZE(list);i++){
        forge_hook_create((void*)(base+list[i].off),(void*)list[i].fn,(void**)list[i].dest);
        if(!*list[i].dest)return false;
    }
    return true;
}
