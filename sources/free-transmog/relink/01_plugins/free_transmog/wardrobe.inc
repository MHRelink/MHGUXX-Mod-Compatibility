// Optional Hunter Wardrobe coverage v1, with selection v1 fallback for 3.1.0.
// The public contract is documented in Daozaa/MHGU-Hunter-Wardrobe/mhguxx-relink/sdk.
// These are local ABI declarations. Never retain a provider table or a game object.
#include "mod_native_resources.h"
typedef struct {
    uint32_t size, abi, flags, weapon_kind;
    uint32_t model, weapon_key, outfit_key, mount;
    char weapon_tag[64], outfit_tag[64];
} FtSelection;
typedef struct {
    RmInterfaceHeader header;
    int (*query)(FtSelection *, uint32_t);
} FtSelectionService;
_Static_assert(sizeof(FtSelection)==160 && sizeof(FtSelectionService)==16, "Wardrobe v1 ABI");
enum { HW_SAVE_CARD=1, HW_SWITCHING=16, HW_HIDE_SHEATHED=64 };
typedef struct {
    uint32_t size, abi, flags, weapon_kind, hunter_mask, hide_mode, palico_mask[2], suspended;
} FtCoverage;
typedef struct {
    RmInterfaceHeader header;
    int (*query)(FtCoverage *, uint32_t);
} FtCoverageService;
typedef struct {
    RmInterfaceHeader header;
    uint32_t (*state)(void);
} FtEditorService;
_Static_assert(sizeof(FtCoverage)==36 && sizeof(FtCoverageService)==16 && sizeof(FtEditorService)==16,
               "Wardrobe cooperation v1 ABI");

// No nested peer queries. The host invokes this on the game thread.
static uint32_t ft_editor_state(void) {
    uint32_t state=0;
    if(!host || !ready || !base_arm || host->guest_read_u32(host,base_arm+FT_EDITOR_STATE,&state))return 0;
    return state;
}
RM_NATIVE_EXPORT const RmInterfaceHeader *rmod_query_interface(const char *name,uint32_t abi) {
    static const FtEditorService editor={{sizeof editor,1},ft_editor_state};
    return host && name && abi==1 && !strcmp(name,"transmog.editor") ? &editor.header : NULL;
}
enum { FT_PROVIDER=1, FT_HIDE=2, FT_CARD=4, FT_SWAPPING=8, FT_COOP=16, FT_WEAPON_SKIN=32 };
static uint32_t ft_local_state(uint32_t flags,uint32_t kind) {
    if (kind>=15 || kind==5) return 0;
    return ((kind+1)<<8) | (flags&HW_SAVE_CARD ? FT_CARD:0) | (flags&HW_SWITCHING ? FT_SWAPPING:0);
}
static uint32_t ft_read_coverage(RmNativeQueryInterfaceFn resolve) {
    const RmInterfaceQuery q={sizeof q,1,"hunter-wardrobe","wardrobe.coverage",1,sizeof(FtCoverageService)};
    const FtCoverageService *s=(const FtCoverageService *)resolve(&q);
    if(!s || s->header.abi!=1 || s->header.size<sizeof *s || !s->query)return 0;
    FtCoverage v={0};
    int ok=s->query(&v,sizeof v);
    if ((ok!=0 && ok!=1) || v.size!=sizeof v || v.abi!=1 || v.hide_mode>2 ||
        (v.hunter_mask&~0x9fu) || ((v.palico_mask[0]|v.palico_mask[1])&~17u) ||
        (v.suspended&~30u))return 0;
    uint32_t state=FT_PROVIDER|FT_COOP|(v.hide_mode?FT_HIDE:0);
    if(!ok)return state;
    state|=ft_local_state(v.flags,v.weapon_kind);
    if(v.hunter_mask&0x80)state|=FT_WEAPON_SKIN;
    // Keep masks separate from the actor/kind and the fitting acknowledgment.
    state|=(v.suspended<<16) | ((v.hunter_mask&31)<<21);
    for(unsigned i=0;i<2;i++){
        uint32_t slots=(v.palico_mask[i]&1) | ((v.palico_mask[i]&16)>>3);
        state|=slots<<(26+2*i);
    }
    return state;
}
static uint32_t ft_read_selection(RmNativeQueryInterfaceFn resolve_service) {
    const RmInterfaceQuery q={sizeof q,1,"hunter-wardrobe","wardrobe.selection",1,sizeof(FtSelectionService)};
    const FtSelectionService *service=(const FtSelectionService *)resolve_service(&q);
    if(!service || service->header.abi!=1 || service->header.size<sizeof *service || !service->query)return 0;
    FtSelection s={0};
    int ok=service->query(&s,sizeof s);
    if(!ok)return FT_PROVIDER;
    if(ok!=1 || s.abi!=1 || s.size!=sizeof s)return 0;
    return FT_PROVIDER | ft_local_state(s.flags,s.weapon_kind) | (s.flags&HW_HIDE_SHEATHED ? FT_HIDE:0);
}
static void wardrobe_frame(const RmHostApi *api) {
    static RmNativeQueryInterfaceFn resolve_service;
    static int initialized;
    static uint32_t previous;
    if (!initialized) {
        resolve_service=(RmNativeQueryInterfaceFn)sa_optional(api,"rm_native_query_interface");
        initialized=1;
    }
    if (!resolve_service) return;
    // Avoid probing absent services on every frame, without caching their pointers.
    static unsigned ticks;
    unsigned retry=ticks++%60==0;
    if(!previous && !retry)return;
    uint32_t state=(retry || (previous&FT_COOP)) ? ft_read_coverage(resolve_service) : 0;
    if(!state)state=ft_read_selection(resolve_service);
    // A selection can precede the actual swap. The game-side logic checks each
    // live model before allowing Wardrobe to take over a specific piece.
    if (state!=previous && !api->guest_write_u32(api,base_arm+FT_WARDROBE_STATE,state)) {
        if ((state^previous)&(FT_PROVIDER|FT_COOP))
            api->log(api,1,state&FT_COOP ? "free-transmog: wardrobe.coverage v1 active" :
                           state ? "free-transmog: wardrobe.selection v1 active" :
                                   "free-transmog: wardrobe.selection released");
        previous=state;
    }
}
