/* Offline setup only. The source pose, ground and skill settings are
 * controlled. Tests submit input to case 26, never a target move. */
static unsigned seed_input(Word a,Word args,Word f){
    unsigned src=args&8191;
    const struct Move *m=move(src);
    if(!m->id)return 0;
    reset_hunt();
    base=0;owner=a;selected=0;page=(args>>13)&1;
    prefs.flags[0]=prefs.blue[0]=(args>>16)&127;
    prefs.split[0]=(args>>23)&1;
    apply_page(page);
    score.trio=(args>>14)&1;
    score.gauge=(args&(1<<15))?100:0;
    for(unsigned j=(args>>24)&3;j<3;j++){bug_left[j]=400.f;bug_max[j]=500.f;}
    bool stationary=src==231||src==232||src==247;
    bind_action(a,stationary?0:src,stationary?0:slots[m->clip]);
    group=H(a,0x2506)=stationary?(src==231?1:2):16;
    action=H(a,0x250a)=0;
    H(a,0x4b4)=0x500+(stationary?slots[clip_for[src==247?5:src==232?4:1]]:active);
    B(a,0x2749)=!travelling(src);
    draw_attack=(args>>29)&1;
    H(a,0x1410)=(args&(1<<26))?127:0;
    H(a,0x140c)=(args>>27&3)*16384;
    U(a,0x2540)=1;
    face(a,0);
    F(a,0x1c)=1;
    F(a,0x50c)=m->rate;
    F(a,0x500)=(float)f>m->rate?(float)f-m->rate:0.f;
    turn_origin=0;
    /* The entry test does not fabricate earlier hits, notes or songs.
       Incoming actions start their own timers in enter(). */
    next_hit=next_event=4;applied=true;
    bool flying=drawn_fall(src)||src==4031||src==4032||
        (travelling(src)&&!field_landing(src)&&!sheathed_roll(src)&&!sheathed_step(src)&&!swap_id(src)&&
         !slope_ground(src)&&src!=2402);
    if(slope_ground(src)){
        slope.actor=a;slope.speed=slopeStartSpeed;slope.advance=6.f;
        F(a,0x1080)=F(a,0x1088)=0.f;F(a,0x1084)=1.f;
        U(a,0x2514)&=~0x400u;B(a,0x1062)=B(a,0x2ed4)=0;U(a,0x1068)=0;
    }
    B(a,0x2505)=flying?2:0;
    F(a,0x44)=flying?1200.f:0.f;
    F(a,0x10f0)=0.f;
    F(a,0x1024)=-.91f;
    air.live=flying;
    air.used=air.original=-.91f;
    air.speed=air.drag=air.fall_age=0;
    air.age=f;air.guard=0;
    field.holding=src==653||src==654;
    field.age=src==654?120.f:(float)f;
    field.airborne=flying;
    return (stationary?free_ground(a):bound(a))?src:0;
}
