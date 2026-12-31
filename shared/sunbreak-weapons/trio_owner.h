/* GU 1.4.0. A stale skill window cannot authorize another weapon's write.
 * The guest still checks the specific motion, style, row and calling site. */
#ifndef TRIO_OWNER_H
#define TRIO_OWNER_H

typedef struct {
    uint32_t box, menu, down;
} TrioPanel;
static TrioPanel trio_panel;

static int trio_word(const RmHostApi *api,uint32_t address,uint32_t offset,uint32_t *value){
    return address && !(address&3) && address<=UINT32_MAX-offset-3 &&
           api->guest_read_u32(api,address+offset,value)==0;
}

static int trio_admit(const RmHostApi *api,RmCallHandle *call,uint32_t site,
                      uint32_t weapon,uint32_t vtable){
    uint32_t actor,vt,remote,gear,kind;
    switch(site){
    case 0x548b7c: {
        /* Opening a different window invalidates the old selection even
         * when the new menu belongs to a different weapon. */
        TrioPanel p={0};
        trio_panel=p;
        if(!api->call_arg(api,call,0,&p.box) && !api->call_arg(api,call,1,&p.menu) &&
           !api->call_arg(api,call,2,&p.down))trio_panel=p;
        return 1;
    }
    case 0x6394b8: {
        TrioPanel p=trio_panel;
        uint32_t down,menu,widget;
        return p.down && !api->call_arg(api,call,0,&down) && down==p.down &&
               trio_word(api,p.box,8,&widget) && widget==down &&
               trio_word(api,p.box,4,&menu) && menu==p.menu &&
               trio_word(api,menu,100,&kind) && kind==weapon;
    }
    case 0x28015c: case 0x2a5ce4: case 0x2f0c9c: case 0x2a2720:
        return !api->call_arg(api,call,0,&actor) &&
               trio_word(api,actor,0,&vt) && vt==api->game_base(api)+vtable &&
               trio_word(api,actor,0x13c8,&remote) && !remote &&
               trio_word(api,actor,0x13c4,&gear) &&
               trio_word(api,gear,0x4d4,&kind) && (kind&255)==weapon;
    default:
        return 1;
    }
}
#endif
