#include "silk_frame.h"
static struct SilkFrame silk_frame __attribute__((used));
static Word silk_owner,silk_gear;
static bool silk_hit(Word a,float x,float y,float z,unsigned index){
    if(!a||a!=silk_owner||index>6||area_paused||B(a,0x1054)!=silk_frame.area||
       U(a,0x13c4)!=silk_gear)return false;
    float p[]={x,y,z};
    if(!dust_near(p,(float[]){F(a,0x40),F(a,0x44),F(a,0x48)},3000))return false;
    struct SilkContact *c=silk_frame.contact+index;
    for(unsigned j=0;j<3;j++)c->point[j]=p[j];
    c->left=index?16:17;
    if(!index)silk_frame.tier=dances>3?3:dances;
    TRACE("[ig] silk contact=%u xyz=%d,%d,%d",index,(int)x,(int)y,(int)z);
    return insect.enabled;
}
static void silk_pop(Word a,const float *p,unsigned req){
    if(!a||a!=silk_owner||req<12||req>15)return;
    /* Mixed explosions also spawn a healing pulse at the same position. */
    if(req==15&&silk_frame.remaining==21)return;
    for(unsigned j=0;j<3;j++)silk_frame.pop[j]=p[j];
    silk_frame.burst=req-11;
    silk_frame.stock=dust.stock;silk_frame.healing=dust.good;
    TRACE("[ig] silk powder=%u heal=%u hue=%u",dust.stock,dust.good,req-11);
    silk_frame.remaining=21;
}
static void silk_sample(Word a,float dt){
    struct SilkFrame *s=&silk_frame;
    Word m=U(base,0x184d750),cam=m?U(m,0x54):0;
    if(!cam||U(cam,0x85c)!=a||!drawn(a)||B(a,0x31e0)){
        silk_owner=0;return;
    }
    if(silk_owner!=a||s->camera!=cam||s->area!=B(a,0x1054)||silk_gear!=U(a,0x13c4)){
        s->motion=s->tier=0;s->remaining=0;
        for(unsigned i=0;i<7;i++)s->contact[i].left=0;
        silk_owner=a;silk_gear=U(a,0x13c4);
        s->camera=cam;s->area=B(a,0x1054);
    }
    unsigned previous=s->motion;
    s->motion=s->count=0;s->gather=s->age=0;
    if(s->remaining>0)s->remaining=clampf(s->remaining-dt,0,21);
    if(dust.gather&&dust.stock&&dust.trails_used<=7&&dust_local(a,local_kinsect(a))){
        s->count=dust.trails_used;
        s->gather=clampf(dust.swirl/CLOUD_GATHER,0,1);
        for(unsigned j=0;j<3;j++)s->center[j]=dust.center[j];
        for(unsigned i=0;i<s->count;i++){
            s->kind[i]=dust.trails[i].req;
            for(unsigned j=0;j<3;j++)s->from[i][j]=dust.trails[i].from[j];
        }
    }
    if(bound(a)){
        float f=F(a,0x500);
        if(node==4137||node==4138||(node==4139&&f<18)){
            s->motion=node;s->age=f;
            if(node!=4139)s->tier=dances>3?3:dances;
            else if(previous!=4137&&previous!=4138&&previous!=4139)s->tier=0;
        }else if(ig_span.kind==IGS_SWOOP&&insect.actor==a&&wing.kind==IGS_SWOOP&&
                 glide_owned(a)&&!glide.back){
            s->motion=4209;s->age=insect.age;
            for(unsigned j=0;j<3;j++){
                s->hand[j]=insect.hand[j];s->tow[j]=insect.position[j];
            }
            if(H(glide.insect,0x15bc)==1){
                float end[3];
                for(unsigned j=0;j<3;j++)end[j]=F(glide.insect,0x40+4*j);
                if(dust_near(end,s->hand,2450))
                    for(unsigned j=0;j<3;j++)s->tow[j]=end[j];
            }
        }
    }
    bool contact=false;
    for(unsigned i=0;i<7;i++)if(s->contact[i].left>0){
        s->contact[i].left=clampf(s->contact[i].left-dt,0,17);
        contact|=s->contact[i].left>0;
    }
    if(contact||s->motion||s->count||s->remaining>0){
        /* Once grounded the ring belongs to the terrain, even if pushed. */
        if(s->motion!=4139||previous!=4139)
            for(unsigned j=0;j<3;j++)s->root[j]=F(a,0x40+4*j);
        s->actor=a;
    }
}
