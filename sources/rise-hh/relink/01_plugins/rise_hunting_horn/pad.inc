/* VibrationPad is a motion event. PlayerHitAction2 only fires on
   a confirmed weapon contact, independently for each of Trio's rows. */
struct HhPadCue {uint16_t id;uint8_t work,row,type,first;};
#include "hh_pad.h"
_Static_assert(ARRAY_SIZE(hh_cues)<=32,"pad cue mask");
static struct {
    Word actor,record;
    unsigned id,area,remaining;
} haptic;
static void pad_begin(Word a){
    haptic.remaining=0;
    for(unsigned i=0;i<ARRAY_SIZE(hh_cues);i++)if(hh_cues[i].id==node)haptic.remaining|=1u<<i;
    if(!haptic.remaining)return;
    haptic.actor=a;haptic.id=node;haptic.area=B(a,0x1054);haptic.record=U(a,0x13c4);
}
static bool current_work(Word a,Word h);
static void pad_feedback(Word a,unsigned row,float frame){
    if(!haptic.remaining||!a||a!=owner||haptic.actor!=a||node!=haptic.id)return;
    for(unsigned i=0;i<ARRAY_SIZE(hh_cues);i++){
        const struct HhPadCue *q=hh_cues+i;
        if(!(haptic.remaining&(1u<<i))||q->row!=row||(row==255&&frame<q->first))continue;
        /* A disabled device or an interrupted frame consumes the cue.
           It may not be replayed on a later target or after unpausing. */
        haptic.remaining&=~(1u<<i);
        if(!bound(a)||group!=16||action||!drawn(a)||haptic.area==0xff||
           haptic.area!=B(a,0x1054)||(int16_t)H(a,0x13d6)<=0||U(a,0)!=base+VT||
           U(a,0x13c8)||!haptic.record||haptic.record!=U(a,0x13c4)||
           B(haptic.record,0x4d4)!=12||B(haptic.record,0x4d9)||blocked())return;
        if(row!=255&&(q->work>=4||move(node)->hits[q->work]!=row+1||!current_work(a,a+0x3020)))return;
        Word manager=U(base,0x1896f5c),driver=U(base,0x183cbfc);
        Word device=driver?U(driver,0):0;
        if(!manager||!B(manager,0x1c20)||!device){
            TRACE("[hh] pad off type=%u node=%u row=%u",q->type,node,row);
            return;
        }
        const float gain[2]={1.f,1.f};
        call(0xbac628,device,0,(Word)(uintptr_t)hh_waveforms[q->type],(Word)(uintptr_t)gain);
        call(0xbac764,device,0,0,0);
        TRACE("[hh] pad type=%u node=%u row=%u f100=%u",q->type,node,row,(unsigned)(frame*100.f+.5f));
        return;
    }
}
