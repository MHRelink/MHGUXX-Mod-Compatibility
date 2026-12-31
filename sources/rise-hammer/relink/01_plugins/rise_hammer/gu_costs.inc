#include "hm_stamina.h"
/* GU clears the two flags at +2ab9e8 when it changes actions. Some of
   our distinct source states share a GU action. Return only the flag
   we requested on this actual clip, never a native roll or a new hit
   reaction's flag. Leave GU's delay, Dash Juice and skill gates intact. */
static bool held_recovery;
static Word recovery_motion;
/* A stage transfer can replace a clip at the same numeric slot before
   OnUpdate. Resolve through the hunter's current resource. Never read a
   retained header when the bank has already left the hunter. */
static Word recovery_cell(Word a,unsigned cell){
    Word resource=U(a,0xf18);
    if(!resource||!bank||U(resource,0x64)!=bank||H(bank,6)!=BANK_COUNT||cell>=BANK_COUNT)return 0;
    return bank+8+cell*4;
}
static Word recovery_clip(Word a,unsigned cell){
    Word row=recovery_cell(a,cell);
    return row?U(row,0):0;
}
static bool recovery_carrier(Word a,unsigned slot,Word motion){
    if(!motion||H(a,0x4b4)!=0x500+slot)return false;
    Word row=recovery_cell(a,slot);
    return row&&(!U(row,0)||U(row,0)==motion);
}
static void release_recovery(Word a){
    /* A truncated source cancels bound() before we undo our own pause.
       Look only at the displayed cell on the same carrier. A vacant cell
       is distinct from an unmounted bank or a replacement GU motion. */
    if(held_recovery&&a&&a==owner&&active&&recovery_motion==active_motion&&
       H(a,0x2506)==group&&H(a,0x250a)==action&&(B(a,0x2749)&2)&&
       recovery_carrier(a,active,recovery_motion))call(0x2a25f0,a,1,0,0);
    held_recovery=false;
    recovery_motion=0;
}
static void bind_recovery(Word a,unsigned id){
    if(no_recovery[index_of[id]]&&!(B(a,0x2749)&2)){
        Word motion=recovery_clip(a,active);
        if(!motion)return;
        call(0x2a25a8,a,1,0,0);
        recovery_motion=motion;
        held_recovery=true;
    }
}
/* The two GU stamina APIs have distinct skill and clock contracts.
   Hammer's held charge is continuous. Swap Evade, Wirefall, drop
   recovery and air evade are fixed costs with the stock roll selector. */
static void charge_cost(Word a){
    typedef void (__attribute__((pcs("aapcs-vfp"))) *Drain)(Word,float);
    ((Drain)(uintptr_t)(base+0x2a5ce4))(a,-1.f);
}
static void stamina_cost(Word a){
    typedef void (__attribute__((pcs("aapcs-vfp"))) *Debit)(Word,Word,float);
    ((Debit)(uintptr_t)(base+0x2a5ebc))(a,0,-150.f);
}
static bool pioneer(unsigned id){return id>=2982&&id<=2985;}
/* The ten EscapeMutekiTimer Type 0 moves are asserted from the source
   FSM. GU has already initialized its timer on 1/6. Custom carriers
   query the same native selector once when their motion binds. */
static void hammer_evasion(Word a,unsigned id,bool prebound,float duration){
    float prior=F(a,0x2b40);
    if(prebound){
        F(a,0x2b40)=prior>=12.f?duration+(prior-12.f):prior;
        return;
    }
    if(id==497||id==4298||id==4478||id==4481){
        call(0x2a6844,a,0,0,0);
        float native=F(a,0x2b40);
        if(native>=12.f)duration+=native-12.f;
        else if(native>0.f&&native<duration)duration=native;
    }
    F(a,0x2b40)=prior>duration?prior:duration;
}
/* W02 1/6 already has GU roll initialization. The private 16 carrier
   bypasses both that entry and the shallow-water test. EscapeType 0
   and 3 get one normal reduction on bind, only grounded 0 washes. */
static Word pioneer_water(Word a,Word query,Word c,Word d){
    if(query==1&&a&&a==owner&&pioneer(node)&&bound(a)&&!quest_ended&&
       group==16&&drawn(a)&&!B(a,0x2505)&&B(a,0x1054)!=0xff&&(U(a,0x1068)&0x800006u))return 1;
    return call(0x2697c8,a,query,c,d);
}
