/* Temporarily join +16b15c, including when no hunter motion is active.
   A later participant may prepend another work or reserve more shapes. */
static bool pulse_entries(void){
    return morph_weapon_entry(0x1706a8,0xe92d4800,0xe1a0c000)&&
           morph_weapon_entry(0x16b8bc,0xe5d12005,0xe3520000)&&
           morph_weapon_entry(0x16b920,0xe302102c,0xe30e3a5f)&&
           U(base,0x1784e0)==0xe1a09001&&U(base,0x1785b8)==0xe5902748&&
           U(base,0x1785c0)==0xe12fff32;
}
/* The callback can replace a work, reserve a cell, or append after the
   sphere. A returned count alone never establishes ownership. */
struct PulseCell {
    Word saved[8],placed[8],work;
    uint16_t slot,id;
};
static bool pulse_unchanged(const struct PulseCell *c,Word row){
    for(unsigned j=0;j<8;j++)if(U(row,4*j)!=c->placed[j])return false;
    return true;
}
static bool pulse_intact(const struct PulseCell *c,Word row,Word a){
    Word h=c->work;
    return pulse_unchanged(c,row)&&(!h||
        (U(h,0x1c)==c->slot&&H(h,0x34)==c->id&&U(h,0xc)==a&&U(h,0x70)==a&&
         U(h,0x84)==collision_world->table&&U(h,0x88)==7));
}
static void pulse_hold(Word manager,unsigned mask){
    for(unsigned i=0;i<ARRAY_SIZE(pulse);i++)
        if(mask&(1u<<i))pulse_lists[i]=manager;
    pulse_held|=mask;
}
static unsigned pulse_unlink(Word manager,unsigned left,unsigned first){
    Word link=manager+0x2020;
    unsigned keep=0;
    for(unsigned n=0;n<4096;n++){
        Word h=U(link,0);
        if(!h)return keep;
        if(h<0x10000||h>=0xff000000||(h&3))break;
        unsigned i=(h-(Word)pulse)/sizeof(*pulse);
        if(i<ARRAY_SIZE(pulse)&&h==(Word)pulse[i].work&&(left&(1u<<i))){
            U(link,0)=U(h,0x2c);
            U(h,0x2c)=0;
            left&=~(1u<<i);
            if(!left&&first>=64)return 0;
        }else{
            if(first<64){
                unsigned cell=U(h,0x1c)-first;
                if(cell<ARRAY_SIZE(pulse))keep|=1u<<cell;
            }
            link=h+0x2c;
        }
    }
    return ~0u;
}
/* Only the outer, current manager owns this operation. A retired W13
   list must not depend on a new player's weapon, roster or quest state. */
static bool pulse_resume(Word manager){
    if(pulse_held){
        unsigned mask=0;
        for(unsigned i=0;i<ARRAY_SIZE(pulse);i++)
            if((pulse_held&(1u<<i))&&pulse_lists[i]==manager)mask|=1u<<i;
        if(mask){
            if(pulse_unlink(manager,mask,64)==~0u)return false;
            pulse_held&=~mask;
        }
    }
    return true;
}
static Word pulse_pass(Word manager){
    if(!pulse_live||pulse_linked||manager!=U(base,0x1857830)||blocked())return native_collision(manager);
    Word a=owner; /* blocked() has already rechecked the live roster slot. */
    if(!a||!pulse_entries())return native_collision(manager);
    struct PulseCell cells[ARRAY_SIZE(pulse)];
    unsigned count=0;
    unsigned initial=U(manager,0x2830),limit=initial;
    for(unsigned i=0;i<ARRAY_SIZE(pulse)&&limit<64;i++){
        if(manager!=U(base,0x1857830)||!same_pass(a))break;
        if(!((pulse_live&~pulse_held)&(1u<<i)))continue;
        struct KinPulse *p=pulse+i;
        if(!pulse_owner(p,a)||U(p->table,0x54)!=HTS_LEN){
            pulse_live&=~(1u<<i);continue;
        }
        unsigned index=pulse_step(p);
        if(!index||!(p->age<p->end))continue;
        Word h=(Word)p->work,row=manager+0x2030+limit*32;
        if(U(manager,0x2830)!=limit)break;
        struct PulseCell *cell=cells+count;
        for(unsigned j=0;j<8;j++)cell->saved[j]=U(row,4*j);
        float x=p->center[0],y=p->center[1],z=p->center[2],r=kin_shells[p->req].radius;
        float sphere[9]={x,y,z,0,x,y,z,0,r};
        Word n=call(0x1706a8,manager,1,(Word)sphere,0);
        /* +1706a8 stores byte zero, leaves the other three bytes alone
           and fills both endpoints, including the sphere's unused end. */
        if(manager!=U(base,0x1857830)||U(manager,0x2830)!=limit+1||n!=limit||
           U(row,0)!=((cell->saved[0]&~255u)|1u)||F(row,4)!=r||
           F(row,8)!=x||F(row,12)!=y||F(row,16)!=z||
           F(row,20)!=x||F(row,24)!=y||F(row,28)!=z)break;
        cell->slot=n;cell->work=0;cell->id=0;
        for(unsigned j=0;j<8;j++)cell->placed[j]=U(row,4*j);
        ++limit;++count;
        if(!same_pass(a)||!pulse_owner(p,a))break;
        if(index!=p->ordinal){
            unsigned id=call(0x16b920,manager,0,0,0);
            if(!same_pass(a)||!pulse_owner(p,a)||U(manager,0x2830)!=limit||
               !pulse_unchanged(cell,row))break;
            if(id>59999||H(manager,0x202c)!=id)continue;
            p->id=id;
            p->ordinal=index;
            TRACE("[ig] pulse req=%u n=%u id=%u mv=%u f100=%u",p->req,index,
                  p->id,H(h,0x38),(unsigned)(p->age*100));
        }
        H(h,0x34)=p->id;U(h,0x1c)=n;
        F(h,0x60)=p->end-p->age;
        B(h,5)=1;B(h,6)=255;B(h,0xb4)=0;U(h,0xac)=U(h,0xb0)=0;
        cell->work=h;cell->id=p->id;
        /* A peer may already have prepended another work at return. */
        pulse_linked|=1u<<i;
        call(0x16b8bc,manager,h,0,0);
    }
    /* One of the insertion callbacks can change even an earlier cell.
       Detach invalid works before GU can hit with the replacement shape. */
    unsigned changed=0;
    if(pulse_linked&&manager==U(base,0x1857830)){
        unsigned end=U(manager,0x2830),remove=0;
        for(unsigned j=0;j<count;j++){
            struct PulseCell *cell=cells+j;
            if(!cell->work)continue;
            unsigned i=(cell->work-(Word)pulse)/sizeof(*pulse);
            if(end>64||cell->slot>=end||!pulse_intact(cell,manager+0x2030+32*cell->slot,a)){
                changed|=1u<<j;
                remove|=1u<<i;
            }else if(!same_pass(a)||!pulse_owner(pulse+i,a))remove|=1u<<i;
        }
        if(remove){
            if(pulse_unlink(manager,remove,initial)==~0u)pulse_hold(manager,remove);
            pulse_linked&=~remove;
        }
    }
    Word result=native_collision(manager);
    if(manager!=U(base,0x1857830)){
        pulse_hold(manager,pulse_linked);
        pulse_linked=0;
        return result;
    }
#ifdef IG_TRACE
    if(same_pass(a))for(unsigned i=0;i<ARRAY_SIZE(pulse);i++)if(pulse_linked&(1u<<i)){
        struct KinPulse *p=pulse+i;
        Word h=(Word)p->work;
        if((p->req<5||p->req>=12)&&B(h,0xb4)==1&&U(h,0xb0)&&U(h,0xac))
            TRACE("[ig] dust hit req=%u id=%u target=%x part=%u hp=%u",p->req,p->id,
                  U(h,0xb0),B(U(h,0xac),8),U(U(h,0xb0),0x17b0));
    }
#endif
    unsigned keep=count?pulse_unlink(manager,pulse_linked,initial):0;
    if(keep==~0u)pulse_hold(manager,pulse_linked);
    pulse_linked=0;
    unsigned end=U(manager,0x2830);
    while(count&&end<=64){
        const struct PulseCell *cell=cells+--count;
        unsigned n=cell->slot;
        Word row=manager+0x2030+32*n;
        if(n>=end||((keep|changed)&(1u<<count))||!pulse_intact(cell,row,a))continue;
        /* Never resurrect stale cells in a hole before a peer's tail. */
        if(n+1==end){
            for(unsigned j=0;j<8;j++)U(row,4*j)=cell->saved[j];
            U(manager,0x2830)=--end;
        }else{
            B(row,0)=0;
        }
    }
    return result;
}
