/* The native adapter returns a value, never a borrowed provider pointer.
 * Low two bits select the policy. The following 16 bits use DbTalent order,
 * then two bits each for Whisperer and Redirection. A zero skill set is valid.
 * Only db_talent_bits() and prefs are persistent, never the provider copy. */
extern Word db_rules(Word slot,Word phase,Word local,Word status);
enum { DB_INDEPENDENT, DB_GU, DB_LINK_LOCAL, DB_LINK_SKILLS };
enum { DB_VILLAGE, DB_DEPART, DB_OWNER, DB_EQUIPMENT, DB_RESIST, DB_ACTIONS, DB_VITAL, DB_PULSE };
enum { DB_LOCAL_ON=1, DB_W11=2, DB_GUILD=4, DB_OWNED=8, DB_ENABLED=16 };
static Word db_vitals,db_mantles;
static Word db_base[6];
static Word db_policy,db_last_status,db_quest_bits;
static struct DbGear {
    Word actor;
    unsigned raw,defense;
    int affinity,resist[5];
    bool logged;
} db_gear;
static void db_fetch_gear(Word slot){
    db_gear=(struct DbGear){0};
    Word item=db_rules(slot,DB_EQUIPMENT,0,0);
    if((item>>30)!=2||!(item&1023)||((item>>10)&255)>200||!((item>>18)&4095))return;
    Word resist=db_rules(slot,DB_RESIST,0,0);
    if((resist>>30)!=2)return;
    db_gear.raw=item&1023;
    db_gear.affinity=(int)((item>>10)&255)-100;
    db_gear.defense=(item>>18)&4095;
    for(unsigned i=0;i<5;i++)db_gear.resist[i]=(int)((resist>>(6*i))&63)-32;
}
static unsigned db_mode(void){return db_policy&3u;}
static bool db_external(void){return db_mode()==DB_LINK_SKILLS;}
static bool db_wants_style(bool local){
    return db_mode()==DB_INDEPENDENT?local:db_mode()!=DB_GU;
}
static bool db_skills_inactive(void){
    return db_mode()==DB_GU||(quest_slot<3&&(!quest_rise||quest_slot!=selected));
}
static unsigned db_effective_bits(void){
    if(db_skills_inactive())return 0;
    if(db_external())return (db_policy>>2)&0xffffu;
    return quest_slot<3?db_quest_bits:db_talent_bits();
}
static unsigned db_level(unsigned id){return db_talent_at(db_effective_bits(),id);}
static unsigned db_whisper(void){return db_skills_inactive()?0:db_external()?(db_policy>>18)&3u:3u;}
static unsigned db_redirect(void){return db_skills_inactive()?0:db_external()?(db_policy>>20)&3u:2u;}
static unsigned db_scroll_level(unsigned shift){
    return db_external()&&!db_skills_inactive()&&selected<3&&quest_slot==selected?
           (db_policy>>shift)&3u:0;
}
#include "db_dragon.inc"
enum { DB_MAIL_SHIFT=26, DB_DERELICTION_SHIFT=28 };
static Word db_checked_policy(Word word){
    if((word&3u)!=DB_LINK_SKILLS)return word&3u;
    unsigned bits=(word>>2)&0xffffu,redirect=(word>>20)&3u;
    if(word>>30)return DB_GU;
    if(redirect>2||db_talent_at(bits,DB_HELLION)>1||
       db_talent_at(bits,DB_BERSERK)>2)return DB_GU;
    return word;
}
/* Upper bits are internal to the ARM/host bridge. The native client converts
 * saved scroll positions to names using the DB menu's own SKILLS table. */
static Word db_equipment_status(Word record,bool local){
    Word flags=local?DB_LOCAL_ON:0;
    if(selected<3)flags|=(1u<<7)|((page&1u)<<6)|
        ((prefs.flags[selected]&126u)<<8)|((prefs.blue[selected]&126u)<<16);
    if(record&&B(record,1236)==11){
        flags|=DB_W11;
        if(!B(record,1241))flags|=DB_GUILD;
    }
    return flags;
}
static bool use_quest_style(bool hunt,bool local,Word record){
    if(!hunt){
        if(db_link_books){
            db_link_books=0;
            if(loaded&&selected<3)apply_page(0);
        }
        quest_slot=3;
        quest_rise=false;
        for(unsigned i=0;i<6;i++)db_base[i]=0;
        db_quest_bits=0;db_vitals=db_mantles=db_dragon=db_resists=0;
        db_gear=(struct DbGear){0};
        db_last_status=~0u;
    }
    if(!loaded||selected>=3){
        if(!hunt)db_policy=DB_INDEPENDENT;
        return false;
    }
    if(!hunt||quest_slot>=3){
        Word status=db_equipment_status(record,local);
        Word policy=db_checked_policy(db_rules(selected,hunt?DB_DEPART:DB_VILLAGE,
                                               db_talent_bits(),status));
        /* Discard an uncommitted local toggle when its owner changes. */
        if((policy&3u)!=db_mode())draft.opened=draft.commit=false;
        db_policy=policy;
        if(!hunt)return false;
        quest_slot=selected;
        db_quest_bits=db_talent_bits();
        if((db_mode()==DB_GU||db_external())&&(!record||(status&DB_W11)))db_fetch_gear(quest_slot);
        /* A different weapon or a non-Guild style at departure cannot
         * become our carrier later. A missing actor during loading is
         * normal. The live actor and resources still gate every bind. */
        quest_rise=db_wants_style(local)&&(!record||(status&DB_GUILD));
        db_vitals=quest_rise&&db_external()?db_rules(selected,DB_VITAL,0,0):0;
        for(unsigned i=0;i<6;i++)
            db_base[i]=quest_rise&&db_external()?db_rules(selected,12,i,0):0;
        db_mantles=quest_rise&&db_external()?db_rules(selected,8,0,0):0;
        if((db_mantles>>18)>5||!((db_mantles>>6)&4095))db_mantles=0;
        db_dragon=quest_rise&&db_external()?db_rules(selected,10,0,0):0;
        if((db_dragon&~0xff7fu)||((db_dragon>>4)&7)>5||!(db_dragon&15))db_dragon=0;
        db_resists=db_dragon?db_rules(selected,11,0,0):0;
        if(db_vitals>>16||((db_vitals>>13)&&!(db_vitals&0x8000u))||((db_vitals>>4)&7)>4)db_vitals=0;
        db_link_books=0;
        if(quest_rise&&db_mode()>=DB_LINK_LOCAL){
            Word books=db_rules(selected,DB_ACTIONS,0,0);
            if((books&0xffff8181u)==0x80000000u&&(books&0x30u)!=0x30u&&(books&0x3000u)!=0x3000u)
                db_link_books=books;
        }
        db_log(1,"[db] quest style slot=%u rise=%u mode=%u skills=%x whisper=%u redirect=%u",
                  quest_slot,quest_rise,db_mode(),db_effective_bits(),db_whisper(),db_redirect());
    }
    if(selected!=quest_slot)return false;
    if(record&&!(db_equipment_status(record,local)&DB_GUILD))quest_rise=false;
    return quest_rise;
}
static void db_report_owner(Word equip,bool local,bool eligible){
    if(quest_slot>=3||quest_slot!=selected)return;
    Word status=db_equipment_status(equip,local);
    if(eligible&&(status&DB_GUILD))status|=DB_ENABLED;
    if(owner)status|=DB_OWNED;
    if(status==db_last_status)return;
    db_last_status=status;
    (void)db_rules(selected,DB_OWNER,db_talent_bits(),status);
}
