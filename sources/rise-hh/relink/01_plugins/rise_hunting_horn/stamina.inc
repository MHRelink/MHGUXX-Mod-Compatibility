/* Natural regeneration only. GU clears both recovery bits when it
   selects another action (+2AB9E8). Never retire another action's lock
   or a bit which was already set before our request. */
static struct RecoveryHold {
    Word actor,record;
    struct MotionStamp motion;
} recovery_hold;
static void release_recovery(Word live){
    struct RecoveryHold prev=recovery_hold;
    recovery_hold.actor=0;
    if(!live||prev.actor!=live||U(live,0)!=base+VT||
       (U(live,0x13c4)!=prev.record&&!(lost_equipment(live)&&prev.record==verified.equipment&&same_motion(live,prev.motion)))||
       U(live,0x13c8)||H(live,0x2506)!=prev.motion.group||H(live,0x250a)!=prev.motion.action||
       !(B(live,0x2749)&2))return;
    call(0x2a25f0,live,1,0,0);
    TRACE("[hh] natural allow g=%u/%u flags=%x",prev.motion.group,prev.motion.action,B(live,0x2749));
}
static void prevent_recovery(Word a,bool hold){
    if(!a||a!=owner)return;
    Word eq=U(a,0x13c4);
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    if(recovery_hold.actor&&(recovery_hold.actor!=a||recovery_hold.record!=eq||
       recovery_hold.motion.group!=g||recovery_hold.motion.action!=n||!(B(a,0x2749)&2)))
        recovery_hold.actor=0;
    if(!hold||action_locked(a)||!H(a,0x13d6)||
       U(a,0)!=base+VT||U(a,0x13c8)||!eq||B(eq,0x4d4)!=12||B(eq,0x4d9)){
        release_recovery(a);
        return;
    }
    if(B(a,0x2749)&2){
        if(recovery_hold.actor==a)recovery_hold.motion=motion_stamp(a);
        return;
    }
    call(0x2a25a8,a,1,0,0);
    if(B(a,0x2749)&2){
        recovery_hold=(struct RecoveryHold){a,eq,motion_stamp(a)};
        TRACE("[hh] natural block g=%u/%u flags=%x",g,n,B(a,0x2749));
    }
}
