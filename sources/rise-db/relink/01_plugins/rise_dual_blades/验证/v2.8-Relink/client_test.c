/* Test the actual native consumer against a changing provider on one game thread. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mod_native.h"
#include "sunbreak_api.h"
static unsigned queries, resolves, disabled;
static int unavailable,provide_gear,scrolls;
static uint32_t extra;
static SbEquipmentSnapshot item;
#define MOVE {{"Action", "Skill"},{"Help","Controls"}}
#define TWO {MOVE,MOVE}
static const SbAction db_actions[SB_ACTIONS][SB_OPTIONS]={TWO,TWO,TWO,{MOVE,MOVE,MOVE},TWO};
static SbSnapshot answer;
static unsigned rite=1,awakening,survival,base_tag;
static unsigned mantle_tag,powder,conditions,conversion;
static unsigned mail,der,swap_tag,vital_tag,steel;
static unsigned trigger,foray,tag;
static int legacy,short_status;
static int resolve(const SbRequest *r,SbSnapshot *out){
    if(r->phase>=SB_BLIGHT_POLL){
        assert(r->slot==1&&r->weapon==SB_DB&&!strcmp(r->module,"rise-db"));
        assert(r->size==sizeof *r&&out->size==sizeof(SbVitalPulse));
        *out=answer;out->size=short_status?sizeof *out:sizeof(SbVitalPulse);
        if(legacy&&r->phase!=SB_BLIGHT_POLL)return -1;
        uint32_t pulse=0;
        if(r->phase==SB_BLIGHT_CONTACT){assert(r->flags==0xc112234);pulse=1200;}
        else if(r->phase==SB_BLIGHT_RELIEF){assert(!r->flags);pulse=960;}
        else{
            assert(r->phase==SB_BLIGHT_POLL&&r->flags==SB_BLIGHT_DETAIL);
            pulse=legacy?7:(7|SB_SILVER_SLICERS|SB_LUNA_CHALLENGE|(1200u<<16));
        }
        ((SbVitalPulse *)out)->pulse=pulse;
        return 0;
    }
    assert(r->size>=sizeof *r && out->size>=sizeof *out && r->flags==(SB_GUILD|SB_EQUIPPED));
    if(scrolls){
        assert(r->size==sizeof(SbScrollRequest) && out->size>=sizeof(SbScrollSnapshot));
        const SbScrollRequest *req=(const SbScrollRequest *)r;
        assert(req->tag==SB_SCROLLS_TAG && req->catalog==db_actions && req->active==1);
        assert(req->local[0][0]==1 && req->local[0][3]==2 && req->local[1][4]==1);
    }else assert(r->size==sizeof *r);
    assert(!strcmp(r->module,"rise-db") && r->slot==1 && r->weapon==SB_DB);
    assert(r->phase==SB_DEPART && r->supported==SB_DB_MASK);
    resolves++;
    unsigned capacity=out->size;
    *out=answer;
    if(scrolls){
        SbScrollSnapshot *moves=(SbScrollSnapshot *)out;
        moves->tag=scrolls==2?0:SB_SCROLLS_TAG;
        moves->choice[0][3]=2;moves->choice[1][0]=scrolls==3?2:1;
        out->size=sizeof *moves;
    }
    if(tag){
        assert(capacity>=sizeof(SbStatusSnapshot));
        SbStatusSnapshot *s=(SbStatusSnapshot *)out;
        s->status_tag=tag;s->trigger=trigger;s->foray=foray;
        out->size=sizeof *s;
    }
    if(swap_tag){
        assert(capacity>=sizeof(SbSwapSnapshot));
        SbSwapSnapshot *s=(SbSwapSnapshot *)out;
        s->swap_tag=swap_tag;s->mail=mail;s->dereliction=der;
        out->size=sizeof *s;
    }
    if(vital_tag){
        assert(capacity>=sizeof(SbVitalSnapshot));
        SbVitalSnapshot *v=(SbVitalSnapshot *)out;
        v->vital_tag=vital_tag;v->up=2;v->speed=3;v->kushala=steel;v->rite=rite;v->lust=2;
        out->size=sizeof *v;
    }
    if(mantle_tag){
        assert(capacity>=sizeof(SbMantleSnapshot));
        SbMantleSnapshot *m=(SbMantleSnapshot *)out;
        m->mantle_tag=mantle_tag;m->powder=powder;m->heaven=3;m->extra_wire=1;m->attack=310;
        out->size=sizeof *m;
        if(conditions){
            assert(capacity>=sizeof(SbConditionSnapshot));
            SbConditionSnapshot *ext=(SbConditionSnapshot *)out;
            ext->condition_tag=SB_CONDITION_TAG;
            ext->latent=conditions;ext->redirect=1;
            out->size=sizeof *ext;
            if(conversion){
                assert(capacity>=sizeof(SbDragonSnapshot));
                SbDragonSnapshot *d=(SbDragonSnapshot *)out;
                d->dragon_tag=SB_DRAGON_TAG;d->conversion=conversion;d->furious=2;
                d->heart=1;d->resist[4]=-15;d->resist[3]=-2;d->resist[0]=45;
                out->size=sizeof *d;
                if(awakening){
                    assert(capacity>=sizeof(SbBloodSnapshot));
                    SbBloodSnapshot *b=(SbBloodSnapshot *)out;
                    b->blood_tag=SB_BLOOD_TAG;b->awakening=awakening;out->size=sizeof *b;
                    if(survival){
                        assert(capacity>=sizeof(SbSurvivalSnapshot));
                        SbSurvivalSnapshot *z=(SbSurvivalSnapshot*)out;
                        z->survival_tag=SB_SURVIVAL_TAG;z->guts=survival;out->size=sizeof *z;
                        if(base_tag){
                            SbBasesSnapshot *a=(SbBasesSnapshot*)out;
                            assert(capacity>=sizeof *a);
                            a->bases_tag=base_tag;a->base[0]=34100;a->base[1]=5u<<24;
                            a->base[5]=(4u<<24)|480000;out->size=sizeof *a;
                        }
                    }
                }
            }
        }
    }
    return 0;
}
static SbRules provider={{sizeof(SbRules),SB_ABI},resolve};
static int read_equipment(const SbSnapshot *in,SbEquipmentSnapshot *out){
    assert(in->slot==1&&in->weapon==SB_DB&&out->size==sizeof *out);
    *out=item;
    return 0;
}
static SbEquipment equipment={{sizeof(SbEquipment),SB_ABI},read_equipment};
static const RmInterfaceHeader *query(const RmInterfaceQuery *q){
    assert(q->size==sizeof *q && q->version==1 && q->abi==1);
    if(!strcmp(q->name,SB_EQUIPMENT)){
        assert(!strcmp(q->mod_id,SB_MOD)&&q->min_size==sizeof(SbEquipment));
        return provide_gear?&equipment.header:NULL;
    }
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
    return db_query_rules(&api,1,SB_DEPART,0x2c20,SB_GUILD|SB_EQUIPPED|extra);
}
static uint32_t peek_word(unsigned slot,unsigned phase){
    const RmHostApi api={.log=log_msg};
    return db_query_rules(&api,slot,phase,0,0);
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
    unavailable=0;answer.slot=1;
    item=(SbEquipmentSnapshot){.size=sizeof item,.slot=1,.weapon=SB_DB,.departure=1,
        .attack=317,.affinity=-15,.defense=450,.resist={-32,0,31,-12,5}};
    provide_gear=1;
    assert(depart()==SB_STYLE&&!peek_word(1,3));
    answer.mode=SB_GU;
    assert(depart()==SB_GU);
    assert(peek_word(1,3)==(0x80000000u|317u|(85u<<10)|(450u<<18)));
    assert(peek_word(1,4)==(0x80000000u|(32u<<6)|(63u<<12)|(20u<<18)|(37u<<24)));
    assert(!peek_word(2,3)&&!peek_word(0,4)&&!peek_word(3,3));
    SbEquipmentSnapshot good=item;
    for(int i=0;i<11;i++){
        item=good;
        switch(i){
        case 0:item.departure++;break;
        case 1:item.slot=2;break;
        case 2:item.weapon--;break;
        case 3:item.revision++;break;
        case 4:item.size--;break;
        case 5:item.attack=1024;break;
        case 6:item.defense=4096;break;
        case 7:item.resist[3]=-33;break;
        case 8:item.affinity=101;break;
        case 9:item.resist[0]=32;break;
        case 10:item.attack=0;break;
        }
        assert(depart()==SB_GU&&!peek_word(1,3)&&!peek_word(1,4));
    }
    item=good;answer.mode=SB_LOADOUT;answer.valid=SB_DB_MASK;
    extra=0x4028c0;scrolls=1;
    assert((depart()&3)==SB_LOADOUT&&peek_word(1,3)&&peek_word(1,5)==0x80000820u);
    assert(!peek_word(2,5));
    for(scrolls=2;scrolls<=3;scrolls++)
        assert((depart()&3)==SB_LOADOUT&&!peek_word(1,5));
    scrolls=0;extra=0x4030c0;
    assert((depart()&3)==SB_LOADOUT&&!peek_word(1,5));
    tag=SB_STATUS_TAG;
    for(foray=0;foray<=3;foray++)for(trigger=0;trigger<=3;trigger++){
        unsigned bits=depart();
        assert((bits&3)==SB_LOADOUT&&(bits>>22)==(foray|(trigger<<2)));
    }
    assert(!(depart()>>22));
    tag=1;foray=trigger=3;assert(!(depart()>>22));
    assert(peek_word(1,6)==0);
    vital_tag=SB_VITAL_TAG;steel=4;
    assert((depart()&3)==SB_LOADOUT&&peek_word(1,6)==(2+12+64+128+1024)&&!peek_word(2,6));
    assert(!peek_word(1,8));
    mantle_tag=SB_MANTLE_TAG;powder=2;
    assert((depart()&3)==SB_LOADOUT&&peek_word(1,8)==(2+12+16+(310<<6))&&!peek_word(0,8));
    conditions=5;
    assert(((depart()>>20)&3)==1&&peek_word(1,8)>>18==5);
    assert(!peek_word(1,10));
    conversion=3;assert((depart()&3)==SB_LOADOUT);
    assert(peek_word(1,10)==0xf11b&&peek_word(1,11)==0xfe00002d&&!peek_word(0,10));
    awakening=3;assert((depart()&3)==SB_LOADOUT&&peek_word(1,6)>>11==3);
    survival=2;assert((depart()&3)==SB_LOADOUT&&(peek_word(1,6)>>13)==6);
    assert(!peek_word(0,13)&&!peek_word(2,14));
    assert(peek_word(1,13)==(7|SB_SILVER_SLICERS|SB_LUNA_CHALLENGE|(1200u<<16)));
    assert(db_query_rules(NULL,1,14,0xc112234,0)==1200&&peek_word(1,15)==960);
    legacy=1;assert(peek_word(1,13)==7&&!peek_word(1,14)&&!peek_word(1,15));legacy=0;
    short_status=1;assert(!peek_word(1,13));short_status=0;
    unavailable=1;assert(!peek_word(1,13)&&!peek_word(1,14));unavailable=0;
    assert(!peek_word(1,12));
    base_tag=SB_BASES_TAG;depart();
    assert(peek_word(1,12)==34100&&!peek_word(2,12));
    assert(db_query_rules(NULL,1,12,5,0)==((4u<<24)|480000));
    assert(!db_query_rules(NULL,1,12,6,0)&&!db_query_rules(NULL,1,12,1,0));
    base_tag=1;depart();assert(!peek_word(1,12));base_tag=0;
    survival=4;assert((depart()&3)==SB_LOADOUT&&(peek_word(1,6)>>13)==0);
    survival=0;
    rite=0;assert((depart()&3)==SB_LOADOUT&&((peek_word(1,6)>>11)&3)==3);
    rite=1;
    awakening=4;assert((depart()&3)==SB_LOADOUT&&!(peek_word(1,6)>>11));
    awakening=0;
    conversion=4;assert((depart()&3)==SB_LOADOUT&&!peek_word(1,10)&&!peek_word(1,11));
    conversion=0;
    conditions=6;
    assert(!((depart()>>20)&3)&&!(peek_word(1,8)>>18));
    conditions=0;
    powder=4;assert((depart()&3)==SB_LOADOUT&&!peek_word(1,8));
    mantle_tag=0;
    steel=5;assert((depart()&3)==SB_LOADOUT&&!peek_word(1,6));
    steel=3;vital_tag=0;
    tag=SB_STATUS_TAG;swap_tag=SB_SWAP_TAG;
    for(mail=0;mail<=3;mail++)for(der=0;der<=3;der++)
        assert((depart()>>22)==(15u|(mail<<4)|(der<<6)));
    assert((depart()>>22)==15);
    mail=der=3;swap_tag=1;assert((depart()>>22)==15);
    unavailable=1;assert(depart()==SB_LOCAL&&!peek_word(1,3)&&!peek_word(1,4)&&!peek_word(1,5));
    puts("PASS optional equipment, stale stamps, signed ranges, scroll choices and absent provider");
    puts("PASS client lookup, changing provider, short table, slot, departure, empty and invalid levels");
    return 0;
}
