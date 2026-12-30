/* Fixed-width packet without addresses. The separate actor identity is
 * validated and used only for this frame. Units are cm and 60 Hz. */
#ifndef RISE_DBFX_H
#define RISE_DBFX_H
enum ThreadKind { THREAD_NONE, THREAD_CAST, THREAD_HANG, THREAD_FALL, THREAD_TOWER,
                  THREAD_VAULT, THREAD_KUNAI, THREAD_HONE, THREAD_SPIRAL, THREAD_FLASH };
enum DbEffect {
    FX_NONE, FX_ON, FX_OFF, FX_AURA, FX_FERAL, FX_ELECTRIC,
    FX_SHARP, FX_LEFT, FX_RIGHT, FX_BUFF,
    FX_START, FX_DASH, FX_HIT, FX_DRILL, FX_FINISH, FX_LAND,
    FX_KICK, FX_RISE, FX_STEP, FX_SKID, FX_TOUCH,
    FX_WIRE, FX_KNOT, FX_TRAIL, FX_COIL, FX_SEND, FX_BLAST, FX_GLINT,
    FX_RETURN, FX_CUT, FX_STRIKE,
    FX_PIN, FX_PIERCE, FX_DETONATE, FX_POLISH, FX_ANCHOR, FX_FORK,
    FX_AIKI, FX_COUNT
};
enum { FX_MAX_KEYS=16, FX_LINES=4, FX_POINTS=25 };
struct DbFxEvent {
    uint32_t kind,span,line;
    float lag,origin[3],angle,scale[3];
};
struct DbFxLine {
    uint32_t kind,variant,hand;
    float age,flight,echo,xyz[FX_POINTS][3];
};
struct DbFxPacket {
    uint32_t epoch,serial,mid,mode,hands,events,lines;
    float clock,frame,facing,turn,pitch,cam[15],root[3],cog[3],arm[2][3];
    struct DbFxEvent event[FX_MAX_KEYS];
    struct DbFxLine line[FX_LINES];
    /* Remaining 00_9150 lead-in frames per wirebug. Zero means absent. */
    float inbound[3];
};
#endif
