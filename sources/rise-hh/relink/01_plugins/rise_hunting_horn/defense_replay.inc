/* Synthetic delivery records. The production collision and damage
 * handlers are unchanged. Neither this nor replay.c ships in the mod. */
static Word replay_actor,replay_mode,dispatch_count;
static Word mock_collision(Word manager){
    Word a=replay_actor;
    ++dispatch_count;
    if(!B(a,0x31e0)){
        B(a,0x31e0)=1;
        if(replay_mode!=1)B(a,0x31e8)=(B(a,0x31e8)+1)%20;
        if(replay_mode==2)B(a,0x1054)=2;
        if(replay_mode==3)owner=0;
        if(replay_mode==4)H(a,0x4b4)=0x600;
        if(replay_mode==5)B(a,0x31e8)=(B(a,0x31e8)+1)%20;
        if(replay_mode==6)U(a,0x13c4)^=4;
        if(replay_mode==7)U(a,0x319c)^=8;
        if(replay_mode==8)U(base,0x1857830)^=4;
        if(replay_mode==9)area_paused=true;
        if(replay_mode==10)quest_ended=true;
        if(replay_mode==11)U(a,0xf18)^=4;
        if(replay_mode==12)bind_action(a,node,active);
    }
    return manager;
}
static Word replay_contact(Word a,Word manager,Word mode){
    dispatch_count=0;
    replay_actor=a;replay_mode=mode;
    native_collision=mock_collision;
    selected=0;
    apply_page(0);
    swap_pending=swap_id(node);swap_area=1;
    bug_left[0]=400;bug_max[0]=1000;
    bug_left[1]=480;bug_max[1]=600;
    Word old_equip=U(a,0x13c4),old_hit=U(a,0x319c),old_manager=U(base,0x1857830),anim=U(a,0xf18);
    Word result=contact_pass(manager,a);
    U(a,0x13c4)=old_equip;U(a,0x319c)=old_hit;U(base,0x1857830)=old_manager;U(a,0xf18)=anim;
    if(result!=manager||dispatch_count!=1)return 0xffffffff;
    return node;
}
static Word reenter_collision(Word manager){
    ++dispatch_count;
    if(dispatch_count!=1)return 0;
    native_collision=(Word(*)(Word))(uintptr_t)replay_mode;
    return process_collision(manager);
}
static Word mock_value(Word a,Word value,Word c,Word d){return value;}
static Word mock_false(Word a,Word b,Word c,Word d){return 0;}
static Word mock_damage(Word a,Word b,Word c,Word d){
    ++dispatch_count;
    Word noop=guarded_hp(a,7,0,1);
    Word extra=guarded_hp(a,-4,0,3);
    Word foreign=guarded_hp(a+4,-6,0,1);
    if(noop!=7||extra!=(Word)-4||foreign!=(Word)-6)return 0xffffffff;
    Word loss=guarded_hp(a,b,0,c);
    if(b&&guarded_hp(a,-4,0,2)!=(Word)-4)return 0xfffffffe;
    Word flinch=guarded_flinch(a,0,0,0);
    Word block=guarded_armor(a,5,0,0);
    Word roar=guarded_armor(a,43,0,0);
    return ((-loss)&65535)|(flinch<<16)|(block<<17)|(roar<<18)|((Word)B(a,0x31e0)<<19);
}
static Word replay_damage(Word a,Word debit,Word kind){
    native_flinch=native_armor=mock_false;
    native_hp=mock_value;native_damage=mock_damage;
    dispatch_count=0;
    Word result=damage_dispatch(a,-debit,kind,0);
    if(dispatch_count!=1||guard_window.actor||guard_window.reduce||guarded_flinch(a,0,0,0)||
       guarded_hp(a,-16,0,1)!=(Word)-16)return 0xfffffffd;
    return result;
}
/* Exercise a second damage dispatch during the first one. For the
   other rows intervene after entry, then record the real wrappers. */
static Word inner_damage;
static Word mock_guard_switch(Word a,Word b,Word c,Word d){
    if(replay_mode==16)B(a,0x1054)=2;
    if(replay_mode==17)H(a,0x2506)=64;
    if(replay_mode==18)U(a,0x13c4)=0;
    if(replay_mode==19)H(a,0x4b4)++;
    return 0;
}
static Word mock_guard_return(Word a,Word b,Word c,Word d){
    if(d!=0x37||b!=(Word)-25||c!=1)return 0xffffffffu;
    if(replay_mode<=3){
        Word armed=B(a,0x31e0),cause=B(a,0x3216);
        if(replay_mode==1)B(a,0x31e0)=0;
        if(replay_mode==2)B(a,0x3216)=25;
        native_damage=mock_damage;
        inner_damage=damage_dispatch(a,-17,2,0);
        B(a,0x31e0)=armed;B(a,0x3216)=cause;
    }else switch(replay_mode){
    case 4:B(a,0x1054)=2;break;
    case 5:H(a,0x2506)=64;break;
    case 6:H(a,0x250a)=5;break;
    case 7:H(a,0x4b4)++;break;
    case 8:U(a,0x13c4)=0;break;
    case 9:U(a,0xf18)+=4;break;
    case 10:B(a,0x2749)&=~1u;break;
    case 11:H(a,0x13d6)=0;break;
    case 12:owner=0;break;
    case 13:B(a,0x31e0)=0;break;
    case 14:U(a,0x319c)+=4;break;
    case 20:bind_action(a,node,active);break;
    }
    return mock_damage(a,b,c,d);
}
static Word replay_guard_return(Word a,Word mode){
    native_hp=mock_value;native_flinch=native_armor=mock_false;
    if(mode==16||mode==17)native_flinch=mock_guard_switch;
    if(mode==18||mode==19)native_armor=mock_guard_switch;
    native_damage=mock_guard_return;
    replay_mode=mode;inner_damage=0;dispatch_count=0;
    Word res=damage_dispatch(a,-25,1,0x37);
    if(dispatch_count!=1+(mode<=3)||guarded_flinch(a,0,0,0)||
       guarded_armor(a,5,0,0)||guarded_hp(a,-16,0,1)!=(Word)-16)return ~0u;
    return res;
}
