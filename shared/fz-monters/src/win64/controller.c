// Relink Windows x64 adapter. Each DLL contains one unmodified battle controller.
// Only published native v17 services are used. No host or game patching.
#include "mod_native.h"
#include "mod_native_monster.h"
#include "mod_native_pcm.h"
#include <string.h>
#ifdef _MSC_VER
#include <windows.h>
#else
__declspec(dllimport) void *__stdcall GetModuleHandleA(const char *);
__declspec(dllimport) void *__stdcall GetProcAddress(void *, const char *);
#endif

// Suppress the WASM imports in the shared C translation unit.
#define RMOD_WASM_H
#define RM_EXPORT(name)
#define RM_STR(s) (s), (int)(sizeof(s) - 1)
static const RmHostApi *fz;
static const RmMonsterViewV2 *current_view;
static RmMonsterExchangeV2 *active_exchange;
static const char *failure;
static int frame_handle;
static RmNativeRegisterMonstersV2 native_register;
static RmNativeMonsterWorldV1 native_world;
static RmNativeMonsterActionV1 native_action;
static RmNativeMonsterActionStateV1 native_state;
static RmNativeMonsterPoseV1 native_pose;
static RmNativeMonsterTraceV1 native_trace;
static RmNativePcmV1 native_pcm;
static RmSceneAtlasFnV1 native_atlas;
static RmSceneSubmitFnV1 native_scene;
#ifdef FZ_HYPNOC
static RmNativeMonsterCombatV1 native_combat;
#endif

static uint32_t native_think(const RmMonsterViewV2 *, RmMonsterControlV2 *);
static void native_frame(const RmHostApi *, void *, const char *, double);
static int rm_register_monsters_v2(const char *json, int len, RmMonsterExchangeV2 *x) {
    active_exchange = x;
    return native_register(fz, json, (uint32_t)len, native_think);
}
static int rm_event_add(const char *event, int n, int priority, const char *func, int nf) {
    if (n != 10 || strcmp(event, "host.frame") || frame_handle || (size_t)nf != strlen(func)) return -1;
    if (fz->event_add(fz, event, priority, native_frame, NULL, &frame_handle)) return -1;
    return frame_handle;
}
static void rm_log(int level, const char *msg, int n) {
    char local[512];
    if (n < 0 || (size_t)n >= sizeof local) return;
    memcpy(local, msg, (size_t)n);
    local[n] = 0;
    fz->log(fz, level, local);
}
static int rm_asset_read(const char *name, int len, void *dst, int capacity) {
    void *buf = NULL;
    int n = 0;
    if ((size_t)len != strlen(name) || fz->asset_read(fz, name, &buf, &n)) return -1;
    if (!buf || n < 0 || n > capacity) n = -1;
    else memcpy(dst, buf, (size_t)n);
    if (buf) fz->asset_free(buf);
    return n;
}
static int rm_pcm_v1(const RmPcmV1 *cmd) { return native_pcm(fz, cmd); }
static int rm_scene_atlas_v1(unsigned width, unsigned height, const void *pixels, unsigned bytes) {
    RmSceneAtlasV1 a = {sizeof a, 1, width, height, bytes, pixels};
    return native_atlas(fz, &a);
}
static int rm_scene_submit_v1(unsigned flags, const RmSceneVertexV1 *vertices, unsigned n, float span) {
    RmSceneDepthFadeV1 d = {{sizeof d, 1, flags, n, vertices}, span};
    return native_scene(fz, &d.batch);
}
static int rm_monster_world_v1(RmMonsterWorldV1 *out) { return native_world(fz, current_view, out); }
static int rm_monster_action_v1(const RmMonsterActionV1 *cmd) { return native_action(fz, current_view, cmd); }
static int rm_monster_action_state_v1(unsigned slot, RmMonsterActionStateV1 *out) {
    return native_state(fz, current_view, slot, out);
}
static int rm_monster_pose_v1(RmMonsterPoseV1 *out) { return native_pose(fz, current_view, out); }
static int rm_monster_trace_v1(const RmMonsterTraceV1 *q, RmMonsterTraceResultV1 *out) {
    return native_trace(fz, current_view, q, out);
}
#ifdef FZ_HYPNOC
static int rm_monster_combat_v1(RmMonsterCombatV1 *out) { return native_combat(fz, current_view, out); }
#include "hypnoc/main.c"
#define DRAW_FRAME draw
#elif defined(FZ_SHIGINRYU) || defined(FZ_TOA)
static int rm_setting_bool(const char *id, int ni, const char *page, int np, const char *key, int nk,
                           const char *label, int nl, const char *help, int nh, int def) {
    if (ni < 0 || np < 0 || nk < 0 || nl < 0 || nh < 0) return -1;
    return fz->setting_bool(fz, id, page, key, label, help, def);
}
static int rm_config_get_bool(const char *key, int n) {
    int val = 0;
    return n > 0 && !fz->config_get_bool(fz, key, &val) ? val : 0;
}
#ifdef FZ_TOA
#include "toa/main.c"
#define DRAW_FRAME draw_frost
#else
#include "shiginryu/main.c"
#define DRAW_FRAME draw_silver
#endif
#else
#error Select one hunt module
#endif

static void native_frame(const RmHostApi *api, void *user, const char *name, double dt) {
    (void)user; (void)name; (void)dt;
    if (api == fz) DRAW_FRAME(1);
}
static uint32_t native_think(const RmMonsterViewV2 *view, RmMonsterControlV2 *control) {
    if (!view || !control || !active_exchange || current_view) return RM_MONSTER_DEFAULT;
    // The SDK checks pointer identity for action, pose, terrain and world queries.
    current_view = view;
    *active_exchange = (RmMonsterExchangeV2){.view = *view};
    uint32_t move = think(active_exchange);
    *control = active_exchange->control;
    current_view = NULL;
    return move;
}
RM_NATIVE_EXPORT uint32_t rmod_abi_min(void) { return 17; }
RM_NATIVE_EXPORT uint32_t rmod_abi_max(void) { return 17; }
RM_NATIVE_EXPORT const char *rmod_last_error(void) { return failure; }
RM_NATIVE_EXPORT int rmod_init(const RmHostApi *api) {
    failure = "This build needs Relink native ABI 17 and the V2 monster services";
    if (!api || api->version != 17 || !RM_HOST_HAS_FIELD(api, log) ||
        !api->log || !api->event_add || !api->event_remove || !api->asset_read || !api->asset_free ||
        !api->setting_bool || !api->config_get_bool) return -1;
    void *exe = GetModuleHandleA(NULL);
    if (!exe) return -1;
#define LOAD(name, type, export_name) do { \
    name = (type)GetProcAddress(exe, "rm_native_" #export_name); \
    if (!name) { failure = "Missing Relink export rm_native_" #export_name; return -1; } \
} while (0)
    LOAD(native_register, RmNativeRegisterMonstersV2, register_monsters_v2);
    LOAD(native_world, RmNativeMonsterWorldV1, monster_world_v1);
    LOAD(native_action, RmNativeMonsterActionV1, monster_action_v1);
    LOAD(native_state, RmNativeMonsterActionStateV1, monster_action_state_v1);
    LOAD(native_pose, RmNativeMonsterPoseV1, monster_pose_v1);
    LOAD(native_trace, RmNativeMonsterTraceV1, monster_trace_v1);
    LOAD(native_pcm, RmNativePcmV1, pcm_v1);
    LOAD(native_atlas, RmSceneAtlasFnV1, scene_atlas_v1);
    LOAD(native_scene, RmSceneSubmitFnV1, scene_submit_v1);
#ifdef FZ_HYPNOC
    LOAD(native_combat, RmNativeMonsterCombatV1, monster_combat_v1);
#endif
#undef LOAD
    fz = api;
    failure = "Could not load the hunt assets, subscribe to frames or register the monsters";
    if (init() != 0) {
        if (frame_handle > 0) api->event_remove(api, frame_handle);
        frame_handle = 0;
        return -1;
    }
    failure = NULL;
    api->log(api, 1, "FZ controller ready (Windows x64, native ABI 17)");
    return 0;
}
