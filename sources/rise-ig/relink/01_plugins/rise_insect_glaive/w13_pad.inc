/* W13 has exactly one enabled pad event per tagged source action.
   Timed cues do not depend on camera motion or a collision. Hit cues
   follow the originating strike, including Diving Wyvern's fall loop. */
struct IgPadCue {uint16_t source;uint8_t request,frame,type;};
#include "ig_pad.h"
static const struct IgPadCue *ig_pad_active;

static void ig_pad_play(Word a,const struct IgPadCue *key){
    if(!key||!a||a!=owner||!bound(a)||!drawn(a)||blocked()||U(a,0)!=base+VT||
       U(a,0x13c8)||B(a,0x1054)==0xff||(int16_t)H(a,0x13d6)<=0)return;
    Word manager=U(base,0x1896f5c),driver=U(base,0x183cbfc);
    if(!manager||!B(manager,0x1c20)||!driver||!U(driver,0))return;
    Word device=U(driver,0);
    const float gain[2]={1.f,1.f};
    call(0xbac628,device,0,(Word)(uintptr_t)ig_waves[key->type],(Word)(uintptr_t)gain);
    call(0xbac764,device,0,0,0);
    TRACE("[ig] pad type=%u from=%u n=%u req=%u f100=%u",key->type,key->source,node,
          key->request,(unsigned)(F(a,0x500)*100.f+.5f));
}
static void ig_pad_send(Word a){
    const struct IgPadCue *key=ig_pad_active;
    ig_pad_active=0;
    ig_pad_play(a,key);
}
/* The separate insect setting has no FSM frame. A single 250 ms pulse
   covers the closely spaced hits of one Awakened Kinsect Attack. */
static void ig_pad_throw(Word a,unsigned req){
    if((node!=4215&&node!=4216)||req<50||req>81)return;
    const struct IgPadCue hit={node,req,0,IG_PAD_INSECT_THROW};
    ig_pad_play(a,&hit);
}
static void ig_pad_at(Word a,float frame){
    const struct IgPadCue *key=ig_pad_active;
    if(key&&node==key->source&&key->request==255&&frame>=key->frame)ig_pad_send(a);
}
static void ig_pad_start(Word a,unsigned entry,float first,bool keep){
    if(keep&&ig_pad_active&&ig_pad_active->request!=255)return;
    ig_pad_active=0;
    for(unsigned i=0;i<ARRAY_SIZE(ig_pad_keys);i++){
        const struct IgPadCue *key=ig_pad_keys+i;
        if(key->source!=node)continue;
        if(key->request!=255||entry<=key->frame)ig_pad_active=key;
        ig_pad_at(a,first);
        return;
    }
}
static void ig_pad_contact(Word a,unsigned index,unsigned req){
    const struct IgPadCue *key=ig_pad_active;
    if(!key||key->request!=req)return;
    const struct Move *m=move(key->source);
    if(index>=m->hit&&index<m->hit+m->count)ig_pad_send(a);
}
