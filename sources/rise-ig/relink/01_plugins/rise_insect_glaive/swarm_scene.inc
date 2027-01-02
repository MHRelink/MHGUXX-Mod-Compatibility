/* IG_Ins052 LOD2, untextured emissive echoes. Use the luminance at the
   center of the core tile, independently of the GU Kinsect material. */
#include "swarm_data.h"
static void swarm_mesh(ReDraw *d,ReVec at,ReVec axis,ReVec hue,float beat,float fade){
    if(!re_normalize(&axis)||!re_room(d,288))return;
    ReVec side=re_cross(axis,re_vec(0,1,0));
    if(!re_normalize(&side))side=d->view.x;
    ReVec up=re_cross(side,axis);
    float bank=.65f*sinf(beat*.39f);
    side=re_mad(re_mul(side,cosf(bank)),up,sinf(bank));
    up=re_cross(side,axis);
    ReTile core=silk_tile(CELL_CORE);
    float stroke=sinf(beat),size=68+16*fade;
    RmSceneVertexV1 vertex[138];
    for(unsigned wing=0;wing<=1;wing++){
        const unsigned char (*faces)[3]=wing?kin_wing:kin_body;
        for(unsigned i=0;i<(wing?14u:138u);i++){
            ReVec v=wing?re_mix(kin_mid[i],stroke>0?kin_high[i]:kin_low[i],fabsf(stroke)):kin_shell[i];
            ReVec p=re_mad(re_mad(re_mad(at,axis,v.z*size),side,v.x*size),up,v.y*size);
            float glow=wing?.91f:(.18f+.72f*v.y);
            ReVec tint=wing?re_mix(hue,re_vec(.39f,1,.93f),.26f):hue;
            vertex[i]=re_vertex(&d->view,p,&core,.5f,.5f,re_color(tint,fade*glow));
        }
        for(unsigned i=0;i<(wing?6u:90u);i++)
            for(unsigned j=0;j<3;j++)d->vertices[d->n++]=vertex[faces[i][j]];
    }
}
