#pragma once
#include <stdint.h>
#include <stdbool.h>
/* Codes 1..3 follow the input lanes, independent of GU color. Older
 * notes occupy lower positions. "Used" consumes a pair, not its color. */
struct Score {
    uint8_t note[4],count,used,gauge;
    bool trio;
};
static unsigned note_set(const struct Score *s){
    unsigned mask=0;
    for(unsigned i=0;i<s->count;i++)mask|=1u<<(s->note[i]-1);
    return mask;
}
static void erase_notes(struct Score *s){
    s->count=s->used=0;
    for(unsigned i=0;i<4;i++)s->note[i]=0;
}
static unsigned record_note(struct Score *s,unsigned key,bool echo){
    if(key<1||key>3)return 0;
    if(s->count==4){
        for(unsigned i=0;i<3;i++)s->note[i]=s->note[i+1];
        s->used>>=1;
        s->count=3;
    }
    s->note[s->count++]=key;
    if(note_set(s)==7)s->trio=true;
    if(echo||s->count<2)return 0;
    unsigned pos=s->count-2;
    if(s->note[pos]!=key||(s->used&(3u<<pos)))return 0;
    s->used|=3u<<pos;
    return 1u<<(key-1);
}
static unsigned perform(struct Score *s,bool echo,bool big){
    if(big){
        if(!s->trio)return 0;
        s->trio=false;
        return 7;
    }
    if(!echo)return 0;
    unsigned mask=note_set(s);
    erase_notes(s);
    return mask;
}
static void charge(struct Score *s,unsigned gain,bool locked){
    if(!locked&&s->gauge<100)
        s->gauge=gain>=100u-s->gauge?100u:s->gauge+gain;
}
