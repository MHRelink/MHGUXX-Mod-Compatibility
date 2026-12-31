#pragma once
/* MHGU 1.4.0, physical hard-float argument s0. The escape helper
   tail-calls +2A5CE4 after applying the local half/no-cost checks. */
enum { PACE_FEE=-3, PACE_PUSH=-4, PACE_ESCAPE_PUSH=0x2e6b94 };
static inline int pace_escape_fee(uint32_t pc){return pc==0x2e6940||pc==0x2e6b24;}
static inline int pace_site(int edit,uint32_t pc,float v){
    if(edit==PACE_FEE){
        if(pace_escape_fee(pc)&&(v==-1.f||v==-.5f))return 13;
        if(v!=-.5f)return 0;
        if(pc==0x2e695c)return 13;
        if(pc==0x2e735c)return 11;
        if(pc==0x2e77c0)return 2;
    }else if(edit==PACE_PUSH){
        if(pc==0x2e7368&&v==.75f)return 11;
        if((pc==0x2e7824||pc==0x2e7868)&&v==2.5f)return 2;
        if(pc==PACE_ESCAPE_PUSH&&v==2.5f)return 13;
    }
    return 0;
}
static inline float pace_amount(int edit,uint32_t pc,float v,unsigned action,unsigned tenths){
    int site=pace_site(edit,pc,v);
    if(!site||tenths>12||((unsigned)site!=action&&!(site==2&&action==15)))return v;
    if(edit==PACE_PUSH)return 0.f;
    /* A modified s0 from another mod is not an unmodified GU debit. */
    return tenths*(pace_escape_fee(pc)?v*.1f:-.1f);
}
static inline unsigned pace_debit(unsigned *paid,unsigned amount){
    if(*paid>=amount)return 0;
    unsigned d=amount-*paid;
    *paid=amount;
    return d;
}
