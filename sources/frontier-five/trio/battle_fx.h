// 4024 and 4001 are separate native PEL lists inside the two W0x banks.
// These are short one-shot layers. Use the action clock, never wall time.
#include "stock_routes.h"
static void stock_burst(U w,U route,Vec where,Vec angles){
    Anchor a=world(where,angles);
    submit_fx(w,(w==2?hm_routes:la_routes)+route,&a);
}
static void hammer_burst(U route,U joint,U turn){
    Bone m;Vec v;
    if(joint==21){
        // 102956A5 builds a virtual point from the two capsule ends.
        if(!direct(actor,8,&m))return;
        v=transformed(&m,hammer_head);
    }else if(joint==10){
        if(!direct(actor,2,&m))return;
        v=m.p;
    }else{
        if(!direct(actor,-1,&m))return;
        v=transformed(&m,(Vec){0,200,150});
    }
    stock_burst(2,route,v,rotation(0,H(actor+4076)+turn,0));
}
static Vec axis(const Bone *hand,Vec u){
    return add(add(mul(hand->x,u.x),mul(hand->y,u.y)),mul(hand->z,u.z));
}
static void lance_release(U route){
    // 10283141..102832CA place the release at the outer end of the
    // contact, with the local shaft frame rotated by FZ joint 14.
    Bone hand;
    if(!direct(actor,8,&hand))return;
    Bone shaft={.x=axis(&hand,lance_axes[0]),.y=axis(&hand,lance_axes[1]),.z=axis(&hand,lance_axes[2])};
    if(length(shaft.z)<.01f)return;
    stock_burst(3,route,add(hand.p,mul(shaft.z,lance_tip)),joint_angles(&shaft,false));
}
static void lance_pulse(U route,bool advancing){
    Vec v;
    if(advancing){
        Bone m;
        if(!direct(actor,2,&m))return;
        v=m.p;
    }else if(!point(actor+64,&v))return;
    stock_burst(3,route,v,(Vec){0});
}
void stock_fx(U p,U id,U old,float previous,float frame){
    // Do not replay a passed event on a stall or a corrected sample.
    static float high;
    static bool third;
    if(id!=old){
        high=-1;
        third=old==102&&previous>=60;
    }
    if(id==167){
        if(frame<14)return;
        frame-=14;
    }
    float before=high;
    if(frame<=before)return;
    high=frame;
    if(local()!=QUEST||actor!=p||B(eq+1236)!=(id<140?2:3)||bad)return;
#define CROSSED(at) (before<(at)&&frame>=(at))
    if(id<=102){
        // 1440. Counter starts at -1 and advances on each crossing of 60.
        // The >=2 event at 54 belongs to a further loop, never the third.
        if(CROSSED(56))hammer_burst(1,10,0);
        if(id>=101){
            if(CROSSED(60)){
                hammer_burst(1,10,0x4000);
                // 1027A01A: ((rank>1)-1 & 3) + 5 -> 8, then 5.
                hammer_burst(id==101?8:5,10,0);
            }
            if(CROSSED(66))hammer_burst(1,10,0);
            if(CROSSED(72))hammer_burst(1,10,0x4000);
            if(id==102)for(U at=60;at<82;at+=12)if(CROSSED(at))hammer_burst(7,10,0);
        }
    }else if(id<=105){
        if(third){
            if(CROSSED(16))hammer_burst(0,10,0);
            if(CROSSED(20))hammer_burst(1,10,0);
            if(CROSSED(26))hammer_burst(0,10,0);
            if(CROSSED(34))hammer_burst(0,10,0);
            if(CROSSED(78))hammer_burst(4,0,0x8000);
            if(CROSSED(82))hammer_burst(4,21,0x4000);
        }
        if(CROSSED(84))hammer_burst(2,21,0);
    }else if(id==156||id==167){
        // 10282C9E. One tick per two timeline units, pulse on 3 mod 4.
        if(before<0)lance_pulse(2,false);
        for(U at=6;at<60;at+=8)if(CROSSED(at))lance_pulse(0,false);
        if(CROSSED(60))lance_pulse(4,false);
        for(U at=62;at<104;at+=8)if(CROSSED(at))lance_pulse(3,false);
    }else{
        bool advance=id==158||id==160;
        if(advance)for(U at=6;at<26;at+=8)if(CROSSED(at))lance_pulse(id==160?3:0,true);
        if(CROSSED(advance?26:14))lance_release(id>=159?5:1);
    }
#undef CROSSED
}
