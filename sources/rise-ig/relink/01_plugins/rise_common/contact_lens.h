#ifndef RISE_CONTACT_LENS_H
#define RISE_CONTACT_LENS_H

/* Include after the W02 lens solver and the weapon's generated contact table.
 * A repeated hit ID from one source action uses the same request. The owner
 * calls this on the first target only. Reset the two words on real move entry.
 * A source motion always takes precedence over a contact cue.
 */
static inline void rise_contact_lens(Word a, unsigned req, unsigned sent[2],
                                     const struct HammerViewKey *pulse){
    if(!pulse||pulse->mid||req>=64||!a||a!=owner||a!=lens.actor||!lens.mid||
       lens.area==0xff||lens.area!=B(a,0x1054)||(int16_t)H(a,0x13d6)<=0||
       quest_ended||forge_graphics_isMenuOpen()||menu_open())return;
    unsigned *word=sent+(req>>5),mask=1u<<(req&31u);
    if(*word&mask)return;
    *word|=mask;
    if(lens.key&&(lens.key->mid||lens.key->frame>=pulse->frame))return;
    lens.key=pulse;
    lens.active=true;
    lens.reported=false;
    lens.age=0.f;
}

#endif
