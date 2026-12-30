/* Screen-space work for the private translucent passes. Depth fade and
 * camera clipping remain separate from these SDR headroom adjustments. */
_Static_assert(DB_LEN(fx_clear_border)==DB_LEN(fx_tiles),"regenerate Dual Blades atlas metadata");
static float fx_z(ReVec p){
    const ReView *v=&dbfx.add.view;
    return re_dot(re_mad(p,v->eye,-1.f),v->z);
}
/* Fraction of the short (vertical) edge at the emitter's actual depth.
   Compute in view space so changing resolution alone has no effect. */
static float fx_extent(float length,float z){
    const ReView *v=&dbfx.add.view;
    return .5f*v->sy*length/fmaxf(z,v->near_z);
}
static float fx_coverage(float projected,float lo,float hi){
    return re_smoothstep((projected-lo)/(hi-lo));
}
/* Project both centres onto the same depth plane. An off-axis pair at
   different depths can overlap even if the world positions are far apart. */
static float fx_overlap(ReVec a,ReVec b,float ra,float rb){
    const ReView *v=&dbfx.add.view;
    a=re_mad(a,v->eye,-1);b=re_mad(b,v->eye,-1);
    float za=re_dot(a,v->z),zb=re_dot(b,v->z);
    if(!(za>v->near_z&&zb>v->near_z&&za<v->far_z&&zb<v->far_z))return 0;
    float ratio=za/zb,radius=ra+rb*ratio;
    ReVec gap=re_mad(a,b,-ratio);
    return radius>0?re_smoothstep(1.f-re_dot(gap,gap)/(radius*radius)):0;
}
/* New flashes last six ticks, embers keep travelling after that. Only
   neighbouring, still luminous contacts contribute to the shared peak. */
static float fx_neighbours(const FxInstance *s){
    float overlap=0;
    for(unsigned i=0;i<FX_INSTANCES;i++){
        const FxInstance *b=dbfx.pool+i;
        if(b==s||(b->kind!=FX_CUT&&b->kind!=FX_STRIKE))continue;
        float t=dbfx.clock-b->start;
        if(t<0||t>=10)continue;
        float weight=re_unit((10.f-t)*.2f);
        overlap+=weight*fx_overlap(s->p,b->p,59.f*s->scale.x,59.f*b->scale.x);
    }
    return overlap;
}
/* A triangle wholly outside one homogeneous side plane cannot touch a
   scene sample. Leave anything that straddles an edge to the renderer.
   Bit 4 is an exact zero in the final 8-bit vertex alpha. */
static unsigned fx_outside(const RmSceneVertexV1 *q){
    const float *p=q->clip;
    return (p[0] < -p[3])|((p[0]>p[3])<<1)|((p[1] < -p[3])<<2)|((p[1]>p[3])<<3)|
           ((!(q->rgba&255))<<4);
}
static void fx_cull_spark(ReDraw *d,unsigned before){
    if(d->n!=before+6)return;
    const RmSceneVertexV1 *v=d->vertices+before;
    unsigned mask=fx_outside(v);
    if(mask&&(mask&fx_outside(v+1)&fx_outside(v+2)&fx_outside(v+4)))d->n=before;
}
/* Two blends may share a card. Build four corners once in clip space.
   Crop only whole zero-alpha margins in the current UV frame, including
   the flipped variant. The red base and light core keep the same depth. */
static void fx_light_card(ReDraw *d,ReVec at,float w,float h,float angle,
                          unsigned tile,bool flip,uint32_t base,uint32_t core){
    const ReView *v=&d->view;
    ReVec rel=re_mad(at,v->eye,-1);
    float z=re_dot(rel,v->z);
    if(!(base&255)||!(z>v->near_z&&z<v->far_z))return;
    const ReTile *tex=fx_tiles+tile;
    const float *b=fx_clear_border[tile];
    float sn=sinf(angle),cs=cosf(angle),x=re_dot(rel,v->x),y=re_dot(rel,v->y);
    float depth=(z-v->near_z)*(v->far_z/(v->far_z-v->near_z));
    RmSceneVertexV1 q[4];
    unsigned outside=15;
    for(unsigned i=0;i<4;i++){
        bool right=(i==1||i==2);
        float u=right!=flip?1.f-b[2]:b[0],t=i>=2?1.f-b[3]:b[1];
        float a=(flip?.5f-u:u-.5f)*w,c=(.5f-t)*h;
        float px=v->sx*(x+a*cs-c*sn),py=v->sy*(y+a*sn+c*cs);
        outside&=(px < -z)|((px>z)<<1)|((py < -z)<<2)|((py>z)<<3);
        q[i]=(RmSceneVertexV1){{px,py,depth,z},{tex->u+tex->w*u,tex->v+tex->h*t},base};
    }
    if(outside)return;
    re_quad(d,q);
    if((core&255)&&fx_room()>=6){
        for(unsigned i=0;i<4;i++)q[i].rgba=core;
        re_quad(&dbfx.add,q);
    }
}
