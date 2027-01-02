/* Compile the shipping include against a tiny GU actor / HUD fixture.
 * The real ARM bindings, native death animation and game HUD need Relink. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t Word;
typedef Word (*Call)(Word,Word,Word,Word);
typedef struct {void *address; bool enabled;} Patch;
enum {VT=0x174f2b4, DB_STRIFE, DB_BERSERK, PLAYER=0x1000, OTHER=0x5000, HUD=0x9000};
static const Word base=0x200000;
static _Alignas(8) uint8_t data[0x9600];
static Word owner,view_actor,patch_slot,manager=0x1111,hook_value;
static bool quest_ended,area_paused,hook_ok=true;
static unsigned page,strife,berserk,alarms,faints,hits;
static unsigned guts,guard_seen;
static bool foreign_write;
static unsigned transfer;
static unsigned db_level(unsigned id){return id==DB_STRIFE?strife:berserk;}
static Word *word(Word a,Word o){
    if(a==base&&o==0x1885b58)return &manager;
    if(a==base+VT+0x4f0&&!o)return &patch_slot;
    assert(a&&a+o+4<=sizeof data);
    return (Word*)(data+a+o);
}
#define U(a,o) (*word(a,o))
#define F(a,o) (*(float*)(data+(a)+(o)))
#define H(a,o) (*(uint16_t*)(data+(a)+(o)))
#define B(a,o) data[(a)+(o)]
#define TRACE(...) do { if(0) printf(__VA_ARGS__); } while(0)
static void db_log(int n,const char *msg){assert(n==2&&strstr(msg,"Berserk disabled"));alarms++;}
static bool camera_site(Word a,Word b,Word c){return a==base+0x645868&&b==0xe92d48f0&&c==0xe1a04000;}
static Word gauge(Word hud,Word b,Word c,Word d){
    assert(b==7&&c==8&&d==9);
    F(hud,0x60)=H(view_actor,0x13d6); F(hud,0xcc)=H(view_actor,0x13da);
    return 11;
}
static void db_add_hook(void *p,void *handler,void **out){
    assert((uintptr_t)p==base+0x645868&&handler);
    *out=hook_ok?(void*)gauge:NULL;
}
static Patch db_make_patch(void *p,const void *fn,Word size,Word flags){
    assert((uintptr_t)p==base+VT+0x4f0&&size==4&&!flags);
    hook_value=(Word)(uintptr_t)*(const Call*)fn;
    return (Patch){p,false};
}
static void db_enable_patch(Patch *p){p->enabled=true;patch_slot=hook_value;}
static void db_disable_patch(Patch *p){p->enabled=false;patch_slot=base+0x2a451c;}
static Word call(Word,Word,Word,Word,Word);
static bool db_internal_heal(void){return false;}
static unsigned db_vital_up(Word a){(void)a;return 0;}
static bool db_blight_contact(Word a){(void)a;return false;}
static void db_blight_keep(Word a,unsigned hp){(void)a;(void)hp;}
static unsigned db_vital_scale(Word a,unsigned n,bool blue,Word mode){(void)mode;(void)a;(void)blue;return n;}
static unsigned db_mantles,db_dragon;
static unsigned db_mantle_damage(Word a,unsigned n){(void)a;return n;}
static Word db_vitals,quest_slot,selected;
static bool db_external(void){return true;}
static bool db_skills_inactive(void){return false;}
#include "../../db_berserk.inc"
static Word call(Word off,Word a,Word b,Word c,Word d){
    if(off==0x276278){assert(a==manager&&!b&&!c&&!d);return view_actor;}
    if(off==0x2864c4)return b==0xc0&&(guts&1);
    if(off==0x2864d4)return b==0x2b&&(guts&2);
    if(off==0x2864e0)return b==0x59&&(guts&4);
    if(off==0x2f0c9c){
        assert(a==owner&&(int32_t)b<0&&c&&d==1);
        Word dead=db_berserk_hp(a,b,d,0);
        /* f_4f0c9c clears the red endpoint before dispatching the cart. */
        if(dead){H(a,0x13da)=0;faints++;}
        return dead;
    }
    assert(off==0x2a451c&&a);
    int now=H(a,0x13d6)+(int32_t)b;
    if(now>H(a,0x13d8))now=H(a,0x13d8);
    H(a,0x13d6)=now>0?now:0;
    if(H(a,0x13da)<H(a,0x13d6))H(a,0x13da)=H(a,0x13d6);
    return !H(a,0x13d6);
}
static Word contact(Word a,Word damage,Word mode,Word d){
    assert(d==44);
    hits++;
    if(B(a,0x31e0)&&damage){
        unsigned initial=H(a,0x13d6);
        db_berserk_hp(a,0u-damage,mode,0);
        guard_seen=db_berserk_guts;
        if(mode==2&&initial>=64&&damage>=initial){
            if(guts&5)assert(U(a,0x2874)==1);
            if(guts&2)assert(U(a,0x2878)==1);
            if(foreign_write)U(a,0x2878)=2;
            if(transfer==1)owner=OTHER;
            if(transfer==2)area_paused=true;
            if(transfer==3)view_actor=OTHER;
            if(transfer==4)db_berserk_reset();
            if(transfer==5)B(a,0x1054)++;
            if(transfer==6)U(a,0x13c4)++;
        }
    }
    return 22;
}
static void take(Word a,Word value,Word mode,bool pending){
    H(a,0x321c)=value;B(a,0x31e0)=pending;
    assert(db_berserk_damage(contact,a,value,mode,44)==22&&!db_berserk_contact);
}
static void start(unsigned hp,unsigned end,unsigned lv){
    db_berserk_reset();owner=view_actor=PLAYER;page=1;
    strife=3;berserk=lv;area_paused=quest_ended=false;
    for(Word a=PLAYER;a<=OTHER;a+=OTHER-PLAYER){
        U(a,0)=base+VT;H(a,0x2506)=1;U(a,0x13c4)=0x2222;
        U(a,0x2874)=U(a,0x2878)=0;
        H(a,0x13d6)=hp;H(a,0x13d8)=150;H(a,0x13da)=end;
        F(a,0x13e0)=550.f;F(a,0x13e4)=600.f;
    }
    db_berserk_step(owner,0.f);
}
static void ticks(unsigned n,float dt){while(n--)db_berserk_step(owner,dt);}
int main(void){
    const Word a=PLAYER;
    db_berserk_install();assert(alarms==1&&!db_berserk_ready&&!patch_slot);
    patch_slot=base+0x2a451c;hook_ok=false;db_berserk_install();
    assert(alarms==2&&!db_berserk_ready&&patch_slot==base+0x2a451c);
    start(79,110,2);ticks(60,1.f);assert(H(a,0x13d6)==79&&!db_berserk.actor);
    hook_ok=true;db_berserk_install();assert(db_berserk_ready&&patch_slot==hook_value);
    start(75,121,2);
    assert(H(a,0x13d6)==121&&H(a,0x13da)==121&&db_strife_unlimited(a));
    assert(db_berserk_gauge(HUD,7,8,9)==11&&F(HUD,0x60)==0&&F(HUD,0xcc)==121);
    view_actor=OTHER;db_berserk_gauge(HUD,7,8,9);assert(F(HUD,0x60)==75);
    page=0;ticks(3,0.f);assert(H(a,0x13d6)==61&&H(a,0x13da)==121);
    page=1;ticks(3,0.f);assert(H(a,0x13d6)==121);
    ticks(60,1.f);assert(H(a,0x13d6)==119);
    start(150,150,1);ticks(30,2.f);assert(H(a,0x13d6)==147);
    start(150,150,2);ticks(120,.5f);assert(H(a,0x13d6)==148);
    printf("PASS install fallback, local gauge, odd HP swaps, 30/60/120 Hz elapsed-time control\n");
    start(100,100,2);
    take(a,60,2,false);take(a,0,2,true);take(OTHER,30,2,true);
    assert(db_berserk.twice_rate==2&&H(OTHER,0x13d6)==70);
    take(a,1,1,true);take(a,29,2,true);ticks(60,1.f);
    assert(db_berserk.twice_rate==3&&H(a,0x13d6)==97);
    take(a,30,2,true);take(a,59,1,true);ticks(60,1.f);
    assert(db_berserk.twice_rate==4&&H(a,0x13d6)==93);
    take(a,60,2,true);take(a,2,2,true);ticks(60,1.f);
    assert(db_berserk.twice_rate==8&&H(a,0x13d6)==85&&hits==9);
    area_paused=true;ticks(60,1.f);assert(H(a,0x13d6)==85&&!db_strife_unlimited(a));
    area_paused=false;ticks(60,1.f);assert(H(a,0x13d6)==77&&db_berserk.twice_rate==8);
    page=0;ticks(1,0.f);page=1;ticks(1,0.f);
    assert(H(a,0x13d6)==77&&db_berserk.twice_rate==2);
    db_berserk_hp(a,(Word)-2,4,0);assert(H(a,0x13d6)==75&&H(a,0x13da)==75);
    db_berserk_hp(a,20,0,0);assert(H(a,0x13d6)==90);
    for(unsigned i=0;i<4;i++)db_berserk_hp(a,1,0,0);
    assert(H(a,0x13d6)==93&&H(a,0x13da)==93);
    db_berserk_hp(a,250,0,0);assert(H(a,0x13d6)==150&&!db_berserk.quarters);
    printf("PASS no pending hit, zero, foreign owner, 1/30/60 bands, transfer, reset, ailment and healing\n");
    start(64,64,1);guts=3;
    take(a,63,2,true);assert(!guard_seen);
    take(a,64,1,true);assert(!guard_seen);
    take(a,64,2,true);
    assert(guard_seen==3&&!U(a,0x2874)&&!U(a,0x2878)&&H(a,0x13d6)==64);
    U(a,0x2874)=1;take(a,65,2,true);
    assert(guard_seen==2&&U(a,0x2874)==1&&!U(a,0x2878));
    U(a,0x2874)=0;guts=6;foreign_write=true;take(a,65,2,true);
    assert(guard_seen==3&&!U(a,0x2874)&&U(a,0x2878)==2);
    foreign_write=false;start(63,63,1);take(a,65,2,true);assert(!guard_seen);
    for(transfer=1;transfer<=6;transfer++){
        start(64,64,1);take(a,65,2,true);
        /* Never restore flags into a different or released hunter. */
        assert(U(a,0x2874)==1&&U(a,0x2878)==1);
    }
    transfer=0;
    guts=0;
    printf("PASS mode-2 Guts, spent charge, both flags, concurrent change and owner guards\n");
    /* A direct mode-2 contact is converted once. Native ailment
       deltas use mode 0 and must neither accelerate nor reset the clock. */
    start(100,100,2);
    guts=3;
    take(a,160,2,true);
    assert(guard_seen==3&&H(a,0x13d6)==100&&db_berserk.twice_rate==8);
    assert(!U(a,0x2874)&&!U(a,0x2878));
    ticks(60,1.f);
    assert(H(a,0x13d6)==92);
    db_berserk_hp(a,(Word)-2,0,0);
    take(a,1,2,true);
    ticks(60,1.f);
    assert(H(a,0x13d6)==82&&db_berserk.twice_rate==8);
    page=0;ticks(1,0.f);
    assert(H(a,0x13d6)==41&&H(a,0x13da)==82);
    page=1;ticks(60,1.f);
    assert(H(a,0x13d6)==80&&db_berserk.twice_rate==2);

    /* No direct-hit Guts charge is spent on lethal blue drain.
       Simulate HP restored on the same actor, without calling start(). */
    start(64,64,2);take(a,160,2,true);
    unsigned prior_faints=faints;
    ticks(480,1.f);
    assert(faints==prior_faints+1&&!db_berserk.actor&&!H(a,0x13d6));
    assert(!U(a,0x2874)&&!U(a,0x2878));
    ticks(60,1.f);
    assert(faints==prior_faints+1);
    H(a,0x13d6)=H(a,0x13da)=100;
    ticks(60,1.f);
    assert(H(a,0x13d6)==98&&db_berserk.twice_rate==2);
    guts=0;
    printf("PASS 4x drain, mode-0 loss, smaller hit, reset, faint and actor reuse\n");
    start(40,40,0);
    assert(!db_strife_affinity(a)&&db_strife_element(a)==1.f);
    H(a,0x13da)=129;
    for(unsigned lv=1;lv<=3;lv++){
        strife=lv;
        assert(db_strife_affinity(a)==(lv==1?5:10));
        assert(fabsf(db_strife_element(a)-(1.f+.05f*lv))<.0001f&&!db_strife_unlimited(a));
        H(a,0x13da)=130;
        assert(db_strife_affinity(a)==5*(lv+1));
        assert(fabsf(db_strife_element(a)-(1.f+.05f*(lv+1)))<.0001f&&db_strife_unlimited(a)==(lv==3));
        H(a,0x13da)=129;
    }
    assert(!db_strife_affinity(OTHER));strife=0;assert(!db_strife_affinity(a));
    start(90,90,2);assert(db_strife_unlimited(a));
    F(a,0x13e0)=400.f;ticks(1,1.f);assert(F(a,0x13e0)==550.f);
    F(a,0x13e0)=575.f;ticks(1,1.f);F(a,0x13e0)=400.f;ticks(1,1.f);
    assert(F(a,0x13e0)==575.f);
    F(a,0x13e4)=450.f;F(a,0x13e0)=400.f;ticks(1,1.f);assert(F(a,0x13e0)==450.f);
    ticks(32,1.f);assert(H(a,0x13d6)==89&&!db_strife_unlimited(a));
    F(a,0x13e0)=225.f;ticks(1,1.f);assert(F(a,0x13e0)==225.f);
    start(1,1,1);ticks(24,1.f);
    assert(faints==prior_faints+2&&!H(a,0x13d6)&&!H(a,0x13da)&&!db_berserk.actor);
    ticks(60,1.f);assert(faints==prior_faints+2);
    start(1,1,1);page=0;ticks(1,0.f);assert(H(a,0x13d6)==1&&H(a,0x13da)==1);
    start(1,1,1);db_berserk_hp(a,(Word)-1,0,0);ticks(1,0.f);
    assert(!db_berserk.actor&&!H(a,0x13d6));
    start(120,120,1);quest_ended=true;ticks(60,1.f);
    assert(!db_berserk.actor&&!db_strife_affinity(a)&&H(a,0x13d6)==120);
    quest_ended=false;
    for(unsigned lv=1;lv<=3;lv++){
        unsigned threshold=88-8*lv;
        db_vitals=0x8000|(lv<<13);
        db_life_reset();start(threshold,threshold,0);
        take(a,160,2,true);
        assert(H(a,0x13d6)==1&&db_life.spent);
        H(a,0x2506)=512;db_life_step(a,1.f,false);assert(db_life.spent);H(a,0x2506)=0;
        H(a,0x13d6)=100;
        take(a,160,2,true);
        assert(!H(a,0x13d6));
        db_life_step(a,1.f,false);
        assert(!db_life.spent);
        start(threshold-1,150,0);take(a,160,2,true);
        assert(!H(a,0x13d6)&&!db_life.spent);
    }
    db_life_reset();start(100,100,2);
    B(a,0x29b8)=4;F(a,0x29c0)=58;
    db_life_step(a,1.f,false);
    assert(db_life.bank==15&&!F(a,0x29c0));
    db_bleed_action(a,5);
    for(int i=0;i<120;i++)db_life_step(a,1.f,true);
    assert(db_life.bank==21);
    db_berserk_hp(a,(Word)-2,0,0);
    assert(db_life.bank==21&&H(a,0x13d6)==98);
    take(a,39,2,true);
    assert(!db_life.bank&&db_berserk.twice_rate==8&&!db_life.spent);
    for(int i=0;i<14;i++)db_bleed_action(a,5);
    assert(db_life.bank==60);
    B(a,0x29b8)=0;db_life_step(a,1.f,false);
    assert(!db_life.bank&&db_life.boost==3600.f);
    page=0;ticks(1,0.f);
    H(a,0x13d6)=80;
    take(a,160,2,true);
    assert(db_life.spent&&H(a,0x13d6)==1);
    db_life_reset();db_vitals=0;start(80,80,0);
    B(a,0x29b8)=4;F(a,0x29c0)=58;
    db_life_step(a,1.f,true);
    assert(!db_life.bank&&F(a,0x29c0)==58);
    printf("PASS Guts 80/72/64, single use, blue priority, bleed cap, cure, independent mode\n");
    printf("PASS Strife 0-3, 89/90 boundary, stamina cap/recovery, faint dispatch and quest exit\n");
    return 0;
}
