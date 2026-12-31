/* GU 1.4.0, Relink Runtime Mods API 1. All offsets are main-text relative. */
#include "rmod_wasm.h"
#include <stdint.h>
#include <stdbool.h>
typedef uint32_t U;
typedef struct {U offset,entry,ordinal;} Request;
typedef struct {U offset,entry;} Site;
#include "link.h"
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
#define STR(a) a,(sizeof(a)-1)
#define OUT(s) rm_log(1,STR(s))
#define REQUIRE(x) do{if(!(x))return stop(__LINE__,at);}while(0)
extern U controller[];
static U game,arena;
static int running;
static Site routes[LEN(sites)];
static U stamps[LEN(sites)];
_Static_assert(LEN(sites)==36 && LEN(expected)==36 && LEN(setups)==8,"controller layout");
enum {RUG=0xf8100000u, APP=0xb8692c, LDR_PC=0xe51ff004u};
static int stop(U line,U where){
    char msg[]="frontier-five stopped, line 00000000, location 00000000";
    for(int i=0;i<8;++i){
        msg[35-i]="0123456789abcdef"[line&15];line>>=4;
        msg[sizeof(msg)-2-i]="0123456789abcdef"[where&15];where>>=4;
    }
    rm_log(3,STR(msg));running=-1;
    return -1;
}
static bool read_guest(U p,void *data,U n){return rm_guest_read_bytes(p,data,n)==0;}
static bool write_guest(U p,const void *data,U n){return rm_guest_write_bytes(p,data,n)==0;}
static bool shared(U off){
    return off==0x268818||off==0x308b3c;
}
static int install(void){
    U at=RUG;
    U host[9];
    REQUIRE(read_guest(RUG,host,sizeof host) && host[0]==0x31475552 && host[5]==0 &&
            host[3]<=0xf9000000u && host[4]<host[3] &&
            host[1]>=RUG+sizeof host && host[1]<host[4] && host[2]>=RUG+sizeof host && host[2]<host[4] &&
            host[6]>=RUG+sizeof host && host[6]<host[4] && !(host[6]&3));
    U words[LEN(sites)][2];
    for(U i=0;i<LEN(sites);i++){
        at=sites[i];
        REQUIRE(read_guest(game+at,words[i],8));
        REQUIRE((words[i][0]*0x9e3779b1u^words[i][1])==gates[i]);
    }
    arena=rm_guest_alloc(ARM_SIZE+LEN(sites)*20);
    REQUIRE(arena>=65536 && arena!=UINT32_MAX && !(arena&3));
    for(U i=0;i<LEN(internal);++i)controller[internal[i]/4]+=arena;
    for(U i=0;i<LEN(retail);++i)controller[retail[i]/4]+=game;
    for(U pos=0;pos<ARM_SIZE;pos+=4096){
        U n=ARM_SIZE-pos;
        REQUIRE(write_guest(arena+pos,controller+pos/4,n>4096?4096:n));
    }
    for(U i=0;i<LEN(sites);++i){
        at=sites[i];
        U previous=arena+ARM_SIZE+i*20;
        if(shared(at)){
            previous=arena+((at==0x268818||at==0x308b3c)?GU_FORWARD:GU_NONE);
        }else{
            /* Replay the two verified instructions with the actual GU stack,
             * LR and VFP registers. Only the roll entry uses a PC literal. */
            U back[]={words[i][0],words[i][1],LDR_PC,game+at+8,0};
            if(at==0x2acfa4) REQUIRE(read_guest(game+at+16,back+4,4));
            REQUIRE(write_guest(previous,back,sizeof back));
        }
        routes[i]=(Site){at,previous};
    }
    U s=rm_guest_exec(arena+GU_PREPARE,game,host[6],0,0,0,0,0,0);
    at=s;
    REQUIRE(s>=arena && s<arena+ARM_SIZE);
    REQUIRE(write_guest(s+24,routes,sizeof routes));
    for(U i=0;i<LEN(setups);++i){
        at=i+1;
        REQUIRE(!rm_guest_exec(arena+GU_BIND,i+1,arena+setups[i],0,0,0,0,0,0));
    }
    U header[6];
    Request calls[LEN(expected)];
    REQUIRE(read_guest(s,header,sizeof header));
    REQUIRE(read_guest(s+24,routes,sizeof routes));
    REQUIRE(read_guest(s+24+sizeof routes,calls,sizeof calls));
    for(U i=0;i<header[4]&&i<32;i++){
        char message[240];
        REQUIRE(read_guest(s+24+sizeof routes+sizeof calls+244*i+4,message,sizeof message));
        U n=0;while(n<sizeof message&&message[n])n++;
        if(n)rm_log(1,message,n);
    }
    at=header[2];
    REQUIRE(header[0]==1&&header[1]==0&&header[2]==LEN(expected)&&header[3]==LEN(sites)&&header[5]==LEN(setups));
    for(U i=0;i<LEN(expected);++i){
        at=calls[i].offset;
        REQUIRE(calls[i].offset==expected[i].offset && calls[i].entry==arena+expected[i].entry && calls[i].ordinal==expected[i].ordinal);
    }
    for(U i=0;i<LEN(sites);++i){
        at=sites[i];
        U p=0;
        for(U j=0;j<LEN(expected);++j)if(expected[j].offset==at)p=expected[j].entry;
        REQUIRE(p&&routes[i].offset==at&&routes[i].entry==arena+p);
    }
    for(U i=0;i<LEN(sites);i++){
        at=sites[i];
        if(shared(at))continue;
        U jump[]={LDR_PC,routes[i].entry};
        int token=rm_patch_add(game+at,jump,8,STR("frontier-five: controller"));
        if(token<1){
            while(i){--i;if(stamps[i])rm_patch_remove(stamps[i]);}
            rm_patch_remove(cb);
            return stop(__LINE__,at);
        }
        stamps[i]=token;
    }
    running=1;
    OUT("frontier-five: 8 source controllers bound, 36 requests at 36 sites");
    return 0;
}
RM_EXPORT("frontier_start") void start(int call){
    (void)call;
    if(!running)install();
}
/* These two original handlers either finish the action with zero, or
 * tail-call the next owner with the same arguments. Keep RM in charge. */
static void select_or_pass(int call,U i){
    if(running!=1){rm_call_next(call);return;}
    U result=rm_guest_exec(routes[i].entry,rm_call_arg(call,0),rm_call_arg(call,1),0,0,0,0,0,0);
    if(result==0)rm_call_skip(call,0);else rm_call_next(call);
}
RM_EXPORT("frontier_style") void style(int c){select_or_pass(c,SITE_268818);}
RM_EXPORT("frontier_switch") void switch_motion(int c){select_or_pass(c,SITE_308B3C);}
RM_EXPORT("rmod_init") int rmod_init(void){
    game=rm_game_base();
    U at=0;
    REQUIRE(game);
#define BIND(addr,phase,priority,fn) do{at=(addr);REQUIRE(rm_hook_add_addr(game+at,phase,priority,STR(fn),0)>0);}while(0)
    BIND(APP,RM_BEFORE,30,"frontier_start");
    BIND(0x268818,RM_AROUND,-1000000,"frontier_style");
    BIND(0x308b3c,RM_AROUND,-50,"frontier_switch");
#undef BIND
    extern int register_styles(void),register_particles(void);
    REQUIRE(register_particles());
    return register_styles();
}
