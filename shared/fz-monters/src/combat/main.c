#include "mod_native.h"
#include "mod_native_monster.h"
#include "rmod_wasm.h"
#include "controller.h"
#include "registration.h"
#include "fx.h"
#include "target.h"

static RmMonsterExchangeV2 exchange;
enum { HALF_PIXELS = FZ_SIDE * FZ_SIDE, HALF_BYTES = 4 * HALF_PIXELS };
// PCM_STORE copies the samples at init. Reuse that storage for the single
// immutable atlas. The extra word detects truncated reads of oversized files.
static union {
    int16_t samples[FZ_MAX_SAMPLES + 1];
    uint32_t pixels[2 * HALF_PIXELS + 1];
} storage;
_Static_assert(2 * FZ_SIDE <= RM_SCENE_MAX_SIDE_V1, "Relink atlas dimensions");
_Static_assert(sizeof content - 1 <= 1u << 20, "Relink registration limit");

RM_EXPORT("rmod_init") int init(void) {
    if (hypnoc_init(storage.samples) || silver_init(storage.samples) || frost_init(storage.samples))
        return 1;
    if (rm_asset_read(RM_STR("silver.rgba"), storage.pixels, HALF_BYTES + 1) != HALF_BYTES ||
        rm_asset_read(RM_STR("frost.rgba"), storage.pixels + HALF_PIXELS, HALF_BYTES + 1) != HALF_BYTES)
        return 1;
    hypnoc_write_mist(storage.pixels);
    if (rm_event_add(RM_STR("host.frame"), 0, RM_STR("draw_combat")) < 1) return 2;
    return rm_register_monsters_v2(RM_STR(content), &exchange);
}

static int uploaded, attempted;
int fz_atlas_ready(void) {
    if (!uploaded && !attempted) {
        // Scene services can be unavailable until the first active frame.
        // Retry next frame without changing UV mode midway through this one.
        attempted = 1;
        uploaded = !rm_scene_atlas_v1(FZ_SIDE, 2 * FZ_SIDE, storage.pixels, 2 * HALF_BYTES);
    }
    return uploaded;
}

RM_EXPORT("rmod_monster_think_v2") uint32_t think(RmMonsterExchangeV2 *x) {
    if (x != &exchange || x->view.size != sizeof x->view || x->view.version != 2)
        return RM_MONSTER_DEFAULT;

    world_state = 0;
    switch (x->view.base.species) {
        case 174: case 430: case 686: fx_begin(&x->view.base); return hypnoc_think(x);
        case 330: case 586: fx_begin(&x->view.base); return silver_think(x);
        case 150: fx_begin(&x->view.base); return frost_think(x);
        default: return RM_MONSTER_DEFAULT;
    }
}

RM_EXPORT("draw_combat") void draw_combat(int kind) {
    if (kind != 1) return;
    draw(kind);
    draw_silver(kind);
    draw_frost(kind);
    fx_publish();
    attempted = 0;
}
