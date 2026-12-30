/* Guard the passive ledge overlay by the real group, phase, clip and
 * originating action. GU supplies the flight, floor test and area exit.
 * Attacks during the jump are still dispatched by ledge(). */
static bool drop_pose(Word a,unsigned src){
    const struct Move *m=moves+src;
    if(!m->mid||!clip_for[m->mid])return false;
    unsigned cell=bind_slot(slot[clip_for[m->mid]-1]);
    if(!cell)return false;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+cell,0x81,4.f,0.f,m->speed);
    if(H(a,0x4b4)!=0x500+cell)return false;
    drop.src=src;drop.cell=cell;
    TRACE("[db] ledge pose 4/%u src=%u mid=%u armed=%u evade=%u",drop.kind,src,m->mid,drop.armed,drop.evade);
    return true;
}
static unsigned drop_landing(Word a){
    bool run=H(a,0x1410)>=50;
    if(!drop.armed){
        unsigned small=drop.kind?60:62,large=drop.kind?120:100;
        if(drop.age<small)return run?1900:1898;
        if(drop.age>=large)return run?1927:1929;
        return run?1903:1902;
    }
    bool big=drop.age>=60.f;
    if(drop.ki)return big?(run?4159:4160):(run?4152:4156);
    if(drop.evade)return big?(run?572:574):(run?567:569);
    return big?(run?544:538):(run?549:547);
}
static void drop_update(Word a,float dt){
    if(active){drop.src=0;return;}
    if(blocked()||!dt||B(a,0x31e0)){
        /* A paused tick does not advance a jump or detach its blades. */
        if(!falling_pose(a))drop.src=0;
        return;
    }
    unsigned g=H(a,0x2506),n=H(a,0x250a),mot=H(a,0x4b4);
    unsigned old=H(a,0x2508);
    if(drop.src){
        if(drop.area!=B(a,0x1054)||drop.armed!=drawn(a)||drop.ki!=demon(a)){
            drop.src=0;return;
        }
        drop.age+=dt;
        if(falling_pose(a)){
            const struct Move *m=moves+drop.src;
            if((drop.src==163||drop.src==473||drop.src==537||drop.src==561||drop.src==4153)&&
               F(a,0x500)+dt*m->speed>=length[clip_for[m->mid]-1]-1)
                if(!drop_pose(a,m->exit))drop.src=0;
            return;
        }
#ifdef DB_TRACE
        unsigned source=drop.src;
#endif
        drop.src=0;
        if(old!=4||H(a,0x250c)!=drop.kind||B(a,0x2505)||B(a,5)!=1||F(a,0x500)>2.f)return;
        bool normal=g==4&&n==3&&mot==(drop.armed?0x534:62);
        /* A short sprint drop (4/0) onto a slope also uses 2/23,16.
           Check the real landing clip after verifying the takeoff above. */
        bool running=!drop.armed&&g==2&&
                     ((!drop.kind&&n==21&&mot==80)||(n==23&&mot==16));
        if(!normal&&!running)return;
        unsigned id=drop_landing(a);
        TRACE("[db] ledge landed src=%u age=%u carrier=%u/%u node=%u",source,(unsigned)drop.age,g,n,id);
        reset_field();
        transition(a,id,0,6,false);
        if(!bound(a)||node!=id)return;
        if(!drop.armed)field_step(a,0.f,0.f);
        else if(!read_command(a,id,0.f))continue_run(a,0.f);
        return;
    }
    /* Repeated sprints off the same ledge use either bare clip 14
       or 15. Only accept 14 for the observed sprint carrier. */
    if(g!=4||n>1||B(a,5)!=1||B(a,0x2505)!=2||
       (old!=1&&old!=2&&old!=16))return;
    if(drawn(a)?mot!=0x533:(mot!=15&&(mot!=14||n||old!=2)))return;
    float first=F(a,0x500);
    if(n?(first<54.f||first>62.f):first>2.f)return;
    drop.area=B(a,0x1054);drop.age=0.f;drop.kind=n;
    drop.armed=drawn(a);drop.ki=demon(a);drop.evade=old==16&&drop.evade;
    TRACE("[db] ledge entry 4/%u mot=%u prev=%u/%u f100=%u",n,mot,old,H(a,0x250c),(unsigned)(first*100));
    drop_pose(a,!drop.armed?(n?163:473):drop.ki?4153:drop.evade?561:537);
}
