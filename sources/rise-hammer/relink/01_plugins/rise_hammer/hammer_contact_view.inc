/* Independent of pad availability. The primary callback has already
   matched the owner, work ID, target and active motion. */
#include "hm_contact_view.h"
/* A jumping work may survive the cut from MOT 129 to 130 or 131.
   Keep its source until the next registration, independently of the
   receiving clip's attack cursor. */
static unsigned camera_delivered,camera_source,camera_row;
static void bind_contact_view(unsigned row){
    if(camera_source!=node)camera_delivered=0;
    camera_source=node;camera_row=row;
}
static void contact_view(Word a){
    unsigned row=camera_row;
    if(row>6||!row||!lens.mid||lens.actor!=a||lens.area!=B(a,0x1054)||
       quest_ended||lens.area==0xff||(int16_t)H(a,0x13d6)<=0)return;
    unsigned code=contact_keys[index_of[camera_source]][row-1];
    if(!code)return;
    unsigned bit=1u<<(code>>2);
    if(camera_delivered&bit)return;
    camera_delivered|=bit;
    /* A motion track takes priority. A stronger impact may replace
       a contact cue but never restart an existing action vibration. */
    unsigned type=(code&3u)-1;
    if(lens.key&&(lens.key->mid||lens.key->frame>=type))return;
    if(forge_graphics_isMenuOpen()||menu_open())return;
    lens.key=contact_pulses+type;
    lens.active=true;
    lens.reported=false;
    lens.age=0.f;
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] view contact node=%u row=%u id=%u type=%u active=%u",camera_source,row,contact,type,node);
#endif
}
