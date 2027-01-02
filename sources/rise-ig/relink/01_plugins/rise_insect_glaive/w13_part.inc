/* Snapshot joint-local geometry while GU still owns the contact record.
   Only resolve it while that exact monster is live in our area. */
struct IgPart {
    Word target;
    uint16_t joint,joint_b;
    float local[3],local_b[3],blend,radius;
};
#include "ig_part.h"
static struct {
    struct IgPart anchor;
    Word uid,pose,map;
    unsigned stage;
} part;
static void remember_part(Word a,Word m,Word h){
    Word shape=U(h,0xac);
    part.stage=0;
    if(!shape||!U(m,0)||!U(m,0x1428)||!in_zone(a,m)||H(shape,4)>2)return;
    struct IgPart hit={.target=m};
    if(!bind_pin(&hit,m,shape,h+0x20))return;
    part.anchor=hit;
    part.uid=U(m,0x1428);part.pose=U(m,0x494);part.map=U(m,0x498);
    part.stage=aerial_count+1;
    TRACE("[ig] part stage=%u zone=%u joint=%u radius=%d",part.stage,B(shape,8),hit.joint,(int)hit.radius);
}
static bool part_at(Word a,unsigned stage,float *x,float *z){
    Word m=part.anchor.target;
    if(part.stage!=stage||!in_zone(a,m)||U(m,0x1428)!=part.uid||
       U(m,0x494)!=part.pose||U(m,0x498)!=part.map)return false;
    float p[3];
    if(!pin_world_position(&part.anchor,p))return false;
    float dx=p[0]-F(m,0x40),dz=p[2]-F(m,0x48);
    if(!(dx*dx+dz*dz<1600.f*1600.f))return false;
    *x=p[0];*z=p[2];return true;
}
