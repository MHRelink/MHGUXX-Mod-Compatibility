#ifndef RISE_COMMON_LATE_GRIP_H
#define RISE_COMMON_LATE_GRIP_H
/* GU 1.4.0, guest-side helper. A successful contact can switch moves after
 * the engine has already placed the weapon. The caller checks the active
 * owner, move, frame and grip track. Its local pass must not call GU's
 * placement routine or advance any animation clocks a second time.
 * Word, U, B and F use the same guest definitions as the weapon code. */
static inline Word rise_wrist_matrix(Word actor, Word model, unsigned joint) {
    if (!actor || !model || (joint != 8 && joint != 12) ||
        U(actor, 0x23a0) != model || U(model, 0x30) != actor) return 0;
    Word palette = U(actor, 0x494), remap = U(actor, 0x498);
    if (!palette || !remap) return 0;
    unsigned index = B(remap, joint);
    if (index == 255 || index >= U(actor, 0x490)) return 0;
    return palette + 160 * index + 16;
}

static inline bool rise_late_grip(Word actor, unsigned joint,
                                  void (*set_local)(Word model, Word actor)) {
    if (!actor || !set_local) return false;
    Word model = U(actor, 0x23a0);
    if (!rise_wrist_matrix(actor, model, joint)) return false;
    set_local(model, actor);
    Word arm = rise_wrist_matrix(actor, model, joint);
    if (!arm || U(model, 0x13cc) != joint) return false;
    float x = F(model, 0x50), y = F(model, 0x54);
    float z = F(model, 0x58), w = F(model, 0x5c);
    const float basis[3][3] = {
        {1-2*(y*y+z*z), 2*(x*y+w*z), 2*(x*z-w*y)},
        {2*(x*y-w*z), 1-2*(x*x+z*z), 2*(y*z+w*x)},
        {2*(x*z+w*y), 2*(y*z-w*x), 1-2*(x*x+y*y)}
    };
    /* Row-vector convention. Scale the three local axes independently.
     * Preserve each fourth component and all unrelated equipment fields. */
    for (unsigned j = 0; j < 3; ++j) {
        float u = F(arm, 4*j), v = F(arm, 16+4*j), t = F(arm, 32+4*j);
        for (unsigned i = 0; i < 3; ++i)
            F(model, 0xb0+16*i+4*j) = F(model, 0x60+4*i) *
                (basis[i][0]*u + basis[i][1]*v + basis[i][2]*t);
        F(model, 0xe0+4*j) = F(arm, 48+4*j) + F(model, 0x40)*u
                             + F(model, 0x44)*v + F(model, 0x48)*t;
    }
    return true;
}
#endif
