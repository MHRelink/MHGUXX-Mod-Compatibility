/* W02/W03 one-shot effects and local PEL readers. */
#include "rmod_wasm.h"
#include <stdbool.h>
#include <stdint.h>
typedef unsigned U;
typedef struct { uint16_t first,count; } Fx;
static U base,actor,scene_key,eq;
static bool bad;
static bool ptr(U v) {return v>=0x10000 && v<0xffff0000;}
static U read_at(U a,int n) {
    U v=0;
    if(!ptr(a)||rm_guest_read_bytes(a,&v,n))bad=true;
    return v;
}
#define W(a) read_at(a,4)
#define H(a) read_at(a,2)
#define B(a) read_at(a,1)
#define call(off,a,b,c,d) ((U)rm_guest_call(base+(off),(a),(b),(c),(d)))


typedef enum { NONE, TOWN, QUEST } Scene;
static Scene local(void) {
    bad=false;
    U q=W(base+0x188ad90),ctl=W(base+0x188ca48),list=W(base+0x1885b58),net=W(base+0x18843f0);
    if(!ptr(q)||!ptr(ctl)||!ptr(list)||(net&&(!ptr(net)||B(net+0x63e))))return NONE;
    U mode=W(ctl+28),state=B(q+80);
    bool town=mode>=2&&mode<=4;
    if(town?(state!=0||B(ctl+76)>7):state!=2)return NONE;
    U i=W(ctl+48);if(i>=4)return NONE;
    U p=W(list+28+4*i);if(!ptr(p)||bad)return NONE;
    U gear=W(p+5060);
    if(!ptr(gear)||(B(p+5068)&13)!=1||(int16_t)H(p+5078)<=0||bad)return NONE;
    if(town&&(W(p+5064)!=1||W(gear+1292)!=p||bad))return NONE;
    U key=town?ctl:q;
    if(actor!=p||eq!=gear||scene_key!=key){actor=p;eq=gear;scene_key=key;}
    return town?TOWN:QUEST;
}
static U load_resource(const char path_name[40],U dti) {
    U manager=W(base+0x2126a64);
    if(!ptr(manager))return 0;
    // GU's manager vtable can point at an ARM branch thunk rather than the loader entry.
    U load=W(W(manager)+48);
    if(load!=base+0xbcad18 && !(load==base+0x3def38&&W(load)==0xea1faf76))return 0;
    if(bad)return 0;
    U path=rm_guest_alloc(40);if(!ptr(path))return 0;
    U res=0;
    if(!rm_guest_write_bytes(path,path_name,40))
        res=call(0xbcad18,manager,base+dti,path,1);
    rm_guest_free(path);
    if(!ptr(res))return 0;
    if((W(res+80)&0x51)==1&&!bad)return res;
    call(0x887660,res,0,0,0);return 0;
}
static U resource(U type,U bank){
    static const char stock[2][40]={"effect\\twinsmod_hm\\particles","effect\\twinsmod_la\\particles"};
    if(type>=2)return type<4&&bank==3?load_resource(stock[type-2],0x1889fdc):0;
    return 0;
}
static bool write_u(U a,U v,int len){return rm_guest_write_bytes(a,&v,len)==0;}
typedef struct { float x,y,z; } Vec;
typedef struct { Vec x;float a;Vec y;float b;Vec z;float c;Vec p;float d; } Bone;
static Vec add(Vec a,Vec b){return (Vec){a.x+b.x,a.y+b.y,a.z+b.z};}
static Vec mul(Vec a,float b){return (Vec){a.x*b,a.y*b,a.z*b};}
static float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static float length(Vec a){return __builtin_sqrtf(dot(a,a));}
static Vec unit(Vec v){float n=length(v);return n>.001f?mul(v,1/n):(Vec){0};}
static bool point(U a,Vec *v){return ptr(a)&&!rm_guest_read_bytes(a,v,12)&&dot(*v,*v)<1.e12f;}
#include "angles.h"
typedef struct {Vec position,angles;} Anchor;
static Anchor world(Vec p,Vec angles){return (Anchor){p,angles};}
static bool direct(U owner,int j,Bone *m){
    if(!ptr(owner)||!W(owner+1172)||!W(owner+1176)||bad)return false;
    U mat=j<0?owner+176:call(0xc1628,owner,j,0,0);
    if(!ptr(mat)||(j>=0&&mat==owner+176))return false;
    return !rm_guest_read_bytes(mat,m,sizeof *m)&&dot(m->p,m->p)<1.e12f&&
           dot(m->x,m->x)<1.e6f&&dot(m->y,m->y)<1.e6f&&dot(m->z,m->z)<1.e6f;
}
static bool set_anchor(U p,const Anchor *a){
    return dot(a->position,a->position)<1.e12f && write_u(p+4,10,4) &&
           write_u(p+12,1,4) && write_u(p+70,3,1) &&
           !rm_guest_write_bytes(p+176,&a->position,12) && !rm_guest_write_bytes(p+32,&a->angles,12);
}
static U submit_fx(U t,const Fx *fx,const Anchor *a){
    if(!fx->count)return 0;
    U mgr=W(base+0x188a0d4);
    if(!ptr(mgr)||!W(base+0x2126f48)||!W(actor+1172)||!W(actor+1176)||bad)return 0;
    U pel=resource(t,3);if(!pel)return 0;
    U h=call(0x3268d8,mgr,pel,0,0);
    call(0x887660,pel,0,0,0);
    if(!ptr(h))return 0;
    U id=W(h+4),sent=0;
    if(id==UINT32_MAX)return 0;
    for(U i=0;!bad&&i<fx->count;i++){
        U u=call(0x3288c4,416,16,0,0);if(!ptr(u))break;
        call(0x328900,u,0,0,0);
        if(set_anchor(u+128,a)&&
           rm_guest_call8(base+0x3267d0,mgr,u,id,1,fx->first+i,0,0,0)==1){
            sent++;
        }else{
            U vt=W(u),destroy=ptr(vt)?W(vt+4):0;
            if(destroy==base+0x328a08)call(0x328a08,u,0,0,0);
        }
    }
    call(0x326c78,mgr,h,0,0);
    return sent;
}
#include "particle.h"
#include "battle_fx.h"
int register_particles(void){
    base=rm_game_base();
    return rm_hook_add_addr(base+0xa9958c,RM_AROUND,3,RM_STR("stock_birth"),0)>0 &&
           rm_hook_add_addr(base+0xa9a280,RM_AFTER,3,RM_STR("stock_advance"),0)>0 &&
           rm_hook_add_addr(base+0xc90380,RM_AROUND,3,RM_STR("stock_draw"),0)>0;
}
