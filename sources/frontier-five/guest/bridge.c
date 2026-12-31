/* GU 1.4 ARM guest side of a single RM API 1 WASM.
 * Built as a position-independent part of the controller, never a host executable.
 * All locations passed here belong to the checked GU image or to this mod's arena.
 */
#include <stdint.h>
#include <stddef.h>
typedef uint32_t U;
typedef U (*Function)(U);
typedef void (*Install)(void);
typedef struct {U target, fn, previous, context, cell, has_context;} Route;
typedef struct {U offset, entry;} Entry;
typedef struct {U offset, entry, caller;} Request;

enum { ENTRIES=53, REQUESTS=71, JOURNAL=32, TEXT=240 };
typedef struct {
    U ready, error, used, entries, notes, package;
    Entry table[ENTRIES];
    Request calls[REQUESTS];
    struct { U level; char text[TEXT]; } messages[JOURNAL];
} State;
_Static_assert(sizeof(State)==24+ENTRIES*8+REQUESTS*12+JOURNAL*(4+TEXT),"Wire format");
static U game;
static State state;

U gu_base(void){return game;}
U gu_level(void){return 1;}
U gu_none(void){return 0;}
U gu_forward(void){return 0xf17e0d42u;}

void gu_log(U level, const char *text, const char *message){
    if(level<1 || state.notes>=JOURNAL || !text)return;
    if(text[0]=='%' && text[1]=='s' && !text[2] && message)text=message;
    U n=state.notes++;
    state.messages[n].level=level;
    for(U i=0;i<TEXT-1 && text[i];++i)state.messages[n].text[i]=text[i];
}

/* The WASM preloads one continuation for each GU function. The seven
 * styles sharing an address see the same ordering as the source pack. */
void gu_route(Route *out, U target, U fn, U *previous){
    out->target=target;out->fn=fn;
    out->previous=out->cell=out->context=out->has_context=0;
    U off=target-game;
    if(state.used>=REQUESTS||target<game||off>=0x13f1dec||!fn){
        state.error=101;return;
    }
    state.calls[state.used++]=(Request){off,fn,state.package};
    U i=0;
    while(i<state.entries && state.table[i].offset!=off)i++;
    if(i==state.entries){state.error=102;return;}
    if(previous)*previous=out->previous=state.table[i].entry;
    state.table[i].entry=fn;
}

static U registry(const char *name, U magic){
    typedef U (*Crc)(const char *,int);
    U id=((Crc)(game+0x7cbdb4))(name,-1)&0x7fffffff;
    U p=((Function)(game+0x7aef68))(id);
    if(!p)return 0;
    U *record=(U*)p;
    if(record[8]!=magic||!record[9])return UINT32_MAX;
    return record[9];
}

#include "hit.h"

/* RUG1 is the GU 1.4 guest ABI defined in runtime/gu/layout.ld. When
 * the host has already exposed the same services, never publish again.
 * Before requesting publication, ask the adapter to check every DTI.
 */
U gu_prepare(U base, U compat){
    game=base;
    U styles=registry("mhgu::StyleRegistryV4",0x34475253);
    U weapons=registry("mhgu::WeaponRegistryV9",0x394e5057);
    if(!styles&&!weapons){
        if(!compat || ((Function)compat)(0))return 11;
        if(((Function)compat)(1))return 12;
        styles=registry("mhgu::StyleRegistryV4",0x34475253);
        weapons=registry("mhgu::WeaponRegistryV9",0x394e5057);
    }
    if(!styles || styles==UINT32_MAX || !weapons || weapons==UINT32_MAX)return 13;
    U hit_error=prepare_hits();
    if(hit_error)return hit_error;
    state.entries=ENTRIES;
    state.ready=1;
    return (U)&state;
}

U gu_bind(U ordinal, U entry){
    if(state.ready!=1 || ordinal!=state.package+1 || ordinal>16 || !entry)return 103;
    state.package=ordinal;
    ((Install)entry)();
    return state.error;
}
