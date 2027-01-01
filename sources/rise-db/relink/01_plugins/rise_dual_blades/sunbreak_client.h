/* The platform bridge resolves the optional host export once. Never cache
 * a mod-owned interface table, even across two callbacks in one frame. */
#pragma once
#include "sunbreak_api.h"

static uint32_t db_query_rules(const RmHostApi *api,uint32_t slot,uint32_t phase,
                               uint32_t local,uint32_t flags){
    static RmNativeQueryInterfaceFn lookup;
    static int checked;
    if(slot>=3 || phase>SB_REPORT)return SB_LOCAL;
    if(!checked){
        lookup=(RmNativeQueryInterfaceFn)sa_optional(api,"rm_native_query_interface");
        checked=1;
    }
    const RmInterfaceQuery q={sizeof q,1,SB_MOD,SB_RULES,SB_ABI,sizeof(SbRules)};
    const SbRules *rules=lookup?(const SbRules *)lookup(&q):NULL;
    SbRequest in={sizeof in,slot,SB_DB,phase,flags,SB_DB_MASK,"rise-db"};
    SbSnapshot out={.size=sizeof out};
    uint32_t packed=SB_LOCAL;
    if(rules && rules->header.size>=sizeof *rules && rules->header.abi==SB_ABI &&
       rules->resolve && !rules->resolve(&in,&out) && out.size>=sizeof out &&
       out.weapon==SB_DB && out.slot==slot && out.mode<=SB_LOADOUT &&
       (phase==SB_TOWN || out.departure)){
        packed=out.mode;
        if(out.mode==SB_LOADOUT){
            if(out.valid!=SB_DB_MASK || !sb_levels_valid(out.level)) packed=SB_GU;
            else for(unsigned i=0;i<SB_LEVELS;i++) packed|=(uint32_t)out.level[i]<<(2+2*i);
        }
    }
    if(phase!=SB_TOWN){
        char msg[200];
        snprintf(msg,sizeof msg,"[db.rules] slot=%u phase=%u service=%u revision=%u departure=%u mode=%u local=%04x flags=%02x",
                 slot,phase,rules!=NULL,out.revision,out.departure,packed&3u,local,flags);
        api->log(api,1,msg);
    }
    return packed;
}
