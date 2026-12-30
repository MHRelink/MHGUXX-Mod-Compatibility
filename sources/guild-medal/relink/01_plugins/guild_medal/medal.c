/* Guild Medal: Savior's Guild Crystal. GU 1.4.0, ARM32 Recomp. */
#include "api.h"
#define VAL(t,p,n) (*(t *)((u8 *)(p)+(n)))
#define PTR(p,n) VAL(u8*,p,n)
#define U(p,n) VAL(u32,p,n)
#define F(p,n) VAL(float,p,n)
#define FN(off,type) ((type)(base+(off)))
#define NOTE(...) forge_log(1,"[GuildMedal] " __VA_ARGS__)
#if TRACE
#define TRACELOG(...) NOTE(__VA_ARGS__)
#else
#define TRACELOG(...) ((void)0)
#endif
void *memcpy(void *d,const void *s,u32 n){u8 *a=d;const u8 *b=s;while(n--)*a++=*b++;return d;}
void *memset(void *d,int v,u32 n){u8 *a=d;while(n--)*a++=(u8)v;return d;}
void __aeabi_memcpy(void *d,const void *s,u32 n){memcpy(d,s,n);}
void __aeabi_memcpy4(void *d,const void *s,u32 n){memcpy(d,s,n);}

typedef u32 (*Draw)(u8 *,u8 *);
typedef u8 *(*Load)(u8 *,u32,const char *,u32);
typedef void (*Unary)(u8 *);
typedef void (*Binary)(u8 *,u8 *);
typedef struct {float x,y,z,w;} V;
typedef struct {V x,y,z,p;} Matrix;
typedef struct {u8 pad[16];Matrix pose;u8 rest[80];} Joint;
_Static_assert(sizeof(Joint)==160,"GU joint stride");
static u32 base,frame,active,tick,draws;
static void *original;
static u8 *arc,*owner,*primary;
static u8 charm[0x1000] __attribute__((aligned(16)));
static bool ready,failed;
static float size=.60f;
static bool enabled=true;
static V vec(float x,float y,float z){return (V){x,y,z,0};}
static V add(V a,V b){return vec(a.x+b.x,a.y+b.y,a.z+b.z);}
static V mul(V a,float s){return vec(a.x*s,a.y*s,a.z*s);}
static V at(Matrix *m,float x,float y,float z){
    return add(m->p,add(mul(m->x,x),add(mul(m->y,y),mul(m->z,z))));
}
static u8 *local(void){
    u8 *manager=PTR(base,0x1885b58),*session=PTR(base,0x188ca48);
    if(!manager||!session||U(session,48)>=4)return NULL;
    u8 *a=PTR(manager,28+4*U(session,48));
    if(!a||U(a,5064)>1||(a[5068]&8)||!PTR(a,5060))return NULL;
    u32 type=PTR(a,5060)[1236];
    return type<15&&type!=5?a:NULL;
}
static bool named(u8 *p,const char *s){
    for(u32 i=0;i<64;i++){
        u8 c=p[i];if(c=='\\')c='/';
        if(c!=s[i])return false;
        if(!c)return true;
    }
    return false;
}
static void release(void){
    if(ready){
        ready=false;
        FN(0x93992c,Unary)(charm);
    }
    if(arc){FN(0x887660,Unary)(arc);arc=NULL;}
    TRACELOG("detached, draws=%u",draws);
    primary=NULL;draws=0;tick=0;
}
static void prepare(void){
    u8 *mgr=PTR(base,0x2126a64);
    if(!mgr||failed||ready)return;
    if(!arc){
        arc=((Load)U(PTR(mgr,0),0x30))(mgr,base+0x2124df0,"arc/forge/guild_medal",1);
        TRACELOG("archive %x", (u32)arc);
        if(!arc){failed=true;NOTE("private ARC unavailable");}
        return;
    }
    if(arc[0x50]&0x50){failed=true;NOTE("ARC load failed");return;}
    if(!(arc[0x50]&1))return;
    u8 **children=VAL(u8**,arc,0x64);
    if(!children)return;
    if(U(arc,0x68)!=4){failed=true;NOTE("unexpected private ARC");return;}
    for(u32 i=0;i<4;i++){
        if(!children[i])return;
        if(children[i][0x50]&0x50){failed=true;NOTE("child %u failed",i);return;}
        if(!(children[i][0x50]&1))return;
    }
    u8 *model=children[3];
    if(!named(model+8,"weapon/gm194/crystal")||U(model,0x68)!=58){
        NOTE("unexpected model %s joints=%u",model+8,U(model,0x68));failed=true;return;
    }
    memset(charm,0,sizeof(charm));
    FN(0x9396a8,Unary)(charm);
    TRACELOG("constructed, vt=%x",U(charm,0)-base);
    FN(0x939da4,Binary)(charm,model);
    if(PTR(charm,0xf0)!=model||U(charm,0x490)!=58||!PTR(charm,0x494)){
        FN(0x93992c,Unary)(charm);failed=true;NOTE("model bind failed");return;
    }
    U(charm,0x214)=0;
    ready=true;
    NOTE("private model ready, 30 physical + 28 glow joints");
}

/* Settings index only. local() still rejects the reserved game type. */
#define FOLDSTRING_SLOT 5u
static u32 current=15;
#include "ribbon.h"
#include "settings.h"
static u32 draw(u8 *model,u8 *ctx){
    u32 result=((Draw)original)(model,ctx);
    if(model!=primary||!ready||!enabled||current>=15||(hidden&(1u<<current))||
       PTR(model,48)!=owner||local()!=owner||!PTR(model,0xf0)||
       !PTR(model,0x494)||!U(model,0x490)||ctx[0x168]==9||F(model,0x158)<=0)return result;
    Matrix *hand=&VAL(Joint*,model,0x494)[0].pose;
    if(current==FOLDSTRING_SLOT){
        /* In bow mode the primary becomes an arrow. The bow root alone
         * is also active for the stowed accessory, so check the limb. */
        u8 *bow=PTR(owner,9124);
        if(bow&&PTR(bow,48)==owner&&PTR(bow,0xf0)&&
           named(PTR(bow,0xf0)+8,"weapon/foldstring/bow")&&
           U(bow,0x490)>=2&&PTR(bow,0x494)){
            Joint *j=VAL(Joint*,bow,0x494);
            if(dot(j[0].pose.x,j[0].pose.x)>.25f&&dot(j[1].pose.x,j[1].pose.x)>.25f)
                hand=&j[0].pose;
        }
    }
#if TRACE
    static u32 passes;
    if(ctx[0x168]<32 && !(passes&(1u<<ctx[0x168]))){
        passes|=1u<<ctx[0x168];NOTE("render pass %u",ctx[0x168]);
    }
#endif
    if(tick!=frame){
        if(!pose(hand))return result;
        tick=frame;
        draws++;
#if TRACE
        if(draws<=4||draws%120==0){
            NOTE("draw %u frame=%u pass=%u mode=%u type=%u path=%s",draws,frame,ctx[0x168],U(owner,5064),PTR(owner,5060)[1236],PTR(model,0xf0)+8);
            NOTE("pose %d %d %d X %d %d %d Y %d %d %d Z %d %d %d",(int)hand->p.x,(int)hand->p.y,(int)hand->p.z,
                (int)(hand->x.x*100),(int)(hand->x.y*100),(int)(hand->x.z*100),
                (int)(hand->y.x*100),(int)(hand->y.y*100),(int)(hand->y.z*100),
                (int)(hand->z.x*100),(int)(hand->z.y*100),(int)(hand->z.z*100));
        }
#endif
    }
    F(charm,0x158)=F(model,0x158);
    FN(0x93b124,Draw)(charm,ctx);
    return result;
}
PUBLIC void forge_onLoad(PluginInitParam *p){
    p->major=1;p->minor=5;p->patch=1;
    const char name[]="Guild Medal - Savior's Guild Crystal";
    memcpy(p->name,name,sizeof(name));
}
PUBLIC void forge_onInit(void){
    base=forge_mem_getMainTextAddr();
    if(!base||forge_mem_getMainRodataAddr()-base!=0x13f2000||U(base,0x539da4)!=0xe92d4830||
       U(base,0x9396a8)!=0xe92d41f0||U(base,0x939da4)!=0xe92d4ff0||U(base,0x93b124)!=0xe92d4830){
        NOTE("unsupported executable or draw hook occupied");return;
    }
    forge_hook_create((void *)(base+0x539da4),(void*)draw,&original);
    if(!original){NOTE("draw hook unavailable");return;}
    active=1;NOTE("1.2.1 ready");
}
PUBLIC void forge_onUpdate(float dt){
    step=dt>0&&dt<=4?clamp(dt,.2f,2.f):1.f;
    if(!active)return;
    frame++;
    u8 *a=local();
    if(request){request=0;preferences(true);}
    else if(a&&loads<4&&(!loads||frame%120==0)){loads++;preferences(false);}
    if(owner!=a){
        if(owner)release();
        owner=a;failed=false;
        TRACELOG("actor %x frame=%u",(u32)a,frame);
    }
    current=a?PTR(a,5060)[1236]:15;
    if(!a)return;
    u8 *part=PTR(a,9120);
    if(primary!=part)tick=0;
    primary=part;
    if(!part||PTR(part,48)!=a||!PTR(part,0xf0))return;
    if(named(PTR(part,0xf0)+8,"weapon/foldstring/blade"))current=FOLDSTRING_SLOT;
    if(enabled&&current<15&&!(hidden&(1u<<current)))prepare();
}
PUBLIC void forge_onImGuiRender(void){
    if(active)user_interface();
}
