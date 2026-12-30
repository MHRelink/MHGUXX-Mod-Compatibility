/* Per-hunter options. Keep the original 20-byte scroll files readable
 * by previous versions. Fixed Wirebug Whisperer / Redirection need no bits. */
enum DbTalent {
    DB_HELLION, DB_PROLONG, DB_BURST, DB_ADRENALINE,
    DB_BLADESCALE, DB_WIND, DB_BERSERK, DB_STRIFE, DB_TALENTS
};
enum { DB_TALENT_LIMIT=3, DB_TALENT_MAGIC=0x44540101, DB_TALENT_END=0x4254 };
struct DbTalentFile {
    uint32_t magic,serial;
    uint16_t skills[3],end;
};
_Static_assert(sizeof(struct DbTalentFile)==16 && DB_TALENTS==8,"DB skill save layout");
static const char *const db_skill_files[]={
    "savedata:/rise_db_skills_a.bin","savedata:/rise_db_skills_b.bin"
};
static struct DbTalentFile db_skills={.magic=DB_TALENT_MAGIC,.end=DB_TALENT_END};
static bool db_skills_loaded,db_skills_readonly;
static unsigned db_max_level(unsigned id){
    return id>=DB_TALENTS?0:id==DB_HELLION?1:id==DB_BERSERK?2:3;
}
static unsigned db_talent_at(unsigned bits,unsigned id){
    return id<DB_TALENTS?(bits>>(id*2))&3u:0;
}
static unsigned db_talent_count(unsigned bits){
    unsigned count=0;
    for(unsigned i=0;i<DB_TALENTS;i++)count+=db_talent_at(bits,i)!=0;
    return count;
}
static bool db_valid_talents(unsigned bits){
    return bits<=0xffffu && db_talent_at(bits,DB_HELLION)<=1 &&
        db_talent_at(bits,DB_BERSERK)<=2 && db_talent_count(bits)<=DB_TALENT_LIMIT;
}
static unsigned db_talent_bits(void){
    return db_skills_loaded&&selected<3?db_skills.skills[selected]:0;
}
static unsigned db_level(unsigned id){
    return db_talent_at(db_talent_bits(),id);
}
static void db_load_talents(void){
    if(db_skills_loaded||!forge_fs_mountSaveData())return;
    for(unsigned i=0;i<2;i++){
        void *file=fopen(db_skill_files[i],"rb");
        if(!file)continue;
        struct DbTalentFile p;
        unsigned n=fread(&p,1,sizeof p,file);
        uint8_t extra;
        bool longer=fread(&extra,1,1,file)!=0;
        if(fclose(file)!=0||longer){db_skills_readonly=true;continue;}
        /* A partial write is not newer than a valid opposite slot. Never
         * overwrite a complete, unrecognised format from a future build. */
        if(n!=sizeof p)continue;
        if(p.magic!=DB_TALENT_MAGIC||p.end!=DB_TALENT_END){
            db_skills_readonly=true;continue;
        }
        if((p.serial&1u)!=i||p.serial<=db_skills.serial)continue;
        if(!db_valid_talents(p.skills[0])||!db_valid_talents(p.skills[1])||
           !db_valid_talents(p.skills[2]))continue;
        db_skills=p;
    }
    forge_fs_unmountSaveData();
    db_skills_loaded=true;
    forge_log(1,"[db] skills loaded serial=%u readonly=%u",db_skills.serial,db_skills_readonly);
}
static bool db_save_talent(unsigned id,unsigned level){
    if(!db_skills_loaded||db_skills_readonly||selected>=3||id>=DB_TALENTS||
       level>db_max_level(id)||owner||active||db_skills.serial==UINT32_MAX)return false;
    unsigned bits=(db_talent_bits()&~(3u<<(2*id)))|(level<<(2*id));
    if(!db_valid_talents(bits))return false;
    if(bits==db_talent_bits())return true;
    if(!forge_fs_mountSaveData())return false;
    struct DbTalentFile next=db_skills;
    next.skills[selected]=(uint16_t)bits;
    next.serial++;
    void *file=fopen(db_skill_files[next.serial&1u],"wb");
    bool ok=false;
    if(file){
        unsigned n=fwrite(&next,1,sizeof next,file);
        ok=fclose(file)==0&&n==sizeof next;
    }
    forge_fs_unmountSaveData();
    if(ok){
        db_skills=next;
        forge_log(1,"[db] skills saved slot=%u id=%u level=%u flags=%u serial=%u",
                  selected,id,level,bits,next.serial);
    }
    return ok;
}
