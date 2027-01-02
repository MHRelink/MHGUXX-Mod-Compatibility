// Relink V2 processes a single monster callback synchronously. Share its
// immutable world snapshot with the combat, effects and trace consumers.
RmMonsterWorldV1 world;
static int world_state;

int fz_read_world(void) {
    if (!world_state) {
        world = (RmMonsterWorldV1){.size=sizeof world,.version=1};
        world_state = !rm_monster_world_v1(&world) &&
                      world.size==sizeof world && world.version==1 ? 1 : -1;
    }
    return world_state > 0;
}

// Relink retains TARGET_LOCK until the slot leaves. Never replace a live
// lock just because a second hunter crossed the monster's path. A zero
// local slot means GU's automatic selection, 1..4 represent hunters 0..3.
static int set_hunter(FzLock *lock, unsigned slot) {
    if (lock->slot == slot) return 1;
    RmMonsterActionV1 a = {.size=sizeof a,.version=1,.kind=RM_ACTION_TARGET,
        .data.target={.mode=slot ? RM_TARGET_LOCK : RM_TARGET_AUTO,.hunter=slot ? slot-1 : 0}};
    if (rm_monster_action_v1(&a)) {
        lock->retry = 12;
        return 0;
    }
    lock->slot = slot;
    if (slot) {
        char msg[] = "FZ: locked hunter 0";
        msg[sizeof msg-2] += (char)(slot-1);
        rm_log(0, RM_STR(msg));
    }
    return 1;
}

int fz_target(FzLock *lock, const RmMonsterViewV2 *v) {
    const RmMonsterFrameV1 *f = &v->base;
    unsigned flags = f->flags;
    const unsigned reset = RM_MONSTER_SUSPEND|RM_MONSTER_AREA_CHANGED|RM_MONSTER_RETIRED|
                           RM_MONSTER_SLAIN|RM_MONSTER_CAPTURED;
    // GU discards the same actor's action packet at these boundaries.
    if (flags & (reset|RM_MONSTER_SPAWN)) *lock = (FzLock){0};
    if (!f->hp || !f->instance || flags & (reset|RM_MONSTER_REPLICA|RM_MONSTER_REACTION|
        RM_MONSTER_RIDING|RM_MONSTER_SEEK) || !(f->delta>0 && f->delta<=8)) return FZ_HOLD;
    if (lock->retry>0 && (lock->retry -= f->delta)>0)
        return lock->slot ? FZ_HOLD : FZ_ORIGINAL;
    if (v->trap_left>0 || v->signals & (RM_MONSTER_BLIND|RM_MONSTER_ASLEEP|
        RM_MONSTER_PARALYZED|RM_MONSTER_STUNNED|RM_MONSTER_SHOCK_TRAP)) {
        set_hunter(lock, 0);
        return FZ_HOLD;
    }
    // A dormant monster can see a new hunter on entry or when GU raises
    // TARGET. Do not poll an empty room while waiting for either event.
    if (!lock->slot && !(flags & (RM_MONSTER_TARGET|RM_MONSTER_SPAWN|RM_MONSTER_ENTRY)))
        return FZ_HOLD;
    if (!fz_read_world() || world.instance!=f->instance || (world.hunters & ~15u)) {
        lock->retry = 12;
        return lock->slot ? FZ_HOLD : FZ_ORIGINAL;
    }

    unsigned primary = world.target_kind==1 && world.target<4 ? world.target+1 : 0;
    unsigned chosen = 0;
    float best = 0;
    for (unsigned i=0; i<4; ++i) {
        if (!(world.hunters & (1u<<i))) continue;
        if (primary==i+1 && (v->signals & RM_HUNTER_ACTIVE) && !v->hunter_hp) continue;
        const float *p = world.hunter[i];
        float dx=p[0]-f->position[0], dz=p[2]-f->position[2];
        float d2=dx*dx+dz*dz;
        if (!__builtin_isfinite(d2) || !__builtin_isfinite(p[1])) continue;
        if (lock->slot==i+1) { chosen=i+1; break; }
        if (!chosen || d2<best) { chosen=i+1; best=d2; }
    }
    if (!set_hunter(lock, chosen) || !chosen) return FZ_HOLD;
    // A new command changes the host's bearing on the *next* tick.
    if (primary!=chosen || !(flags & RM_MONSTER_TARGET) || !(f->distance>0) ||
        !(f->bearing>=-180 && f->bearing<=180)) return FZ_HOLD;
    return FZ_LOCKED;
}

// Use the live residual angle over the remaining authored turn, then
// make only small corrections in the settling frames before the attack.
float fz_live_turn(const RmMonsterFrameV1 *f, float speed, float from, float to) {
    if (f->sample <= from) return 0;
    float dt = f->delta * speed;
    float left = to > f->sample ? to - f->sample : 0;
    float step = f->bearing * dt / (left + dt);
    float cap = (left > 0 ? 180.f/(to-from)+1.f : 1.4f) * dt;
    return step < -cap ? -cap : step > cap ? cap : step;
}

// Only the forward attacks below can steer during anticipation. Preserve
// side swipes, spins, movement tracks, release yaw and all live projectiles.
void fz_windup(const RmMonsterViewV2 *v, RmMonsterControlV2 *o) {
    const RmMonsterFrameV1 *f=&v->base;
    if (o->flags & RM_CONTROL_TURN || f->open_channels || f->markers ||
        (f->flags & RM_MONSTER_END) || (v->signals & RM_MONSTER_IN_FLIGHT) ||
        f->distance < 120 || __builtin_fabsf(f->bearing)>70) return;
    unsigned until;
    switch (f->species) {
    case 150:
        switch (f->move) {
        case 21: case 41: until=8; break;
        case 46: until=44; break;
        case 47: until=70; break;
        case 130: until=96; break;
        case 140: case 160: until=40; break;
        default: return;
        }
        break;
    case 330: case 586:
        switch (f->move) {
        case 21: until=18; break;
        case 135: case 136: case 162: until=68; break;
        case 138: case 141: case 163: case 164: case 168: until=100; break;
        default: return;
        }
        break;
    default: // Hypnocatrice's existing pursuit and leap tracks take priority.
        switch (f->move) {
        case 17: until=8; break;
        case 36: until=34; break;
        case 40: case 52: until=18; break;
        case 105: until=72; break;
        default: return;
        }
    }
    if (!(f->sample>=0 && f->sample<until)) return;
    float cap = 1.4f * f->delta;
    o->turn_degrees = f->bearing < -cap ? -cap : f->bearing > cap ? cap : f->bearing;
    o->flags |= RM_CONTROL_TURN;
}
