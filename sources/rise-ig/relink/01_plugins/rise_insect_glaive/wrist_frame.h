#pragma once
/* No game pointers other than the validated local camera are read by
   the host. Both halves use the same packed collection of 32-bit words. */
struct IgWristFrame {
    uint32_t enabled,actor,camera,area,sequence,manual,ready;
    float dt,frame,hand[3],inbound[3];
};
_Static_assert(sizeof(struct IgWristFrame)==60,"W13 frame layout");
