/* W13 world-space effects. Geometry follows GU simulation time, never the
   number of render passes. Source cells share the acc027 / wrist page. */
static ReTile silk_tile(unsigned i){
    float w=ig_scene.atlas.w,h=ig_scene.atlas.h;
    return (ReTile){(256.5f+128*(i%6))/w,(h+.5f+128*(i/6))/(h+384),127/w,127/(h+384),0,0,1};
}
static ReVec silk_vec(const float *p){return re_vec(p[0],p[1],p[2]);}
static ReVec silk_hue(unsigned i){
    static const ReVec palette[]={{.24f,1,.9f},{.65f,.19f,1},{1,1,.2f},{1,.32f,.16f},{.55f,1,.25f}};
    return palette[i<=4?i:0];
}
static void silk_light(ReDraw *d,unsigned id,ReVec p,float size,float a,float angle,ReVec rgb){
    ReTile tile=silk_tile(id);
    re_sprite(d,p,size,size,angle,&tile,re_color(rgb,a));
}
#include "swarm_scene.inc"
static void silk_fall(ReDraw *d,ReVec root,float age,unsigned tier){
    ReVec p[41];float alpha[41];
    ReTile flow=silk_tile(CELL_FLOW);
    for(int j=0;j<2;j++){
        for(int i=0;i<=40;i++){
            float t=i/40.f,r=49+(65+7*tier)*t,theta=t*(9.9f+.79f*tier)+age*(.26f+.025f*tier)+j*3.14159f;
            p[i]=re_mad(root,re_vec(r*cosf(theta),28+560*t,r*sinf(theta)),1);
            alpha[i]=sinf(t*3.14159f);
        }
        re_tape(d,p,alpha,41,14,j?re_vec(.04f,.48f,.66f):re_vec(.16f,.65f,.51f),&flow,0,1);
        for(int i=5;i<39;i+=6)silk_light(d,CELL_MOTE,p[i],16,alpha[i],0,silk_hue(0));
    }
}
static void silk_shock(ReDraw *d,ReVec root,float t,unsigned type,unsigned stock,unsigned heal){
    float scale=type?.515f+.148f*stock:1;
    float ratio=stock?(float)heal/stock:0;
    ReVec p[49],col=silk_hue(type);
    float alpha[49],fade=1-t,r=45+(type?312:253)*t*(2-t);
    r*=scale;
    if(type){
        ReVec cold=silk_hue(4);
        col=re_mad(re_mul(col,1-.55f*ratio),cold,.55f*ratio);
        if(type!=4)col=re_mad(col,re_vec(.014f,.024f,.028f),stock-1);
    }
    ReTile tile=silk_tile(CELL_FLOW);
    root.y+=type?0:11;
    for(int i=0;i<=48;i++){
        float a=i*6.2831853f/48;
        p[i]=re_mad(root,re_vec(cosf(a),type?.29f*sinf(2*a):0,sinf(a)),r);
        alpha[i]=fade;
        if(i%3==0){
            ReVec tip=p[i];
            tip.y+=type?2*r*(.12f+.46f*sinf(i*1.54f+.8f)):
                        4*t*fade*(31+54*(.5f+.5f*sinf(i*1.54f+.8f)));
            silk_light(d,type?CELL_SCATTER:CELL_GRIT,tip,16+9*(i%4),.6f*fade,a,type?(i<48*ratio?silk_hue(4):silk_hue(type)):re_vec(1,.73f,.4f));
        }
    }
    re_tape(d,p,alpha,49,19,re_mul(col,.49f),&tile,.36f,.64f);
    if(!type){
        root.y+=40;
        silk_light(d,CELL_WAVE,root,160+115*t,fade*.085f,t,col);
        silk_light(d,CELL_BLUR,root,163,.11f*fade*fade,.5f,re_vec(.9f,1,1));
    }else{
        /* A colored front outside the common GU burst remains legible
           when the central spark and the target overlap. */
        for(int i=0;i<=48;i++){
            float a=i*6.2831853f/48;
            p[i]=re_mad(re_mad(root,d->view.x,r*cosf(a)),d->view.y,r*sinf(a));
            alpha[i]=fade*(.57f+.27f*sinf(6*a+9*t));
        }
        unsigned split=(unsigned)(48*ratio);
        if(split)re_tape(d,p,alpha,split+1,21,re_vec(.05f,.94f,.42f),&tile,.4f,.6f);
        if(split<48)re_tape(d,p+split,alpha+split,49-split,18,col,&tile,.4f,.6f);
        silk_light(d,CELL_BOKEH,root,scale*(135+310*t),.19f*fade,-t,col);
        silk_light(d,CELL_BURST,root,scale*(231+280*t),fade*.27f,t,col);
        silk_light(d,CELL_CINDER,root,scale*(285+378*t),.54f*fade,1.f+t,col);
    }
}
static void silk_pull(ReDraw *d,const struct SilkFrame *f){
    ReVec hand=silk_vec(f->hand),end=silk_vec(f->tow),axis=re_mad(end,hand,-1);
    float sq=re_dot(axis,axis);
    if(!(sq>32*32&&sq<2500*2500))return;
    ReVec side=re_cross(axis,d->view.z);
    if(!re_normalize(&side))side=d->view.x;
    ReTile tile=silk_tile(CELL_TOW);
    for(int j=-1;j<=1;j+=2){
        ReVec p[25];float alpha[25];
        for(int i=0;i<25;i++){
            float t=i/24.f,k=sinf(t*3.14159f),phase=t*7-f->age*.32f;
            p[i]=re_mad(re_mad(hand,axis,t),side,j*k*(24+12*sinf(phase)));
            p[i].y+=k*(13*cosf(phase)-19);
            alpha[i]=.85f*k;
        }
        re_tape(d,p,alpha,25,12,re_mul(silk_hue(0),.45f),&tile,.1f,.9f);
        int ix=2+(int)fmodf(f->age*1.3f+(j+1)*5,21);
        silk_light(d,CELL_MOTE,p[ix],33,.94f,0,re_vec(.83f,1,.91f));
    }
}
static void silk_collect(ReDraw *d,const struct SilkFrame *f){
    ReVec center=silk_vec(f->center);
    ReTile tile=silk_tile(CELL_DRAW);
    for(unsigned j=0;j<f->count;j++){
        ReVec p[15],hue=silk_hue(f->kind[j]);
        float alpha[15];
        for(int i=0;i<15;i++){
            float t=fmaxf(0,f->gather-.013f*(14-i)),v=t*(2-t);
            float a=j*2.40008f+6.2831853f*(t+.6f*t*t);
            float r=4*t*(1-t)*(121+14*(j%3));
            p[i]=re_mad(re_mul(silk_vec(f->from[j]),1-v),center,v);
            p[i]=re_mad(p[i],re_vec(sinf(a),.32f+.66f*cosf(a),cosf(a)),r);
            alpha[i]=i/14.f;
        }
        re_tape(d,p,alpha,15,19,re_mul(hue,.63f),&tile,.1f,.85f);
        silk_light(d,CELL_CORE,p[14],48,.57f,f->gather*5,hue);
    }
    silk_light(d,CELL_SPIN,center,215-100*f->gather,.26f,f->gather*11,silk_hue(0));
}
/* World-space contacts survive a transition to recovery, but not a change
   of actor, area, equipment or camera. They do not schedule damage. */
static void silk_contact(ReDraw *d,const struct SilkContact *c,unsigned index,unsigned tier){
    float fade=c->left/(index?16.f:17.f),t=1-fade;
    ReVec at=silk_vec(c->point);
    ReTile stroke=silk_tile(CELL_NEEDLE);
    if(!index){
        ReVec ice=re_mix(re_vec(.12f,.68f,1),re_vec(.9f,.58f,.19f),tier/3.f);
        /* Stagger the arcs to keep the first contact visible. */
        for(unsigned ring=0;ring<tier;ring++){
            float u=t*1.32f-ring*.15f;
            if(u<0||u>1)continue;
            ReVec arc[21];float strength[21];
            for(unsigned j=0;j<=20;j++){
                float v=j/20.f,a=ring*2.0944f+v*4.25f+u*1.8f;
                arc[j]=re_mad(at,re_vec(cosf(a),.24f*sinf(a+ring),sinf(a)),55+(125+22*ring)*u);
                arc[j].y+=113.f-56.f*ring-102*u;
                strength[j]=sinf(v*3.14159f)*(1-u)*.46f;
            }
            re_tape(d,arc,strength,21,16,ring%2?silk_hue(0):ice,&stroke,.25f,.75f);
        }
        for(int j=-1;j<=1;j++){
            ReVec p[9];float alpha[9];
            for(int i=0;i<=8;i++){
                float u=i*.125f;
                p[i]=re_mad(at,re_vec(j*.14f,1,j*.05f),345+42*tier-(536+42*tier)*u-125*t);
                alpha[i]=sinf(u*3.14159f)*fade*(.28f+.39f*fminf(1,t*4));
            }
            re_tape(d,p,alpha,9,j?9:21,j?ice:re_vec(.53f,1,.92f),&stroke,0,1);
        }
        silk_light(d,CELL_STRIKE,at,118+148*t,.12f*fade,t,ice);
        for(unsigned i=0;i<14+3*tier;i++){
            float a=i*2.4f;
            ReVec v=re_vec(cosf(a),.62f*sinf(i*4.f)-t,sinf(a));
            silk_light(d,CELL_PIERCE,re_mad(at,v,28+215*t),12+i%4*3,.64f*fade,a,ice);
        }
        return;
    }
    /* Each actual work ID has its own origin and fan phase. */
    ReVec hue=index%2?re_vec(.03f,.63f,1):re_vec(.08f,1,.53f);
    silk_light(d,CELL_RUSH,at,96+84*t,.13f*fade,index,hue);
    for(int j=0;j<5;j++){
        bool echo=(j==0||j==3)&&t>.065f;
        ReVec p[6];float alpha[6];
        for(int i=0;i<6;i++){
            float u=fmaxf(0,t-.06f*(5-i));
            float a=index*2.4f+j*1.25664f+u*1.35f;
            ReVec v=re_vec(cosf(a),.78f*sinf(a)+.35f*u,.51f*cosf(a*2));
            if(echo){
                /* Separate the pair in camera space even on end-on hits. */
                float b=index*2.4f+u*1.15f+(j?3.14159f:0.f);
                v=re_mad(re_mul(d->view.x,cosf(b)),d->view.y,.8f*sinf(b));
                v=re_mad(v,d->view.z,.24f*cosf(2*b));
            }
            p[i]=re_mad(at,v,echo?48+285*u*(2-u):16+(246+21*j)*u*(1.55f-.55f*u));
            alpha[i]=fade*i*.18f;
        }
        re_tape(d,p,alpha,6,13,hue,&stroke,.12f,.86f);
        if(echo)
            swarm_mesh(d,p[5],re_mad(p[5],p[4],-1),hue,34*t+index+j,fminf(1,fade*1.7f));
        else silk_light(d,CELL_SWARM,p[5],24,fade,0,hue);
        silk_light(d,CELL_PIERCE,p[5],echo?9:23,fade,0,re_vec(.88f,1,.95f));
    }
}
static void silk_draw(const RmHostApi *api){
    if(!ig_scene.enabled||!wire_send)return;
    struct SilkFrame f;
    ReCamera camera;
    ReDraw *d=&ig_scene.draw;
    if(api->guest_read_bytes(api,base_arm+ENTRY_silk_frame,&f,sizeof f)||!f.actor||
       !f.camera||f.camera>UINT32_MAX-256||f.area>=255||f.count>7||f.tier>3||
       !(f.gather>=0&&f.gather<=1&&f.age>=0&&f.age<100000&&f.remaining<=21)||
       api->guest_read_bytes(api,f.camera+0x30,&camera,sizeof camera)||!re_begin(d,&camera))return;
    if(f.remaining>0&&(f.burst<1||f.burst>4||!f.stock||f.stock>7||f.healing>f.stock))return;
    for(unsigned j=0;j<3;j++){
        if(!(fabsf(f.root[j])<1e6f&&fabsf(f.pop[j])<1e6f&&fabsf(f.center[j])<1e6f&&
             fabsf(f.hand[j])<1e6f&&fabsf(f.tow[j])<1e6f))return;
        for(unsigned i=0;i<f.count;i++)if(!(fabsf(f.from[i][j])<1e6f))return;
    }
    if(!wire_registered&&wire_page(api,NULL))return;
    /* Local straight-alpha falloff under the piercing stroke. The stock
       critical spark is still visible. Keep the radius bounded up close. */
    const struct SilkContact *hit=f.contact;
    if(hit->left>0&&hit->left<=17){
        ReVec at=silk_vec(hit->point);
        float depth=re_dot(re_mad(at,d->view.eye,-1),d->view.z);
        if(fabsf(at.x)<1e6f&&fabsf(at.y)<1e6f&&fabsf(at.z)<1e6f&&depth>d->view.near_z){
            const ReTile radial={-1,-1,2,2,0,0,1};
            float size=fminf(1140.f,1.95f*depth/d->view.sy);
            float gain=fminf(1.f,hit->left/6.f)*fminf(1.f,(18-hit->left)/3.f);
            re_sprite(d,at,size,size,0,&radial,re_color(re_vec(.026f,.061f,.084f),.32f*gain));
            if(d->n){
                RmSceneBatchV1 shade={sizeof shade,1,RM_SCENE_RADIAL_V1,d->n,d->vertices};
                wire_send(api,&shade);
                d->n=0;
            }
        }
    }
    ReVec root=silk_vec(f.root);
    if(f.motion==4137||f.motion==4138)silk_fall(d,root,f.age,f.tier);
    if(f.motion==4139&&f.age<18)silk_shock(d,root,f.age/18,0,0,0);
    if(f.motion==4209)silk_pull(d,&f);
    if(f.count)silk_collect(d,&f);
    if(f.remaining>0)silk_shock(d,silk_vec(f.pop),1-f.remaining/21,f.burst,f.stock,f.healing);
    for(unsigned i=0;i<7;i++){
        const struct SilkContact *c=f.contact+i;
        if(!(c->left>0&&c->left<=(i?16:17)))continue;
        if(fabsf(c->point[0])<1e6f&&fabsf(c->point[1])<1e6f&&fabsf(c->point[2])<1e6f)
            silk_contact(d,c,i,f.tier);
    }
    if(!d->n||d->overflow)return;
    RmSceneBatchV1 b={sizeof b,1,RM_SCENE_TEXTURED_V1|RM_SCENE_ADDITIVE_V1,d->n,d->vertices};
    int rc=wire_send(api,&b);
#ifdef IG_TRACE
    char log[144];
    snprintf(log,sizeof log,"[ig] silk motion=%u age=%.1f clouds=%u gather=%.2f pop=%.1f tier=%u vertices=%u rc=%d",
             f.motion,f.age,f.count,f.gather,f.remaining,f.tier,d->n,rc);
    api->log(api,1,log);
#else
    (void)rc;
#endif
}
