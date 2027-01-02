#pragma once
/* W12 private ARM-to-host snapshot. Never changes the field anchor. */
struct BugFrame {
    uint32_t enabled,actor,camera,area,kind,sequence;
    float age,position[3],sn,cs,release;
};
_Static_assert(sizeof(struct BugFrame)==52,"wire frame ABI");
