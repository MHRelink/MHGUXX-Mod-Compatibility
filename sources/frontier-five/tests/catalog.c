/* Read the published GU 1.4.0 service tables on the offline test thread.
 * No inventory, save, quest or registration writes. */
#include <stdint.h>
#include <stddef.h>
typedef uint32_t U;
typedef uint16_t H;
typedef uint8_t B;
typedef struct {H id,weapon; B rarity,unused[7]; U price;} Base;
typedef struct {int16_t attack,e0,e1; B defense; int8_t affinity; B slots,sharpness,tier;} Level;
typedef struct {U id,w,rarity,price,count;Level rows[8];char archive[48],model[64];} Item;
typedef struct {U id; H equipment,upgrade;} Instance;
typedef struct {
    U reg;
    U (*equipped)(void);
    U grant,upgrade;
    _Bool (*instance)(U,Instance *);
    U add;
    const Base *(*item)(H);
    const Level *(*level)(H,H);
    const char *(*model_path)(H,_Bool);
} Weapons;
_Static_assert(offsetof(Weapons,item)==24 && offsetof(Weapons,model_path)==32,"WPN9");
static _Bool same(const char *a,const char *b){
    if(!a || !b)return 0;
    for(;*a && *a==*b;a++,b++){}
    return *a==*b;
}
typedef struct {U reg; U (*selected)(U);} Styles;
_Static_assert(offsetof(Base,price)==12 && offsetof(Level,slots)==8 && sizeof(Level)==12,"GU 1.4.0");
#include "expected.h"

static U registry(U base, const char *name, U magic) {
    U (*crc)(const char*,int)=(void*)(base+0x7cbdb4);
    const U *(*get)(U)=(void*)(base+0x7aef68);
    const U *p=get(crc(name,-1)&0x7fffffff);
    return p&&p[8]==magic?p[9]:0;
}

__attribute__((section(".text.check")))
U check(U base,U key,U expected_style,U loadout){
    const Weapons *weapons=(void*)registry(base,"mhgu::WeaponRegistryV9",0x394e5057);
    const Styles *styles=(void*)registry(base,"mhgu::StyleRegistryV4",0x34475253);
    if(!weapons||!styles)return 1;
    U rows=0;
    for(U i=0;i<sizeof(items)/sizeof(*items);i++){
        const Item *want=items+i;
        U id=want->id;
        const Base *b=weapons->item(id);
        if(!b)return (1<<24)|id;
        if(id!=b->id||b->weapon!=want->w||b->rarity!=want->rarity||b->price!=want->price)
            return (2<<24)|id;
        if(!same(weapons->model_path(id,1),want->archive))return (7<<24)|id;
        if(!same(weapons->model_path(id,0),want->model))return (8<<24)|id;
        for(U j=0;j<want->count;j++){
            const Level *actual=weapons->level(id,j),*v=want->rows+j;
            if(!actual)return (3<<24)|(j<<16)|id;
            if(actual->attack!=v->attack||actual->e0!=v->e0||actual->e1!=v->e1||
               actual->affinity!=v->affinity||actual->defense!=v->defense||actual->slots!=v->slots||
               actual->sharpness!=v->sharpness||actual->tier!=v->tier)return (4<<24)|(j<<16)|id;
            rows++;
        }
        if(weapons->level(id,want->count))return (5<<24)|id;
    }
    U current=styles->selected(key);
    if(current!=expected_style)return (6<<24)|(current&0xffff);
    if(loadout){
        Instance owned;
        if(weapons->equipped()!=key || !weapons->instance(0,&owned))return 9<<24;
        if(owned.id!=1 || owned.equipment!=(loadout&0xffff) || owned.upgrade!=(loadout>>16))
            return (10<<24)|((U)owned.upgrade<<16)|owned.equipment;
    }
    return rows;
}
