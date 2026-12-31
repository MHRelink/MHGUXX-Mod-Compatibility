/* One delivery per source PlayerHitAction2, including repeated IDs and
   simultaneous targets. Water Strike's success has its own entry cue. */
#include "hm_pad.h"
static bool pad_delivered;
static void pad_feedback(Word a,unsigned row){
    unsigned type=hm_pad_type(node,row);
    if(!type||pad_delivered||!a||a!=owner||!bound(a)||!drawn(a)||quest_ended||
       (int16_t)H(a,0x13d6)<=0||B(a,0x1054)==0xff||
       forge_graphics_isMenuOpen()||menu_open())return;
    pad_delivered=true;
    Word manager=U(base,0x1896f5c),driver=U(base,0x183cbfc);
    if(!manager||!B(manager,0x1c20)||!driver||!U(driver,0))return;
    Word device=U(driver,0);
    const float gain[2]={1.f,1.f};
    call(0xbac628,device,0,(Word)(uintptr_t)hm_waves[type],(Word)(uintptr_t)gain);
    call(0xbac764,device,0,0,0);
    forge_log(1,"[hammer] pad=%u node=%u row=%u frame100=%u",type,node,row,(unsigned)(100.f*F(a,0x500)+.5f));
}
