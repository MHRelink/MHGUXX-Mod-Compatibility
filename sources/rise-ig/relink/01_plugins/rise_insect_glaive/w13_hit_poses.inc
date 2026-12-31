/* GU keeps the 64:* action, phase, hit packet, down timer, physics and
   decision to leave it. Only the motion channel can be borrowed. */
static struct DamageClip {
    Word actor,gear,pool,ptr;
    uint16_t n,original,mid,index,cell;
    uint8_t phase,physics,area;
    bool armed;
} damage_clip;
static bool hit_origin(Word a,unsigned n){
    if(n!=119&&n!=120)return true;
    return H(a,0x2508)==64&&H(a,0x250c)==(n==119?4:5);
}
static bool hit_clip_valid(Word a){
    const struct DamageClip *r=&damage_clip;
    return a&&a==r->actor&&a==owner&&!active&&r->pool==bank&&r->gear==U(a,0x13c4)&&
        H(a,0x2506)==64&&H(a,0x250a)==r->n&&B(a,5)==r->phase&&B(a,0x2505)==r->physics&&
        B(a,0x1054)==r->area&&drawn(a)==r->armed&&hit_origin(a,r->n)&&H(a,0x4b4)==0x500+r->cell&&
        r->ptr&&clip_row(r->index)==r->ptr&&U(bank,8+4*r->cell)==r->ptr;
}
static bool hit_roar(unsigned n){return n==80||(n>=12&&n<=15);}
static unsigned hit_grip(Word a){
    if(H(a,0x2506)!=64)return 0;
    if(hit_clip_valid(a)){
        /* The common airborne, roar and landing tracks have no weapon
           socket. Their arm inherits an idle W13 grip until the armed
           pose takes over. A sheathed clip always uses GU's own back. */
        if(damage_clip.mid<1000||!drawn(a))return damage_clip.index+1;
        return clip_id(1);
    }
    unsigned n=H(a,0x250a),phase=B(a,5),mot=H(a,0x4b4);
    if(drawn(a)&&!B(a,0x2505)&&hit_roar(n)&&
       ((phase==1&&mot==267)||(phase==2&&mot==268)))return clip_id(1);
    return 0;
}
static bool hit_escape(Word a){
    const struct DamageClip *r=&damage_clip;
    if(r->mid==3030||r->mid==3033)return !touched(a);
    if(r->mid==3016||r->mid==3022)return true;
    return ((r->mid>=450&&r->mid<=453)||(r->mid>=3450&&r->mid<=3453))&&
            F(a,0x500)>=0.f&&F(a,0x500)<length[r->index]-1;
}
static unsigned hit_source(Word a,unsigned n,unsigned phase,unsigned mode,unsigned mot,float *t){
    bool held=drawn(a);
    if(!mode&&phase==1){
        if(n==0&&(mot==256||mot==257||(held&&mot==0x5c9)))return held?400:3001;
        if(n==1&&(mot==257||(held&&mot==0x5c9)))return held?403:3004;
        if(n==2&&mot==258)return 3005;
        if(n==3&&(mot==259||mot==260))return 3006;
    }
    if(!mode&&hit_roar(n)){
        if(phase==1&&mot==267)return 3045;
        /* Short roar waits until GU F76. Its F70 source cannot do so. */
        if(n!=80&&phase==2&&mot==268)return held?455:3455;
    }
    if(!mode&&(n==16||n==17)&&phase==3&&mot==282){
        float offset=*t-(n==16?20.f:0.f);
        if(!(offset>=0.f&&offset<=2.f))return 0;
        *t=15.f+offset;
        return held?454:3454;
    }
    if(n==4||n==5){
        if(phase==1&&mode==2){
            if(mot==(n==4?261:264))return n==4?3015:3021;
            if(mot==(n==4?270:276))return n==4?3030:3033;
        }
        if(phase==2&&mode==4&&mot==(n==4?262:265))return n==4?3016:3022;
    }
    for(unsigned j=0;j<ARRAY_SIZE(wire_recovery_motions);j++){
        const struct WireRecoveryMotion *q=wire_recovery_motions+j;
        if(q->action!=n||q->motion!=mot||q->phase!=phase||q->physics!=mode||
           (q->previous&&(H(a,0x2508)!=64||H(a,0x250c)!=q->previous))||
           *t<q->first_frame||*t>=q->end_frame)continue;
        unsigned mid=(held?0:3000)+(n==2?450:n==3?451:n==119?452:453);
        unsigned idx=clip_id(mid)-1;
        if(idx>=CLIP_COUNT||length[idx]!=q->source_frames+1)return 0;
        *t-=q->first_frame;
        return mid;
    }
    return 0;
}
static void hit_motion(Word a){
    struct DamageClip *r=&damage_clip;
    if(!a||a!=owner||active||H(a,0x2506)!=64||B(a,0x31e0)||blocked()){
        r->actor=0;return;
    }
    unsigned n=H(a,0x250a),phase=B(a,5),mode=B(a,0x2505),mot=H(a,0x4b4);
    float first=F(a,0x500);
    unsigned mid;
    if(hit_clip_valid(a)){
        if((r->mid!=3015&&r->mid!=3021)||first<length[r->index]-1||touched(a))return;
        /* GU checks the native launch clip by ID. Continue the pose into
           the loop only if the native hunter is still airborne. */
        mid=r->mid==3015?3030:3033;
        mot=r->mid==3015?270:276;
        first=0.f;
    }else{
        r->actor=0;
        mid=hit_source(a,n,phase,mode,mot,&first);
    }
    bool wind=mid==454||mid==3454,loop=mid==3030||mid==3033;
    unsigned idx=clip_id(mid)-1;
    if(!mid||idx>=CLIP_COUNT||!(first>=0.f&&first<length[idx]-1)||
       first>(mid==3015||mid==3021||wind?18.f:2.f))return;
    Word ptr=clip_row(idx);
    if(!ptr)return;
    unsigned cell=bind_slot(slot[idx]);
    if(!cell)return;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+cell,0x81,loop?0.f:wind?18.f:4.f,first,1.f);
    r->actor=a;r->gear=U(a,0x13c4);r->pool=bank;r->ptr=ptr;
    r->n=n;r->phase=phase;r->physics=mode;r->original=mot;r->area=B(a,0x1054);
    r->armed=drawn(a);r->index=idx;r->cell=cell;r->mid=mid;
    if(!hit_clip_valid(a)){r->actor=0;return;}
    reaction_pose(a);
    TRACE("[ig] reaction n=%u phase=%u physics=%u native=%u mid=%u slot=%u f100=%u held=%u",
          n,phase,mode,mot,mid,slot[idx],(unsigned)(100.f*first),r->armed);
}
