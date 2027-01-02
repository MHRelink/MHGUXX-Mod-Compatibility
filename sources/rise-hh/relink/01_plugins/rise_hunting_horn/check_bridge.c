/* Host-only synthetic chain. Compile the around and guest continuation
   directly from native.c against the selected production SDK. */
#include "mod_native.h"
#include "pace_rules.h"
#include <assert.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
typedef RmGuestFrame Cpu;
static RmCallArmFn arm;
static RmCallOriginFn call_origin;
static RmF32GetFn float_arg;
static RmF32SetFn set_float_arg;
static uint32_t base_arm=0x8200000;
enum { ENTRY_hh_walk_back=0x1124 };
#include "../rise_common/trio_owner.h"
#include "test_bridge.h"
struct RmCallHandle {
    uint32_t site,actor,n,debit,ret;
    int reject,called,edited,via,inner;
    float v,other,expected;
};
static uint32_t game(const RmHostApi *api){return 0x200000;}
static int origin(const RmHostApi *api,RmCallHandle *c,RmCallOrigin *o){
    assert(o->size==sizeof *o&&o->version==1);
    o->entry_lr=c->site;
    return c->reject==1?-1:0;
}
static int getf(const RmHostApi *api,RmCallHandle *c,RmF32 *v){
    assert(v->size==sizeof *v&&v->version==1&&v->target==RM_FP_ARGUMENT&&!v->index);
    v->value=c->v;
    return c->reject==2?-1:0;
}
static int setf(const RmHostApi *api,RmCallHandle *c,const RmF32 *v){
    assert(v->size==sizeof *v&&v->version==1&&v->target==RM_FP_ARGUMENT&&!v->index);
    assert(!c->called&&!c->edited++);
    if(c->reject==3)return -1;
    c->v=v->value;
    return 0;
}
static int next(const RmHostApi *api,RmCallHandle *c){
    assert(!c->called++&&c->other==37.25f);
    assert(fabsf(c->v-c->expected)<.0001f);
    c->ret=0x98abcdef;
    if(c->inner){
        Chain *saved=active;
        RmCallHandle inner={.site=game(api)+0x2e7368,.actor=0x123456,.n=11,
                             .v=.75f,.other=37.25f,.expected=0.f};
        around_arm(&inner,api,hooks+1);
        assert(saved==active&&inner.called==1&&inner.via==1&&inner.ret==0x98abcdef);
    }
    return 0;
}
static int result(const RmHostApi *api,RmCallHandle *c,uint32_t *ret){*ret=c->ret;return 0;}
static int arg(const RmHostApi *api,RmCallHandle *c,int slot,uint32_t *v){
    assert(!slot);
    *v=c->actor;
    return c->reject==4?-1:0;
}
static int fake_arm(const RmHostApi *api,RmCallHandle *c,const RmArmEntry *spec){
    assert(active&&active->b->entry==spec->entry&&!c->via++);
    if(c->reject==5)return -1;
    Cpu f={0};
    f.r[0]=c->actor+(c->reject==6);f.r[1]=c->n;f.r[2]=c->debit;f.r[3]=0xaabbccdd;
    assert(next_arm(api,active->b,&f)==RM_GUEST_RETURN);
    assert(f.r[0]==0x98abcdef&&f.r[1]==c->n&&f.r[2]==c->debit&&f.r[3]==0xaabbccdd);
    assert(next_arm(api,active->b,&f)==RM_GUEST_ORIGINAL);
    return 0;
}
static void attempt(unsigned pc,int edit,float value,unsigned action,unsigned tenths,
                    float expected,int reject,int called,int inner){
    const RmHostApi api={.call_arg=arg,.call_next=next,.call_result=result,.game_base=game};
    RmCallHandle c={.site=pc+game(&api),.actor=0x4567,.n=action,.debit=tenths,.reject=reject,
                     .v=value,.other=37.25f,.expected=expected,.inner=inner};
    unsigned i=edit==KEEP_ARGS?(pc==0x955c84?2:3):(edit==PACE_PUSH);
    around_arm(&c,&api,hooks+i);
    assert(!active&&c.via==called&&c.called==1&&c.ret==0x98abcdef);
}

// The camera calls never replace GU. A successful ARM entry that
// returns before invoking its continuation must not strand the chain.
static int camera_arm(const RmHostApi *api,RmCallHandle *call,const RmArmEntry *spec){
    assert(active&&active->call==call&&!active->called);
    unsigned mode=call->reject;
    if(mode&1){
        Cpu c={0};
        assert(next_arm(api,active->b,&c)==RM_GUEST_RETURN);
        assert(c.r[0]==0x98abcdef);
    }
    return (mode&2)?-1:0;
}
static void camera_chain(void){
    const RmHostApi host_api={.call_next=next,.call_result=result};
    RmCallArmFn saved=arm;
    arm=camera_arm;
    const uint32_t sites[]={0x21a90,0x22350,0x2e846c};
    for(unsigned i=0;i<3;i++)for(int mode=0;mode<4;mode++){
        Binding b={.site=sites[i],.entry=37,.edit=edited_register(sites[i])};
        RmCallHandle call={.other=37.25f};
        call.reject=mode;
        around_arm(&call,&host_api,&b);
        assert(!active&&call.called==(i<2||mode!=0));
    }
    arm=saved;
    puts("Camera start/end forwarded once with and without guest continuation or entry failure. Explicit floor handling preserved.");
}
int main(void){
    camera_chain();
    arm=fake_arm;call_origin=origin;float_arg=getf;set_float_arg=setf;
    hooks[used++]=(Binding){.entry=555,.edit=edited_register(0x2a5ce4)};
    hooks[used++]=(Binding){.entry=777,.edit=edited_register(0x28015c)};
    assert(used==2&&hooks[0].edit==PACE_FEE&&hooks[1].edit==PACE_PUSH);
    hooks[used++]=(Binding){.entry=778,.edit=edited_register(0x955c84)};
    hooks[used++]=(Binding){.entry=779,.edit=edited_register(0x956aa0)};
    assert(hooks[2].edit==KEEP_ARGS&&hooks[3].edit==KEEP_ARGS&&HOOK_COUNT==26);
    attempt(0x955c84,KEEP_ARGS,17.f,0x1004,0x234,17.f,0,1,1);
    attempt(0x956aa0,KEEP_ARGS,-4.f,0x3005,0x678,-4.f,0,1,0);
    attempt(0x956aa0,KEEP_ARGS,-4.f,0x3005,0x678,-4.f,5,1,0);
    attempt(0x2e77c0,PACE_FEE,-.5f,2,2,-.2f,0,1,1);
    attempt(0x2e77c0,PACE_FEE,-.5f,15,8,-.8f,0,1,0);
    attempt(0x2e77c0,PACE_FEE,-.5f,2,0,0,0,1,0);
    attempt(0x2e735c,PACE_FEE,-.5f,11,2,-.2f,0,1,0);
    attempt(0x2e695c,PACE_FEE,-.5f,13,12,-1.2f,0,1,0);
    attempt(0x2e6940,PACE_FEE,-1.f,13,12,-1.2f,0,1,0);
    attempt(0x2e6b24,PACE_FEE,-.5f,13,12,-.6f,0,1,0);
    attempt(0x2e6b24,PACE_FEE,0.f,13,12,0.f,0,0,0);
    attempt(0x2e6b24,PACE_FEE,-.3f,13,12,-.3f,0,0,0);
    attempt(0x2e7868,PACE_PUSH,2.5f,2,0,0,0,1,0);
    attempt(0x2e7824,PACE_PUSH,2.5f,15,0,0,0,1,0);
    attempt(0x2e7824,PACE_PUSH,2.5f,13,0,2.5f,0,1,0);
    unsigned ret=base_arm+ENTRY_hh_walk_back-game(0);
    attempt(0x2e6b94,PACE_PUSH,2.5f,13,0,2.5f,0,0,1);
    attempt(0x2e6b94,PACE_PUSH,2.5f,13,1,2.5f,0,0,0);
    attempt(0x2e6b94,PACE_FEE,-.5f,13,2,-.5f,0,0,0);
    attempt(ret,PACE_PUSH,2.5f,13,0,0,0,1,1);
    attempt(ret,PACE_PUSH,2.5f,2,0,2.5f,0,1,0);
    attempt(ret,PACE_PUSH,.75f,13,0,.75f,0,0,0);
    attempt(ret,PACE_PUSH,2.5f,13,0,0,0,1,0);
    attempt(ret+4,PACE_PUSH,2.5f,13,0,2.5f,0,0,0);
    attempt(0x2e77c0,PACE_FEE,-.5f,0,0,-.5f,0,1,0);
    attempt(0x2e77c0,PACE_FEE,-.5f,2,13,-.5f,0,1,0);
    for(int i=1;i<=6;i++)attempt(0x2e77c0,PACE_FEE,-.5f,2,2,-.5f,i,i==3||i>=5,0);
    puts("HH around: real s0 code, native callers, 2e6b94 bypass, private escape, half, no cost, relocation, nested call, actor mismatch, fallback, exactly one next");
}
