/* Shared GU note parameters. Each backend owns the PEL lookup and lifetime. */
typedef union {uint32_t u[64];float f[64];} PinkParams;
static void note_params(PinkParams *a,unsigned area,unsigned anchor,const float *pos,float size,float height){
    a->u[2]=3;
    ((uint8_t*)a)[12]=area;
    a->u[5]|=0x40000000;
    a->u[7]|=3;
    a->u[52]=anchor;
    for(unsigned i=0;i<3;i++){
        a->f[16+i]=size;
        a->f[48+i]=pos[i];
    }
    a->f[49]+=height;
}
static void local_fx(HornActor p,unsigned id,float size,float height);
static unsigned ring_key,ring_step;
static float ring_age;
static bool ring_success;
static void pulse(HornActor p,float dt){
    if(!ring_key)return;
    ring_age+=dt;
    /* GU orbit life is 6. Space the three starts at 0/4/8 so adjacent rings overlap. */
    while(ring_step<3&&ring_age>=ring_step*4){
        local_fx(p,ring_key,.14f+.092f*ring_step,72);
        if(ring_success&&ring_step==1)local_fx(p,155,.209f,5);
        ring_step++;
    }
    if(ring_step==3)ring_key=0;
}
static void brass(HornActor p,unsigned color,bool success){
    if(color<1||color>9)return;
    // 41/11 or 41/18. Each native child owns its original wait, scale,
    // colour and life. A cancelled action cannot cut the last two rings.
    static const uint8_t frontier[10]={0,1,2,5,3,6,4,7,0,8};
    unsigned key=frontier[color];
    if(key){
        ring_key=0;
        for(unsigned j=0;j<4;j++)local_fx(p,156+(key-1)*4+j,1,0);
        return;
    }
    // GU alone has orange. It has no PC counterpart or success accent.
    success=false;
    ring_key=145+color;ring_age=0;ring_step=0;ring_success=success;
    pulse(p,0);
}
