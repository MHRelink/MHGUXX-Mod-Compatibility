/* W13 damage_end (374) leaves stun, stand-up and all forced motion to
   GU. Only carry distinct physical edges to the first actual idle call.
   Four simulation frames is the shared weapon policy for recoveries,
   independent of the PreFrame fields of normal W13 follow-ups. */
static struct AfterHit {
    Word actor,gear,pool,weapon,keys,down;
    uint16_t n,motion;
    uint8_t phase,physics,area;
    bool out,split,exiting;
    float last,age[6];
} after_hit;
static bool hit_tail_pose(Word a,unsigned n,unsigned phase,unsigned physics,unsigned mot){
    if(physics==4){
        if(phase==3)return (n==25&&mot==285)||(n==36&&mot==287);
        if(phase!=1||H(a,0x2508)!=64)return false;
        return (n==119&&mot==263&&H(a,0x250c)==4)||
               (n==120&&mot==272&&H(a,0x250c)==5);
    }
    if(physics)return false;
    if(phase==1){
        if(n==0)return mot==256||mot==257||(drawn(a)&&mot==0x5c9);
        if(n==1)return mot==257||(drawn(a)&&mot==0x5c9);
        if(n==18)return mot==283;
        return (n==21||n==22)&&mot==26&&!drawn(a);
    }
    if(phase==2){
        if(n==2)return mot==272;
        if(n==3)return mot==263;
        return (n==80||(n>=12&&n<=15))&&mot==268;
    }
    return phase==3&&mot==282&&(n==16||n==17);
}
static bool hit_matches(Word a){
    return after_hit.actor==a&&after_hit.gear==U(a,0x13c4)&&after_hit.pool==bank&&
           after_hit.area==B(a,0x1054)&&after_hit.out==drawn(a)&&
           after_hit.split==split_keys&&after_hit.weapon==weapon_key();
}
static bool hit_idle(Word a){
    return hit_matches(a)&&H(a,0x2506)==1&&!H(a,0x250a)&&!B(a,0x2505)&&
        H(a,0x2508)==64&&H(a,0x250c)==after_hit.n&&!(U(a,0x2514)&0x400u)&&
        !B(a,0x31e0)&&delta(a)>0.f&&F(a,0x500)>=0.f&&F(a,0x500)<=delta(a)+.01f;
}
/* 64/80 and stand-up can return through an internal GU call instead
   of the regular play-motion hook. The native 0x501 idle has already
   been selected by then. Accept only the verified first free frame. */
static void hit_restore_idle(Word a){
    if(!drawn(a)||active||H(a,0x4b4)!=0x501||B(a,5)!=1)return;
    unsigned idx=clip_id(1)-1;
    if(!clip_row(idx)||slot[idx]>=256)return;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+slot[idx],0x81,4.f,F(a,0x500),1.f);
    if(H(a,0x4b4)!=0x500+slot[idx])return;
    reaction_pose(a);
    TRACE("[ig] recovered idle from=%u cell=%u",H(a,0x250c),slot[idx]);
}
/* The 12 invulnerable frames after getting up can begin with the
   action still locked. Return only the animation, independently of
   the attack buffer. The previous clip has one update to prove the
   transition, including its original high-slot alias and model. */
static void hit_stand_idle(Word a,float dt){
    const struct DamageClip *r=&damage_clip;
    if(r->actor!=a||!r->armed||!r->ptr||r->pool!=bank||r->gear!=U(a,0x13c4)||
       r->area!=B(a,0x1054)||dt<=0.f||active||B(a,0x2505)||B(a,0x31e0)||
       H(a,0x2506)!=1||H(a,0x250a)||H(a,0x2508)!=64||H(a,0x250c)!=r->n||
       !((r->n==119&&r->mid==452)||(r->n==120&&r->mid==453))||
       !(F(a,0x500)>=0.f&&F(a,0x500)<=dt+.01f)||
       clip_row(r->index)!=r->ptr||U(bank,8+4*r->cell)!=r->ptr||blocked())return;
    hit_restore_idle(a);
}
static void hit_observe(Word a,float dt){
    struct AfterHit *h=&after_hit;
    if(!a||active||dt<=0.f||B(a,0x31e0)||blocked()){h->actor=0;return;}
    if(H(a,0x2506)!=64){
        /* The common action selector may run before or after host.frame. */
        if(h->actor){
            if(h->exiting||!hit_idle(a))h->actor=0;
            else {h->exiting=true;hit_restore_idle(a);}
        }
        return;
    }
    Word p=pad();
    unsigned n=H(a,0x250a),phase=B(a,5),physics=B(a,0x2505),motion=H(a,0x4b4);
    float f=F(a,0x500);
    unsigned native=hit_clip_valid(a)?damage_clip.original:motion;
    if(!p||!(f>=0.f&&f<3000.f)||!hit_tail_pose(a,n,phase,physics,native)){
        h->actor=0;return;
    }
    Word held=U(p,0x1d0),edge=U(p,0x1e0);
    if((held|edge)&(0x100|ZL)){h->actor=0;return;}
    if(!hit_matches(a)||h->n!=n||h->phase!=phase||h->physics!=physics||
       h->motion!=motion||h->exiting||f+.01f<h->last){
        h->actor=a;h->gear=U(a,0x13c4);h->pool=bank;
        h->area=B(a,0x1054);h->out=drawn(a);h->split=split_keys;h->weapon=weapon_key();
        h->n=n;h->phase=phase;h->physics=physics;h->motion=motion;
        h->keys=h->down=0;h->exiting=false;
        /* No pending attack or tap from before the hit. */
        abandon_input();
        if(f<.01f)edge=0;
    }
    h->last=f;
    Word fresh=held&edge&~h->down;
    h->down=held;h->keys&=held;
    static const Word masks[]={X,A,ROLL,R,ZR,Y};
    for(unsigned i=0;i<ARRAY_SIZE(masks);i++){
        Word key=masks[i];
        if(fresh&key){h->keys|=key;h->age[i]=0.f;}
        else if((h->keys&key)&&(h->age[i]+=dt)>=4.f)h->keys&=~key;
    }
}
static void hit_resume(Word a){
    if(!after_hit.actor)return;
    bool same=hit_idle(a);
    if(same&&!after_hit.exiting)hit_restore_idle(a);
    after_hit.actor=0;
    if(!same||!buttons.valid||buttons.spent||buttons.pair||
       ((buttons.bits|buttons.edge)&(0x100|ZL)))return;
    Word mask=X|A|ROLL|R|ZR|Y;
    Word carried=after_hit.keys&buttons.bits;
    if(!carried)return;
    Word genuine=buttons.edge&~after_hit.down;
    Word useful=(carried|genuine)&mask;
    if(!drawn(a)&&(buttons.bits&Y))return;
    /* B is considered before attacks on drawn idle 231. If this roll
       actually cannot be paid for, a separate live attack can still win.
       A held aim or sprint alone is never synthesized as a fresh tap. */
    if((useful&ROLL)&&(useful&(X|A))&&!(useful&weapon_key())&&
       !can_enter(a,drawn(a)?235:5))useful&=~ROLL;
    if(!(useful&(X|A|ROLL|Y|(drawn(a)&&split_keys?R:0))))return;
    buttons.bits=(buttons.bits&~mask)|(buttons.bits&useful);
    buttons.edge=(genuine&~mask)|useful;
    TRACE("[ig] recover action=%u carry=%x edge=%x use=%x stick=%u",
          after_hit.n,carried,genuine,useful,H(a,0x1410));
}
