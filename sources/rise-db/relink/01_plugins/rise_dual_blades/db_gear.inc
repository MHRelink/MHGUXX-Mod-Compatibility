#include "sunbreak_effects.h"
/* Sunbreak equipment is independent of the optional move set. Stay inside the
 * existing RM collision chain, including for native GU moves. The equipment
 * indices, skill tables, actor pointer and save records are never replaced. */
static struct DbGearPass {
    Word actor,info;
    uint16_t old[6],applied[6];
    struct DbGearRoll {Word hit,id;uint16_t old,applied;} crit[3];
} db_pass;

static bool db_gear_enter(Word manager){
    unsigned mail=db_scroll_level(DB_MAIL_SHIFT);
    bool dragon=db_dragon&&db_external()&&!db_skills_inactive()&&db_d.actor==owner&&
                !area_paused&&!quest_ended&&(!page||(db_dragon&3));
    if((!db_gear.raw&&!mail&&!dragon)||db_pass.actor||selected>=3||quest_slot!=selected||
       !manager||manager!=U(base,0x1857830))return false;
    Word m=U(base,0x1885b58),a=m?call(0x2772c4,m,0,0,0):0;
    if(!a||a!=(db_gear.raw?db_gear.actor:owner)||U(a,0)!=base+VT||U(a,0x13c8)||(int16_t)H(a,0x13d6)<=0)return false;
    Word info=U(a,0x13c4);
    if(!info||B(info,1236)!=11)return false;
    db_pass.actor=a;db_pass.info=info;
    /* GU 175918 / 175ff4 / 178b00 read the signed defense and elemental
     * resistances directly from the local combat summary. Bound the override
     * to this synchronous collision pass. Do not touch permanent armor data. */
    for(unsigned i=0;i<6;i++){
        unsigned at=0x34a+2*i;
        db_pass.old[i]=H(info,at);
        int v=(int16_t)db_pass.old[i];
        if(db_gear.raw)v=i?db_gear.resist[i-1]:(int)db_gear.defense;
        if(dragon&&a==owner){
            if(!i&&!page)v+=10*((db_dragon>>2)&3);
            if(i)v=!page&&(db_dragon&3)?0:db_dragon_resist(a,i-1);
        }
        if(mail){
            if(i&&page==1)v-=sb_mail_penalty(mail,1);
            if(!i&&!page){v-=sb_mail_penalty(mail,0);if(v<1)v=1;}
        }
        db_pass.applied[i]=(uint16_t)v;
        H(info,at)=db_pass.applied[i];
    }
    return true;
}
static void db_gear_leave(void){
    for(unsigned i=0;i<3;i++){
        struct DbGearRoll *r=db_pass.crit+i;
        Word h=r->hit;
        if(!h)continue;
        if(U(h,0xc)==db_pass.actor&&H(h,0x34)==r->id&&H(h,0x90)==r->applied)
            H(h,0x90)=r->old;
        r->hit=0;
    }
    for(unsigned i=0;i<6;i++){
        unsigned at=0x34a+2*i;
        if(H(db_pass.info,at)==db_pass.applied[i])H(db_pass.info,at)=db_pass.old[i];
    }
    db_pass.actor=db_pass.info=0;
}
static float db_gear_physical(Word hit,float rate){
    Word a=db_pass.actor;
    if(!db_gear.raw||!a||!hit||U(hit,0xc)!=a||B(hit,0x10)||!(U(hit,0x30)&0x20u)||
       (U(hit,0x30)&0x100000u)||U(a,0x13c4)!=db_pass.info)return rate;
    const struct Contact *c=resolve_contact(a,hit);
    if(!c||(c==contacts+2&&(!c->live||a!=owner||H(hit,0x34)!=c->id)))return rate;
    int native=(int16_t)H(db_pass.info,0x320);
    if(native<=0)return rate;
    /* Replace only the baseline while retaining other RM rate multipliers.
     * GU rolls affinity from this work, not from the character sheet. Undo
     * the hand-local override after the weapon's own Strife/Hellion layer. */
    float adjusted=rate*(float)db_gear.raw/(float)native;
    if(U(hit,0x30)&0x20000u){
        struct DbGearRoll *r=db_pass.crit+(c-contacts);
        if(r->hit!=hit||r->id!=H(hit,0x34)){
            r->hit=hit;r->id=H(hit,0x34);r->old=H(hit,0x90);
            int aff=(int16_t)r->old+db_gear.affinity-(int16_t)H(db_pass.info,0x322);
            r->applied=(uint16_t)(aff>100?100:aff< -100?-100:aff);
            H(hit,0x90)=r->applied;
        }
    }
    if(!db_gear.logged){
        db_gear.logged=true;
        db_log(1,"[db.gear] blade mode=%u attack=%u base=%u crit=%d defense=%u rate1000=%u",
               db_mode(),db_gear.raw,(unsigned)native,(int16_t)H(hit,0x90),
               db_gear.defense,(unsigned)(adjusted*1000.f+.5f));
    }
    return adjusted;
}
