#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t Word;
enum {owner=1,base=0,selected=0};
static unsigned page,quest_ended,db_mantles,pulse,test_hp=100,edge,damage,invalid,falling,out=1,far;
static float bug_left[4],bug_max[4],stamina=100,zero;
static Word flags;
static Word *word(Word a,Word i){
    static Word ptr;
    if(i==0x2850)return &flags;
    ptr=i==0x1851fe0?2:a==2&&i==0x1c?3:a==3&&i==0x17b0?1:i==0x1428?4:0;
    return &ptr;
}
#define U(a,i) (*word(a,i))
static uint16_t timers[0x3000/2]={[0x1b6/2]=10};
#define H(a,i) timers[((void)(a),(i)/2)]
static unsigned char status[1600]={[416]=1};
#define B(a,i) status[((void)(a),(i)%1600)]
static float effects[0x3000/4];
#define F(a,i) (*((i)>=0x28e4?&effects[(i)/4]:(i)==0x13e0?&stamina:(i)==0x13e4?&test_cap:((a)==3&&far)?&distant:&zero))
static float test_cap=100,distant=4000;
#define TRACE(...) ((void)0)
#define db_external() (!invalid)
#define db_skills_inactive() 0
#define db_berserk_local(a) ((a)==owner)
#define drawn(a) out
static void heal_edge(Word a,unsigned amount){assert(a==owner);edge+=amount;}
static struct {unsigned blight;} db_v;
static unsigned relief;
static Word db_rules(unsigned slot,unsigned op,unsigned h,unsigned v){
    if(op==15){assert(slot==selected&&!h&&!v);relief++;return 960;}
    assert(slot==selected&&op==9&&h<=1&&!v);Word p=pulse;pulse=0;return p;
}
static void call(Word at,Word t,Word part,Word power,Word kind){
    assert(at==0x9d6f8&&t==3&&part==2&&kind==1);damage+=power;
}
#include "../../db_dragon.inc"
#include "../../db_mantle.inc"
static bool db_mantle_knockback(Word a){return a==owner&&falling;}
static void tick(unsigned n){while(n--)db_mantle_step(owner,1);}
static void hit(unsigned n){pulse=(10u<<16)|(2u<<8)|n;tick(1);}
int main(void){
    H(owner,0x13d6)=test_hp;
    for(unsigned i=1;i<=3;i++){
        db_mantle_reset();page=0;flags=0x7ff;damage=edge=falling=0;out=1;
        db_mantles=i|(i<<2)|(i<<4)|(310<<6);
        unsigned need=(unsigned[]){0,75,56,38}[i],wait=i==1?1800:900;
        hit(need-1);assert(!db_m.dust);hit(1);assert(db_m.dust==1);
        tick(wait-3);assert(!db_heaven(owner));tick(1);
        assert(db_heaven_rate(owner)==(i==3?0.f:.5f));
        H(owner,0x288c)=H(owner,0x28e0)=123;
        for(unsigned off=0x28e4;off<=0x2900;off+=4)F(owner,off)=120;
        B(owner,0x28e8)=6;
        B(owner,0x29b8)=1;
        page=1;tick(2);
        assert(H(owner,0x288c)==(i==3?0:123)&&H(owner,0x28e0)==(i==3?0:123));
        assert(B(owner,0x28e8)==(i==3?0:6));
        for(unsigned off=0x28e4;off<=0x2900;off+=4)
            assert(F(owner,off)==(i==3&&off!=0x28e8&&off!=0x28f0?0:120));
        assert(B(owner,0x29b8)==(i==3?0:1));
        H(owner,0x288c)=32;tick(1);assert(H(owner,0x288c)==32);
        assert(edge==50&&flags==(i==3?0x400:0x7ff));
        assert(db_mantle_damage(owner,40)==20&&db_mantle_damage(owner,40)==40);
        falling=1;tick(1);assert(!db_heaven(owner));falling=0;
        if(i!=1)assert(damage==93);
        db_wire_grant(owner);assert(db_wire_count()==4&&db_m.wire==1800*i);
        bug_left[0]=77;bug_left[3]=123;out=0;tick(i==1?60:180);
        assert(db_wire_count()==3&&!bug_left[3]&&bug_left[0]==77);
        db_mantle_reset();damage=0;out=1;hit(need);tick(1200);
        assert(db_m.dust==2);hit(1);assert(damage==388&&!db_m.dust);hit(1);assert(damage==388);
        far=1;tick(1);assert(!db_heaven(owner));far=0;
        invalid=1;tick(1);assert(!db_m.actor);invalid=0;
        if(i==3){
            db_mantles=3u<<2;page=0;edge=0;hit(1);tick(900);
            db_v.blight=1200;page=1;tick(1);
            assert(edge==50&&relief==1&&!H(owner,0x288c));
            H(owner,0x288c)=32;page=0;tick(1);
            assert(edge==100&&relief==1&&H(owner,0x288c)==32);
            tick(598);page=1;tick(1);
            assert(edge==150&&relief==2&&!H(owner,0x288c));
            db_v.blight=0;db_mantle_reset();
        }
    }
    for(unsigned lv=1;lv<=5;lv++){
        db_mantles=(lv<<18)|(310<<6);
        tick(10000);assert(!db_latent(owner));
        hit(2);far=1;tick(100);far=0;
        tick(9883);assert(!db_latent(owner));tick(1);
        assert(db_latent(owner)==lv&&db_heaven_rate(owner)==(lv<3?.7f:.5f));
        tick(7199);assert(db_latent(owner)==lv);
        tick(1);assert(!db_latent(owner));
        db_mantle_reset();
    }
    db_mantles=310<<6;
    for(unsigned lv=1;lv<=3;lv++){
        db_mantle_reset();page=0;db_dragon=lv|(lv<<2);
        tick(6500);assert(!db_d.anger);
        hit(1);tick(2000);page=1;hit(39);assert(!db_d.free&&db_d.hits==39);
        page=0;tick(1);assert(!db_d.hits);
        tick(3998);assert(db_d.anger==6000);
        unsigned bonus=(unsigned[]){0,6,11,37}[lv];
        assert(db_dragon_element(owner)==bonus);
        page=1;hit(39);assert(db_d.free==1800*lv-1&&db_heaven_rate(owner)==0.f);
        hit(1);assert(db_d.hits==40&&!db_dragon_element(owner));
        assert(db_dragon_resist(owner,0)==((int[]){0,13,20,25}[lv]));
        page=0;tick(1);assert(!db_d.free&&db_heaven_rate(owner)==1.f);
        assert(db_dragon_element(owner)==((unsigned[]){0,13,22,56}[lv]));
        page=1;tick(1);assert(!db_d.hits&&!db_d.free);
    }
    db_mantle_reset();db_dragon=15;page=1;
    hit(39);tick(599);assert(db_d.hits==39);tick(1);assert(!db_d.hits);
    hit(40);tick(610);assert(db_d.hits==40);page=0;tick(1);
    assert(db_dragon_element(owner)==56);
    tick(5999);page=1;stamina=90;tick(1);stamina=60;tick(1);assert(stamina==90);
    tick(5398);assert(db_heaven_rate(owner)==1.f);
    page=0;db_dragon=3;db_resists=0x7f80ff00u;
    assert(db_dragon_element(owner)==19);
    db_dragon=15;db_resists=0x50505050;db_d.hits=40;
    assert(db_dragon_element(owner)==61);
    db_dragon|=50u<<8;assert(db_dragon_element(owner)==62);
    invalid=1;tick(1);assert(!db_d.actor&&!db_dragon_element(owner));
    puts("PASS Dragon Conversion and Furious, signed resistances, cap, both swaps and reset");
    puts("PASS ranks, shield once, swap, orange and blue, wire expiry, distance, ownership");
}
