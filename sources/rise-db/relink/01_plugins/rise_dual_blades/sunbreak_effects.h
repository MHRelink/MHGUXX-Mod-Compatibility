/* Shared, freestanding melee formulas. No engine, callbacks or mutable state.
 * Weapon code reports actual triggers, drain, timings and pre-hit ownership.
 * Use the Sunbreak skill ranks, not GU tree ids. Keep this file identical
 * when vendoring it into a standalone RM weapon. */
#pragma once
#include <stdint.h>

/* Berserk's active blue pool counts as red once. A normal hunter instead
 * uses the recoverable segment, capped at maximum life. */
static inline unsigned sb_strife_tier(int hp,int cap,int red_end,int berserk){
    if(hp<=0||hp>cap||cap>65535)return 0;
    int red=berserk?hp:red_end<=hp?0:(red_end>cap?cap:red_end)-hp;
    return !red?0:red*5>=cap*3?2:1;
}
static inline unsigned sb_strife_affinity(unsigned rank,unsigned tier){
    static const uint8_t add[][3]={{0},{0,5,10},{0,10,15},{0,10,20}};
    return rank<=3&&tier<=2?add[rank][tier]:0;
}
static inline float sb_strife_element(unsigned rank,unsigned tier){
    return rank&&rank<=3&&tier&&tier<=2?1.f+.05f*(rank+tier-1):1.f;
}
static inline int sb_strife_unlimited(unsigned rank,unsigned tier){
    return rank==3&&tier==2;
}
/* Stages use successful Dereliction debits, not time or Berserk drain.
 * The calling weapon resets the count on swap. 0/1/2 = 1/2/3 Qurio. */
static inline unsigned sb_qurio_stage(unsigned debits){
    return debits>=100?2:debits/50;
}
static inline unsigned sb_dereliction_raw(unsigned rank,unsigned stage){
    return rank&&rank<=3&&stage<=2?15+5*(rank-1+stage):0;
}
static inline unsigned sb_dereliction_element(unsigned rank,unsigned stage){
    static const uint8_t bonus[4][3]={{0},{5,8,12},{7,12,15},{10,15,20}};
    return rank<=3&&stage<=2?bonus[rank][stage]:0;
}
static inline unsigned sb_mail_raw(unsigned rank){
    return rank&&rank<=3?15+10*(rank-1):0;
}
static inline float sb_mail_element(unsigned rank){
    static const float bonus[]={1.f,1.05f,1.10f,1.20f};
    return rank<=3?bonus[rank]:1.f;
}
static inline int sb_mail_penalty(unsigned rank,int blue){
    static const int penalty[][4]={{0,50,75,100},{0,10,25,50}};
    return rank<=3?penalty[blue!=0][rank]:0;
}
static inline int sb_dragonheart_active(unsigned rank,int hp,int cap){
    static const unsigned threshold[]={0,50,50,70,70,80};
    return rank&&rank<=5&&hp>0&&hp<=cap&&cap<=65535&&
           (unsigned)hp*100<=(unsigned)cap*threshold[rank];
}
static inline int sb_conversion_resist(int base_res,unsigned conversion,unsigned furious,
                                        unsigned heart,int blue,int charged,int hp,int cap){
    static const int passive[]={0,3,5,10},fury[]={0,5,10,20};
    if(conversion>3||furious>3||base_res< -32768||base_res>32767)return base_res;
    if(sb_dragonheart_active(heart,hp,cap))return heart==1?30:50;
    int v=base_res+passive[conversion]+(blue?0:fury[furious]);
    if(conversion&&charged)v+=conversion==1?10:15;
    return v>50?50:v;
}
static inline unsigned sb_conversion_melee(unsigned rank,unsigned positive_sum){
    return rank&&rank<=3&&positive_sum<=250?positive_sum*(rank==3?25:15)/100:0;
}
static inline unsigned sb_blood_awakening(unsigned rank,unsigned stage,int element){
    static const uint8_t bonus[][4]={{0},{0,5,5,15},{0,10,20,40}};
    if(rank>3||stage>2)return 0;
    return stage==2&&rank==3&&element?30:bonus[stage][rank];
}
/* Apply the special 1.1x only for a weapon with that explicit trait on
 * eligible drain. This header makes no assumptions about weapon identity. */
enum { SB_HEAL_UNITS=40000 };
static inline unsigned sb_healing(unsigned cents,unsigned rank,int berserk,int enhanced_drain){
    if(rank>3||cents>UINT32_MAX/(13u*4u*11u))return 0;
    return cents*(10+rank)*(berserk?3:4)*(enhanced_drain?11:10);
}
static inline unsigned sb_awakening_stage(unsigned units){
    return units>=150*SB_HEAL_UNITS?2:units>=50*SB_HEAL_UNITS?1:0;
}
static inline unsigned sb_foray_raw(unsigned rank){return rank&&rank<=3?(rank==3?15:10):0;}
static inline unsigned sb_foray_affinity(unsigned rank){return rank&&rank<=3?(rank-1)*10:0;}
static inline unsigned sb_bloodlust_raw(unsigned rank){return rank&&rank<=3?5+5*rank:0;}
static inline unsigned sb_bloodlust_element(unsigned rank){
    static const uint8_t bonus[]={0,5,7,10};
    return rank<=3?bonus[rank]:0;
}
static inline unsigned sb_bloodlust_cured(unsigned rank){
    return rank&&rank<=3?(rank==1?20:25):0;
}
static inline float sb_stamina_rate(unsigned heaven,unsigned latent){
    if(heaven>3||latent>5)return 1.f;
    return (heaven==3?0.f:heaven?.5f:1.f)*(latent>=3?.5f:latent?.7f:1.f);
}
