#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef uintptr_t Word;
static Word owner=1;
static unsigned page,quest_ended,enabled=1,paused,blocks,heals;
static uint16_t data[0x3000/2];
static float timer;
#define H(a,i) data[(i)/2]
#define F(a,i) timer
#define TRACE(...) ((void)0)
#define db_scroll_level(x) enabled
#define db_berserk_local(a) (!paused)
#define db_berserk_active(a) 0
#define db_berserk_red(a) ((void)0)
static void call(Word addr,Word a,unsigned delta,Word survived,int mode){
    assert(addr==0x2f0c9c&&a==owner&&survived&&mode==4);
    if(blocks)return;
    if(delta!=0u-1)heals++;
    H(a,0x13d6)+=delta;
}
#include "../../db_scroll.inc"
static void seconds(unsigned n){for(unsigned i=0;i<n*60;i++)db_scroll_step(owner,1.f);}
int main(void){
    assert(db_qurio_element(1,1)==8&&db_qurio_element(3,2)==20);
    H(owner,0x13d6)=150;
    blocks=1;seconds(10);blocks=0;paused=1;seconds(1);paused=0;
    assert(!db_scroll.lost);
    seconds(49);assert(!db_qurio_stage(owner)&&timer==7);
    timer=80;seconds(1);assert(db_qurio_stage(owner)==1&&timer==80);
    page=1;seconds(0);db_scroll_step(owner,0);db_scroll_step(owner,0);
    assert(heals==1&&H(owner,0x13d6)==150&&!db_scroll.lost);
    seconds(100);assert(db_qurio_stage(owner)==2&&H(owner,0x13d6)==50);
    page=0;db_scroll_step(owner,0);assert(heals==2&&H(owner,0x13d6)==150);
    H(owner,0x13d6)=2;seconds(101);assert(H(owner,0x13d6)==1&&db_scroll.lost==1);
    enabled=0;seconds(1);assert(!db_scroll.actor);
    enabled=1;seconds(1);quest_ended=1;seconds(1);assert(!db_scroll.actor);
    quest_ended=0;H(owner,0x13d6)=0;seconds(1);assert(!db_scroll.actor);
    puts("PASS debit, timer, stages, swap, 1 HP floor, disabled, end and death");
}
