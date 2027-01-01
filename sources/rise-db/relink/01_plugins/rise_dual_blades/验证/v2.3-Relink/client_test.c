/* Test the actual native consumer against a changing provider on one game thread. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mod_native.h"
#include "sunbreak_api.h"
static unsigned queries, resolves, disabled;
static int unavailable;
static SbSnapshot answer;
static int resolve(const SbRequest *r,SbSnapshot *out){
    assert(r->size==sizeof *r && out->size==sizeof *out);
    assert(!strcmp(r->module,"rise-db") && r->slot==1 && r->weapon==SB_DB);
    assert(r->phase==SB_DEPART && r->supported==SB_DB_MASK);
    resolves++;
    *out=answer;
    return 0;
}
static SbRules provider={{sizeof(SbRules),SB_ABI},resolve};
static const RmInterfaceHeader *query(const RmInterfaceQuery *q){
    assert(q->size==sizeof *q && q->version==1 && q->abi==1);
    assert(!strcmp(q->mod_id,"sunbreak-core") && !strcmp(q->name,"sunbreak.rules"));
    assert(q->min_size==sizeof(SbRules));
    queries++;
    return unavailable?NULL:&provider.header;
}
static RmNativeQueryInterfaceFn sa_optional(const RmHostApi *api,const char *name){
    assert(api && !strcmp(name,"rm_native_query_interface"));
    return disabled?NULL:query;
}
static void log_msg(const RmHostApi *api,int level,const char *line){
    assert(api && level==1 && strstr(line,"[db.rules]"));
}
#include "sunbreak_client.h"
static uint32_t depart(void){
    const RmHostApi api={.log=log_msg};
    return db_query_rules(&api,1,SB_DEPART,0x2c20,SB_GUILD|SB_EQUIPPED);
}
int main(int argc,char **argv){
    (void)argv;
    if(argc>1){
        disabled=1;
        assert(depart()==SB_LOCAL && !queries);
        return 0;
    }
    unavailable=1;
    assert(depart()==SB_LOCAL);
    unavailable=0;
    provider.header.abi++;
    assert(depart()==SB_LOCAL);
    provider.header.abi--;
    provider.header.size--;
    assert(depart()==SB_LOCAL && !resolves);
    provider.header.size++;
    answer=(SbSnapshot){.size=sizeof answer,.slot=1,.weapon=SB_DB,.mode=SB_LOADOUT,.valid=SB_DB_MASK};
    assert(depart()==SB_LOCAL);
    answer.departure=1;
    assert(depart()==SB_LOADOUT);
    answer.level[SB_BURST]=2;
    answer.level[SB_WHISPERER]=3;
    answer.level[SB_REDIRECTION]=2;
    assert(depart()==(SB_LOADOUT|(2u<<6)|(3u<<18)|(2u<<20)));
    answer.level[SB_REDIRECTION]=1;
    assert(depart()==SB_GU);
    answer.level[SB_REDIRECTION]=0;
    answer.valid=0;
    assert(depart()==SB_GU);
    answer.mode=SB_STYLE;
    assert(depart()==SB_STYLE);
    answer.slot=0;
    assert(depart()==SB_LOCAL);
    unavailable=1;
    assert(depart()==SB_LOCAL && queries==11 && resolves==7);
    puts("PASS client lookup, changing provider, short table, slot, departure, empty and invalid levels");
    return 0;
}
