#pragma once
struct SilkContact {float point[3],left;};
struct SilkFrame {
    uint32_t actor,camera,area,motion,count,burst;
    float root[3],age,center[3],gather;
    float from[7][3];
    uint32_t kind[7];
    float pop[3],remaining,hand[3],tow[3];
    uint32_t stock,healing;
    struct SilkContact contact[7]; /* 0 for dive, 1..6 for confirmed throws */
    uint32_t tier;
};
_Static_assert(sizeof(struct SilkFrame)==332,"W13 silk packet");
