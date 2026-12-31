/* FB08 local presentation only. Borrow the live PEL; never cache game pointers. */
#define NOTE_ROWS 93
static int note_list(void) {
    static const char path[]="effect\\pel\\pl\\w12_000";
    unsigned mgr=W(base+0x188a0d4);
    if (!mgr || W(base+0x1850a50)>=136) return -1;
    unsigned count=W(mgr+92), table=W(mgr+96);
    if (!table || count>1024 || failed) return -1;
    for (unsigned i=0;i<count;i++) {
        unsigned obj=W(table+4*i);
        if (!obj || W(obj+92)!=0x5a525c16 || W(obj+124)!=NOTE_ROWS || !W(obj+136)) continue;
        char name[sizeof path];
        if (rm_guest_read_bytes(obj+8,name,sizeof name)) continue;
        unsigned j=0;
        while (j<sizeof name && name[j]==path[j]) j++;
        if (j==sizeof name) return (int)i;
    }
    return -1;
}

// PC w08 reads node 3 of its weapon, not the actor root. The GU hue
// rig has two coincident handles (0/1) and its distal point at 2.
// Sample the world transform. Never retain a game object across requests.
static bool horn_tip(unsigned p,float *pos) {
    unsigned part=W(p+9120);
    if (!part || part==UINT32_MAX || W(part+48)!=p || !W(part+240) ||
        W(part+52)!=8 || W(W(part)+72)!=base+0x45884 ||
        !W(part+1172) || !W(part+1176) || !entry(0xc1628,0xe3510000,0xba000009) || failed) return false;
    unsigned mat=rm_guest_call(base+0xc1628,part,2,0,0);
    if (mat<0x10000 || mat==part+176 || mat>UINT32_MAX-60 ||
        rm_guest_read_bytes(mat+48,pos,12)) return false;
    return pos[0]*pos[0]+pos[1]*pos[1]+pos[2]*pos[2]<1.e12f;
}

static void local_fx(unsigned p,unsigned id,float size,float height) {
    failed=false;
    int list=note_list();
    if (list<0 || W(W(p)+304)!=base+0x6be88 || !entry(0x6be88,0xe2800efd,0xe12fff1e) ||
        !entry(0x40978,0xe92d4bf0,0xe24dd008) || !entry(0x40b10,0xe92d4010,0xe1a04000) ||
        !entry(0x40b50,0xe92d4010,0xe1a04000)) return;
    float pos[3];
    unsigned area=B(p+0x1054);
    if (failed || area==255) return;
    unsigned anchor=0;
    if (id>=156 && id<=192) {
        if (!horn_tip(p,pos)) return;
    } else
    {
        if (rm_guest_read_bytes(p+0xe0,pos,sizeof pos)) return;
        anchor=rm_guest_call(base+0x6be88,p,0,0,0);
        if (!anchor || anchor==UINT32_MAX) return;
    }
    struct {PinkParams params; unsigned table[2];} fx;
    unsigned buf=rm_guest_alloc(sizeof fx);
    if (!buf) return;
    if (rm_guest_call(base+0x40b10,buf,0,0,0)!=-1) {
        if (!rm_guest_read_bytes(buf,&fx.params,sizeof fx.params)) {
            note_params(&fx.params,area,anchor,pos,size,height);
            if (!anchor) {
                fx.params.u[5]=10; // Use world translation, no parent offset.
                fx.params.u[7]=1;
                ((uint8_t*)&fx.params)[86]=3;
            }
            fx.table[0]=0;fx.table[1]=list;
            if (!rm_guest_write_bytes(buf,&fx,sizeof fx))
                rm_guest_call8(base+0x40978,buf+sizeof fx.params,1,id,buf,0,0,0,0);
        }
        rm_guest_call(base+0x40b50,buf,0,0,0);
    }
    rm_guest_free(buf);
}

static bool horn_audio_entry(void) {
    if (entry(0x4eeaa4,0xe92d4bf0,0xe59d6020)) return true;
    // gs_wh285_sound can chain the sound entry after init. Still call GU, never the plugin directly.
    if (failed || W(base+0x4eeaa4)!=0xe51ff004) return false;
    unsigned dst=W(base+0x4eeaa8);
    return ((dst>=0x03200000 && dst<0x03e00000) || (dst>=0xf0100000 && dst<0xf8100000)) &&
           (dst&0xffff)==0x1820 && W(dst)==0xe92d4ff0 && W(dst+4)==0xe28db01c &&
           W(dst+8)==0xe24dd074 && W(dst+12)==0xe59f454c && !failed;
}

static void horn_sound(unsigned p,unsigned cue) {
    static const char path[]="sound\\se\\pl\\cn_horn\\we08";
    unsigned mgr=W(base+0x2126a64), audio=W(base+0x1896f5c);
    if (!mgr || !audio || failed) return;
    unsigned load=W(W(mgr)+48);
    // Relink can expose GU's branch to the same loader instead of its direct address.
    if ((load!=base+0xbcad18 && !(load==base+0x3def38 && W(load)==0xea1faf76)) ||
        !entry(0xbcad18,0xe92d4ff0,0xe24dd054) ||
        !entry(0x887660,0xe1a01000,0xe59f0010) || !entry(0xb68280,0xe1a02000,0xe59230a4) ||
        !horn_audio_entry()) return;
    unsigned name=rm_guest_alloc(sizeof path);
    if (!name) return;
    unsigned bank=0;
    if (!rm_guest_write_bytes(name,path,sizeof path)) bank=rm_guest_call(base+0xbcad18,mgr,base+0x2125bec,name,1);
    rm_guest_free(name);
    if (!bank || bank==UINT32_MAX) return;
    // The loader grants one reference even if the request failed or is pending.
    if ((W(bank+80)&0x51)==1 && !failed) {
        unsigned row=rm_guest_call(base+0xb68280,bank,cue,0,0);
        if (row && row!=UINT32_MAX && H(row)==cue && !failed)
            rm_guest_call8(base+0x4eeaa4,audio,7,bank,cue,p,p+64,0,0);
    }
    rm_guest_call(base+0x887660,bank,0,0,0);
}

// AFTER: do not run the original a second time or change the damage result.
RM_EXPORT("trio_contact") void trio_contact(int call) {
    unsigned p=rm_call_arg(call,0), hit=rm_call_arg(call,1), enemy=rm_call_arg(call,2);
    if (rm_call_arg(call,3)!=1 || hit!=p+0x3020 || !enemy || enemy==UINT32_MAX) return;
    unsigned id=current_move(p);
    if (!id || slots[id]>>8!=12 || W(p)!=base+0x174fb80 || W(hit+12)!=p || B(hit+16) ||
        B(hit+109)!=1 || !W(enemy+0x1428)) return;
    unsigned tag=H(hit+52);
    if (failed) return;
    if (serial!=tag) {serial=tag;seen_count=0;}
    for (unsigned i=0;i<seen_count;i++) if (seen[i]==enemy) return;
    if (seen_count==16) return;
    seen[seen_count++]=enemy;
    horn_sound(p,6202);
}
