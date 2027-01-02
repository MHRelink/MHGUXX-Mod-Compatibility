/* GU owns the creature, its path, the hit list, and the transition from
   carrying an extract to applying it. Don't push a light on a button edge. */
static bool throw_owner(Word a,Word k){
    if(!a||!k||(k&3u)||k!=U(a,0x3338)||U(k,0)!=base+0x17623f8||
       B(k,0x1054)!=B(a,0x1054))return false;
    Word desc=U(k,0x136c);
    return desc&&!(desc&3u)&&U(desc,12)==a;
}
/* A replacement descriptor can point at the same owner and occupy the
   same shell address. A prior flight must not transfer to that link. */
static bool kin_owner_is(Word a,Word k,Word descriptor){
    return throw_owner(a,k)&&U(k,0x136c)==descriptor;
}
/* The outgoing actor may still have a non-null wrist pointer while a
   replacement shell is being installed. Check both halves of the link
   before even asking GU for an at-arm state. */
static Word local_kinsect(Word a){
    if(!a||a!=owner||B(a,0x1054)==255)return 0;
    Word k=U(a,0x3338);
    return throw_owner(a,k)?k:0;
}
/* A different, fully valid insect can occupy the same wrist on the
   release frame of an earlier command. Compare with the wind-up, not
   only with the current links. Never follow a saved pointer here. */
struct KinLink {Word actor,insect,descriptor,gear;unsigned area;};
static struct KinLink windup;
static struct KinLink kin_link(Word a,Word k){
    if(!k)return (struct KinLink){0};
    return (struct KinLink){a,k,U(k,0x136c),U(a,0x13c4),B(a,0x1054)};
}
static bool same_kin_link(Word a,const struct KinLink *link){
    Word k=local_kinsect(a);
    return k&&a==link->actor&&k==link->insect&&link->descriptor==U(k,0x136c)&&
           link->gear==U(a,0x13c4)&&link->area==B(a,0x1054);
}
static bool insect_command(unsigned id){
    return id==4144||id==4146||id==3991||id==3993||id==3994||id==4166||
           id==4213||id==4226||id==4200||id==4201||id==4207||id==4209;
}
/* Never turn a lost identity into an "away" result. Both answers can
   issue a follow-up order, and the replacement may still point to a. */
static int arm_status(Word a){
    Word insect=local_kinsect(a);
    if(!insect)return -1;
    struct KinLink link=kin_link(a,insect);
    Word home=call(0x480364,insect,0,0,0);
    return same_kin_link(a,&link)?(int)(home==1):-1;
}
static bool at_arm(Word a){return arm_status(a)==1;}
static bool can_fly(Word a){
    Word insect=local_kinsect(a);
    return insect&&(int16_t)H(a,0x3340)>0&&
        !(H(insect,0x15bc)==1&&(H(insect,0x15be)==2||H(insect,0x15be)==12));
}
static bool kin_target(Word a,float *x,float *y,float *z){
    Word insect=local_kinsect(a);
    if(!insect||arm_status(a)!=0)return false;
    *x=F(insect,0x40);*y=F(insect,0x44);*z=F(insect,0x48);
    float dx=*x-F(a,0x40),dy=*y-F(a,0x44),dz=*z-F(a,0x48);
    float d2=dx*dx+dy*dy+dz*dz;
    return d2>=300.f*300.f&&d2<=2000.f*2000.f;
}
static unsigned ig_species(Word a){
    Word gear=U(a,0x13c4);
    unsigned i=gear?B(gear,40):0;
    return i<ARRAY_SIZE(insect_family)?i:0;
}
static void skill_order(Word a,Word k,unsigned request,unsigned prior,bool home);
static void burst_begin(Word a,Word k,unsigned mode,unsigned power);
static void dust_order(Word a,Word k,unsigned request);
static bool dust_ready(Word a,Word k);
static void dust_begin(Word a,Word k);
static void dust_clear(void);
static bool issuing(Word a,const struct KinLink *link,unsigned source){
    return node==source&&same_kin_link(a,link)&&!ig_locked(a);
}
static bool order(Word a,unsigned request){
    Word insect=local_kinsect(a);
    if(!insect||request>2||(request&&!can_fly(a)))return false;
    struct KinLink link=kin_link(a,insect);
    unsigned source=node;
    if(!request&&arm_status(a)!=0)return false;
    int cost=request?(int16_t)call(0x11d2bec,a,request-1,0,0):0;
    if(!issuing(a,&link,source))return false;
    TRACE("[ig] order n=%u cmd=%u kin=%x state=%u/%u stamina=%d cost=%d carry=%u lights=%u",node,
         request,insect,H(insect,0x15bc),H(insect,0x15be),(int16_t)H(a,0x3340),cost,B(a,0x3350),extracts(a));
    unsigned prior=H(insect,0x13dc);
    bool home=H(insect,0x15bc)==0&&H(insect,0x15be)==3;
    dust_order(a,insect,request);
    if(!issuing(a,&link,source))return false;
    call(0x4824dc,insect,request,0,0);
    if(!issuing(a,&link,source))return false;
    skill_order(a,insect,request,prior,home);
    if(!issuing(a,&link,source))return false;
    if(cost>0){
        call(0x11d2698,a,-cost,0,0);
        if(!issuing(a,&link,source))return false;
    }
    call(0x11d2768,a,request?8:9,1,0);
    return issuing(a,&link,source);
}
#include "throw.inc"
#include "recall.inc"
#ifdef IG_AIM_TRACE
static void trace_aim(Word a,unsigned mode){
    Word m=U(base,0x184d750),c=m?U(m,0x54):0;
    if(!c)return;
#define IG_VEC(p,o) (int)(10*F(p,o)),(int)(10*F(p,o+4)),(int)(10*F(p,o+8))
    TRACE("[ig] optical %u %d %d %d %d %d %d %d %d %d",mode,IG_VEC(a,0x40),IG_VEC(c,0x40),IG_VEC(c,0x60));
#undef IG_VEC
}
#else
#define trace_aim(a,mode) ((void)0)
#endif
/* Snapshot the optical axis at command time. Project the shoulder onto
   that line so camera lag while strafing cannot offset the whole path. */
struct InsectRay { float x,y,z; };
static bool insect_ray(Word a,struct InsectRay *dir,float *x,float *y,float *z){
    Word m=U(base,0x184d750),cam=m?U(m,0x54):0;
    if(!cam)return false;
    float px=F(cam,0x60),py=F(cam,0x64),pz=F(cam,0x68);
    float dx=px-F(cam,0x40),dy=py-F(cam,0x44),dz=pz-F(cam,0x48);
    float len=wire_length(dx,dy,dz);
    if(!(len>.001f&&__builtin_isfinite(len)))return false;
    dx/=len;dy/=len;dz/=len;
    float ax=F(a,0x40),ay=F(a,0x44)+170.f,az=F(a,0x48);
    float depth=(ax-px)*dx+(ay-py)*dy+(az-pz)*dz;
    px+=depth*dx;py+=depth*dy;pz+=depth*dz;
    if(!(wire_length(px-ax,py-ay,pz-az)<300.f))return false;
    *dir=(struct InsectRay){dx,dy,dz};
    *x=px;*y=py;*z=pz;
    return true;
}
#include "w13_glide.inc"
#include "w13_quick.inc"
#include "w13_burst.inc"
/* A regular send goes through 0/4 before GU recomputes its destination
   in 1/0. Commit the target once and retain the ray only for the
   initial departure from the wrist. GU supplies all collision. */
enum { SIGHT_RANGE=1300, SIGHT_JOIN=80, SIGHT_RELEASE=150 };
static struct {
    struct KinLink link;
    float x,y,z,dx,dy,dz;
    bool departure,launched;
} sight;
static void sight_apply(Word k){
    if(!k||sight.link.insect!=k)return;
    Word a=owner;
    if(!a||node!=4146||!bound(a)||blocked()||!same_kin_link(a,&sight.link)){
        sight.link.insect=0;return;
    }
    if(!sight.launched&&!H(k,0x15bc)&&H(k,0x15be)==4)return;
    if(H(k,0x15bc)!=1||H(k,0x15be)>1||B(k,5)>(sight.launched?2:1)){
        sight.link.insect=0;return;
    }
    if(sight.launched)return;
    sight.launched=true;
    if(!sight.departure)sight.link.insect=0;
    F(k,0x15c0)=sight.x;F(k,0x15c4)=sight.y;F(k,0x15c8)=sight.z;
    TRACE("[ig] sight target=%d,%d,%d",(int)sight.x,(int)sight.y,(int)sight.z);
}
static void sight_send(Word a,bool manual,bool held){
    sight.link.insect=0;
    bool wrist=manual&&held&&same_kin_link(a,&windup)&&!H(windup.insect,0x15bc)&&H(windup.insect,0x15be)==3;
    if(!order(a,1)||!manual||!same_kin_link(a,&windup))return;
    struct InsectRay d;
    float x,y,z;
    if(!insect_ray(a,&d,&x,&y,&z))return;
    if(!held){
        if(kin_mark(a,windup.insect))return;
        float flat=wire_length(d.x,0,d.z);
        if(!(flat>.001f))return;
        d.x/=flat;d.y=0;d.z/=flat;
        x=F(a,0x40);y=F(a,0x44)+170.f;z=F(a,0x48);
    }
    trace_aim(a,4146);
    sight.x=x+SIGHT_RANGE*d.x;sight.y=y+SIGHT_RANGE*d.y;sight.z=z+SIGHT_RANGE*d.z;
    sight.dx=d.x;sight.dy=d.y;sight.dz=d.z;
    sight.departure=wrist;sight.launched=false;
    sight.link=windup;
    sight_apply(windup.insect);
}
#include "w13_joint.inc"
static void start_kinsect(Word a,unsigned id,bool manual,bool held){
    if(glide.insect&&!glide_loop(id)&&id!=4211&&id!=4204){
        if(id==4203)glide_back(a);
        stop_glide();
    }
    if(insect_command(id)&&!same_kin_link(a,&windup))return;
    switch(id){
    case 4146:sight_send(a,manual,held);break;
    case 4144:case 3991:case 3993:case 3994:order(a,0);break;
    case 4005:case 4007:case 4009:call_back(a);break;
    case 4226:insect_skill_start(a);break;
    case 4213:
        forget_throw();awake.recall=false;
        order(a,0);break;
    case 4222:case 4221:if(same_kin_link(a,&windup))order(a,0);break;
    case 4200:case 4201:case 4207:case 4209:glide_start(a,id);break;
    }
}
static void insect_step(Word a,float f,float dt){
    if(pair.row)kin_progress(a,f);
    if(pair.joined)kin_reel(a,dt);
    if(node==4213||node==4214||node==4215||node==4216)awake.time+=dt;
    if(node==4215){
        if(f<=20&&H(a,0x1410)>=50&&!blocked())steer(a,intent(a,false),12);
        if(previous<41&&f>=41&&!awake.thrown&&same_kin_link(a,&windup))release_throw(a);
    }
    if(node==4215||node==4216)throw_step(a,dt);
    if(glide.insect)glide_step(a,f,dt);
}
#ifdef IG_TRACE
static void kin_trace(Word a){
    static unsigned last=~0u;
    Word k=local_kinsect(a);
    if(!k)return;
    unsigned state=H(k,0x15bc)|(H(k,0x15be)<<8)|(B(a,0x3350)<<16)|(extracts(a)<<24);
    if(state==last)return;
    last=state;
    TRACE("[ig] kin=%x state=%u/%u stamina=%d carry=%u lights=%u timers=%d/%d/%d pos=%d,%d,%d",k,
        H(k,0x15bc),H(k,0x15be),(int16_t)H(a,0x3340),B(a,0x3350),extracts(a),
        (int)F(a,0x3328),(int)F(a,0x332c),(int)F(a,0x3330),
        (int)F(k,0x40),(int)F(k,0x44),(int)F(k,0x48));
}
#endif
