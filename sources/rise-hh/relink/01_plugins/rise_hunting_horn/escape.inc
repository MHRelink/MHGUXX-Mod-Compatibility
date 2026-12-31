/* Private 16/0 motions never enter GU's stock roll initializer. Apply
 * one fixed debit, keep the armor-sensitive part of GU's roll time,
 * and let GU own status changes once the source event is reached. */
static bool escape_pending;
static void sync_recovery(Word a){
    if(!a||a!=owner)return;
    bool hold=active?(bound(a)&&group==16&&!action&&no_stamina_gain[lookup[node]]):
                     (sprint_locks(H(a,0x250a),pace_current(a))||wall_charging(a));
    if(hold||recovery_hold.actor)prevent_recovery(a,hold);
}
static void escape_status(Word a,const struct Move *m,float f){
    if(!escape_pending||f<m->wash||m->id!=node||!bound(a))return;
    escape_pending=false;
    call(0x2a645c,a,m->escape-1,0,0);
    TRACE("[hh] escape node=%u frame=%u mode=%u",node,(unsigned)f,m->escape-1);
}
static void start_cost(Word a,const struct Move *m,float frame,bool free_step){
    float prior=F(a,0x2b40),inv=m->inv;
    if(m->cost&&!free_step&&delta(a)){
        typedef void (__attribute__((pcs("aapcs-vfp"))) *Debit)(Word,Word,float);
        ((Debit)(uintptr_t)(base+0x2a5ebc))(a,0,-.2f*m->cost);
    }
    if(m->escape){
        typedef float (__attribute__((pcs("aapcs-vfp"))) *Setting)(Word,Word);
        float baseline=((Setting)(uintptr_t)(base+0x282828))(a,0x1e);
        call(0x2a6844,a,0,0,0);
        float native=F(a,0x2b40);
        if(baseline>0&&native>0)inv+=native-baseline;
        TRACE("[hh] roll node=%u GU100=%d base100=%d inv100=%d stamina=%u",node,
              (int)(native*100),(int)(baseline*100),(int)(inv*100),(unsigned)F(a,0x13e0));
    }
    if(m->escape||inv>0)F(a,0x2b40)=prior>inv?prior:inv;
    escape_pending=m->escape!=0;
    escape_status(a,m,frame);
    sync_recovery(a);
}
static Word wet_roll(Word a,Word wet,Word c,Word d){
    if(a&&a==owner&&wet==1&&!action_locked(a)&&
       bound(a)&&group==16&&!action&&(drawn(a)||node==5)&&!B(a,0x2505)&&
       B(a,0x1054)!=0xff&&move(node)->escape==1&&(U(a,0x1068)&0x800006u))return 1;
    /* W12 has its own 16/0x80..0xb2 branch for GU's Horn arts. */
    return call(0x11cb08c,a,wet,c,d);
}
