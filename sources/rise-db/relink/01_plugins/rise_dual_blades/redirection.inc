/* Both native hunter damage producers append the request ID at +31ea
   before publishing the packet. Observe our existing collision pass and
   keep only an unambiguous, newly queued monster hit in the same area. */
#include "../rise_charge_blade/redirection_recovery.h"
static void redirect_hit(Word a,Word hit);
static bool evasive_damage(unsigned kind){
    return !(kind>=25&&kind<=29)&&kind!=58&&kind!=67&&kind!=68&&kind!=70;
}
static bool redirect_window(Word a){
    float f=F(a,0x500);
    return db_redirect()!=0&&swap_pending&&swap_id(node)&&bound(a)&&f>=0.f&&f<17.f&&
           !B(a,0x2505)&&redirection.area==B(a,0x1054)&&redirection.area!=0xff&&
           (int16_t)H(a,0x13d6)>0&&!blocked();
}
static Word redirect_source(Word manager,Word a,unsigned before){
    if(!B(a,0x31e0)||before>=20||B(a,0x31e8)!=(before+1)%20||
       (int16_t)H(a,0x321c)<0||!evasive_damage(B(a,0x3216)))return 0;
    unsigned req=H(a,0x31ea+before*2),tag=H(a,0x3214);
    Word h=U(manager,0x2020),match=0;
    TRACE("[db] swap packet node=%u f100=%u ring=%u req=%u tag=%u kind=%u head=%x",node,
        (unsigned)(F(a,0x500)*100),before,req,tag,B(a,0x3216),h);
    for(unsigned i=0;h&&i<HIT_SHAPES;i++,h=U(h,0x2c)){
        if(h<0x200000||h>=0xff000000||(h&3))return 0;
        TRACE("[db] swap shape work=%x owner=%x family=%u/%u area=%u req=%u tag=%u kind=%u target=%x",h,
            U(h,0xc),B(h,0x10),B(h,0x6e),B(h,7),H(h,0x34),H(h,0x36),B(h,0x3a),U(h,0xb0));
        if(H(h,0x34)!=req||H(h,0x36)!=tag||B(h,7)!=B(a,0x1054))continue;
        if(!U(h,0xc)||U(h,0xc)==a||(B(h,0x10)!=1&&B(h,0x6e)!=1)||B(h,0x3a)==65)return 0;
        if(match&&U(match,0xc)!=U(h,0xc))return 0;
        match=h;
    }
    return h?0:match;
}
static Word contact_pass(Word manager,Word a){
    bool watch=db_v.challenge&&db_v.actor==a&&db_vital_local(a);
    bool swap=swap_pending&&redirect_window(a);
    if((!watch&&!swap)||B(a,0x31e0))return native_collision(manager);
    unsigned before=B(a,0x31e8);
    Word result=native_collision(manager);
    if(a==owner&&B(a,0x31e0)){
        Word hit=redirect_source(manager,a,before);
        if(watch&&db_v.actor==a){
            /* The shape list is gone by the HP callback. Save no pointers
               to hit work and require the same request and tag there. */
            db_v.pending=0;
            if(hit&&U(hit,0xb0)==a&&(int16_t)H(a,0x321c)>0){
                db_v.pending=U(hit,0xc);
                db_v.request=H(hit,0x34);
                db_v.tag=H(hit,0x36);
                db_v.ring=before;
                db_v.ttl=6.f;
            }
        }
        if(!swap||!redirect_window(a))return result;
        if(hit&&db_redirect()==1){
            redirection.braced=true;
            redirection.ring=before;
            redirection.tag=H(a,0x3214);
            redirection.request=H(a,0x31ea+before*2);
        }else if(hit)redirect_hit(a,hit);
    }
    return result;
}
