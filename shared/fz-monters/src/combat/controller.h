#pragma once

// The original controllers can still be exercised in isolation. When linked
// together only main.c exports the callbacks and owns the exchange buffer.
#ifdef FZ_UNIFIED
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
#else
#define FZ_INIT(family, buffer) RM_EXPORT("rmod_init") int init(void)
#define FZ_THINK(family) RM_EXPORT("rmod_monster_think_v2") uint32_t think
#define FZ_FRAME(name) RM_EXPORT(name)
enum { FZ_SILVER_PAGE = 0, FZ_FROST_PAGE = 0 };
#endif
