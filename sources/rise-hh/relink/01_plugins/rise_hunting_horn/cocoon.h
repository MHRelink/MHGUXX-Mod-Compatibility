#pragma once
/* HHShell020 has an initialization state, three charge states and a
 * one-shot blast. The final one-second state is for the effect tail. */
struct Cocoon {float pos[3],remaining,age;unsigned area,energy;};
static bool hears_bead(const struct Cocoon *q,unsigned area,float x,float y,float z,bool big){
    if(q->remaining<=0.f||q->area!=area)return false;
    float dx=q->pos[0]-x,dy=q->pos[1]-y,dz=q->pos[2]-z;
    float r=big?BEAD_BIG_RANGE:BEAD_RANGE;
    return dx*dx+dz*dz<r*r&&dy>-BEAD_HEIGHT&&dy<BEAD_HEIGHT;
}
/* GU refreshes/upgrades on each call. A Resonance Bead must not
 * upgrade an attack effect twice from the same performance. */
static unsigned bead_attack(unsigned color,const unsigned lanes[3],unsigned mask){
    unsigned id=color==2?74:2;
    for(unsigned j=0;j<3;j++)
        if((mask&(1u<<j))&&attack_rank[lanes[j]]>=attack_rank[id])return 0;
    return id;
}
static unsigned egg_rank(unsigned energy){
    return energy>=100?3:energy>=BLOOM_BIG?2:energy>=BLOOM_MEDIUM?1:0;
}
static unsigned expansion(unsigned mask,bool echo_mode,bool big){
    unsigned n=(mask&1u)+((mask>>1)&1u)+((mask>>2)&1u);
    return big?EGG_BIG:EGG_SMALL+(echo_mode?EGG_ECHO*n:0);
}
static bool bloom_ready(const struct Cocoon *q,unsigned area){
    return q->remaining>0&&q->area==area&&q->age>=BLOOM_START;
}
static bool bloom_add(struct Cocoon *q,unsigned area,unsigned add){
    if(!add||!bloom_ready(q,area)||q->energy>=100)return false;
    q->energy=add>=100-q->energy?100:q->energy+add;
    return true;
}
static bool bloom_tick(struct Cocoon *q,unsigned area,float dt,float distance2){
    if(q->remaining<=0)return false;
    if(q->area!=area){q->remaining=0;return false;}
    q->age+=dt;
    q->remaining-=dt;
    if(q->age<BLOOM_START)return false;
    return q->remaining<=0||q->energy==100||distance2>=BLOOM_LIMIT*BLOOM_LIMIT;
}
