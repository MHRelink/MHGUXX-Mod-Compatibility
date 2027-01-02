#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef uintptr_t Word;
static Word owner=1,quest_slot,selected,db_vitals,pulse;
static unsigned quest_ended,paused,blue,cleanses,der;
static uint16_t data[0x3000/2];
static float timer,immunizer;
#define H(a,i) data[((void)(a),(i)/2)]
#define F(a,i) (*((i)==0x13ec?&immunizer:&timer))
#define TRACE(...) ((void)0)
#define db_scroll_level(x) der
#define db_external() 1
#define db_skills_inactive() 0
#define db_berserk_local(a) (!paused&&(a)==owner)
#define db_berserk_active(a) blue
#define db_berserk_red(a) (H(a,0x13da)=H(a,0x13d6))
#define DB_PULSE 7
static Word blight;
static Word db_rules(Word slot,unsigned phase,unsigned clean,unsigned extra){
    if(phase==13){Word loss=blight;blight=0;return loss;}
    assert(!slot&&phase==7&&!extra);
    cleanses+=clean;
    Word ret=pulse;pulse=0;return ret;
}
static void call(Word addr,Word a,unsigned amount,Word ptr,int mode){
    assert(a==owner&&addr==0x2f0c9c&&ptr&&mode==4);
    H(a,0x13d6)+=amount;
}
static void db_wire_grant(Word a){(void)a;}
static struct {Word actor;float boost;} db_life;
#include "../../db_vital.inc"
static void tick(unsigned ticks){while(ticks--)db_vital_step(owner,1);}
#define HP H(owner,0x13d6)
int main(void){
    H(owner,0x13d8)=100;HP=30;
    db_vitals=(3<<2)|(4<<4);
    tick(59);assert(HP==30);
    H(owner,0x13da)=32;tick(29);assert(HP==30);
    tick(1);assert(HP==31);
    H(owner,0x13da)=31;tick(59);assert(HP==31);
    tick(1);assert(HP==32);
    db_vital_reset();HP=30;H(owner,0x13da)=0;
    db_vitals=3|(3<<2)|(3<<4)|(3<<7)|(2<<9);
    assert(!db_internal_heal()&&db_vital_up(owner)==3);
    assert(db_vital_scale(owner,20,false)==26);
    blue=1;assert(db_vital_scale(owner,40,true)==39);
    tick(2400);assert(HP==69);
    der=1;tick(120);assert(HP==69);der=0;
    pulse=(400u<<16)|40;tick(1);assert(HP==72&&db_infection(owner)==2);
    assert(db_frenzy_cost(owner)==.8f);
    pulse=40;tick(1);assert(HP==72);
    tick(58);assert(HP==71);
    pulse=200u<<16;tick(1);
    assert(HP==100&&cleanses==1&&db_cured_affinity(owner)==25);
    paused=1;tick(3600);assert(db_v.window==3600);paused=0;
    tick(3600);assert(!db_cured_affinity(owner));
    pulse=600u<<16;tick(1);assert(db_infection(owner)==2);
    pulse=100u<<16;tick(1);assert(cleanses==2);
    quest_ended=1;tick(1);assert(!db_v.actor);quest_ended=0;
    blue=0;HP=50;H(owner,0x13da)=60;tick(120);assert(HP==54);
    HP=1;pulse=20u<<16;tick(180);assert(HP==1);
    db_vitals=0;tick(1);assert(!db_v.actor);
    db_vitals=1<<9;HP=100;pulse=1<<16;tick(1);
    tick(7199);assert(db_infection(owner));tick(1);
    assert(db_v.failed&&!db_cured_affinity(owner)&&!db_infection(owner));
    HP=50;H(owner,0x13da)=80;pulse=700<<16;tick(1);
    assert(H(owner,0x13da)==50&&!db_cured_affinity(owner)&&cleanses==2);
    paused=1;tick(100);paused=0;
    tick(5398);assert(db_v.failed);tick(1);assert(!db_v.failed);
    pulse=1<<16;tick(1);assert(db_infection(owner));
    for(unsigned lv=1;lv<=3;lv++){
        db_vital_reset();HP=100;blue=0;
        db_vitals=(lv<<11)|(3<<7);
        pulse=499;tick(1);assert(!db_v.stage&&db_v.blood==499*400&&!db_infection(owner));
        pulse=1000;tick(11);assert(!db_v.stage);
        pulse=1;tick(1);assert(db_v.stage==1&&HP==100&&db_v.awake==1800);
        assert(db_awake_bonus(owner,false)==(lv==3?15:5));
        tick(1799);pulse=1000;tick(1);assert(db_v.stage==1&&db_v.blood==400000);
        tick(12);pulse=500;tick(1);
        assert(db_v.stage==2&&db_v.awake==1800);
        assert(db_awake_bonus(owner,false)==(10u<<(lv-1))&&db_awake_bonus(owner,true)==10*lv);
        tick(12);pulse=1000;tick(1);assert(db_v.awake==1787);
        tick(1787);assert(!db_v.blood&&!db_awake_bonus(owner,true));
    }
    db_vital_reset();HP=25;blue=1;db_vitals=3|(3<<7)|(3<<11);
    pulse=400;tick(1);assert(HP==64&&db_v.blood==39*4000);
    tick(12);pulse=120;tick(1);assert(HP==75&&db_v.stage==1);
    db_vital_reset();assert(!db_v.blood&&!db_v.stage);
    /* 20 seconds of uncapped blue recovery. No double application,
       no credit to Awakening, and no timer write. */
    for(unsigned active=0;active<=1;active++){
        db_vital_reset();HP=20;blue=1;db_vitals=3|(3<<4)|(3<<7)|(3<<11);
        immunizer=active?18000.f:0.f;
        tick(1200);assert(HP==(active?59:39)&&db_v.rem==(active?0u:2000u));
        assert(!db_v.blood&&immunizer==(active?18000.f:0.f));
    }
    db_vital_reset();HP=20;blue=0;db_vitals=3<<4;
    H(owner,0x13da)=20;tick(20);immunizer=0;
    tick(19);assert(HP==20);tick(1);assert(HP==21);
    immunizer=60;paused=1;tick(60);paused=0;
    der=1;tick(60);der=0;assert(HP==21);
    db_vitals=2<<4;tick(60);assert(HP==21);
    db_vitals=(3<<4)|(3<<2);H(owner,0x13da)=30;
    tick(29);assert(HP==21);tick(1);assert(HP==22);
    db_vital_reset();db_vitals=(3<<7)|(3<<11);HP=30;
    pulse=50;tick(1);assert(HP==35);
    tick(10);pulse=90;tick(1);assert(HP==35);
    pulse=40;tick(1);assert(HP==39&&db_v.blood==9*4000);
    assert(db_v.cooldown==12);tick(12);assert(HP==39);
    db_vital_reset();db_vitals=0x8000u;HP=30;H(owner,0x13da)=40;
    db_life.actor=owner;db_life.boost=3600;immunizer=60;
    tick(59);assert(HP==30);tick(1);assert(HP==31);
    db_vital_reset();db_vitals|=3<<4;H(owner,0x13da)=31;
    tick(29);assert(HP==31);tick(1);assert(HP==32);
    db_life.boost=0;immunizer=0;tick(59);assert(HP==32);tick(1);assert(HP==33);
    puts("PASS Immunizer, expiration, phase isolation and 11/12 tick multi-hit");
    db_vital_reset();blue=0;HP=100;db_vitals=0x8000u|(3<<11);
    blight=500;tick(1);assert(db_v.blood==15*4000);
    tick(10);blight=100;tick(1);assert(db_v.blood==15*4000);
    HP=10;H(owner,0x13da)=50;
    blight=500;tick(1);assert(HP==50&&db_v.stage==1&&db_v.blood==55*4000);
    db_vitals|=3<<7;pulse=100;blight=100;tick(1);
    assert(HP==60&&db_v.blood==65*4000);
    tick(11);blue=1;pulse=100;blight=100;tick(1);
    assert(db_v.blood==86*4000&&HP==81);
    HP=0;tick(1);assert(!db_v.blight_cd&&!db_v.blood);
    puts("PASS Bloodblight caps, 11/12 ticks, Blood Rite overlap, Berserk and faint");
    puts("PASS fractions, cooldown, pause, floor, red speed, stages, cure and reset");
}
