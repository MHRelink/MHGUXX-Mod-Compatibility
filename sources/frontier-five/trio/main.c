#include "rmod_wasm.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct { unsigned pattern, effect, first, add, cap; } Song;
typedef struct { uint8_t score_id, timer_plus_one; } Binding;
#include "songs.h"
#include "content.h"
typedef unsigned HornActor;
#include "note_fx.h"

enum { DISPATCH=0x2b8178, SET=0x283238, CLEAR=0x28321c, GUARD=0x2f0670,
       PLAY=0x2aff84, HEAL=0x2a451c, DASH=0x2a70d0, R=0x40, ZR=0x800 };
static unsigned base, owner, equipment, quest, quest_id, clock_left, last, notes;
static unsigned serial, seen[16], seen_count;
static float previous;
static bool failed, guard_bit, lance_active;
static unsigned bars, pending_guards;

static unsigned read_at(unsigned addr, int size) {
    unsigned v=0;
    if (addr<0x10000 || rm_guest_read_bytes(addr,&v,size)!=0) failed=true;
    return v;
}
#define W(a) read_at(a,4)
#define H(a) read_at(a,2)
#define B(a) read_at(a,1)

static float real(unsigned addr) {
    union { unsigned u; float f; } bits={W(addr)};
    return bits.f;
}

// Only the offline, living, locally controlled hunter. A failed read is never an offline signal.
void clear_particle_windows(void);
static bool local(unsigned p) {
    failed=false;
    if (!p || p==UINT32_MAX) return false;
    unsigned q=W(base+0x188ad90), ctl=W(base+0x188ca48), list=W(base+0x1885b58), net=W(base+0x18843f0);
    if (!q || !ctl || !list || B(q+80)!=2 || (net && B(net+0x63e))) return false;
    unsigned idx=W(ctl+48);
    if (idx>=4 || W(list+28+4*idx)!=p || (B(p+5068)&5)!=1 || (int16_t)H(p+5078)<=0 ||
        (B(p+10057)&65)!=1) return false;
    unsigned eq=W(p+5060), record=W(q+164), now=W(q+28);
    if (!eq || !record) return false;
    unsigned id=W(record+8);
    if (failed) return false;
    if (p!=owner || eq!=equipment || q!=quest || id!=quest_id || now>clock_left) {
        owner=p; equipment=eq; quest=q; quest_id=id;
        last=notes=seen_count=ring_key=0; guard_bit=lance_active=false;
        clear_particle_windows();
        bars=pending_guards=0;
    }
    clock_left=now;
    return true;
}

static bool entry(unsigned off, unsigned a, unsigned b) {
    return W(base+off)==a && W(base+off+4)==b && !failed;
}

static bool own_motion(unsigned p,unsigned id) {
    unsigned motion=H(p+1204), bank=motion>>8;
    unsigned weapon=slots[id]>>8;
    if(weapon==3)return motion==0x500u+(slots[id]&255u);
    if(bank<8 || bank>=16 || (motion&255u)!=(slots[id]&255u))return false;
    unsigned r=W(p+3844+bank*4);
    const char *path=weapon==2 ? HAMMER_BANK : HORN_BANK;
    unsigned size=weapon==2 ? sizeof HAMMER_BANK : sizeof HORN_BANK;
    char name[sizeof HAMMER_BANK > sizeof HORN_BANK ? sizeof HAMMER_BANK : sizeof HORN_BANK];
    if(!r || rm_guest_read_bytes(r+8,name,size))return false;
    for(unsigned i=0;i<size;i++)if(name[i]!=path[i])return false;
    return true;
}

static unsigned current_move(unsigned p) {
    failed=false;
    if (!p || p==UINT32_MAX) return 0;
    unsigned id=H(p+9482)-0x8000;
    if (id>=256 || !slots[id] || H(p+9478)!=16 || !own_motion(p,id) || failed ||
        !local(p) || B(equipment+0x4d4)!=(slots[id]>>8) || failed) return 0;
    return id;
}

#include "horn.h"

// Request the equipped instrument's SRQR tone without pushing into GU's note queue.
static void tone(unsigned p, unsigned index) {
    unsigned audio=W(base+0x1896f5c), bank=W(p+0x1294), cue=15+index;
    if (!audio || !bank || !entry(0x4ef96c,0xe92d4bf0,0xe1a04003) ||
        W(base+0x11c9500)!=0xebcc9919 || W(base+0xb68284)!=0xe59230a4) return;
    unsigned row=rm_guest_call(base+0xb68280,bank,cue,0,0);
    if (row && row!=UINT32_MAX && H(row)==cue && !failed) {
        unsigned area=B(p+0x1054);
        if (!failed && area!=255) rm_guest_call8(base+0x4ef96c,audio,2,cue,p,0,area,-2,0);
    }
}

static void melody(unsigned p, unsigned id) {
    if (id<217) {
        unsigned color=H(equipment+0x356+2*(id-214));
        if (H(p+5108)&ZR) color=9;
        if (failed || !color || color>9) return;
        notes=((notes<<4)|color)&65535;
    }
    const Song *best=0;
    for (unsigned i=0; i<sizeof songs/sizeof *songs; i++) {
        const Song *s=songs+i;
        unsigned mask=s->pattern>4095 ? 65535 : s->pattern>255 ? 4095 : 255;
        if ((notes&mask)==s->pattern && (!best || s->pattern>best->pattern)) best=s;
    }
    if (best) {
        Binding b=equivalents[best->effect];
        if ((b.score_id || b.timer_plus_one) && entry(PLAY,0xe92d4ff0,0xe24dd004)) {
            unsigned song=best->pattern==0x22 ? 1 : b.score_id;
            if (rm_guest_call(base+PLAY,p,song,0,0)!=-1 && id>=217) notes=0;
        }
    }
    if (id<217) {
        tone(p,id-214);
        brass(p,notes&15,best!=0);
    } else {
        horn_sound(p,best ? 6206 : 6203);
        // 102B920D emits 4009/0 only on failure. No fabricated success ring.
        if (!best) for(unsigned i=188;i<193;i++)local_fx(p,i,1,0);
    }
}

static void release(unsigned p) {
    if (!bars) return;
    int missing=(int16_t)H(p+0x13d8)-(int16_t)H(p+0x13d6);
    if (failed || missing<0 || missing>32767 || W(W(p)+0x4f0)!=base+HEAL ||
        !entry(HEAL,0xe92d48f0,0xe1a05002)) return;
    bool used=false;
    if (missing) used=rm_guest_call(base+HEAL,p,missing>50 ? 50 : missing,0,0)!=-1;
    if (bars>=2 && real(p+0x2904)<21600 && entry(DASH,0xe92d4010,0xe1a04000)) {
        unsigned args[2]={p,0}, out;
        float duration=21600.f;
        if (rm_guest_call_fp(base+DASH,args,2,&duration,1,0,0,&out,0,0)==1) used=true;
    }
    if (used) bars=pending_guards=0;
}

RM_EXPORT("trio_guard") void trio_guard(int call) {
    unsigned p=rm_call_arg(call,0);
    bool candidate=local(p) && lance_active && B(equipment+0x4d4)==3 && (B(p+0x2510)&16) &&
                   B(p+0x31e0) && B(p+0x3256)==2 && H(p+0x321a)!=0xffff && !failed;
    if (rm_call_next(call)!=0 || rm_call_result(call)!=1) return;
    if (!candidate) return;
    if (bars==3 || ++pending_guards<3) return;
    pending_guards=0;
    char count[]="1 / 3";
    count[0]='0'+(++bars);
    rm_notify(RM_STR("长枪 · 防御蓄积"),RM_STR(count));
}

static void shield(unsigned p, float frame, bool fresh) {
    // GU clears these flags on action change. Do not clear a new action's guard.
    if (fresh) guard_bit=false;
    if (frame<66 && !guard_bit && !(B(p+0x2510)&16) && W(base+SET)==0xe3021510 &&
        W(base+SET+12)==0xe1812002 && W(base+CLEAR)==0xe3021510 && W(base+CLEAR+12)==0xe1c12002 && !failed)
        guard_bit=rm_guest_call(base+SET,p,0,16,0)!=-1;
    if (frame>=66 && guard_bit && rm_guest_call(base+CLEAR,p,0,16,0)!=-1) guard_bit=false;
}

void stock_fx(unsigned p,unsigned id,unsigned old,float previous,float frame);
// Relay one fresh X to the next open branch, never one per held frame.
// 1412 must complete before switching to 1413. The first update of the
// short 1402 recovery has the same entry pose and no active attack.
static bool hammer_link(unsigned p,unsigned id,unsigned old,float frame,bool fresh){
    static bool queued;
    if(fresh && !(id==107 && old==86))queued=false;
    unsigned edge=H(p+5112),down=edge|H(p+5108);
    if(failed || (W(p+5180)&7) || (B(p+9493)&4) || failed){queued=false;return false;}
    if(edge&(R|128|256|ZR))queued=false;
    else if((edge&32) && !(down&256) && !fresh && id!=107)queued=true;
    if(id==86 || frame<61 || !queued)return false;
    queued=false;
    if((down&(256|R|128|ZR)) || (edge&32) || (id==107 && frame>=79))return false;
    uint16_t pressed=edge|32;
    return !rm_guest_write_bytes(p+5112,&pressed,2);
}
// 1420. PC accepts at cursor 6 (shield) or 20 (combo) and first
// permits release at 46. Queue only a fresh single attack press.
// Defer to the host for both the legal branch and the strength.
static unsigned lance_buffer(unsigned p,unsigned id,float frame,bool fresh){
    static unsigned queued;
    if(fresh)queued=0;
    unsigned edge=H(p+5112),down=edge|H(p+5108);
    if(failed || (W(p+5180)&7) || (B(p+9493)&4) || failed ||
       (edge&(R|128|ZR)) || (down&288)==288){
        queued=0;return 0;
    }
    if(frame<46){
        if(frame>=(id==167?20:6) && !queued)queued=edge&288;
        return 0;
    }
    unsigned send=queued;
    queued=0;
    if(!send || (edge&288) || (down&(288^send)) || frame>=104)return 0;
    uint16_t pressed=edge|send;
    return rm_guest_write_bytes(p+5112,&pressed,2)?0:send;
}
// Only replace a B branch which already goes to 155. Neutral and
// longitudinal input keep the ordinary backstep and its native window.
static void lance_step(unsigned p,unsigned id,float frame){
    unsigned at=0,end=0;
    if(id>=140 && id<=151){at=32;end=(id-140)%3==2?102:106;}
    else if(id==153){at=54;end=126;}
    else if(id==156 || id==167){at=id==167?22:8;end=104;}
    else if(id>=157 && id<=160){at=(id&1)?28:40;end=(id&1)?102:120;}
    else if(id==163){at=15;end=86;}
    if(frame<at || frame>=end || !(H(p+5112)&128) || (H(p+5112)&(32|R|256|ZR)) ||
       (W(p+5180)&7) || (B(p+9493)&4) || (int16_t)H(p+5136)<50 || failed)return;
    unsigned yaw=H(p+5280);
    if(failed)return;
    int angle=(int16_t)(rm_guest_call(base+0x27f5d0,p,0,0,0)-yaw);
    unsigned next=angle>=0x2000 && angle<0x6000?165:angle>=-0x6000 && angle< -0x2000?166:0;
    if(next)rm_guest_call(base+0x2ab670,p,16,0x8000+next,0);
}
// Same local, grounded 51212 hold, gate and signed direction as turn25.c.
// Only the reverse A route needs an explicit entry. X+A, R, B, arts
// and a neutral / forward / left / back stick retain stock dispatch.
static void reverse_turn(unsigned p,unsigned id,float frame){
    unsigned edge=H(p+5112),down=H(p+5108)|edge;
    static const uint8_t ends[3]={106,98,104};
    if(frame<20 || frame>=ends[id-214] || !(edge&256) || (down&(32|R|128|ZR)) ||
       (W(p+5180)&7) || (B(p+9493)&4) || (int16_t)H(p+5136)<50 || failed)return;
    unsigned yaw=H(p+5280);
    if(failed)return;
    int angle=(int16_t)(rm_guest_call(base+0x27f5d0,p,0,0,0)-yaw);
    if(angle>=-0x6000 && angle< -0x2000){
        static const uint8_t start[3]={236,237,239};
        rm_guest_call(base+0x2ab670,p,16,0x8000+start[id-214],0);
    }
}
// No action replacement: Relink owns progression, motion banks, hit construction and cleanup.
RM_EXPORT("trio_frame") void trio_frame(int call) {
    unsigned p=rm_call_arg(call,0);
    unsigned id=current_move(p);
    uint16_t injected=0;
    if (!id && p==owner && !failed) last=ring_key=0;
    if (id) {
        float frame=real(p+1280);
        if (!failed && frame>=0 && frame<3600) {
            bool fresh=last!=id || previous>frame;
            float prev=fresh ? -1.f : previous;
            if (fresh) ring_key=0;
            if((id>=100 && id<=105) || (id>=156 && id<=160) || id==167)
                stock_fx(p,id,last,previous,frame);
            if((id==85 || id==86 || id==107) && hammer_link(p,id,last,frame,fresh))injected=32;
            if(id==156 || id==167)injected=lance_buffer(p,id,frame,fresh);
            if((id>=140 && id<=163) || id==167)lance_step(p,id,frame);
            previous=frame; last=id;
            if (id>=80 && id<=84) {
                uint16_t edge=H(p+5112);
                if (!(edge&R) && !(H(p+5108)&R) && !failed) {
                    edge|=R;
                    if(!rm_guest_write_bytes(p+5112,&edge,2))injected=R;
                }
            } else if (id>=140 && id<=167) {
                lance_active=true;
                if (id==152) shield(p,frame,fresh);
                if (id==161 && prev<68 && frame>=68) release(p);
            } else if (id==206) {
                for (unsigned i=0;i<2;i++) {
                    unsigned at=swishes[i][0];
                    if (prev<at && frame>=at && frame<swishes[i][1]) horn_sound(p,6217);
                }
            } else if (id>=214 && id<=219) {
                float at=id>=217 ? 75 : 12;
                if (prev<at && frame>=at) melody(p,id);
                if (ring_key) pulse(p,frame-(prev<at ? at : prev));
                if(id<217)reverse_turn(p,id,frame);
            } else if (id==209 && fresh) notes=0;
        }
    }
    rm_call_next(call);
    if (injected) {
        // Preserve input changes made by lower-priority handlers, remove only our synthetic edge.
        uint16_t edge;
        if (!rm_guest_read_bytes(p+5112,&edge,2) && (edge&injected)) {
            edge&=~injected;
            rm_guest_write_bytes(p+5112,&edge,2);
        }
    }
}

int register_loadout(const char *styles, unsigned size);

int register_styles(void) {
    base=rm_game_base();
    failed=false;
    if (!base || base>0xf0000000u || !entry(DISPATCH+8,0xe3510e32,0x3a000002) ||
        !entry(GUARD+8,0xe3a07000,0xe1a05002)) {
        rm_log(2,RM_STR("GU 1.4.0 entry check failed; no styles queued"));
        return 1;
    }
    int frame=rm_hook_add_addr(base+DISPATCH,RM_AROUND,0,RM_STR("trio_frame"),0);
    if (frame<1) {
        rm_log(2,RM_STR("frame hook failed; no styles queued"));
        return 2;
    }
    int guard=rm_hook_add_addr(base+GUARD,RM_AROUND,0,RM_STR("trio_guard"),0);
    if (guard<1 || register_loadout(RM_STR(content))!=0) {
        if (guard>0) {
            rm_hook_remove(guard);
            rm_log(2,RM_STR("frontier-five: equipment and style registration failed."));
        } else rm_log(2,RM_STR("guard hook failed; no styles queued"));
        rm_hook_remove(frame);
        return 3;
    }
    // The GU adapter handles damage even when the optional sound observer is unavailable.
    if (!entry(0x11cac78,0xe92d4830,0xe1a05003) || W(base+0x174fb80+148)!=base+0x11cac78 ||
        rm_hook_add_addr(base+0x11cac78,RM_AFTER,0,RM_STR("trio_contact"),0)<1)
        rm_log(1,RM_STR("horn contact sound unavailable; attacks still enabled in move data"));
    rm_log(0,RM_STR(STYLE_NOTICE));
    return 0;
}
