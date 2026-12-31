/* The W13 tree selects a pose. The GU mark shell handles terrain,
   monster identification, position on the part, lifespan, effects
   and interaction with the live Kinsect. Do not create a staff hit. */
static unsigned mark_pitch;
static bool mark_ready(Word a){
    Word manager=U(base,0x1892550);
    return local_kinsect(a)&&manager&&U(manager,4*(7+59))&&
           (U(a,0xc)&7u)>=1&&(U(a,0xc)&7u)<=2;
}
static unsigned mark_motion(Word a,unsigned id){
    if(id==4166){
        Word pitch=0,heading=H(a,0xfec);
        Word manager=U(base,0x184d750);
        if(manager&&U(manager,0x54))call(0x2a02c4,a,(Word)&pitch,(Word)&heading,0);
        int p=(int16_t)pitch;
        if(p>10923)p=10923;
        if(p< -10923)p=-10923;
        mark_pitch=(uint16_t)p;
        face(a,heading);
    }
    int pitch=(int16_t)mark_pitch;
    unsigned i=((unsigned)(pitch<0?-pitch:pitch)+1820)/3641;
    static const unsigned pose[][2][4]={
        {{129,900,901,131},{129,902,903,133}},
        {{126,904,905,127},{126,906,907,128}}
    };
    return pose[id==4165][pitch>0][i>3?3:i];
}
static void shoot_mark(Word a){
    if(!mark_ready(a)||!same_kin_link(a,&windup)||!bound(a)||node!=4165||blocked())return;
    Word manager=U(base,0x1892550);
    /* Same owned descriptor and allocator as guest +11d0440. Ownership
       passes once to the native shell manager, including failure paths. */
    Word desc=call(0x49ae60,16,16,0,0);
    if(!desc)return;
    U(desc,0)=base+0x1748954;U(desc,4)=59;U(desc,8)=0;U(desc,12)=a;
    Word tilt=U(a,0x14b8),prev=U(a,0x14bc);
    call(0x2a1970,a,mark_pitch,a+0x14b8,0);
    Word shell=call(0x48c4f0,manager,desc,0,0);
    U(a,0x14b8)=tilt;U(a,0x14bc)=prev;
    if(shell&&U(shell,0)==base+0x176255c){
        call(0x11d2768,a,5,0,0);
        call(0x11d2768,a,6,1,0);
        TRACE("[ig] mark shell=%x pitch=%d pose=%u dir=%u pos=%d,%d,%d vel100=%d,%d,%d",
              shell,(int16_t)mark_pitch,motion[clip],H(a,0xfec),(int)F(shell,0x40),(int)F(shell,0x44),
              (int)F(shell,0x48),(int)(100*F(shell,0x1010)),(int)(100*F(shell,0x1014)),(int)(100*F(shell,0x1018)));
    }
}
