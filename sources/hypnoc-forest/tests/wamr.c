// Load the exact release module with Relink's vendored WebAssembly interpreter.
// The game-specific services below are test doubles, with byte-accurate inputs.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "runtime_mod_scene.h"
#include "mod_native_monster.h"
#include "wasm_export.h"

#ifdef FZ_UNIFIED
#define MODULE_FILE "fz-monters.wasm"
#define DRAW_CALLBACK "draw_combat"
static uint32_t pcm_pages[4], stored;
#else
#define MODULE_FILE "mod.wasm"
#define DRAW_CALLBACK "draw_mist"
#endif

static wasm_module_inst_t inst;
static wasm_exec_env_t env;
static wasm_function_inst_t think;
static uint32_t exchange, samples, launches, flights, plays, stops, active, calls;
static unsigned area=7, hp=10000, moves, request, confirmed, arrived, stale;
static RmMonsterCombatV1 report;
static RmSceneFrame frame;
static uint8_t *read_all(const char *path,uint32_t *size) {
    FILE *f=fopen(path,"rb");assert(f);
    assert(fseek(f,0,SEEK_END)==0);
    long n=ftell(f);
    assert(n>0 && n<8*1024*1024);
    rewind(f);
    uint8_t *data=malloc(n);
    assert(data && fread(data,1,n,f)==(size_t)n && !fclose(f));
    *size=(uint32_t)n;return data;
}
static void *memory(uint32_t addr,uint32_t size) {
    assert(addr && wasm_runtime_validate_app_addr(inst,addr,size));
    void *ptr=wasm_runtime_addr_app_to_native(inst,addr);
    assert(ptr);return ptr;
}
static int matches(uint64_t p,uint64_t n,const char *text) {
    return n==strlen(text) && !memcmp(memory(p,n),text,n);
}
static void asset(wasm_exec_env_t e,uint64_t *a) {
#ifdef FZ_UNIFIED
    const char *names[]={"voice.pcm","em140.pcm","em150_0.pcm","em150_1.pcm",
                         "silver.bin","frost.bin","silver.rgba","frost.rgba"};
    for(unsigned i=0;i<sizeof names/sizeof *names;i++) {
        if(!matches(a[0],a[1],names[i]))continue;
        uint32_t n;
        uint8_t *raw=read_all(names[i],&n);
        assert(n<a[3]);
        memcpy(memory(a[2],a[3]),raw,n);free(raw);
        if(i<4)pcm_pages[i]=n/2;
        if(i==0)samples=n/2;
        a[0]=n;
        return;
    }
    assert(0 && "unexpected asset");
#else
    assert(matches(a[0],a[1],"voice.pcm"));
    uint32_t n;uint8_t *raw=read_all("voice.pcm",&n);
    assert(a[3]==n+2 && n%2==0);
    memcpy(memory(a[2],n+2),raw,n);free(raw);
    samples=n/2;a[0]=n;
#endif
}
static void pcm(wasm_exec_env_t e,uint64_t *a) {
    uint32_t *p=memory(a[0],52);assert(p[0]==52);
#ifdef FZ_UNIFIED
    if (p[1]==1) {
        assert(p[4]<4 && !(stored&(1u<<p[4])) && p[6] && p[6]==pcm_pages[p[4]]);
        memory(p[12],p[6]*2);
        stored|=1u<<p[4];
    }
#else
    if (p[1]==1) {assert(p[6]==samples);memory(p[12],samples*2);}
#endif
    else if(p[1]==2){
        assert(!p[4]);
        assert(p[2] && p[6] && p[5]+p[6]<=samples && p[7]==48000);
        float gain;memcpy(&gain,&p[8],4);
        assert(gain>0 && gain<=.31f && p[8]==p[9]);
        plays++;
    }
    else {assert(p[1]==3);stops++;}
    a[0]=0;
}
static void event(wasm_exec_env_t e,uint64_t *a) {
    assert(matches(a[0],a[1],"host.frame") && matches(a[3],a[4],DRAW_CALLBACK));
    a[0]=1;
}
static void submit(wasm_exec_env_t e,uint64_t *a) {
    uint32_t n;uint8_t *raw=read_all("content.json",&n);
    assert(n==a[1] && !memcmp(raw,memory(a[0],n),n));free(raw);
    exchange=a[2];assert(!(exchange&3));memory(exchange,sizeof(RmMonsterExchangeV2));
    a[0]=0;
}
static void message(wasm_exec_env_t e,uint64_t *a) {
    assert(!a[0]);
    if(matches(a[1],a[2],"em174_00: active"))active|=1;
    if(matches(a[1],a[2],"em174_01: active"))active|=2;
    if(matches(a[1],a[2],"em174_02: active"))active|=4;
    if(matches(a[1],a[2],"forest: request accepted"))confirmed++;
    if(matches(a[1],a[2],"forest: arrived 4"))arrived++;
}
static void roster(wasm_exec_env_t e,uint64_t *a) {
    const RmMonsterExchangeV2 *x=memory(exchange,sizeof *x);
    const RmMonsterFrameV1 *f=&x->view.base;
    RmMonsterWorldV1 *w=memory(a[0],sizeof *w);
    assert(w->version==1 && w->size==sizeof *w && !w->instance && !w->count);
    w->instance=f->instance;w->count=w->hunters=1;w->set_id=51;w->revision=2;
    w->flags=request?RM_WORLD_RELOCATE_REQUESTED:0;
    w->roster[0]=(RmMonsterMemberV1){.species=f->species,.hp=hp,.max_hp=10000,.slot=8,.local=1,.area=area,
        .set_id=51,.revision=stale?1:2,.action=f->action};
    a[0]=0;
}
static void unavailable(wasm_exec_env_t e,uint64_t *a){a[0]=UINT32_MAX;}
static void ok(wasm_exec_env_t e,uint64_t *a){a[0]=0;}
static void combat(wasm_exec_env_t e,uint64_t *a){
    const RmMonsterExchangeV2 *x=memory(exchange,sizeof *x);
    RmMonsterCombatV1 *r=memory(a[0],sizeof *r);
    assert(r->size==sizeof *r && r->version==1 && !r->instance);
    assert(!(x->view.base.flags&(RM_MONSTER_SLAIN|RM_MONSTER_SUSPEND|RM_MONSTER_RETIRED)));
    report.size=sizeof *r;report.version=1;report.instance=x->view.base.instance;
    *r=report;
    report=(RmMonsterCombatV1){.part=255,.secondary=255,.last_part=255};
    a[0]=0;
}
static void atlas(wasm_exec_env_t e,uint64_t *a){
#ifdef FZ_UNIFIED
    assert(a[0]==1024 && a[1]==2048 && a[3]==4*1024*2048);
#else
    assert(a[0]==256 && a[1]==256 && a[3]==4*256*256);
#endif
    RmSceneAtlasV1 im={sizeof im,1,a[0],a[1],a[3],memory(a[2],a[3])};
    assert(!rm_scene_register(&frame,7,&im));
    assert(frame.images==1 && frame.image[0].pixels!=im.rgba && !memcmp(frame.image[0].pixels,im.rgba,im.bytes));
    a[0]=0;
}
static void scene(wasm_exec_env_t e,uint64_t *a){
    assert(a[0]==RM_SCENE_TEXTURED_V1 && a[2]==36);
    RmSceneBatchV1 batch={sizeof batch,1,a[0],a[2],memory(a[1],a[2]*sizeof(RmSceneVertexV1))};
    assert(!rm_scene_append(&frame,7,&batch));
    assert(frame.draws[frame.count-1].atlas==1);
    a[0]=0;
}
static void pose(wasm_exec_env_t e,uint64_t *a){
    const RmMonsterExchangeV2 *x=memory(exchange,sizeof *x);
    RmMonsterPoseV1 *p=memory(a[0],sizeof *p);
    *p=(RmMonsterPoseV1){.size=sizeof *p,.version=1,.instance=x->view.base.instance,.flags=RM_POSE_CAMERA_V1,
        .joint_count=1,.joint_mask={1,0},.near_z=1,.far_z=5000,.aspect=1.7f,.fov=55,.eye={0,0,-500},.up={0,1,0},
        .joint={{{1,0,0},{0,1,0},{0,0,1},{10,20,30}}}};
    a[0]=0;
}
static void action(wasm_exec_env_t e,uint64_t *a){
    RmMonsterActionV1 *p=memory(a[0],sizeof *p);
    assert(p->size==sizeof *p && p->version==1);
    if (p->kind==RM_ACTION_LAUNCH){
        assert(p->data.attack.row==14 && p->data.attack.radius==150);
        launches++;
    } else if (p->kind==RM_ACTION_TARGET) {
        assert(!p->slot && p->data.target.mode==RM_TARGET_LOCK && !p->data.target.hunter);
    } else if (p->kind==RM_ACTION_RELOCATE) {
        const RmMonsterExchangeV2 *x=memory(exchange,sizeof *x);
        assert(p->slot==8 && p->data.relocate.species==x->view.base.species);
        assert(p->data.relocate.set_id==51 && p->data.relocate.revision==2 && p->data.relocate.area==4);
        assert(!stale && !request && area==7);
        moves++;request=1;
    } else {
        assert(p->kind==RM_ACTION_FLIGHT);
        const float *v=p->data.flight.velocity;
        assert(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]<=96*96);
        flights++;
    }
    a[0]=0;
}
static NativeSymbol imports[]={
#ifdef FZ_UNIFIED
    {"rm_setting_bool",ok,NULL,NULL},{"rm_config_get_bool",ok,NULL,NULL},
#endif
    {"rm_asset_read",asset,NULL,NULL},{"rm_event_add",event,NULL,NULL},{"rm_log",message,NULL,NULL},
    {"rm_pcm_v1",pcm,"(i)i",NULL},{"rm_register_monsters_v2",submit,"(iii)i",NULL},
    {"rm_monster_action_v1",action,"(i)i",NULL},{"rm_monster_action_state_v1",ok,"(ii)i",NULL},
    {"rm_monster_pose_v1",pose,"(i)i",NULL},{"rm_monster_trace_v1",unavailable,"(ii)i",NULL},
    {"rm_monster_combat_v1",combat,"(i)i",NULL},
    {"rm_monster_world_v1",roster,"(i)i",NULL},
    {"rm_scene_atlas_v1",atlas,"(iiii)i",NULL},{"rm_scene_submit_v1",scene,"(iiif)i",NULL}
};
static uint32_t tick(uint32_t sid,uint32_t move,uint32_t flags,float sample,uint32_t marker,uint32_t sig) {
    RmMonsterExchangeV2 *x=memory(exchange,sizeof *x);
    *x=(RmMonsterExchangeV2){.view={.size=sizeof(RmMonsterViewV2),.version=2,.joint_mask=1,.signals=sig,
        .base={.size=sizeof(RmMonsterFrameV1),.version=1,.instance=sid+7,.species=sid,.flags=flags,
               .area=area,.move=move,.clip=move,.sample=sample,.delta=1,.distance=1200,.markers=marker,
               .action=896+(move>126?126:move),.hp=hp,.max_hp=10000}}};
    uint32_t a=exchange;
    assert(wasm_runtime_call_wasm(env,think,1,&a));
    calls++;
    return a;
}
int main(void){
    _Static_assert(sizeof(RmMonsterExchangeV2)==500,"Relink exchange ABI");
    _Static_assert(sizeof(RmMonsterWorldV1)==1356,"Relink world ABI");
    _Static_assert(sizeof(RmMonsterCombatV1)==72,"Relink combat ABI");
    assert(wasm_runtime_init());
    assert(wasm_runtime_register_natives_raw("rm",imports,sizeof imports/sizeof *imports));
    char error[512]={0};
    uint32_t n;
    uint8_t *code=read_all(MODULE_FILE,&n);
    wasm_module_t module=wasm_runtime_load(code,n,error,sizeof error);
    if(!module){fprintf(stderr,"%s\n",error);return 1;}
    inst=wasm_runtime_instantiate(module,65536,65536,error,sizeof error);
    if(!inst){fprintf(stderr,"%s\n",error);return 1;}
    env=wasm_runtime_create_exec_env(inst,65536);
    wasm_function_inst_t init=wasm_runtime_lookup_function(inst,"rmod_init");
    think=wasm_runtime_lookup_function(inst,"rmod_monster_think_v2");
    wasm_function_inst_t draw=wasm_runtime_lookup_function(inst,DRAW_CALLBACK);
    assert(env && init && think && draw);
    uint32_t a=99;
    assert(wasm_runtime_call_wasm(env,init,0,&a) && a==0 && exchange && samples);
#ifdef FZ_UNIFIED
    assert(stored==15);
    assert(!wasm_runtime_lookup_function(inst,"draw_mist"));
    assert(!wasm_runtime_lookup_function(inst,"draw_silver"));
    assert(!wasm_runtime_lookup_function(inst,"draw_frost"));
#endif
    for(int round=0;round<10;round++){
        for(uint32_t s=174;s<=686;s+=256){
            assert(tick(s,1,517,0,0,0)==UINT32_MAX);
            assert(tick(s,1,4,2,0,0)!=UINT32_MAX);
            assert(tick(s,108,4,108,1,0)==UINT32_MAX);
        }
        a=1;assert(wasm_runtime_call_wasm(env,draw,1,&a));
        assert(frame.count==3 && frame.used==108);
        frame.count=frame.used=0;
        for(int i=0;i<=138;i++)assert(tick(686,120,i?4:5,i,0,0)==UINT32_MAX);
        assert(tick(686,121,4,19,0,RM_MONSTER_LANDED)==122);
        assert(tick(686,122,5,0,0,0)==UINT32_MAX);
        assert(tick(686,122,4,42,0,0)==126);
        for(uint32_t s=174;s<=686;s+=256)assert(tick(s,68,128,0,0,0)==UINT32_MAX);
    }
    assert(launches==30 && flights>700 && plays==70 && active==7 && stops==30);
    const unsigned limit[]={400,450,450,600,600,350,400,350};
    const unsigned poses[]={64,61,62,160,161,64,60,63};
    for(uint32_t s=174;s<=686;s+=256){
        const RmMonsterExchangeV2 *x=memory(exchange,sizeof *x);
        for(unsigned i=0;i<8;i++){
            assert(tick(s,1,517,0,0,0)==UINT32_MAX);
            report.hits=1;report.last_part=i;report.accepted[i]=limit[i]-1;
            assert(tick(s,36,4,16,0,0)==UINT32_MAX);
            report.hits=1;report.last_part=i;report.accepted[i]=1;
            assert(tick(s,36,4,17,0,0)==poses[i]);
            assert(tick(s,poses[i],5,0,0,0)==UINT32_MAX);
            assert(tick(s,poses[i],6,300,0,0)==UINT32_MAX);
            assert(tick(s,1,128,0,0,0)==UINT32_MAX);
        }
        assert(tick(s,1,517,0,0,0)==UINT32_MAX);
        report.flags=RM_COMBAT_REACTION;report.reaction=14;report.part=5;report.secondary=4;
        assert(tick(s,66,33,0,0,0)==UINT32_MAX);
        assert((x->control.flags&RM_CONTROL_REACTION) && x->control.reaction_move==161);
        hp=0;
        for(unsigned i=0;i<3;i++){
            assert(tick(s,68,64+!i,i,0,0)==UINT32_MAX);
            assert(x->control.gate_mask==0x4000 && x->control.gate_set==0x4000 && !x->control.draw_mask);
        }
        assert(tick(s,68,128,0,0,0)==UINT32_MAX);
        hp=10000;
    }
    puts("PASS: WAMR, 24 stagger thresholds, GU reaction overrides and 3 persistent corpse gates");
    hp=4000;
    for(uint32_t s=174;s<=686;s+=256){
        area=7;request=0;stale=1;
        assert(tick(s,1,517,0,0,0)==UINT32_MAX);
        for(int j=0;j<1798;j++)tick(s,36,4,10,0,0);
        assert(tick(s,1,4,2,0,0)!=165 && !request);
        stale=0;
        for(int j=0;j<599;j++)tick(s,36,4,10,0,0);
        assert(tick(s,1,4,2,0,0)==165 && request);
        tick(s,165,5,0,0,0);assert(confirmed==moves);
        tick(s,165,1024,0,0,0);
        area=4;request=0;
        tick(s,1,261,0,0,0);assert(arrived==moves);
        tick(s,1,128,0,0,0);
    }
    assert(moves==3 && arrived==3);
    rm_scene_free_images(&frame);
    wasm_runtime_destroy_exec_env(env);
    wasm_runtime_deinstantiate(inst);
    wasm_runtime_unload(module);
    wasm_runtime_destroy();free(code);
    printf("PASS: WAMR ABI, 10 cycles, %u callbacks, %u shots, %u flight commands, PCM, %u route handoffs, Relink atlas + scene queue\n",calls,launches,flights,moves);
    return 0;
}
