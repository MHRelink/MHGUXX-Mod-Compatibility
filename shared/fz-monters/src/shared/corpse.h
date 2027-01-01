#pragma once

// Bit 14 is reserved on the contact volumes by frontier_loot.dragon_body.
// GU still owns the carve point, tail state (bit 0) and death animation.
static inline void corpse_collision(const RmMonsterFrameV1 *f, RmMonsterControlV2 *out) {
    const unsigned gate = 1u << 14;
    if (f->flags & (RM_MONSTER_RETIRED | RM_MONSTER_SUSPEND)) return;
    if (f->flags & RM_MONSTER_SLAIN) {
        out->gate_mask |= gate;
        out->gate_set |= gate;
    } else if (f->broken_parts & gate) {
        out->gate_mask |= gate;
        out->gate_set &= ~gate;
    }
}
