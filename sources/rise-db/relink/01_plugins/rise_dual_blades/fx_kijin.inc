/* 150:120 consists of two independently scheduled local wrist emitters.
 * Keep a maximum of two occupants per arm. A full emitter waits for a
 * slot, never replaces a particle halfway through its 30-frame fade. */
static void fx_arch(const struct DbFxPacket *p){
    const struct FxGroup *g=fx_groups+FX_ELECTRIC;
    FxInstance s={FX_ELECTRIC,129,0,dbfx.enhanced,1.e8f,p->facing,dbfx.pose.cog,{1,1,1},{0},0};
    float clock=dbfx.clock-dbfx.enhanced;
    float power[2]={0};
    /* Schedule both hands before measuring overlap. A missing socket
       or a gap on one side must not affect the other wrist. */
    for(unsigned i=0;i<g->n;i++){
        const struct FxLayer *l=fx_layers+g->first+i;
        unsigned h=l->index-1;
        if(h>=2||!(p->hands&(1u<<h)))continue;
        FxArc *arc=&dbfx.arcs[h];
        if(clock>=arc->next){
            unsigned j=arc->sequence%2;
            if(clock>=arc->end[j]){
                unsigned seed=129*181+l->index*173+arc->sequence++*71;
                arc->born[j]=clock;arc->seed[j]=seed;
                arc->end[j]=clock+l->rise+l->fade+floorf(5.5f*(1.f+fx_rand(seed+16)));
                arc->next=clock+l->gap+floorf(15.5f*(1.f+fx_rand(seed+22)));
            }
        }
        for(unsigned j=0;j<2;j++)if(clock<arc->end[j])
            power[h]+=re_unit((clock-arc->born[j]+.6f)/l->rise)*re_unit((arc->end[j]-clock)/l->fade);
    }
    dbfx.wrist_share=re_unit(fminf(power[0],power[1]));
    if(dbfx.wrist_share>0.f)
        dbfx.wrist_share*=fx_overlap(dbfx.pose.arm[0],dbfx.pose.arm[1],19.f,19.f);
    for(unsigned i=0;i<g->n;i++){
        const struct FxLayer *l=fx_layers+g->first+i;
        unsigned h=l->index-1;
        if(h>=2||!(p->hands&(1u<<h)))continue;
        FxArc *arc=&dbfx.arcs[h];
        for(unsigned j=0;j<2;j++){
            if(clock>=arc->end[j])continue;
            float t=clock-arc->born[j];
            float fade=re_unit((t+.6f)/l->rise)*re_unit((arc->end[j]-clock)/l->fade);
            unsigned seed=arc->seed[j];
            /* Both EFX entries have zero socket offset. Keep their actual
               velocity, separate colour keys and variable hold time. */
            ReVec at=dbfx.pose.arm[h];
            float dist=(l->speed[0]+l->speed[1]*fx_rand(seed+4))*fx_sum(t,l->drag)*(100.f/60.f);
            at=re_mad(at,l->velocity,dist);
            float sz=l->scale[0]+l->scale[1]*fx_rand(seed+3)+l->grow*fx_sum(fmaxf(0,t-l->at),l->coef);
            fade*=fx_near(at)*((float)(l->color>>24)/255.f);
            if(sz>0&&fade>.005f)fx_card(&s,l,at,sz,t,fade,seed,false);
            if(t==0.f)FX_LOG("[db] arc tick=%u hand=%u life=%.0f gap=%.0f center=%.1f/%.1f/%.1f",
                             (unsigned)p->clock,h,arc->end[j]-clock,arc->next-clock,at.x,at.y,at.z);
        }
    }
}
/* World-space wait particles 4 and 5 have separate AngularVelocity3D
 * records. Reconstruct a short path from their birth pose. Speed and
 * radial growth are adapted to GU cm, rotation coefficients are per tick. */
static ReVec fx_orbit(const struct FxLayer *l,ReVec anchor,unsigned seed,float t){
    const float *a=db_orbit[l->index-4];
    float radius=a[0]+(a[1]+a[2]*fx_rand(seed+2))*fx_sum(t,a[3])/60.f;
    ReVec rot=fx_times(re_vec(a[4],a[5],a[6]),fx_noise(seed+5));
    rot.y+=(a[7]+a[8]*fx_rand(seed+15))*fx_sum(t,a[9]);
    ReVec sn=re_vec(sinf(rot.x),sinf(rot.y),sinf(rot.z)),cs=re_vec(cosf(rot.x),cosf(rot.y),cosf(rot.z));
    ReVec delta=fx_rotate(re_vec(radius,0,0),sn,cs);
    float travel=(l->speed[0]+l->speed[1]*fx_rand(seed+4))*fx_sum(t,l->drag)/60.f;
    return re_mad(anchor,re_mad(delta,l->velocity,travel),100.f);
}
static void fx_aura_trail(const struct FxLayer *l,ReVec center,unsigned seed,float t,float fade){
    if(fx_room()<18||t<.4f)return;
    ReVec q[4];float opacity[4];
    float history=fminf(t,4.f);
    for(unsigned i=0;i<4;i++){
        float v=(float)i/3;
        q[i]=fx_orbit(l,center,seed,t-v*history);
        opacity[i]=fade*fx_depth(l,q[i])*(1.f-v);
    }
    if(opacity[0]>.005f)
        re_tape(&dbfx.add,q,opacity,4,2.f,re_sdr(re_rgb(l->color),0.f),fx_tiles+l->tile,0,1);
}
