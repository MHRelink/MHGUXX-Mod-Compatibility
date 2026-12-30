/* Follow actual GU animated hurt volumes. The pointer must still be a
 * living member of the active monster list in this hunter's area. */
static float expose_pin(Word caster,Word contact,float *normal,float square,float radius);
#include "db_anchor.h"
/* The damage point can be deep inside a capsule. Place only the art on
 * its near face, in the original pair of joint spaces. Freeze that choice
 * on impact so running around the monster cannot drag the knot along. */
static float expose_pin(Word caster,Word contact,float *normal,float square,float radius){
    float to[3],d=0.f;
    for(unsigned i=0;i<3;i++){
        to[i]=F(caster,0x40+4*i)+(i==1?117.f:0.f)-F(contact,4*i)+normal[i];
        d+=to[i]*to[i];
    }
    if(d>1.f){
        float inv=1.f/pin_length(d),bias=square>.01f?.72f/pin_length(square):0;
        square=0;
        for(unsigned i=0;i<3;i++){
            normal[i]=normal[i]*bias+to[i]*inv;
            square+=normal[i]*normal[i];
        }
    }
    return square>.01f?(radius+6.f)/pin_length(square):0;
}
static bool live_enemy(Word a,Word target){
    Word enemies=U(base,0x1851fe0);
    if(!enemies||!target||!a)return false;
    for(unsigned i=0;i<10;i++)
        if(U(enemies,0x1c+4*i)==target)
            return B(target,0x1054)==B(a,0x1054)&&(int32_t)U(target,0x17b0)>0;
    return false;
}
static bool anchor_at(struct Anchor *point,Word a,Word target,Word work){
    point->target=0;
    if(!live_enemy(a,target)||!U(work,0xac)||!bind_pin(point,target,U(work,0xac),work+0x20))return false;
    point->target=target;
    return true;
}
static bool locate(Word a,const struct Anchor *point,float *dst){
    return live_enemy(a,point->target)&&pin_world_position(point,dst);
}
static bool follow_point(Word a,const float *dst,float rise,float reach,float limit){
    float x=dst[0]-F(a,0x40),y=dst[1]+rise-F(a,0x44),z=dst[2]-F(a,0x48);
    float length=wire_length(x,y,z);
    if(!(length<=reach))return false;
    float v=length>limit?limit/length:1;
    F(a,0x1010)=v*x;F(a,0x1014)=v*y;F(a,0x1018)=v*z;
    F(a,0x1024)=air.used=0;
    return true;
}
