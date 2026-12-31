/* Short gaps in GU's actor tables suspend the private quest state. All
   pointers below are identity tokens. Never read through a saved pointer
   until the current GU tables have independently supplied it again. */
static struct {
    Word actor,stage,roster,profile,gear,resource,pool,table,shapes;
    unsigned seat,slot;
    bool pending;
    unsigned book,fall;
    float remaining[3],maximum[3];
    unsigned cell,idx,mode,sub,area;
    Word row;
    bool held;
    float speed,lift,height;
    struct Flight jump;
    struct Contact work[2];
} suspended;

static void note_binding(Word a,Word stage,Word gear,Word resource){
    suspended.actor=a;
    suspended.stage=stage;
    suspended.seat=U(stage,0x30);
    suspended.roster=U(base,0x1885b58);
    suspended.profile=U(base,0x188c76c);
    suspended.slot=quest_slot;
    suspended.gear=gear;
    suspended.resource=resource;
    suspended.pool=bank;
    suspended.table=U(a,0x319c);
    suspended.shapes=U(suspended.table,0x64);
}
/* The same LMT pool can remain resident when a new HTS, weapon or
   local hunter binding arrives. A callback must not adopt the new
   objects before world_update has validated the whole set. */
static bool same_role(Word a){
    Word stage=U(base,0x188ca48);
    return a==suspended.actor&&stage&&stage==suspended.stage&&
           U(stage,0x30)==suspended.seat&&U(base,0x1885b58)==suspended.roster&&
           U(base,0x188c76c)==suspended.profile;
}
static bool mounted_assets(Word a){
    Word table=U(a,0x319c);
    return U(a,0xf18)==suspended.resource&&table&&table==suspended.table&&
           U(table,0x64)==suspended.shapes&&hit_table(a);
}
static bool mounted_actor(Word a){
    return same_role(a)&&U(a,0x13c4)==suspended.gear&&mounted_assets(a);
}
/* On a continuous W13 binding, only the equipment record can be new.
   Finish the hunter's harmless wind-up, never transfer its delayed
   release to the new insect or reactivate it on the way back. */
static void refresh_equipment(Word a,Word gear){
    if(active&&(!bound(a)||windup.actor!=a||move(node)->count||swap_pending||
       contacts[0].live||contacts[1].live||glide.insect||awake.thrown))clear(a);
    windup.gear=0;
    abandon_input();
    suspended.gear=gear;
}
static bool same_hunt(Word stage,bool hunt,Word live,Word gear){
    if(!suspended.actor||quest_ended||!quest_rise||quest_slot!=suspended.slot)return false;
    if(stage){
        if(!hunt||stage!=suspended.stage)return false;
        unsigned seat=U(stage,0x30);
        if(seat<4&&seat!=suspended.seat)return false;
    }
    Word roster=U(base,0x1885b58),profile=U(base,0x188c76c);
    if((roster&&roster!=suspended.roster)||(profile&&profile!=suspended.profile)||
       (selected<3&&selected!=suspended.slot))return false;
    if(!live)return true;
    if(live!=suspended.actor||U(live,0)!=base+VT||U(live,0x13c8)||
       (int16_t)H(live,0x13d6)<=0||H(live,0x2506)>=512)return false;
    if(gear&&(gear!=suspended.gear||B(gear,1236)!=13||B(gear,1241)))return false;
    Word res=U(live,0xf18),ht=U(live,0x319c);
    if(res&&(res!=suspended.resource||(U(res,0x64)&&U(res,0x64)!=suspended.pool)))return false;
    return !ht||(ht==suspended.table&&(!U(ht,0x64)||U(ht,0x64)==suspended.shapes));
}
static void suspend_hunt(Word stage,bool hunt,Word live,Word gear,unsigned old_page){
    if(!same_hunt(stage,hunt,live,gear)){
        suspended.actor=0;
        suspended.pending=false;
        return;
    }
    if(!owner||suspended.pending)return;
    suspended.pending=true;
    suspended.book=old_page;
    suspended.fall=wirefall_slots;
    for(unsigned i=0;i<3;i++){
        suspended.remaining[i]=bug_left[i];
        suspended.maximum[i]=bug_max[i];
    }
    /* Without the table we cannot retire an active hit until its
       original registration has been recovered. Equipment-only gaps
       have their own close path in retire_detached. */
    suspended.cell=0;
    if(!active)return;
    /* A slide owns two dynamic rates. The synchronous release is not
       allowed to use the alias without both the equipment and the LMT.
       Keep only the token until that same row is validated again. */
    bool slide_wait=(node==915||node==916)&&slide_state.actor==owner&&
                    slide_state.leaf==node&&active==slide_state.cell&&
                    slide_state.pool==bank&&slide_state.row==mounted[clip]&&
                    (!live||!slide_link(live));
    if(live&&gear&&hit_table(live)&&!slide_wait)return;
    suspended.cell=active;
    suspended.idx=clip;
    suspended.row=mounted[clip];
    suspended.area=defense_area;
    suspended.mode=group;
    suspended.sub=action;
    suspended.speed=live&&!slide_wait?1.f:move_speed();
    suspended.held=!live&&w13_held==owner;
    suspended.jump=air;
    suspended.lift=stair.actor==owner?stair.offset:0.f;
    suspended.height=stair.last;
    for(unsigned i=0;i<2;i++){
        if(!live||gear)suspended.work[i]=contacts[i];
        else suspended.work[i].live=false;
    }
}
/* compatible() and same_hunt() already accepted this exact binding.
   Never continue the interrupted action. Withdraw only the unmodified
   work and temporary overrides that could not be retired while absent. */
static void close_suspended(Word a){
    if(!suspended.cell||suspended.area!=B(a,0x1054)||changing_area(a)||
       suspended.mode!=H(a,0x2506)||suspended.sub!=H(a,0x250a)||
       H(a,0x4b4)!=0x500+suspended.cell||
       clip_row(suspended.idx)!=suspended.row||
       U(bank,8+4*suspended.cell)!=suspended.row)return;
    for(unsigned i=0;i<2;i++){
        const struct Contact *c=suspended.work+i;
        Word h=work_at(a,i);
        if(c->motion==U(a,0xf18)&&c->resource==suspended.shapes&&B(h,5)&&ours(a,h,c))
            disable_work(h);
    }
    if(suspended.held&&(B(a,0x2749)&2))call(0x2a25f0,a,1,0,0);
    if(suspended.lift>0.f&&!B(a,0x2505)&&F(a,0x44)==suspended.height)
        F(a,0x44)-=suspended.lift;
    float rate=suspended.speed;
    if(rate!=1.f){
        if(F(a,0x14b0)==rate)F(a,0x14b0)=1.f;
        if(F(a,0x50c)==rate)F(a,0x50c)=1.f;
    }
    if(suspended.jump.live&&B(a,0x2505)==2&&B(a,0x2ed3)==1&&
       F(a,0x1024)==suspended.jump.used){
        F(a,0x1024)=suspended.jump.original;
        B(a,0x2ed3)=suspended.jump.jump;
    }
}
static void resume_hunt(Word a,Word stage,Word gear,Word resource,unsigned page_at_entry){
    if(suspended.pending){
        wirefall_slots=suspended.fall;
        for(unsigned i=0;i<3;i++){
            bug_left[i]=suspended.remaining[i];
            bug_max[i]=suspended.maximum[i];
        }
        close_suspended(a);
    }
    apply_page(suspended.pending?suspended.book:page_at_entry);
    suspended.pending=false;
    note_binding(a,stage,gear,resource);
}
