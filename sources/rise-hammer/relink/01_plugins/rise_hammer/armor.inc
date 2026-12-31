/* Scope reaction guards to the native damage dispatch. SuperArmor only
   resists light flinches. Dash Breaker has its own stronger timer and
   a separate damage reduction. GU retains status and pre-existing stun. */
static Call native_hp,native_flinch,native_armor;
static Word armor_actor,debit_actor,light_actor;
/* A second GU dispatch, including one for the same hunter, owns its
   own damage. Do not borrow an outer pass's armor or its single debit.
   GU clears +31e0 as it reads the packet, so it is an entry test only. */
static struct DefenseSource {
    Word actor,stage,roster,gear,file,hts,area,serial;
} defense_source;
static struct HammerDefense { Word actor,serial; bool paused; } defense;
/* The current clip and its length may still match after a same-kind
   equipment change. Only a new placement of the action can re-arm it. */
static void bind_defense(Word a){
    defense_source=(struct DefenseSource){a,U(base,0x188ca48),U(base,0x1885b58),
        U(a,0x13c4),U(a,0xf18),U(a,0x319c),B(a,0x1054),defense_source.serial+1};
}
static bool defense_bound(Word a){
    return a&&a==owner&&a==defense_source.actor&&
        U(base,0x188ca48)==defense_source.stage&&U(base,0x1885b58)==defense_source.roster&&
        U(a,0x13c4)==defense_source.gear&&U(a,0xf18)==defense_source.file&&
        U(a,0x319c)==defense_source.hts&&B(a,0x1054)==defense_source.area&&drawn(a)&&bound(a);
}
static bool defense_current(Word a){
    return a==defense.actor&&!defense.paused&&defense.serial==defense_source.serial&&defense_bound(a);
}
static Word dash_hp(Word a,Word value,Word c,Word d){
    if(a&&a==debit_actor&&(int)value<0&&(d==1||d==2)&&defense_current(a)){
        debit_actor=0;
        int half=(int)value/2;
        value=half?(Word)half:(Word)-1;
    }
    return native_hp(a,value,c,d);
}
static Word dash_flinch(Word a,Word b,Word c,Word d){
    Word result=native_flinch(a,b,c,d);
    if(a&&(a==armor_actor||a==light_actor)&&defense_current(a)){
        if(a==armor_actor)return 1;
        forge_log(1,"[hammer] light flinch node=%u type=%u f100=%u",node,B(a,0x3216),(unsigned)(100*F(a,0x500)));
        return 1;
    }
    return result;
}
static Word dash_armor(Word a,Word kind,Word c,Word d){
    Word result=native_armor(a,kind,c,d);
    if(a&&a==armor_actor&&defense_current(a))switch(kind){
        case 2:case 3:case 4:case 5:case 6:case 7:case 10:case 13:case 18:case 19:case 30:case 31:case 49:return 1;
    }
    return result;
}
static Word damage_dispatch(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||!B(a,0x31e0)||!defense_bound(a)||(int16_t)H(a,0x321c)<0)
        return native_damage(a,b,c,d);
    float f=F(a,0x500);
    bool attack=dash_hit(node)&&f>=DASH_ATTACK_START&&f<DASH_ATTACK_START+DASH_ATTACK_TIME+1;
    bool start=(node==4333&&f>=DASH_WINDUP_START&&f<DASH_WINDUP_START+DASH_WINDUP_TIME)||
               (node==4334&&launch_guard>0.f);
    unsigned kind=B(a,0x3216);
    if((kind>=25&&kind<=29)||kind==58||kind==67||kind==68||kind==70)
        return native_damage(a,b,c,d);
    bool heavy=attack||start;
    if(!heavy&&!(move(node)->flags&HM_SUPER_ARMOR))return native_damage(a,b,c,d);
    if(heavy&&kind==43&&!H(a,0x321c))B(a,0x31e0)=0;
    defense=(struct HammerDefense){a,defense_source.serial,false};
    armor_actor=heavy?a:0;debit_actor=attack?a:0;light_actor=heavy?0:a;
    unsigned hp=H(a,0x13d6);
    Word result=native_damage(a,b,c,d);
    armor_actor=debit_actor=light_actor=0;
    if(heavy&&defense_current(a))
        forge_log(1,"[hammer] dash armor f=%u type=%u reduced=%u hp=%u->%u",(unsigned)f,kind,attack,hp,H(a,0x13d6));
    defense.actor=0;
    return result;
}
static bool install_silk_hooks(void){
    static const struct {Word off,first,second;Call fn;Call *saved;} hooks[]={
        {0x2e846c,0xe92d4df0,0xe28db018,hammer_floor,&native_floor},
        {0x2f0c9c,0xe92d47f0,0xe1a07002,dash_hp,&native_hp},
        {0x2f4ee0,0xe92d4070,0xe1a04000,dash_flinch,&native_flinch},
        {0x2f147c,0xe92d4070,0xe1a06001,dash_armor,&native_armor}
    };
    for(unsigned i=0;i<sizeof hooks/sizeof *hooks;i++){
        Word site=base+hooks[i].off;
        if(!((U(site,0)==hooks[i].first&&U(site,4)==hooks[i].second)||
             (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))return false;
    }
    for(unsigned i=0;i<sizeof hooks/sizeof *hooks;i++){
        forge_hook_create((void*)(base+hooks[i].off),(void*)hooks[i].fn,(void**)hooks[i].saved);
        if(!*hooks[i].saved)return false;
    }
    return true;
}
