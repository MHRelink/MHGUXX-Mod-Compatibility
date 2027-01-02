#pragma once

// The original controllers can still be exercised in isolation. When linked
// together only main.c exports the callbacks and owns the exchange buffer.
enum { FZ_SHATTER,FZ_RIME,FZ_SPLASH,FZ_EDGE,FZ_SLEEP,FZ_BREATH };
enum { FZ_ORIGINAL, FZ_LOCKED, FZ_HOLD };
typedef struct {
    unsigned slot;    // hunter index + 1, zero for automatic selection
    float retry;
} FzLock;
#ifdef FZ_UNIFIED
extern RmMonsterWorldV1 world;
int fz_read_world(void);
int fz_target(FzLock *, const RmMonsterViewV2 *);
float fz_live_turn(const RmMonsterFrameV1 *, float speed, float from, float to);
void fz_windup(const RmMonsterViewV2 *, RmMonsterControlV2 *);
#define FZ_INIT(family, buffer) int family##_init(int16_t *buffer)
#define FZ_THINK(family) uint32_t family##_think
#define FZ_FRAME(name)

enum {
    FZ_SILVER_PAGE = 1, FZ_FROST_PAGE = 2,
    FZ_MAX_SAMPLES = 4 * 1024 * 1024,
    FZ_SIDE = 1024, FZ_MIST_X = 512, FZ_MIST_Y = 768
};
int hypnoc_init(int16_t *);
int silver_init(int16_t *);
int frost_init(int16_t *);
uint32_t hypnoc_think(RmMonsterExchangeV2 *);
uint32_t silver_think(RmMonsterExchangeV2 *);
uint32_t frost_think(RmMonsterExchangeV2 *);
void draw(int);
void draw_silver(int);
void draw_frost(int);
void hypnoc_write_mist(uint32_t *pixels);
int fz_atlas_ready(void);
int fz_fx_enabled(void);
void fz_fx_camera(const RmMonsterPoseV1 *);
void fz_fx_play(unsigned id,const float p[3],float yaw,float scale);
#else
// Keep the legacy, separate controller builds on their original targeting.
static RmMonsterWorldV1 world;
static inline int fz_read_world(void) {
    world = (RmMonsterWorldV1){.size=sizeof world,.version=1};
    return !rm_monster_world_v1(&world) && world.size==sizeof world && world.version==1;
}
#define fz_target(lock,view) FZ_ORIGINAL
#define fz_live_turn(frame,speed,from,to) 0.f
#define fz_windup(view,control) ((void)0)
#define fz_fx_enabled() 0
#define fz_fx_camera(p) ((void)0)
#define fz_fx_play(id,p,yaw,scale) ((void)0)
#define FZ_INIT(family, buffer) RM_EXPORT("rmod_init") int init(void)
#define FZ_THINK(family) RM_EXPORT("rmod_monster_think_v2") uint32_t think
#define FZ_FRAME(name) RM_EXPORT(name)
enum { FZ_SILVER_PAGE = 0, FZ_FROST_PAGE = 0 };
#endif
