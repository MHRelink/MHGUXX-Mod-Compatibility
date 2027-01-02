static bool igv_scene_enabled(void){return insect.enabled;}
/* Sample the last composed GU pose on simulation ticks only. No render
   hook, native hit data, mark cache or model transform is modified. */
struct IgTrail {
    Word actor,source,gear,link;
    unsigned area,mode;
    float xyz[3];
};
static struct IgTrail edge_trail,kin_trail;
static float glow_wait;
static struct {
    Word actor,gear,insect,desc,target;
    unsigned area,part;
    float at[3],left;
} seal;
static void igv_mark_contact(Word a,Word h){
    Word k=local_kinsect(a);
    if(!igv.handle||area_paused||!k)return;
    seal.actor=a;seal.gear=U(a,0x13c4);seal.area=B(a,0x1054);
    seal.insect=k;seal.desc=U(k,0x136c);
    seal.target=U(h,0xb0);seal.part=B(U(h,0xac),8);
    for(unsigned j=0;j<3;j++)seal.at[j]=F(h,0x20+j*4);
    seal.left=8;
}
static void igv_seal(Word a,Word k,float dt){
    if(!seal.actor)return;
    if(seal.actor!=a||seal.area!=B(a,0x1054)||seal.gear!=U(a,0x13c4)||
       !k||seal.insect!=k||U(k,0x136c)!=seal.desc){seal.actor=0;return;}
    if(kin_mark(a,k)&&U(k,0x1610)==seal.target&&B(k,0x1634)==seal.part){
        seal.actor=0;
        igv_emit(a,IGV_SEAL,seal.at);
    }else if((seal.left-=dt)<=0)seal.actor=0;
}
static float trail_dist(const float *p,const float *q){
    float d=0;
    for(unsigned j=0;j<3;j++){float v=p[j]-q[j];d+=v*v;}
    return d;
}
static void igv_trace_point(struct IgTrail *t,Word a,Word obj,Word link,unsigned mode,
                            const float *p,unsigned fx,bool weapon){
    Word gear=U(a,0x13c4);
    unsigned area=B(a,0x1054);
    if(t->actor==a&&t->area==area&&t->source==obj&&t->link==link&&t->gear==gear&&t->mode==mode){
        float d=trail_dist(p,t->xyz);
        if(d<(weapon?16.f*16:32.f*32))return;
        if(d<=(weapon?210.f*210:180.f*180)){
            if(d>64.f*64){
                float mid[3];
                for(unsigned j=0;j<3;j++)mid[j]=(p[j]+t->xyz[j])*.5f;
                igv_emit(a,fx,mid);
            }
            igv_emit(a,fx,p);
        }
    }
    *t=(struct IgTrail){a,obj,gear,link,area,mode,{p[0],p[1],p[2]}};
}
static bool igv_swing(Word a){
    if(!bound(a))return false;
    for(unsigned c=0;c<2;c++){
        Word h=work_at(a,c);
        if(contacts[c].pose==clip&&ours(a,h,contacts+c)&&B(h,5))return true;
    }
    return false;
}
static void igv_weapon(Word a,float dt,bool triple){
    Word m=U(a,0x23a0);
    if(!drawn(a)||!m||U(m,0x30)!=a||!rise_wrist_matrix(a,m,U(m,0x13cc))){
        glow_wait=0;edge_trail.actor=0;return;
    }
    /* Local Z matches the W13 HTS shaft (-130 .. +140 cm). */
    float tip[3],inner[3],root[3],norm=0;
    for(unsigned j=0;j<3;j++){
        float z=F(m,0xd0+4*j),o=F(m,0xe0+4*j);
        tip[j]=o+124*z;inner[j]=o+65*z;root[j]=F(a,0x40+4*j);
        norm+=z*z;
    }
    if(!(norm>.16f&&norm<4.f&&trail_dist(tip,root)<520.f*520)){
        edge_trail.actor=0;glow_wait=0;return;
    }
    /* The scene helix replaces stacked tip stamps throughout the plunge. */
    if(insect.enabled&&(node==4137||node==4138)){edge_trail.actor=0;glow_wait=0;return;}
    bool swing=igv_swing(a);
    if(swing)igv_trace_point(&edge_trail,a,m,U(m,0x13cc),node,tip,triple?IGV_GOLD:IGV_SWEEP,true);
    else edge_trail.actor=0;
    if(!triple)glow_wait=0;
    else if((glow_wait-=dt)<=0){
        glow_wait=5.f;
        if(!swing)igv_emit(a,IGV_GLOW,tip);
        igv_emit(a,IGV_GLOW,inner);
    }
}
static void igv_trails(Word a,float dt,unsigned colors){
    Word k=local_kinsect(a);
    igv_seal(a,k,dt);
    unsigned mode=k?H(k,0x15bc):0,sub=k?H(k,0x15be):0;
    bool out=mode==1&&sub<=1,home=mode==0&&sub==2;
    /* Glide has its own hand-to-insect ribbons. Avoid two overlapping
       flight stamps per tick down the camera axis. Keep GU fallback. */
    bool towing=out&&insect.enabled&&glide.insect==k&&glide_owned(a)&&
                !glide.back&&igv_kind(a)==IGS_SWOOP;
    if(!towing&&(out||home)&&!(node==4215||node==4216)){
        float p[]={F(k,0x40),F(k,0x44),F(k,0x48)};
        igv_trace_point(&kin_trail,a,k,U(k,0x136c),out,p,out?IGV_OUTBOUND:IGV_HOME,false);
    }else kin_trail.actor=0;
    igv_weapon(a,dt,colors==7&&triple_timers(a));
}
static void igv_trails_clear(void){
    seal.actor=edge_trail.actor=kin_trail.actor=0;
    glow_wait=0;
}
