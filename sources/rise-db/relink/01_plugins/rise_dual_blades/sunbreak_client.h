/* The platform bridge resolves the optional host export once. Never cache
 * a mod-owned interface table, even across two callbacks in one frame. */
#pragma once
#include "sunbreak_api.h"

/* Private ARM values. The tables themselves never outlive one query.
 * A second word is enough for all five signed elemental resistances. */
static uint32_t db_mantle_word,db_dragon_word,db_dragon_resists;
static uint32_t db_bases[6];
static uint32_t db_vital_word,db_vital_slot=3;
static uint32_t db_gear_word,db_resist_word,db_gear_slot=3,db_action_word,db_action_slot=3;
static void db_query_equipment(RmNativeQueryInterfaceFn lookup,const SbSnapshot *rules){
    const RmInterfaceQuery q={sizeof q,1,SB_MOD,SB_EQUIPMENT,SB_ABI,sizeof(SbEquipment)};
    const SbEquipment *items=(const SbEquipment *)lookup(&q);
    SbEquipmentSnapshot e={.size=sizeof e};
    if(!items||items->header.size<sizeof *items||items->header.abi!=SB_ABI||!items->read||
       items->read(rules,&e)||e.size<sizeof e||e.weapon!=SB_DB||e.slot!=rules->slot||
       e.departure!=rules->departure||e.revision!=rules->revision||
       e.attack<1||e.attack>1023||e.affinity < -100||e.affinity>100||
       e.defense<1||e.defense>4095)return;
    uint32_t resist=0x80000000u;
    for(unsigned i=0;i<5;i++){
        if(e.resist[i] < -32||e.resist[i]>31)return;
        resist|=(uint32_t)(e.resist[i]+32)<<(i*6);
    }
    db_gear_word=0x80000000u|(uint32_t)e.attack|((uint32_t)(e.affinity+100)<<10)|
                 ((uint32_t)e.defense<<18);
    db_resist_word=resist;
    db_gear_slot=rules->slot;
}

static void db_share_scrolls(SbScrollRequest *ext,uint32_t flags){
    if(!(flags&0x80))return;
    for(unsigned j=0;j<2;j++){
        unsigned raw=flags>>(8+8*j);
        unsigned choice[5]={(raw>>3)&1,(raw>>2)&1,(raw>>1)&1,(raw>>4)&3,(raw>>6)&1};
        if(choice[3]==3)return;
        for(unsigned k=0;k<SB_ACTIONS;k++)ext->local[j][k]=(uint8_t)choice[k];
    }
    ext->catalog=db_actions;
    ext->tag=SB_SCROLLS_TAG;
    ext->active=(flags>>6)&1;
    ext->request.size=sizeof *ext;
}
static void db_consume_scrolls(const SbScrollSnapshot *ext){
    if(ext->rules.size<sizeof *ext||ext->tag!=SB_SCROLLS_TAG)return;
    uint32_t word=0x80000000u;
    const unsigned shift[]={3,2,1,4,6};
    for(unsigned j=0;j<2;j++)for(unsigned k=0;k<SB_ACTIONS;k++){
        unsigned pick=ext->choice[j][k];
        if(pick>=SB_OPTIONS||!db_actions[k][pick].name[0])return;
        word|=pick<<(shift[k]+j*8);
    }
    db_action_slot=ext->rules.slot;
    db_action_word=word;
}
static uint32_t db_query_rules(const RmHostApi *api,uint32_t slot,uint32_t phase,
                               uint32_t local,uint32_t flags){
    static RmNativeQueryInterfaceFn lookup;
    static int checked;
    if(slot>=3)return SB_LOCAL;
    if(phase==16){
        if(!lookup)return 0;
        const RmInterfaceQuery q={sizeof q,1,SB_MOD,SB_SWITCH_VIEW,SB_ABI,sizeof(SbSwitchView)};
        const SbSwitchView *svc=(const SbSwitchView *)lookup(&q);
        if(!svc||svc->header.abi!=SB_ABI||svc->header.size<sizeof *svc||!svc->present)return 0;
        SbSwitchFrame f={.size=sizeof f,.slot=slot,.weapon=SB_DB,.view=local&3,
                         .book=local>>2&1,.row=local>>4&7,.option=local>>8&3,.failed=local>>10&1};
        if(f.view){
            SbScrollRequest data={0};db_share_scrolls(&data,flags);
            if(data.tag!=SB_SCROLLS_TAG)return 0;
            memcpy(f.local,data.local,sizeof f.local);
        }
        return !svc->present(&f);
    }
    if(phase==5)return db_action_slot==slot?db_action_word:0;
    if(phase==3||phase==4)
        return db_gear_slot==slot?(phase==3?db_gear_word:db_resist_word):0;
    if(phase==12)return slot==db_vital_slot&&local<6?db_bases[local]:0;
    if(phase==6)return slot==db_vital_slot?db_vital_word:0;
    if(phase==10||phase==11)return slot==db_vital_slot?(phase==10?db_dragon_word:db_dragon_resists):0;
    if(phase==8)return slot==db_vital_slot?db_mantle_word:0;
    if(phase==SB_VITAL_POLL||phase==SB_MANTLE_POLL||phase==SB_BLIGHT_POLL||
       phase==SB_BLIGHT_CONTACT||phase==SB_BLIGHT_RELIEF){
        if(!lookup||slot!=db_vital_slot)return 0;
        const RmInterfaceQuery q={sizeof q,1,SB_MOD,SB_RULES,SB_ABI,sizeof(SbRules)};
        const SbRules *svc=(const SbRules *)lookup(&q);
        uint32_t flags=phase==SB_BLIGHT_CONTACT?local:
                       phase==SB_BLIGHT_POLL?SB_BLIGHT_DETAIL:local&SB_CLEANSE;
        SbRequest req={sizeof req,slot,SB_DB,phase,flags,SB_DB_MASK,"rise-db"};
        SbVitalPulse result={.rules={.size=sizeof result}};
        if(!svc||svc->header.abi!=SB_ABI||svc->header.size<sizeof *svc||!svc->resolve||
           svc->resolve(&req,&result.rules)||result.rules.size<sizeof result||
           result.rules.slot!=slot||result.rules.weapon!=SB_DB||result.rules.mode!=SB_LOADOUT)return 0;
        return result.pulse;
    }
    if(phase>SB_REPORT)return SB_LOCAL;
    if(phase!=SB_REPORT){
        for(unsigned k=0;k<6;k++)db_bases[k]=0;
        db_gear_word=db_resist_word=0;
        db_gear_slot=db_action_slot=3;
        db_action_word=0;db_vital_slot=3;db_vital_word=db_mantle_word=db_dragon_word=db_dragon_resists=0;
    }
    if(!checked){
        lookup=(RmNativeQueryInterfaceFn)sa_optional(api,"rm_native_query_interface");
        checked=1;
    }
    const RmInterfaceQuery q={sizeof q,1,SB_MOD,SB_RULES,SB_ABI,sizeof(SbRules)};
    const SbRules *rules=lookup?(const SbRules *)lookup(&q):NULL;
    SbScrollRequest in={.request={sizeof(SbRequest),slot,SB_DB,phase,flags&31u,SB_DB_MASK,"rise-db"}};
    if(rules)db_share_scrolls(&in,flags);
    SbBasesSnapshot package={0};
    SbConditionSnapshot *ext=&package.survival.blood.dragon.condition;

    SbStatusSnapshot *response=&ext->mantle.vital.swap.status;
    SbSnapshot *out=&response->scroll.rules;
    out->size=sizeof package;
    uint32_t packed=SB_LOCAL;
    if(rules && rules->header.size>=sizeof *rules && rules->header.abi==SB_ABI &&
       rules->resolve && !rules->resolve(&in.request,out) && out->size>=sizeof *out &&
       out->weapon==SB_DB && out->slot==slot && out->mode<=SB_LOADOUT &&
       (phase==SB_TOWN || out->departure)){
        packed=out->mode;
        if(out->mode==SB_LOADOUT){
            if(out->valid!=SB_DB_MASK || !sb_levels_valid(out->level)) packed=SB_GU;
            else for(unsigned i=0;i<SB_LEVELS;i++) packed|=(uint32_t)out->level[i]<<(2+2*i);
        }
        if(phase==SB_DEPART&&(packed&3u)==out->mode&&
           (out->mode==SB_LOADOUT||out->mode==SB_GU))db_query_equipment(lookup,out);
        if(phase==SB_DEPART&&in.tag==SB_SCROLLS_TAG&&(packed&3u)==out->mode&&out->mode>=SB_STYLE)
            db_consume_scrolls(&response->scroll);
        if(phase==SB_DEPART&&(packed&3u)==SB_LOADOUT&&out->size>=sizeof *response&&
           response->status_tag==SB_STATUS_TAG&&response->foray<=3&&response->trigger<=3)
            packed|=(response->foray<<22)|(response->trigger<<24);
        if(phase==SB_DEPART&&(packed&3u)==SB_LOADOUT&&out->size>=sizeof ext->mantle.vital.swap&&
           ext->mantle.vital.swap.swap_tag==SB_SWAP_TAG&&ext->mantle.vital.swap.mail<=3&&ext->mantle.vital.swap.dereliction<=3)
            packed|=(ext->mantle.vital.swap.mail<<26)|(ext->mantle.vital.swap.dereliction<<28);
    }

    if(phase==SB_DEPART&&(packed&3u)==SB_LOADOUT&&out->size>=sizeof ext->mantle.vital&&
       ext->mantle.vital.vital_tag==SB_VITAL_TAG&&ext->mantle.vital.up<=3&&ext->mantle.vital.speed<=3&&
       ext->mantle.vital.kushala<=4&&ext->mantle.vital.rite<=3&&ext->mantle.vital.lust<=3){
        if(out->size>=sizeof ext->mantle&&ext->mantle.mantle_tag==SB_MANTLE_TAG&&
           ext->mantle.powder<=3&&ext->mantle.heaven<=3&&ext->mantle.extra_wire<=3&&
           ext->mantle.attack>=1&&ext->mantle.attack<=4095)
            db_mantle_word=ext->mantle.powder|(ext->mantle.heaven<<2)|(ext->mantle.extra_wire<<4)|(ext->mantle.attack<<6);
        db_vital_slot=slot;
        if(db_mantle_word&&out->size>=sizeof *ext&&ext->condition_tag==SB_CONDITION_TAG&&
           ext->latent<=5&&ext->redirect<=2){
            const SbDragonSnapshot dragon=package.survival.blood.dragon;
            if(out->size>=sizeof dragon&&dragon.dragon_tag==SB_DRAGON_TAG&&
               dragon.conversion<=3&&dragon.furious<=3&&dragon.heart<=5&&
               (dragon.conversion||dragon.furious)){
                unsigned valid=1;
                for(unsigned i=0;i<5;i++)if(dragon.resist[i]<-128||dragon.resist[i]>127)valid=0;
                if(valid){
                    db_dragon_word=dragon.conversion|(dragon.furious<<2)|(dragon.heart<<4)|
                                   ((uint32_t)(uint8_t)dragon.resist[4]<<8);
                    for(unsigned i=0;i<4;i++)db_dragon_resists|=(uint32_t)(uint8_t)dragon.resist[i]<<(8*i);
                }
            }
            db_mantle_word|=ext->latent<<18;
            if(ext->redirect==1&&!out->level[SB_REDIRECTION])packed|=1u<<20;
        }
        db_vital_word=ext->mantle.vital.up|(ext->mantle.vital.speed<<2)|(ext->mantle.vital.kushala<<4)|(ext->mantle.vital.rite<<7)|(ext->mantle.vital.lust<<9);
        const SbSurvivalSnapshot survival=package.survival;
        const SbBloodSnapshot blood=survival.blood;
        if(out->size>=sizeof package&&package.bases_tag==SB_BASES_TAG&&
           survival.survival_tag==SB_SURVIVAL_TAG&&survival.guts<=3&&
           package.base[0]&&package.base[0]<=409500){
            db_bases[0]=package.base[0];
            for(unsigned k=1;k<=5;k++){
                unsigned word=package.base[k];
                if((word>>24)<=4&&(word&0xffffffu)<=13800000u)db_bases[k]=word;
            }
        }
        if(out->size>=sizeof survival&&survival.survival_tag==SB_SURVIVAL_TAG&&survival.guts<=3)
            db_vital_word|=0x8000u|(survival.guts<<13);
        if(out->size>=sizeof blood&&blood.blood_tag==SB_BLOOD_TAG&&blood.awakening<=3)
            db_vital_word|=blood.awakening<<11;
    }
    if(phase!=SB_TOWN){
        char msg[200];
        snprintf(msg,sizeof msg,"[db.rules] slot=%u phase=%u service=%u revision=%u departure=%u mode=%u local=%04x flags=%02x gear=%u scrolls=%04x",
                 slot,phase,rules!=NULL,out->revision,out->departure,packed&3u,local,flags&31u,db_gear_slot==slot,db_action_word&65535u);
        api->log(api,1,msg);
    }
    return packed;
}
