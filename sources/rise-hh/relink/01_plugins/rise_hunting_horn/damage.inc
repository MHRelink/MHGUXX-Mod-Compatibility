/* W12 native damage reads cut/blunt weights at actor +2b70. Scope the
 * handle stab and bead cutters to that single work in both calculations.
 * No edits to GU's equipment, monster flesh, status or element tables. */
typedef Word (*Melee)(Word,Word,Word,Word,Word,Word,Word,Word);
typedef Word (*Affinity)(Word,Word,Word,Word,Word,Word);
static Melee native_melee;
static Affinity native_affinity;
static const struct Strike *local_strike(Word a,Word h){
    if(!owner||owner!=a||!h||action_locked(a))return 0;
    const struct Contact *c;
    const struct Strike *table;
    if(h==a+0x3020&&swinging&&bound(a)){c=&impact;table=weapon_hits;}
    else{
        unsigned i=(h-(Word)(uintptr_t)waves)/sizeof *waves;
        if(i>=WAVES||!(live_waves&(1u<<i))||h!=(Word)(uintptr_t)waves[i].work)return 0;
        c=&waves[i].contact;table=wave_hits;
    }
    if(c->id!=H(h,0x34)||!current_work(a,h))return 0;
    return table+c->index;
}
static bool cutting(const struct Strike *s){return s&&s->sharp==2;}
/* The native setter applies the current status multiplier. Keep its actual
   halfword for this call only. Retiring the hit need not retire the hunter,
   and neither the next module's weights nor the upper two bytes are ours. */
struct CutWeights {
    Word equipment,pool,hts;
    uint16_t saved,applied;
    uint8_t area;
};
static struct CutWeights apply_cut(Word a){
    struct CutWeights w={U(a,0x13c4),bank,U(a,0x319c),H(a,0x2b70),0,B(a,0x1054)};
    call(0x29b12c,a,100,0,0);
    w.applied=H(a,0x2b70);
    return w;
}
static void restore_cut(Word a,struct CutWeights w){
    if(a!=owner||bank!=w.pool||!w.equipment||w.saved==w.applied||
       (w.applied!=100&&w.applied!=110)||U(a,0x13c4)!=w.equipment||
       U(a,0x319c)!=w.hts||B(a,0x1054)!=w.area||action_locked(a))return;
    if(H(a,0x2b70)==w.applied)H(a,0x2b70)=w.saved;
}
static Word melee(Word mgr,Word h,Word target,Word part,Word point,Word a,Word zone,Word element){
    const struct Strike *s=local_strike(a,h);
#ifdef HH_TRACE
    if(s)inspect_jump(a,h,target,part);
#endif
    bool cut=cutting(s);
    struct CutWeights weights;
    if(cut)weights=apply_cut(a);
    Word result=native_melee(mgr,h,target,part,point,a,zone,element);
    if(cut)restore_cut(a,weights);
    if(s&&s->sharp==4&&zone&&target&&part&&s==local_strike(a,h)){
        /* IgnoreMeat retains GU's current raw sharpness multiplier. The
         * original helper already computed and wrote element separately. */
        unsigned color=U(a,0x13f0);
        Word raw=U(base,0x183a9f4);
        if(color<7&&raw==base+0x1624b4c){
            TRACE("[hh] sonic req=%u before1000=%u raw1000=%u color=%u",H(h,0x34),
                  (unsigned)(F(zone,0)*1000.f),(unsigned)(F(raw,4*color)*1000.f),color);
            F(zone,0)=F(raw,4*color);
        }
    }
    return result;
}
static Word affinity(Word mgr,Word h,Word target,Word part,Word a,Word factor){
    const struct Strike *s=local_strike(a,h);
    if(!cutting(s))return native_affinity(mgr,h,target,part,a,factor);
    struct CutWeights weights=apply_cut(a);
    Word result=native_affinity(mgr,h,target,part,a,factor);
    restore_cut(a,weights);
    return result;
}
