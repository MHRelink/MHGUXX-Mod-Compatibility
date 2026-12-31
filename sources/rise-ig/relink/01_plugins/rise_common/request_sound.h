#ifndef RISE_REQUEST_SOUND_H
#define RISE_REQUEST_SOUND_H
/* MHGU 1.4.0 guest ARC bank. The caller owns the actor check, sequence
 * and weapon-specific lifetime. Audio failure must never gate an action. */
struct RiseSeKey { uint16_t mid, frame; uint8_t first, count; };
/* Keep the 20-byte guest layout. pending is only for a temporary gap.
 * A different resource, channel or actor must lose any pending stop. */
struct RiseSeBank { Word store, arc, requests, row; bool failed, pending; uint8_t retry; };

static inline bool rise_se_member(Word object,const char *path){
    for(unsigned i=0;i<64;i++){
        unsigned c=B(object,8+i);
        if((c==92?47:c)!=(unsigned char)path[i])return false;
        if(!c)return true;
    }
    return false;
}

static inline bool rise_se_absent(struct RiseSeBank *bank,bool pending){
    bank->requests=0;
    bank->failed=!pending;
    bank->pending=pending;
    return false;
}

static inline bool rise_se_ready(struct RiseSeBank *bank,const char *archive,
                                  const char *member,unsigned total,unsigned count){
    Word store=U(base,0x2126a64);
    if(store!=bank->store){
        bank->store=store;
        bank->arc=bank->requests=bank->row=0;
        bank->retry=0;
    }
    bank->failed=bank->pending=false;
    if(!store||!total||!count)return rise_se_absent(bank,false);
    if(!bank->arc){
        if(bank->retry){--bank->retry;return rise_se_absent(bank,true);}
        typedef Word (*Load)(Word,Word,const char*,Word);
        Word vt=U(store,0);
        if(!vt||!U(vt,0x30))return rise_se_absent(bank,true);
        bank->arc=((Load)(uintptr_t)U(vt,0x30))(store,base+0x2124df0,archive,1);
        if(!bank->arc){bank->retry=15;return rise_se_absent(bank,true);}
    }
    /* Keep an acquired ARC through transient errors. Calling Load again
     * on every cue can add another native reference to the same object. */
    Word arc=bank->arc;
    if(U(arc,0)!=base+0x1792808||!rise_se_member(arc,archive))return rise_se_absent(bank,false);
    if((B(arc,0x50)&0x51)!=1)return rise_se_absent(bank,true);
    Word rows=U(arc,0x64);
    if(!rows)return rise_se_absent(bank,true);
    if(U(arc,0x68)!=total)return rise_se_absent(bank,false);
    /* An asset reload in the same quest may replace this row while leaving
     * the container itself alive. Check the current pointer before reading
     * any field from the formerly held requests object. */
    if(bank->requests&&bank->row<total&&U(rows,4*bank->row)==bank->requests&&
       U(bank->requests,0)==base+0x1794210&&(B(bank->requests,0x50)&0x51)==1&&
       U(bank->requests,0x68)==count&&rise_se_member(bank->requests,member))return true;
    bank->requests=0;
    bool pending=false;
    for(unsigned i=0;i<total;i++){
        Word p=U(rows,4*i);
        if(!p||(B(p,0x50)&0x51)!=1){pending=true;continue;}
        if(U(p,0)!=base+0x1794210||!rise_se_member(p,member))continue;
        if(U(p,0x68)!=count)return rise_se_absent(bank,false);
        bank->row=i;
        bank->requests=p;
        return true;
    }
    return rise_se_absent(bank,pending);
}

/* The native queue has 64 records. Confirm which slot actually received
 * this actor and request before marking a loop as live or stopped. */
static inline bool rise_se_submit(const struct RiseSeBank *bank,Word a,unsigned number){
    Word mgr=U(base,0x1896f5c);
    if(!mgr||!a||!bank->requests||bank->failed||bank->pending||bank->store!=U(base,0x2126a64)||
       number>=U(bank->requests,0x68))return false;
    Word p=mgr+0xec;
    unsigned i=0;
    for(;i<64&&B(p,0);i++)p+=36;
    if(i==64)return false;
    typedef void (*Play)(Word,unsigned,Word,unsigned,Word,Word,Word);
    ((Play)(uintptr_t)(base+0x4ee980))(mgr,B(a,0x111a)?13:12,bank->requests,number,a,a+0x40,a);
    return B(p,0)&&U(p,0x10)==number&&U(p,0x14)==a&&U(p,0x20)==bank->requests;
}

static inline unsigned rise_se_seek(const struct RiseSeKey *keys,unsigned n,
                                    unsigned mid,unsigned entry){
    unsigned i=0;
    while(i<n){
        unsigned m=i+(n-i)/2;
        const struct RiseSeKey *k=keys+m;
        if(k->mid<mid||(k->mid==mid&&k->frame<entry))i=m+1;
        else n=m;
    }
    return i;
}
#endif
