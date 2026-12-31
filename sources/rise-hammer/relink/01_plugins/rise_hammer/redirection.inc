/* Both sheathed pairs and the drawn pair carry Hammer's type 10 reflex.
   Keep the Hammer's existing page change at acceptance. A contact during
   the following window changes only the exit and the recovery reward. */
#include "../rise_charge_blade/redirection_recovery.h"
static struct {
    unsigned area;
    bool armed,automatic,align,confirm;
} hm_redirect;
static bool swap_motion(unsigned id){
    return id==2980||id==2986||id==2987||id==2988||id==2991||id==2992;
}
static void reset_redirect(void){
    hm_redirect.armed=hm_redirect.automatic=hm_redirect.align=hm_redirect.confirm=false;
}
static bool redirect_open(Word a){
    float f=F(a,0x500);
    return hm_redirect.armed&&a==owner&&swap_motion(node)&&bound(a)&&owned_mode(a)&&
           f>=0.f&&f<17.f&&!B(a,0x2505)&&!quest_ended&&
           hm_redirect.area!=0xff&&B(a,0x1054)==hm_redirect.area&&
           (int16_t)H(a,0x13d6)>0&&!menu_open()&&!forge_graphics_isMenuOpen();
}
static bool evasive_damage(unsigned kind){
    return !(kind>=25&&kind<=29)&&kind!=58&&kind!=67&&kind!=68&&kind!=70;
}
/* Validation follows the same GU hit packet contract as Dual Blades.
   Check this pass's new ring entry, not a pending packet or a nearby
   monster. A mixed-owner or overlong list must fall through untouched. */
static Word redirect_contact(Word manager,Word a,unsigned before){
    if(before>=20||!B(a,0x31e0)||B(a,0x31e8)!=(before+1)%20||
       (int16_t)H(a,0x321c)<0||!evasive_damage(B(a,0x3216)))return 0;
    unsigned request=H(a,0x31ea+2*before),tag=H(a,0x3214);
    Word h=U(manager,0x2020),source=0;
    for(unsigned n=0;h&&n<CAPACITY;n++,h=U(h,0x2c)){
        if(h<0x200000||h>=0xff000000||(h&3))return 0;
        if(H(h,0x34)!=request||H(h,0x36)!=tag||B(h,7)!=hm_redirect.area)continue;
        Word from=U(h,0xc);
        if(!from||from==a||(B(h,0x10)!=1&&B(h,0x6e)!=1)||B(h,0x3a)==65||
           (source&&from!=source))return 0;
        source=from;
    }
    return h?0:source;
}
static void redirect_to_backstep(Word a,Word source,unsigned request);
static Word hammer_contact_pass(Word manager,Word a){
    if(!hm_redirect.armed||B(a,0x31e0)||!redirect_open(a))return native_collision(manager);
    unsigned before=B(a,0x31e8);
    Word result=native_collision(manager);
    if(a==owner&&redirect_open(a)){
        Word source=redirect_contact(manager,a,before);
        if(source)redirect_to_backstep(a,source,H(a,0x31ea+2*before));
    }
    return result;
}
