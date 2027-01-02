#include "../rise_hunting_horn/insect_frame.h"
#include "bug_motion.h"
static struct BugFrame insect __attribute__((used));
static struct {
    Word actor,gear,table;
    unsigned kind;
    float start[3],from[3],age,back;
    bool returning;
} wing;
static bool wing_hand(Word a,unsigned kind){
    Word m=U(base,0x184d750),camera=m?U(m,0x54):0;
    if(!camera||U(camera,0x85c)!=a)return false;
    if(wing.actor&&(wing.gear!=U(a,0x13c4)||wing.table!=igv.table||
       insect.area!=B(a,0x1054)||insect.camera!=camera))return false;
    unsigned joint=kind==IGS_HANG||kind==IGS_ESCAPE?12:8;
    Word query=U(U(a,0),0xd0);
    Word hand=query?((Call)(uintptr_t)query)(a,joint,0,0):0;
    if(!hand)return false;
    for(unsigned j=0;j<3;j++){
        float v=F(hand,48+4*j),d=v-F(a,0x40+4*j);
        if(!(d>=-350&&d<=350))return false;
        insect.hand[j]=v;
    }
    insect.camera=camera;insect.area=B(a,0x1054);
    return true;
}
static bool wing_cast(Word a,bool fresh,float dt){
    unsigned k=ig_span.kind;
    if(fresh||wing.returning||wing.actor!=a||wing.kind!=k)wing.actor=0;
    if(!insect.enabled||!wing_hand(a,k)){wing.actor=0;return false;}
    if(!wing.actor){
        wing.actor=a;wing.gear=U(a,0x13c4);wing.table=igv.table;wing.kind=k;
        wing.returning=false;wing.age=0;
        for(unsigned j=0;j<3;j++)wing.start[j]=insect.hand[j];
        unsigned yaw=H(a,0xfec);
        insect.sn=hm_hud_sine(yaw);insect.cs=hm_hud_sine(yaw+16384);
        insect.sequence++;
    }
    wing.age+=dt;
    float phase=wing.age-80.f*(unsigned)(wing.age/80.f);
    unsigned key=(unsigned)phase;
    if(key>=80||wing.age>=99980.f){wing.actor=0;return false;}
    float d[3];
    for(unsigned j=0;j<3;j++)
        d[j]=86.f*(bug_offset[key][j]+(phase-key)*(bug_offset[key+1][j]-bug_offset[key][j]));
    float sn=insect.sn,cs=insect.cs;
    float offset[]={-cs*d[0]-sn*d[2],d[1]-(k==IGS_HANG?34:0),sn*d[0]-cs*d[2]};
    float t=k==IGS_HANG?1:clampf(wing.age/9,0,1);
    t*=2-t;
    for(unsigned j=0;j<3;j++)
        insect.position[j]=wing.start[j]+t*(ig_span.at[j]+offset[j]-wing.start[j]);
    insect.actor=a;insect.age=wing.age;insect.release=0;
    insect.kind=k==IGS_HANG?2:k==IGS_ESCAPE?3:k==IGS_LEAP?5:k==IGS_DASH?1:4;
    return true;
}
static void wing_return(Word a,float dt){
    if(!insect.enabled||wing.actor!=a||!bound(a)||!wing_hand(a,wing.kind)){
        wing.actor=0;return;
    }
    if(!wing.returning){
        wing.returning=true;wing.back=0;
        for(unsigned j=0;j<3;j++)wing.from[j]=insect.position[j];
    }
    wing.back+=dt;
    if(wing.back>=10){wing.actor=0;return;}
    float t=wing.back*.1f,u=t*t*(3-2*t);
    for(unsigned j=0;j<3;j++)insect.position[j]=wing.from[j]+u*(insect.hand[j]-wing.from[j]);
    insect.position[1]+=120*t*(1-t);
    insect.actor=a;insect.release=t;insect.age+=dt;
}
