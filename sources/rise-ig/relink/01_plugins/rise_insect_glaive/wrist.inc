/* GU has no natural arrival event for the three independent wirebug
   clocks. Give each positive -> zero transition a single request. */
static void wrist_recharged(unsigned i){
    ig_wrist.inbound[i]=0.f;
    wrist_ready|=1u<<i;
    ig_sound_play(owner,IG_SE_REFUND,IG_SE_REFUNDS);
    TRACE("[ig] wrist ready slot=%u",i);
}
static void wrist_reset(void){
    wrist_ready=wrist_manual=ig_wrist.ready=ig_wrist.actor=0;
    wrist_tail=0;
    for(unsigned i=0;i<3;i++)ig_wrist.inbound[i]=0.f;
}
static void wrist_play(unsigned mid,bool counter){
    wrist_manual=!counter&&((mid>=615&&mid<=618)||(mid>=625&&mid<=628))?mid:0;
    if(wrist_manual)++ig_wrist.sequence;
}
static void wrist_publish(Word a,float delta_frames){
    struct IgWristFrame *f=&ig_wrist;
    f->actor=0;
    f->ready=wrist_ready;
    wrist_ready=0;
    if(!a){wrist_reset();return;}
    if(!f->enabled)return;
    if(f->ready)wrist_tail=83.f;
    else if(wrist_tail>0.f)wrist_tail-=delta_frames;
    f->manual=wrist_manual&&bound(a)&&motion[clip]==wrist_manual?wrist_manual:0;
    f->frame=f->manual?F(a,0x500):0.f;
    if(f->frame>=25.f)f->manual=0;
    if(!f->manual&&wrist_tail<=0.f&&
       !(f->inbound[0]>0||f->inbound[1]>0||f->inbound[2]>0))return;
    Word m=U(base,0x184d750),camera=m?U(m,0x54):0;
    if(!camera||U(camera,0x85c)!=a)return;
    Word query=U(U(a,0),0xd0);
    Word hand=query?((Call)(uintptr_t)query)(a,12,0,0):0;
    if(!hand)return;
    for(unsigned j=0;j<3;j++){
        float value=F(hand,48+4*j),d=value-F(a,0x40+4*j);
        if(!(d>=-350.f&&d<=350.f))return;
        f->hand[j]=value;
    }
    f->camera=camera;
    f->area=B(a,0x1054);
    f->dt=delta_frames;
    f->actor=a;
}
