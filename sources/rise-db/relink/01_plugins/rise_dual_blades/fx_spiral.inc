/* Both hands share the 10_2002 cross section, not a phase. Measure
 * contact in the projected image; do not assume opposite phase keeps
 * the two coils apart when the camera looks down the drill axis. */
static bool fx_coil_pair(const struct DbFxPacket *p,float cross[2][FX_POINTS]){
    if((p->lines&3)!=3)return false;
    for(unsigned h=0;h<2;h++)
        if(p->line[h].variant!=2||p->line[h].kind!=THREAD_SPIRAL)return false;
    const ReView *v=&dbfx.add.view;
    struct Spot {float x,y,r;} spot[2][FX_POINTS];
    for(unsigned h=0;h<2;h++)for(unsigned i=0;i<FX_POINTS;i++){
        ReVec rel=re_mad(fx_vec(p->line[h].xyz[i]),v->eye,-1.f);
        float z=re_dot(rel,v->z);
        float inv=z>v->near_z&&z<v->far_z?1.f/z:0;
        float taper=re_smoothstep((1.f-(float)i/(FX_POINTS-1))*2.7f);
        spot[h][i]=(struct Spot){re_dot(rel,v->x)*inv,re_dot(rel,v->y)*inv,9.f*inv*taper};
        cross[h][i]=0;
    }
    for(unsigned i=0;i<FX_POINTS;i++){
        struct Spot a=spot[0][i];
        if(!a.r)continue;
        for(unsigned j=0;j<FX_POINTS;j++){
            struct Spot b=spot[1][j];
            float x=a.x-b.x,y=a.y-b.y,r=a.r+b.r;
            if(!b.r||fabsf(x)>=r||fabsf(y)>=r)continue;
            float area=re_smoothstep(1.f-(x*x+y*y)/(r*r));
            cross[0][i]=fmaxf(cross[0][i],area);
            cross[1][j]=fmaxf(cross[1][j],area);
        }
    }
    return true;
}
/* A screen-facing strip has the same depth and tangent in every band.
   Project the centre and normal once. Shrink geometry AND U together
   using transparent margins of the original tile, never clip a glow. */
static void fx_coil_bands(const ReVec *p,const float *taper,const float *alpha,ReVec tint,float width,
                          const float *core,ReVec inner){
    ReDraw *d=&dbfx.add;
    const ReView *v=&d->view;
    const ReTile *tex=TILE_10_2002;
    const float *b=fx_clear_border[tex-fx_tiles];
    float margin=fminf(b[0],b[2]),u0=tex->u+margin*tex->w,u1=tex->u+(1.f-margin)*tex->w;
    ReVec last=v->x;
    RmSceneVertexV1 prev[2][2];
    for(unsigned k=0;k<FX_POINTS;k++){
        ReVec dir=re_mad(p[k+(k+1<FX_POINTS)],p[k-(k>0)],-1.f);
        ReVec side=re_cross(dir,v->z);
        if(!re_normalize(&side))side=last;
        if(k&&re_dot(last,side)<0)side=re_mul(side,-1.f);
        last=side;
        RmSceneVertexV1 c=re_vertex(v,p[k],tex,.5f,(float)k/(FX_POINTS-1),0);
        float half=(.5f-margin)*fmaxf(taper[k],0.f);
        float x=v->sx*re_dot(v->x,side)*half,y=v->sy*re_dot(v->y,side)*half;
        for(unsigned band=0;band<(core?2u:1u);band++){
            float w=band?10.f:width;
            c.rgba=band?re_color(inner,core[k]):re_color(tint,alpha[k]);
            RmSceneVertexV1 lo=c,hi=c;
            lo.clip[0]-=x*w;lo.clip[1]-=y*w;lo.uv[0]=u0;
            hi.clip[0]+=x*w;hi.clip[1]+=y*w;hi.uv[0]=u1;
            RmSceneVertexV1 *edge=prev[band];
            if(k&&((edge[0].rgba|c.rgba)&255)){
                /* At a taper tip, one triangle has two identical corners.
                   Both bands were reserved as a whole by the caller. */
                if(taper[k-1]>0){
                    d->vertices[d->n++]=edge[0];d->vertices[d->n++]=edge[1];d->vertices[d->n++]=hi;
                }
                if(taper[k]>0){
                    d->vertices[d->n++]=hi;d->vertices[d->n++]=lo;d->vertices[d->n++]=edge[0];
                }
            }
            edge[0]=lo;edge[1]=hi;
        }
    }
}
