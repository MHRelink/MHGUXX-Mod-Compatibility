/* MHGU 1.4.0. This module shares frontier-five's one startup submission.
 * Bytes and indices below are guest values, never native host addresses. */
#include "rmod_wasm.h"
#include "mod_native_content.h"
#include <stdint.h>
#include <stdbool.h>

typedef uint32_t U;
typedef uint16_t H;
typedef uint8_t B;
typedef struct { unsigned hit[3], frames; } Timing;
#include "zx_tables.h"
#define COUNT(x) (sizeof(x)/sizeof((x)[0]))
#define ARG(c,i) ((U)rm_call_arg(c,i))
static U base;
static bool series(U id) { return id == 1586 || id == 1587; }
static bool load(U p, void *dst, unsigned n) {
    return p >= 0x10000 && p <= UINT32_MAX-n && rm_guest_read_bytes(p,dst,n) == 0;
}
static bool store(U p, const void *src, unsigned n) {
    return p >= 0x10000 && p <= UINT32_MAX-n && rm_guest_write_bytes(p,src,n) == 0;
}
static U word(U p) { U v; return load(p,&v,4) ? v : 0; }
static H half(U p) { H v; return load(p,&v,2) ? v : 0; }
static B byte(U p) { B v; return load(p,&v,1) ? v : 0; }
static float real(U p) { float v; return load(p,&v,4) ? v : 0.f; }
static H get16(const B *a) { return a[0] | (H)a[1]<<8; }
static void put16(B *a, H v) { a[0]=(B)v; a[1]=(B)(v>>8); }
static U scratch(U *location, U size) {
    if (!*location) {
        U p=(U)rm_guest_alloc(size);
        if (p>=0x10000 && p<=UINT32_MAX-size) *location=p;
    }
    return *location;
}
static unsigned pieces(U skill, B worn[5]) {
    if (!skill) return 0;
    unsigned total=0;
    for (U i=1;i<=5;i++) {
        U slot=word(skill+0x18+44*i);
        bool yes=(slot&31)==i && series(slot>>16);
        if (worn) worn[i-1]=yes;
        total+=yes;
    }
    return total;
}

/* GU packs the unmodified defense progression into a byte. Only the two
 * owned series have the response offset, and only at the level getter. */
RM_EXPORT("zx_defense") void zx_defense(int c) {
    U row=word(ARG(c,0)+4);
    bool owned=row && series(word(row+4));
    if (!rm_call_next(c) && owned) {
        U value=(U)rm_call_result(c);
        if (value<=255) rm_call_set_result(c,value+ZX_BIAS);
    }
}
RM_EXPORT("zx_skills") void zx_skills(int c) {
    U calc=ARG(c,0);
    if (rm_call_next(c) || !calc) return;
    U row=word(calc+0x188);
    if (!row || pieces(calc,0)!=5) return;
    /* Merge into the real skill bitmap. IDs 671 and 672 never index it. */
    static const B effects[]={81,84,85,87,89};
    for (unsigned i=0;i<COUNT(effects);i++) {
        U at=row+0x3dc+effects[i]/8;
        B mask=1u<<(effects[i]%8), v;
        if (load(at,&v,1) && !(v & mask)) { v|=mask; store(at,&v,1); }
    }
}

/* Render a temporary skill summary without changing the player's actual
 * skill rows. Each nested draw has independent guest buffers. */
enum { PAGE_SIZE=0x408, MAX_ROWS=6, MAX_DEPTH=4, TREE_LO=138, TREE_HI=179 };
static const char labels[2][4][128]={
    {"剑神","集齐五件辿异司银龙防具发动。","剑神+3","锋利度等级+1、利刃+2、砥匠。\n剑术+2使近战不弹刀并追击20%。"},
    {"幕无强化","连续命中强化会心率及会心伤害。","幕无强化","连续命中，会心率+35/50/60%，\n会心伤害+10/15/20%。超时降段。"}
};
static U text_base;
static bool ensure_text(void) {
    if (text_base) return true;
    static U area;
    if (!scratch(&area,sizeof labels) || !store(area,labels,sizeof labels)) return false;
    text_base=area;
    return true;
}
typedef struct {
    U calc[MAX_ROWS], page[MAX_ROWS], single_area;
    unsigned used;
    H ids[2];
    bool single;
} View;
static View menus[MAX_DEPTH];
static unsigned depth;
static View *current(void) { return depth && depth<=MAX_DEPTH ? &menus[depth-1] : 0; }
static View *begin_view(bool single) {
    ++depth;
    View *v=current();
    if (v) { v->ids[0]=v->ids[1]=0; v->single=single; v->used=0; }
    return v;
}
static void mark(B *taken,int tree) {
    if (tree>=TREE_LO && tree<=TREE_HI) taken[tree-TREE_LO]=1;
}
static bool choose(View *v,const B *taken) {
    if (v->ids[0]) return !taken[v->ids[0]-TREE_LO] && !taken[v->ids[1]-TREE_LO];
    H a=0;
    for (H id=TREE_LO;id<=TREE_HI;id++) if (!taken[id-TREE_LO]) {
        if (!a) a=id;
        else {
            if (!ensure_text()) return false;
            v->ids[0]=a; v->ids[1]=id;
            return true;
        }
    }
    return false;
}
RM_EXPORT("zx_message") void zx_message(int c) {
    View *v=current();
    U replacement=0;
    if (v && v->ids[0]) {
        U table=ARG(c,0), n=ARG(c,1);
        bool effect=n>=512;
        for (unsigned i=0;i<2;i++) {
            if ((n>>1)==(U)v->ids[i]+(effect?122u:0u) &&
                table && table==word(base+(effect ? 0x1896c24u : 0x1896c28u))) {
                replacement=text_base+sizeof(labels[0])*i+sizeof(labels[0][0])*(2*effect+(n&1));
                break;
            }
        }
    }
    if (!rm_call_next(c) && replacement) rm_call_set_result(c,replacement);
}
static U lookup(View *v,U calc) {
    for (unsigned i=0;i<v->used;i++) if (v->calc[i]==calc) return v->page[i];
    return 0;
}
static U project(View *v,U calc,U row) {
    if (v->used>=MAX_ROWS || !calc || !row || row!=word(calc+0x188)) return 0;
    B worn[5], taken[TREE_HI-TREE_LO+1]={0};
    unsigned n=pieces(calc,worn);
    if (!n) return 0;
    B data[PAGE_SIZE];
    if (!load(row,data,sizeof data)) return 0;
    unsigned count=0,active=0;
    for (;count<77;count++) {
        H tree=get16(data+6+count*12);
        if (!tree) break;
        mark(taken,tree);
    }
    for (;active<20;active++) {
        H id=get16(data+0x3a0+2*active);
        if (!id) break;
        mark(taken,(int)id-122);
    }
    if (count>75 || active>18 || !choose(v,taken)) return 0;
    if (n==5 && count>active) {
        B *src=data+4+active*12;
        __builtin_memmove(src+24,src,12*(count-active));
    }
    for (unsigned i=0;i<2;i++) {
        H id=n==5 ? v->ids[i]+122 : 0;
        unsigned k=(n==5 ? active : count)+i;
        B *r=data+4+12*k;
        put16(r,id); put16(r+2,v->ids[i]);
        r[4]=r[10]=0;
        for (unsigned j=0;j<5;j++) r[5+j]=worn[j]*points[i];
        r[11]=n*points[i];
        if (n==5) { put16(data+0x3a0+2*k,id); data[0x3c8+k]=1; }
    }
    U ptr=scratch(&v->page[v->used],sizeof data);
    if (!ptr || !store(ptr,data,sizeof data)) return 0;
    v->calc[v->used++]=calc;
    return ptr;
}
RM_EXPORT("zx_page") void zx_page(int c) {
    U calc=ARG(c,0);
    if (rm_call_next(c)) return;
    View *v=current();
    if (!v || v->single) return;
    U page=lookup(v,calc);
    if (!page) page=project(v,calc,(U)rm_call_result(c));
    if (page) rm_call_set_result(c,page);
}
RM_EXPORT("zx_active") void zx_active(int c) {
    U calc=ARG(c,0), pos=ARG(c,1);
    if (rm_call_next(c)) return;
    View *v=current();
    U page=v && pos<20 ? lookup(v,calc) : 0;
    if (page) rm_call_set_result(c,half(page+0x3a0+2*pos));
}
RM_EXPORT("zx_view") void zx_view(int c) {
    begin_view(false);
    rm_call_next(c);
    --depth;
}
static bool single_piece(int c,View *v) {
    U slot=ARG(c,1), p=word(slot+40);
    U category=word(slot+4)&31;
    if (!p || category<1 || category>5 || !series(half(slot+6))) return false;
    B data[88], taken[TREE_HI-TREE_LO+1]={0};
    if (!load(slot,data,44) || !load(p,data+44,44)) return false;
    unsigned free[2], total=0;
    for (unsigned i=0;i<11;i++) {
        H tree=get16(data+44+4*i);
        if (!tree && total<2) free[total++]=i;
        else if (tree) mark(taken,tree);
    }
    if (total<2 || !choose(v,taken)) return false;
    U tmp=scratch(&v->single_area,sizeof data);
    if (!tmp) return false;
    U rows=tmp+44;
    __builtin_memcpy(data+40,&rows,4);
    for (unsigned i=0;i<2;i++) {
        B *dest=data+44+4*free[i];
        put16(dest,v->ids[i]); put16(dest+2,points[i]);
    }
    return store(tmp,data,sizeof data) && !rm_call_set_arg(c,1,tmp);
}
RM_EXPORT("zx_piece") void zx_piece(int c) {
    View *v=begin_view(true);
    if (v && !single_piece(c,v)) v->ids[0]=v->ids[1]=0;
    rm_call_next(c);
    --depth;
}

/* Keep only numeric identities across callbacks. Reacquire the current
 * hunter and equipment from the quest roster before dereferencing either. */
typedef struct { U actor, equip, kind; } Owner;
typedef struct { Owner owner; unsigned rank, hits; float left; } Chain;
static Chain chain;
static U hunter(void) {
    U q=word(base+0x188ad90);
    if (!q || byte(q+80)!=2) return 0;
    U party=word(base+0x1885b58),ctl=word(base+0x188ca48),slot;
    if (!party || !ctl || !load(ctl+48,&slot,4) || slot>=4) return 0;
    return word(party+28+slot*4);
}
static bool equipped(U p, bool timer, Owner *owner) {
    B state, native;
    if (!p || !load(p+5068,&state,1) || (state&8)) return false;
    U e=word(p+5060);
    if (!e || pieces(e+4,0)!=5 || !load(e+1236,&native,1)) return false;
    /* W16/17 are backed by the stock great sword. Style queries belong
     * on the game thread. The queued update retains the last known kind. */
    U style=timer ? chain.owner.kind : (U)rm_style_query_v1(p);
    U kind=(style==16 || style==17) ? style : native;
    if (kind>=COUNT(timings) || !timings[kind].frames) return false;
    *owner=(Owner){ p,e,kind };
    return true;
}
static bool same(Owner a,Owner b) {
    return a.actor==b.actor && a.equip==b.equip && a.kind==b.kind;
}
static bool blade(U k) { return k!=4 && k!=6 && k!=10; }
static void advance(Owner a) {
    if (!same(a,chain.owner)) chain=(Chain){.owner=a};
    const Timing *t=&timings[a.kind];
    if (chain.hits<t->hit[2]) ++chain.hits;
    chain.left=(float)t->frames;
    if (chain.rank<3 && chain.hits>=t->hit[chain.rank]) ++chain.rank;
}
RM_EXPORT("zx_tick") void zx_tick(int event) {
    (void)event;
    if (!chain.owner.actor) return;
    U p=hunter();
    Owner a;
    if (p!=chain.owner.actor || !half(p+5078) || !equipped(p,true,&a) || !same(a,chain.owner)) {
        chain=(Chain){0};
        return;
    }
    float dt=real(p+28);
    if (!(dt>0.f && dt<=12.f)) return;
    chain.left-=dt;
    if (chain.left>0.f) return;
    if (chain.rank<=1) { chain=(Chain){0}; return; }
    const Timing *t=&timings[a.kind];
    --chain.rank;
    chain.hits=t->hit[chain.rank-1];
    chain.left=(float)t->frames;
}
RM_EXPORT("zx_critical") void zx_critical(int c) {
    unsigned rank=chain.rank;
    if (!rank) { rm_call_next(c); return; }
    U p=ARG(c,4),at=ARG(c,1),mul=ARG(c,5);
    Owner a;
    int16_t original;
    if (p!=chain.owner.actor || !at || !mul || !(byte(at+50)&2) || p!=hunter() ||
        !equipped(p,false,&a) || !same(a,chain.owner) ||
        !load(at+144,&original,2) || original>100 || original< -100) {
        rm_call_next(c); return;
    }
    int value=original+affinity[rank-1];
    int16_t inserted=value>100 ? 100 : value;
    if (!store(at+144,&inserted,2)) { rm_call_next(c); return; }
    int rc=rm_call_next(c);
    /* An attack packet can be reused. Keep downstream changes intact. */
    if (half(at+144)==(H)inserted) store(at+144,&original,2);
    if (!rc && byte(at+84)==2) {
        float m=real(mul);
        if (m>=1.f && m<16.f) { m+=critical[rank-1]; store(mul,&m,4); }
    }
}
RM_EXPORT("zx_damage") void zx_damage(int c) {
    U damage=ARG(c,2),part=ARG(c,1);
    if (!damage || damage>32767 || part>=8 || ARG(c,3)==2) { rm_call_next(c); return; }
    /* SDK v1 hit record: attacker[0], attack[12], shooter[16],
     * signed motion value[23], attribution[24] (1 means matched). */
    U h[31];
    if (rm_hit_context(c,h)!=1 || h[24]!=1 || !h[12]) { rm_call_next(c); return; }
    U p=hunter();
    Owner a;
    if (!p || (h[0]!=p && h[16]!=p) || !equipped(p,false,&a)) { rm_call_next(c); return; }
    U hand=h[12]-p;
    if (blade(a.kind) && h[0]==p && (hand==12320 || hand==12504) && (int32_t)h[23]>0 && damage>=5) {
        U target=ARG(c,0),st=target ? word(target+5160) : 0;
        if (st) {
            U boosted=damage+damage/5;
            int16_t pending;
            float rate=real(st+904);
            if (load(st+1160+2*part,&pending,2) && rate>0.f &&
                (double)boosted*rate*3<=32767-(pending>0 ? pending : 0))
                rm_call_set_arg(c,2,boosted);
        }
    }
    if (rm_call_next(c)) return;
    U accepted=(U)rm_call_result(c);
    if (accepted && accepted<=32767) advance(a);
}
static U random_state=0x7ac39d21;
static bool waive(U p) {
    U r=random_state;
    if (r==0x7ac39d21u) r^=p^word(p+28);
    r^=r<<13; r^=r>>17; r^=r<<5;
    random_state=r ? r : 0x85472e19;
    return (random_state&1)!=0;
}
RM_EXPORT("zx_edge") void zx_edge(int c) {
    U p=ARG(c,0);
    Owner a;
    /* GU already handles one-point losses. Only add the waiver for larger
     * variable costs. Leave fixed-cost actions and other players alone. */
    /* GU passes a signed 32-bit delta, including restoration by peer modules. */
    if ((int32_t)ARG(c,1) < -1 && !ARG(c,2) && p && p==hunter() &&
        equipped(p,false,&a) && blade(a.kind) && waive(p)) rm_call_set_arg(c,1,0);
    rm_call_next(c);
}
RM_EXPORT("zx_polish") void zx_polish(int c) {
    U p=ARG(c,0);
    Owner a;
    if (!p || p!=hunter() || !equipped(p,false,&a) || !blade(a.kind)) { rm_call_next(c); return; }
    float before=real(p+0x277c);
    if (rm_call_next(c)) return;
    float after=real(p+0x277c);
    if (!(after>before && after>=3599.f && after<=3601.f)) return;
    U row=word(a.equip+4+0x188);
    if (!row) return;
    for (U k=0;k<20;k++) {
        H id;
        if (!load(row+0x3a0+2*k,&id,2) || id==89) return;
        if (!id) break;
    }
    float duration=1800.f;
    store(p+0x277c,&duration,4);
}

/* The host accepts one JSON content batch per ordinary WASM module.
 * The no-monster branch contains the identical armor and progression,
 * with no material references and no smithy recipes. */
static int submit(const char *styles, unsigned n, bool fz) {
    static char json[65536+sizeof(zx_full)];
    const char *tail=fz ? zx_full : zx_owned;
    unsigned size=(fz ? sizeof(zx_full) : sizeof(zx_owned))-1;
    if (!n || n>65536 || styles[n-1]!='}' || n-1+size>sizeof(json)) return -1;
    __builtin_memcpy(json,styles,n-1);
    __builtin_memcpy(json+n-1,tail,size);
    return rm_register_content(json,n-1+size);
}
int register_loadout(const char *styles, unsigned size) {
    base=rm_game_base();
    bool fz=rm_mod_loaded(RM_STR("mhfz-em140"))==1;
    static RmCatalogV1 claim={.size=sizeof(RmCatalogV1),.op=RM_CONTENT_CLAIM,.kind="trait"};
    for (U id=671;id<=672;id++) {
        claim.id=id;
        if (rm_catalog_v1(&claim)) return -1;
    }
#define ATTACH(addr,priority,fn) do { \
    if (rm_hook_add_addr(base+(addr),RM_AROUND,priority,RM_STR(#fn),0)<1) return -1; \
} while (0)
    ATTACH(0xcf4f0,0,zx_defense);
    ATTACH(0xdf824,-30,zx_skills);
    ATTACH(0xb84114,0,zx_message);
    ATTACH(0xe0e7c,0,zx_page);
    ATTACH(0xe0e54,0,zx_active);
    ATTACH(0x6307c4,0,zx_view);
    ATTACH(0x63136c,0,zx_view);
    ATTACH(0x5801a8,0,zx_view);
    ATTACH(0x580520,0,zx_piece);
    ATTACH(0x17885c,40,zx_critical);
    ATTACH(0x2ad288,-40,zx_edge);
    ATTACH(0x2d6634,40,zx_polish);
#undef ATTACH
    if (rm_hook_add(RM_STR("game.hit.damage"),RM_AROUND,30,RM_STR("zx_damage"),0)<1 ||
        rm_event_add(RM_STR("game.update"),0,RM_STR("zx_tick"))<1) return -1;
    if (submit(styles,size,fz)) return -1;
    if (fz) rm_log(1,RM_STR("frontier-five: ZX armor + recipes using external mhfz-em140"));
    else rm_log(1,RM_STR("frontier-five: ZX armor retained, recipes require external mhfz-em140 >=0.8.0"));
    return 0;
}
