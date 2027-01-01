/* The native adapter returns a value, never a borrowed provider pointer.
 * Low two bits select the policy. The following 16 bits use DbTalent order,
 * then two bits each for Whisperer and Redirection. A zero skill set is valid.
 * Only db_talent_bits() and prefs are persistent, never the provider copy. */
extern Word db_rules(Word slot,Word phase,Word local,Word status);
enum { DB_INDEPENDENT, DB_GU, DB_LINK_LOCAL, DB_LINK_SKILLS };
enum { DB_VILLAGE, DB_DEPART, DB_OWNER };
enum { DB_LOCAL_ON=1, DB_W11=2, DB_GUILD=4, DB_OWNED=8, DB_ENABLED=16 };
static Word db_policy,db_last_status,db_quest_bits;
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
static Word db_checked_policy(Word word){
    if((word&3u)!=DB_LINK_SKILLS)return word&3u;
    unsigned bits=(word>>2)&0xffffu,redirect=word>>20;
    if((redirect!=0&&redirect!=2)||db_talent_at(bits,DB_HELLION)>1||
       db_talent_at(bits,DB_BERSERK)>2)return DB_GU;
    return word;
}
static Word db_equipment_status(Word record,bool local){
    Word flags=local?DB_LOCAL_ON:0;
    if(record&&B(record,1236)==11){
        flags|=DB_W11;
        if(!B(record,1241))flags|=DB_GUILD;
    }
    return flags;
}
static bool use_quest_style(bool hunt,bool local,Word record){
    if(!hunt){
        quest_slot=3;
        quest_rise=false;
        db_quest_bits=0;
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
        /* A different weapon or a non-Guild style at departure cannot
         * become our carrier later. A missing actor during loading is
         * normal. The live actor and resources still gate every bind. */
        quest_rise=db_wants_style(local)&&(!record||(status&DB_GUILD));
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
