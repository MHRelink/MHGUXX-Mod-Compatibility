/* In-memory GU records. No real game, file I/O or service provider. */
#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../rise_shared_wire/wire_rules.h"
typedef uint32_t Word;
enum { A=0x2000,ROLL=0x4000,X=0x1000,R=0x200,VT=0x174f2b4,
       ACTOR=0x1000,GEAR=0x5000,HIT=0x6000 };
static Word owner,active,base,hunter_slot,edit_book,node;
static bool quest_ended,area_paused,lang,swap_pending;
static _Alignas(8) uint8_t data[0x7000];
#define FIELD(t,a,o) (*(t*)(void*)(data+(a)+(o)))
#define H(a,o) FIELD(uint16_t,a,o)
#define B(a,o) FIELD(uint8_t,a,o)
#define U(a,o) ((o)==0x1857830?99u:(o)==0x1885b58?98u:(o)==0x188c76c?128u:(o)==64?hunter_slot:FIELD(Word,a,o))
#define F(a,o) FIELD(float,a,o)
#define db_log(...) ((void)0)
#define TRACE(...) ((void)0)
#define RISE_TEXT(zh,en) (english()?(en):(zh))
static bool english(void){return lang;}
static bool drawn(Word a){return true;}
static bool db_menu_open(void){return false;}
static Word call(Word site,Word a,Word b,Word c,Word d){return site==0x2772c4&&a==98?ACTOR:0;}
static bool blocked(void){return false;}
static bool bound(Word a){return a==ACTOR;}
static bool swap_id(unsigned n){return true;}
static struct {unsigned area;} redirection;
static struct Contact {unsigned id;bool live,beast,aerial;} contacts[3]={{1,true,false,false}};
static const struct Contact *resolve_contact(Word a,Word hit){return contacts;}
static float physical_original(Word h){return 1.f;}
static bool db_native_air(Word h){return false;}
static float db_offense_physical(Word a,Word h,float rate);
#define DB_KijinJyuAttackRate 1.2f
#include "fixture.inc"
#include "db_perks.inc"
static void db_offense_evade(Word a){}
static void heal_edge(Word a,unsigned amount){}
static bool db_berserk_available(void){return true;}
static unsigned rolls;
static float db_offense_physical(Word a,Word h,float rate){rolls++;return rate+db_level(DB_BURST);}
static Word rules,requests[6],flags,extra[3];
Word db_rules(Word who,Word phase,Word local,Word status){
    assert(who==selected&&who<3&&phase<=12);
    if(phase>=DB_VITAL)return 0;
    if(phase>=DB_EQUIPMENT){requests[phase]++;return extra[phase-3];}
    assert(local==db_skills.skills[who]);
    requests[phase]++;
    flags=status&31u;
    return rules;
}
static void village(Word mode){
    rules=mode;
    assert(!use_quest_style(false,choices(),GEAR));
    assert(quest_slot==3&&!quest_rise);
}
static bool depart(void){return use_quest_style(true,choices(),GEAR);}
static void modes(void){
    village(DB_INDEPENDENT);
    assert(!depart()&&db_whisper()==0&&db_redirect()==0);
    prefs.flags[0]&=~HM_OFF;
    village(DB_INDEPENDENT);
    assert(depart()&&db_whisper()==3&&db_redirect()==2);
    struct Prefs saved=prefs;
    village(DB_GU);
    assert(!selected_style()&&!hammer_menu_user()&&!depart());
    assert(!db_effective_bits()&&!db_whisper()&&!db_redirect());
    assert(!select_style(true)&&!memcmp(&saved,&prefs,sizeof prefs));
    village(DB_INDEPENDENT);
    assert(depart());
    prefs.flags[0]|=HM_OFF;
    db_skills.skills[0]=(3u<<10)|(2u<<12);
    saved=prefs;
    village(DB_LINK_LOCAL);
    assert(flags==(DB_GUILD|DB_W11)&&selected_style()&&select_style(true)&&select_style(false));
    assert(!memcmp(&saved,&prefs,sizeof prefs)&&depart());
    assert(db_level(DB_WIND)==3&&db_level(DB_BERSERK)==2&&db_whisper()==3&&db_redirect()==2);
    Word starts=requests[DB_DEPART];
    db_skills.skills[0]=0;
    rules=DB_GU;
    assert(depart()&&db_level(DB_WIND)==3);
    hunter_slot=1;assert(!depart()&&!db_effective_bits());
    hunter_slot=0;assert(depart()&&requests[DB_DEPART]==starts&&db_level(DB_BERSERK)==2);
    db_report_owner(GEAR,false,true);
    assert(flags==(DB_W11|DB_GUILD|DB_ENABLED));
    owner=ACTOR;
    db_report_owner(GEAR,false,true);
    assert(flags==(DB_W11|DB_GUILD|DB_ENABLED|DB_OWNED));
    db_report_owner(GEAR,false,true);
    assert(requests[DB_OWNER]==2);
    owner=0;
    for(unsigned pass=0;pass<2;pass++){
        B(GEAR,1236)=pass?11:7;B(GEAR,1241)=pass?4:0;
        village(DB_LINK_LOCAL);
        assert(flags==(pass?DB_W11:0)&&!depart());
        B(GEAR,1236)=11;B(GEAR,1241)=0;
        assert(!depart());
    }
    village(DB_LINK_LOCAL);assert(depart());
    assert(use_quest_style(true,false,0)&&depart());
    hunter_slot=3;village(DB_LINK_LOCAL);assert(!depart());
    hunter_slot=0;village(DB_INDEPENDENT);assert(!depart());
    puts("PASS local on/off, GU, linked local, role and quest lock, non-Guild, other weapon, owner reports");
}
static void skills(void){
    /* 120 x 1.15 x 1.05 = 144.9. Apply the +0.1 cutoff before flat adds. */
    assert(db_scaled_element(1200000,1.f,1.15f*1.05f)==145);
    assert(db_scaled_element(1199999,1.f,1.15f*1.05f)==144);
    assert(db_scaled_element(480000,1.35f,1.f)+4==68);
    db_skills.skills[0]=(3u<<10)|(2u<<12);
    struct DbTalentFile saved=db_skills;
    village(DB_LINK_SKILLS);
    assert(db_external()&&db_effective_bits()==0&&depart()&&!db_effective_bits());
    assert(!db_redirect()&&!db_whisper()&&db_wire_speed(ACTOR,true)==1.f);
    assert(!book_set(BOOK_END+DB_BURST,2));
    assert(!memcmp(&saved,&db_skills,sizeof saved));
    village(DB_INDEPENDENT);
    assert(db_level(DB_WIND)==3&&db_level(DB_BERSERK)==2);
    db_skills.skills[0]=0;
    for(unsigned i=0;i<DB_TALENTS;i++)for(unsigned lv=0;lv<=db_max_level(i);lv++){
        village(DB_LINK_SKILLS|(lv<<(2+2*i)));
        assert(!book_editable(BOOK_END+i)&&book_choice(BOOK_END+i)==lv);
        assert(!book_set(BOOK_END+i,lv)&&!db_talent_bits());
        for(unsigned language=0;language<2;language++){
            lang=language;
            assert(*book_text(BOOK_END+i,lv,false)&&*db_skill_help(i,lv));
            assert(*db_skill_count()&&*db_skill_title()&&*db_linked_help());
        }
        assert(depart()&&db_level(i)==lv);
        owner=ACTOR;
        assert(db_physical(HIT)==1.f+(i==DB_BURST?lv:0));
        owner=0;
    }
    village(DB_LINK_SKILLS);assert(depart());owner=ACTOR;
    rolls=0;db_physical(HIT);assert(!rolls);
    db_mantles=5u<<18;db_physical(HIT);assert(rolls==1);
    db_mantles=0;db_vitals=1u<<9;db_physical(HIT);assert(rolls==2);
    db_vitals=0;contacts[0].beast=true;
    db_base[0]=9000; /* 90 weapon attack, 10 flat */
    float feral_rate=db_physical(HIT);
    assert(feral_rate>1.17999f&&feral_rate<1.18001f);
    db_base[0]=0;assert(db_physical(HIT)==1.2f);
    contacts[0].beast=false;owner=0;
    for(unsigned w=0;w<=3;w++)for(unsigned r=0;r<=2;r++){
        village(DB_LINK_SKILLS|(w<<18)|(r<<20));
        assert(depart()&&db_whisper()==w&&db_redirect()==r);
        B(ACTOR,0x2505)=1;
        assert(db_wire_speed(ACTOR,true)==(w>=2?1.25f:1.f));
        B(ACTOR,0x2505)=0;
        assert(db_wire_speed(ACTOR,false)==(w==3?1.2f:1.f));
        swap_pending=true;
        F(ACTOR,0x500)=16.f;assert(redirect_window(ACTOR)==(r!=0));
        F(ACTOR,0x500)=17.f;assert(!redirect_window(ACTOR));
    }
    village(DB_LINK_SKILLS|(3u<<20));assert(!depart());
    village(DB_LINK_SKILLS|(2u<<2));assert(!depart());
    village(DB_LINK_SKILLS|(3u<<14));assert(!depart());
    puts("PASS empty loadout, 8 skill levels, hit routing, read-only bilingual menu, Whisperer 0-3, Redirection 0-2, invalid data");
}
static unsigned binds,gain,reads;
static Word read_art(Word q,unsigned index){reads++;return 143;}
static void bind_art(Word a){binds++;}
static void gain_art(Word a,int amount){gain=amount;}
static void arts(void){
    stock_art_id=stock_art_sp=read_art;stock_art_gain=gain_art;stock_art_bind=bind_art;
    arts_ready=true;
    village(DB_LINK_LOCAL);assert(depart());
    owner=ACTOR;
    sync_quest_arts(owner);
    assert(binds==1&&!quest_art_id(GEAR+4,0)&&!quest_art_sp(GEAR+4,1)&&reads==2);
    assert(quest_art_id(GEAR+8,0)==143&&quest_art_sp(GEAR+4,3)==143);
    quest_art_gain(owner,33);assert(!gain);
    FIELD(Word,ACTOR,0x13c8)=1;
    assert(quest_art_id(GEAR+4,0)==143);
    FIELD(Word,ACTOR,0x13c8)=0;
    owner=0;release_quest_arts(ACTOR);
    village(DB_GU);
    assert(!depart()&&binds==2&&quest_art_id(GEAR+4,0)==143&&quest_art_sp(GEAR+4,1)==143);
    quest_art_gain(ACTOR,33);assert(gain==33);
    puts("PASS Hunter Art and SP filtering, chain, non-local queries and release");
}
static void equipment(void){
    struct Prefs local=prefs;
    extra[0]=0x80000000u|300|(85u<<10)|(624u<<18);
    extra[1]=0x80000000u|(32u<<6)|(63u<<12)|(20u<<18)|(37u<<24);
    extra[2]=0x80004628u;
    village(DB_LINK_SKILLS);
    assert(depart()&&db_gear.raw==300&&db_gear.affinity==-15&&db_gear.defense==624);
    apply_page(0);
    assert(!slide&&!feral&&flight&&silk_x==2&&!silk_a);
    apply_page(1);
    assert(slide&&feral&&!flight&&!silk_x&&silk_a&&!memcmp(&local,&prefs,sizeof prefs));
    village(DB_INDEPENDENT);
    assert(!db_link_books&&!db_gear.raw&&!memcmp(&local,&prefs,sizeof prefs));
    extra[2]=0x80000030u;
    village(DB_LINK_LOCAL);assert(depart()&&!db_link_books);
    village(DB_GU);
    assert(!depart()&&db_gear.raw==300&&!db_link_books);
    db_gear.actor=ACTOR;
    assert(!db_gear_enter(98));
    FIELD(Word,ACTOR,0x13c8)=1;
    assert(!db_gear_enter(99));
    FIELD(Word,ACTOR,0x13c8)=0;
    B(GEAR,1236)=7;
    assert(!db_gear_enter(99));
    B(GEAR,1236)=11;
    H(GEAR,0x320)=120;H(GEAR,0x322)=25;
    FIELD(Word,HIT,0x30)=0x20020;H(HIT,0x90)=35;
    for(unsigned i=0;i<6;i++)H(GEAR,0x34a+2*i)=10+i;
    assert(db_gear_enter(99)&&!db_gear_enter(99));
    assert(H(GEAR,0x34a)==624&&(int16_t)H(GEAR,0x34c)==-32&&H(GEAR,0x350)==31);
    assert((int16_t)H(GEAR,0x352)==-12&&H(GEAR,0x354)==5);
    assert(db_physical(HIT)==2.5f&&(int16_t)H(HIT,0x90)==-5);
    assert(db_gear_physical(HIT,2.f)==5.f&&(int16_t)H(HIT,0x90)==-5);
    db_gear_leave();
    for(unsigned i=0;i<6;i++)assert(H(GEAR,0x34a+2*i)==10+i);
    assert(H(HIT,0x90)==35&&H(GEAR,0x320)==120&&db_physical(HIT)==1.f);
    assert(db_gear_enter(99));
    FIELD(Word,HIT,0xc)=ACTOR+1;
    assert(db_gear_physical(HIT,2.f)==2.f);
    FIELD(Word,HIT,0xc)=ACTOR;
    FIELD(Word,HIT,0x30)=0x120020;
    assert(db_gear_physical(HIT,2.f)==2.f);
    FIELD(Word,HIT,0x30)=0x20020;
    assert(db_gear_physical(HIT,2.f)==5.f);
    H(HIT,0x90)=55;H(GEAR,0x34a)=200;
    db_gear_leave();
    assert(H(HIT,0x90)==55&&H(GEAR,0x34a)==200);
    extra[1]=0;
    village(DB_LINK_SKILLS);assert(depart()&&!db_gear.raw);
    owner=ACTOR;page=0;db_dragon=15;db_d.actor=ACTOR;
    H(GEAR,0x34a)=500;
    assert(db_gear_enter(99)&&H(GEAR,0x34a)==530);
    for(unsigned i=0;i<5;i++)assert(!H(GEAR,0x34c+2*i));
    assert(db_dragon_element(ACTOR)==37);
    db_gear_leave();assert(H(GEAR,0x34a)==500);
    page=1;assert(db_gear_enter(99)&&H(GEAR,0x34a)==500&&H(GEAR,0x34c)==10);
    assert(!db_dragon_element(ACTOR));
    db_gear_leave();page=0;
    db_dragon|=5<<4;H(ACTOR,0x13d8)=100;H(ACTOR,0x13d6)=80;
    assert(db_dragon_element(ACTOR)==62);
    H(ACTOR,0x13d6)=81;assert(db_dragon_element(ACTOR)==37);
    db_dragon=0;owner=0;db_dragon_reset();
    village(DB_INDEPENDENT);
    puts("PASS scroll overrides, local preferences, W11 collision guards, rate, affinity, defense, signed resistances and scoped restoration");
}
int main(void){
    loaded=db_skills_loaded=true;
    style_hunter=0;
    B(GEAR,1236)=11;
    FIELD(Word,ACTOR,0)=base+VT;FIELD(Word,ACTOR,0x13c4)=GEAR;
    H(ACTOR,0x13d6)=100;
    FIELD(Word,HIT,0xc)=ACTOR;H(HIT,0x34)=1;
    modes();skills();arts();equipment();
}
