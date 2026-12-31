#ifndef RISE_COMMON_DRAW_WORK_H
#define RISE_COMMON_DRAW_WORK_H

/* MHGU 1.4.0. The owner of the current attack decides draw eligibility.
 * Native hit setup takes the 0x08 draw-attack flag independently of the
 * 0x01 weapon state. Use the game's bit setter so other state survives.
 * Do not propagate a lingering carrier flag to a separate hit or shell. */
static inline void rise_build_weapon_work(Word actor, unsigned channel,
                                           unsigned row, bool eligible) {
    bool prior = (B(actor, 0x2749) & 8) != 0;
    if (prior != eligible) call(0x2a264c, actor, eligible, 0, 0);
    call(0x2b7240, actor, channel, row, 0);
    if (prior != eligible && ((B(actor, 0x2749) & 8) != 0) == eligible)
        call(0x2a264c, actor, prior, 0, 0);
}

#endif
