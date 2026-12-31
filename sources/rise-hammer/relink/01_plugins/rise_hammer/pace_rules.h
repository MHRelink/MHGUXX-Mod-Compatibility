#pragma once
/* LR identifies a GU 1.4.0 call. The escape push tail-branches instead
   and can only be identified by our dispatcher's relocated return PC. */
enum { PACE_FEE=-3, PACE_PUSH=-4, PACE_ESCAPE_PUSH=0x2e6b94 };
static inline int pace_escape_fee(uint32_t pc){
    return pc==0x2e6940||pc==0x2e6b24;
}
static inline unsigned pace_site(int edit,uint32_t pc,float v){
    if(edit==PACE_FEE){
        if(pace_escape_fee(pc))return v==-1.f||v==-.5f?13:0;
        if(v!=-.5f)return 0;
        return pc==0x2e695c?13:pc==0x2e735c?11:pc==0x2e77c0?2:0;
    }
    if(edit==PACE_PUSH){
        if(pc==0x2e7368&&v==.75f)return 11;
        if(v==2.5f)return pc==PACE_ESCAPE_PUSH?13:pc==0x2e7824||pc==0x2e7868?2:0;
    }
    return 0;
}
static inline float pace_amount(int edit,uint32_t pc,float v,unsigned action,unsigned tenths){
    unsigned expected=pace_site(edit,pc,v);
    if(!expected||tenths>12||(action!=expected&&!(expected==2&&action==15)))return v;
    if(edit==PACE_PUSH)return 0.f;
    return (float)tenths*(pace_escape_fee(pc)?v*.1f:-.1f);
}
static inline unsigned pace_debit(unsigned *paid,unsigned amount){
    if(*paid>=amount)return 0;
    unsigned delta=amount-*paid;
    *paid=amount;
    return delta;
}
