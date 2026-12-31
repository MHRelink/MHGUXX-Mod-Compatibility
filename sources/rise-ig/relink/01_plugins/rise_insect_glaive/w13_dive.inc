/* Keep GU's real escape decision, including its native fixed debit.
   A held shoulder button on ordinary terrain is not a dive request. */
static struct {Word actor;unsigned area;bool owned,buffered;} ig_dive;
static void dive_stop(Word a){
    if(a&&a==ig_dive.actor&&ig_dive.owned&&F(a,0x2b40)>0&&F(a,0x2b40)<=2.f)
        F(a,0x2b40)=0;
    ig_dive.actor=0;
    ig_dive.owned=ig_dive.buffered=false;
}
/* GU 1.4.0 +2d2224..+2d2280 selects travel rows 22/23 instead of 20/21.
   The native 1/36 entry has already charged its own stamina, including
   Constitution. The distance predicate is independent of that debit. */
static bool long_evade(Word a){
    return call(0x2864c4,a,166,0,0)||call(0x2864c4,a,267,0,0)||
           call(0x2864c4,a,285,0,0)||call(0x2864c4,a,318,0,0);
}
static void dive_guard(Word a){
    if(F(a,0x2b40)>=0.f&&F(a,0x2b40)<2.f){
        F(a,0x2b40)=2.f;
        ig_dive.owned=true;
    }else if(F(a,0x2b40)>2.f)ig_dive.owned=false;
}
static void dive_from_native(Word a){
    if(!a||a!=owner||active||!bank||blocked()||drawn(a)||B(a,5)!=1||
       H(a,0x2506)!=1||H(a,0x250a)!=36||H(a,0x4b4)!=46||
       !(F(a,0x500)>=0.f&&F(a,0x500)<=2.f)||B(a,0x31e0)||air.live||(int16_t)H(a,0x13d6)<=0)return;
    if(B(a,0x2505)&&!(B(a,0x2505)==2&&touched(a)&&F(a,0x1014)==0.f))return;
    reset_field();
    if(!play(a,2417,(unsigned)F(a,0x500),2,false))return;
    B(a,0x2505)=0;
    ig_dive.actor=a;ig_dive.area=B(a,0x1054);
    ig_dive.buffered=ig_dive.owned=false;
    dive_guard(a);
#ifdef IG_FX_TRACE
    forge_log(1,"[ig] dive start from=1/36 stamina=%d",(int)F(a,0x13e0));
#endif
}
static bool dive_continue(Word a,unsigned id,unsigned blend){
    if(play(a,id,0,blend,false)){
#ifdef IG_FX_TRACE
        forge_log(1,"[ig] dive step n=%u clip=%u vy100=%d",id,motion[clip],(int)(100*F(a,0x1014)));
#endif
        return true;
    }
    dive_stop(a);
    finish(a,air.live?4:1,air.live?1:0);
    return false;
}
static void dive_advance(Word a,float f,float dt){
    if(ig_dive.actor!=a||ig_dive.area!=B(a,0x1054)||B(a,0x31e0)){
        clear(a);return;
    }
    dive_guard(a);
    float end=length[clip]-1;
    if(node==2417){
        if(f>=end){
            dive_continue(a,long_evade(a)?2425:2423,10);
        }
        return;
    }
    if(node!=2418){
        fly(a,f,dt);previous=f;
        if(landing_due(a,air.age)){
            stop_air(a,true);dive_continue(a,2418,10);
        }else if(!air.live||fall_timeout(a,node,dt,air.age>=360.f)){
            dive_stop(a);finish(a,4,1);
        }else if(node!=2424&&f>=end)dive_continue(a,2424,10);
        return;
    }
    sample_pad(a,dt);
    bool live=!blocked()&&buttons.valid&&!((buttons.bits|buttons.edge)&0x100);
    bool moving=live&&H(a,0x1410)>=50;
    if(!live)ig_dive.buffered=false;
    if(live&&!buttons.spent&&(buttons.edge&ROLL)&&f>=92)ig_dive.buffered=true;
    if(moving&&f>=90&&(buttons.bits&R)&&F(a,0x13e0)>0){
        if(!stride_join(a,f,end)){face(a,intent(a,false));finish(a,2,2);}
        return;
    }
    if(live&&ig_dive.buffered&&f>=96){
        /* One attempt at the first open frame. Stamina regeneration does
           not constitute another press. */
        ig_dive.buffered=false;
        if(can_enter(a,5)){
            dive_stop(a);
            if(moving)face(a,intent(a,false));
            if(!play(a,5,0,10,true))field_return(a);
            return;
        }
    }
    if(f>=end&&(!moving||!stride_join(a,f,end)))field_return(a);
}
