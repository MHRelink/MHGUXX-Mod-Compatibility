/* Native adapter test. No hooks or writes to a running game. */
#include "runtime.c"
#include <assert.h>
struct RmCallHandle {
    uint32_t args[4], writes, reads, continuations;
    uint32_t lr,action,fee,fault,attempt,guest;
    float s0;
};
static int get_arg(const RmHostApi *api,RmCallHandle *call,int index,uint32_t *result){
    assert(index>=0&&index<4);
    call->reads|=1u<<index;
    *result=call->args[index];
    return 0;
}
static int set_arg(const RmHostApi *api,RmCallHandle *call,int index,uint32_t value){
    assert(call->reads==(1u<<index)&&!call->writes&&value!=call->args[index]);
    call->writes|=1u<<index;
    call->args[index]=value;
    return 0;
}
static int forward(const RmHostApi *api,RmCallHandle *call){call->continuations++;return 0;}
static int result(const RmHostApi *api,RmCallHandle *call,uint32_t *ret){*ret=42;return 0;}
/* Simulate another floor query entering the host from call_next().
   Both frames use the same binding, but have independent arguments,
   failover decisions and return values. */
static int floor_result(const RmHostApi *api,RmCallHandle *call,uint32_t *ret){
    assert(active&&active->call==call&&call->continuations==1);
    *ret=0x5420+call->args[3];
    return 0;
}
static int floor_next(const RmHostApi *api,RmCallHandle *call){
    Chain *saved=active;
    assert(saved&&saved->call==call&&!call->continuations++);
    uint32_t depth=call->args[3];
    if(depth){
        RmCallHandle inner={.args={call->args[0],500+depth,620+depth,depth-1},.fault=call->fault};
        around_arm(&inner,api,saved->b);
        assert(active==saved&&inner.guest==1&&inner.continuations==1&&!inner.reads&&!inner.writes);
        assert(inner.args[0]==91&&inner.args[1]==500+depth&&inner.args[2]==620+depth&&inner.args[3]==depth-1);
    }
    return 0;
}
static int floor_callback(const RmHostApi *api,RmCallHandle *call,const RmArmEntry *spec){
    Chain *frame=active;
    assert(frame&&frame->call==call&&!frame->called&&!call->guest++);
    if(!call->args[3]&&call->fault==1)return -1;
    Cpu c={.r={71,72,73,74}};
    assert(next_arm(api,frame->b,&c)==RM_GUEST_RETURN&&c.r[0]==0x5420+call->args[3]);
    assert(active==frame&&frame->called&&c.r[1]==72&&c.r[2]==73&&c.r[3]==74);
    assert(next_arm(api,frame->b,&c)==RM_GUEST_ORIGINAL);
    return !call->args[3]&&call->fault==2?-1:0;
}
static void check_nested_floor(const RmHostApi *api){
    RmHostApi copy=*api;
    copy.call_next=floor_next;copy.call_result=floor_result;
    arm=floor_callback;
    Binding floor={.entry=37,.edit=edited_register(0x2e846c)};
    for(unsigned depth=1;depth<=3;depth++)for(unsigned failure=0;failure<=2;failure++){
        RmCallHandle call={.args={91,92,93,depth},.fault=failure};
        around_arm(&call,&copy,&floor);
        assert(!active&&call.guest==1&&call.continuations==1&&!call.reads&&!call.writes);
        assert(call.args[0]==91&&call.args[1]==92&&call.args[2]==93&&call.args[3]==depth);
    }
    puts("Nested floor: 9 cases, distinct inputs and results, inner failures before/after chaining.");
}
static uint32_t test_base(const RmHostApi *api){return 0x200000;}
static int test_origin(const RmHostApi *api,RmCallHandle *call,RmCallOrigin *out){
    assert(out->size==sizeof *out&&out->version==RM_CALL_ORIGIN_VERSION);
    out->entry_lr=call->lr;
    return call->fault==1;
}
static int test_float(const RmHostApi *api,RmCallHandle *call,RmF32 *out){
    assert(out->target==RM_FP_ARGUMENT&&!out->index&&out->size==sizeof *out&&out->version==1);
    out->value=call->s0;
    return call->fault==2;
}
static int change_float(const RmHostApi *api,RmCallHandle *call,const RmF32 *out){
    assert(!call->attempt++&&out->target==RM_FP_ARGUMENT&&!out->index&&out->value!=call->s0);
    if(call->fault==3)return -1;
    call->s0=out->value;
    return 0;
}
static int walk_callback(const RmHostApi *api,RmCallHandle *call,const RmArmEntry *spec){
    assert(active&&active->call==call&&!call->guest++);
    if(call->fault==4)return -1;
    Cpu c={0};
    c.r[0]=call->args[0]+(call->fault==5?4:0);
    c.r[1]=call->action;c.r[2]=call->fee;c.r[3]=0x11223344;
    assert(next_arm(api,active->b,&c)==RM_GUEST_RETURN&&c.r[0]==42);
    assert(next_arm(api,active->b,&c)==RM_GUEST_ORIGINAL);
    return call->fault==6?-1:0;
}
static void check_pace(const RmHostApi *api){
    call_origin=test_origin;float_arg=test_float;set_float_arg=change_float;arm=walk_callback;
    base_arm=0x69000000;
    const struct {int edit;unsigned pc,n,debit;float gu,out;} sites[]={
        {PACE_FEE,0x2e6940,13,12,-1.f,-1.2f},{PACE_FEE,0x2e6b24,13,12,-.5f,-.6f},
        {PACE_FEE,0x2e695c,13,0,-.5f,0.f},{PACE_FEE,0x2e735c,11,2,-.5f,-.2f},
        {PACE_FEE,0x2e77c0,2,8,-.5f,-.8f},{PACE_FEE,0x2e77c0,15,2,-.5f,-.2f},
        {PACE_PUSH,0x2e7368,11,0,.75f,0.f},{PACE_PUSH,0x2e7824,2,0,2.5f,0.f},
        {PACE_PUSH,0x2e7868,15,0,2.5f,0.f},{PACE_PUSH,0,13,0,2.5f,0.f}};
    unsigned cases=0;
    for(unsigned i=0;i<sizeof sites/sizeof *sites;i++)for(unsigned k=0;k<14;k++){
        Binding binding={.entry=31,.edit=sites[i].edit};
        RmCallHandle call={.args={111,222,333,444},.action=sites[i].n,.fee=sites[i].debit,
            .lr=sites[i].pc?test_base(api)+sites[i].pc:base_arm+ENTRY_hm_walk_back,
            .fault=k,.s0=sites[i].gu};
        if(k==7)call.lr+=64;
        if(k==8)call.action=0;
        if(k==9)call.s0*=.37f;
        if(k==10)call.fee=13;
        if(k==11)call.lr=test_base(api)+0x2e6b94;
        if(k==12)call.args[0]=0;
        if(k==13)call.lr=test_base(api)+0x3dabc;
        float expect=!k||k==6?sites[i].out:call.s0;
        around_arm(&call,api,&binding);
        assert(!active&&call.continuations==1&&!call.writes&&!(call.reads&~1u));
        assert(call.args[0]==(k==12?0:111)&&call.args[1]==222&&call.args[2]==333&&call.args[3]==444);
        assert(fabsf(call.s0-expect)<.00001f&&call.attempt==(!k||k==3||k==6));
        if(k==1||k==2||k==7||k==9||k>=11)assert(!call.guest);
        cases++;
    }
    printf("Pace %u cases. Site, actor, upstream s0, rejected get/set, dispatch LR, no scratch edits and exactly one downstream return.\n",cases);
}
static unsigned char mem[1024],settings[32];
static int nbytes;
static int write_mem(const RmHostApi *api,uint32_t addr,const void *bytes,int n){
    assert(addr+n<=sizeof mem);
    memcpy(mem+addr,bytes,n);
    return 0;
}
static int read_mem(const RmHostApi *api,uint32_t addr,void *bytes,int n){
    assert(addr+n<=sizeof mem);
    memcpy(bytes,mem+addr,n);
    return 0;
}
static int write_denied;
static int write_settings(const RmHostApi *api,const char *name,const void *data,int n){
    assert(!strcmp(name,"save_0/rise_hammer_b.bin")&&n==20);
    if(write_denied)return -1;
    memcpy(settings,data,n);
    return 0;
}
static int clicked;
static int checkbox(const RmHostApi *api,const char *label,int value){
    assert(!strcmp(label,"Separate sprint and charge##hmSplit"));
    return clicked?!value:value;
}
static int button(const RmHostApi *api,const char *label){
    assert(!strcmp(label,"Apply and save##hmApply"));
    return clicked;
}
static int panel_id,removed_panels,bad_add,bad_guest,logged,notices,ncalls;
static unsigned begins[12];
static int add_panel(const RmHostApi *api,const char *title,RmActionFn fn,void *user,int *out){
    assert(!strcmp(title,"Sunbreak Hammer")&&fn==editor&&!user&&!*out);
    if(bad_add)return -1;
    *out=++panel_id;
    return 0;
}
static int remove_panel(const RmHostApi *api,int handle){
    assert(handle==panel_id);
    removed_panels++;
    /* The overlay can close a panel without clearing the local handle. */
    return -1;
}
static int live_panel,focus_calls,rectangles;
static int sized_panel(const RmHostApi *api,const char *title,RmActionFn fn,void *user,
        int input,int positioned,float x,float y,int sized,float w,float h,int *out){
    assert(input==1&&positioned==1&&sized==1);
    assert(x>=0&&x+w<=1280&&y>=0&&y+h<=720&&h>=670&&w>=360);
    ++rectangles;
    int status=add_panel(api,title,fn,user,out);
    if(!status)live_panel=*out;
    return status;
}
static int test_focus(const RmHostApi *api,int handle,int focus){
    assert(handle>0&&handle<=panel_id&&focus==1);
    ++focus_calls;
    return live_panel==handle;
}
static int panel_exec(const RmHostApi *api,uint32_t addr,const uint32_t *args,int n,uint32_t *result){
    assert(addr==base_arm+ENTRY_hm_editor&&n==1&&args&&!result&&ncalls<12);
    begins[ncalls++]=*args;
    return bad_guest?-1:0;
}
static void panel_text(const RmHostApi *api,const char *text){
    assert(text&&*text);notices++;
}
static const char *panel_error(const RmHostApi *api){return "panel refused";}
static void panel_log(const RmHostApi *api,int level,const char *text){
    assert(level==3&&!strcmp(text,"panel refused"));logged++;
}
static void check_open(const RmHostApi *api){
    assert(!ready);
    bad_add=1;open_editor(api,NULL);
    assert(!panel&&logged==1);
    bad_add=0;open_editor(api,NULL);
    editor(api,NULL);
    assert(!ncalls&&notices==1&&panel==1);
    ready=1;bad_guest=1;editor(api,NULL);
    assert(ncalls==1&&notices==2);
    bad_guest=0;editor(api,NULL);editor(api,NULL);
    assert(ncalls==3&&begins[0]==1&&begins[1]==1&&!begins[2]);
    open_editor(api,NULL);editor(api,NULL);editor(api,NULL);
    assert(ncalls==5&&begins[3]==1&&!begins[4]&&panel==2&&removed_panels==1);
    RmHostApi focused=*api;
    focused.ui_panel_add_ex=sized_panel;
    focus_panel=test_focus;
    open_editor(&focused,NULL);
    assert(panel==3&&focus_calls==2&&rectangles==1);
    editor(&focused,NULL);editor(&focused,NULL);
    assert(begins[5]&&!begins[6]);
    open_editor(&focused,NULL);
    assert(panel==3&&focus_calls==3&&rectangles==1);
    editor(&focused,NULL);editor(&focused,NULL);
    assert(begins[7]&&!begins[8]);
    live_panel=0;open_editor(&focused,NULL);
    assert(panel==4&&focus_calls==5&&rectangles==2);
    editor(&focused,NULL);
    assert(begins[9]&&ncalls==10);
    live_panel=0;bad_add=1;open_editor(&focused,NULL);
    assert(!panel&&focus_calls==6&&rectangles==3&&logged==2&&removed_panels==1);
    bad_add=0;focus_panel=NULL;
    open_editor(&focused,NULL);
    assert(panel==5&&rectangles==4&&focus_calls==6);
    ready=0;
    puts("F1 subpanel: 720p bounds, focus, reuse, stale handle, rejected add, fallback and first successful draw OK.");
}
static int edit(unsigned op,uint32_t b){
    Cpu c={0};
    c.r[0]=256;c.r[1]=b;
    assert(service(host,(void*)(uintptr_t)op,&c)==RM_GUEST_RETURN);
    return c.r[0];
}
static int exists(const RmHostApi *api,const char *name){
    assert(strcmp(name,"save_0/rise_hammer_a.bin")==0);
    return nbytes!=0;
}
static int read_file(const RmHostApi *api,const char *name,void **data,int *len,int max){
    if(nbytes<0)return -1;
    *data=malloc(nbytes);
    memcpy(*data,settings,nbytes);
    *len=nbytes;
    return 0;
}
static int read_to(uint32_t address,uint32_t count){
    Cpu c={0};
    c.r[0]=address;c.r[1]=1;c.r[2]=count;c.r[3]=1;
    assert(service(host,(void*)svc_fread,&c)==RM_GUEST_RETURN);
    return c.r[0];
}
static int close_file(void){
    Cpu c={0};
    assert(service(host,(void*)svc_fclose,&c)==RM_GUEST_RETURN);
    return c.r[0];
}
static unsigned removed;
static int remove_patch(const RmHostApi *api,int handle){
    assert(handle>=1&&handle<=VTABLE_COUNT&&!(removed&(1u<<handle)));
    removed|=1u<<handle;
    return 0;
}

// The camera calls never replace GU. A successful ARM entry that
// returns before invoking its continuation must not strand the chain.
static int camera_arm(const RmHostApi *api,RmCallHandle *call,const RmArmEntry *spec){
    assert(active&&active->call==call&&!active->called);
    unsigned mode=call->fault;
    if(mode&1){
        Cpu c={0};
        assert(next_arm(api,active->b,&c)==RM_GUEST_RETURN);
        assert(c.r[0]==42);
    }
    return (mode&2)?-1:0;
}
static void camera_chain(void){
    const RmHostApi host_api={.call_next=forward,.call_result=result};
    RmCallArmFn saved=arm;
    arm=camera_arm;
    const uint32_t sites[]={0x21a90,0x22350,0x2e846c};
    for(unsigned i=0;i<3;i++)for(int mode=0;mode<4;mode++){
        Binding b={.site=sites[i],.entry=37,.edit=edited_register(sites[i])};
        RmCallHandle call={0};
        call.fault=mode;
        around_arm(&call,&host_api,&b);
        assert(!active&&call.continuations==(i<2||mode!=0));
    }
    arm=saved;
    puts("Camera start/end forwarded once with and without guest continuation or entry failure. Explicit floor handling preserved.");
}
int main(void){
    camera_chain();
    const RmHostApi api={.call_arg=get_arg,.call_set_arg=set_arg,.call_next=forward,.call_result=result,
        .guest_write_bytes=write_mem,.save_exists=exists,.save_read=read_file,.asset_free=free,
        .patch_remove=remove_patch,.guest_read_bytes=read_mem,.save_write=write_settings,
        .ui_checkbox=checkbox,.ui_button=button,.ui_panel_add=add_panel,.ui_panel_remove=remove_panel,
        .guest_exec=panel_exec,.ui_text=panel_text,.last_error=panel_error,.log=panel_log,.game_base=test_base};
    host=&api;
    check_open(&api);
    for(unsigned count=1;count<=VTABLE_COUNT;count++){
        removed=0;
        for(unsigned i=0;i<count;i++)patches[npatch++]=i+1;
        assert(!release_patch(1)&&release_patch(1));
        for(unsigned i=2;i<=count;i++)assert(!release_patch(i));
        assert(npatch==0&&removed==(2u<<count)-2);
    }
    puts("Every partial vtable prefix rolls back once. No stale host handles.");
    const uint32_t sites[]={0xe79c8,0xe7a6c,0x2878a0,0x2a2720,0x16b15c,0x2ee508,0x2f4ee0,
        0x2f147c,0x2e846c,0x954a68,0x3078b8,0xab1bec,0x548b7c,0x5490fc,0x62fb78,0x633450,
        0x2f0c9c,0x6394b8,0x169548,0x021a90,0x022350,0x955c84,0x956aa0,0x2a5ce4,0x28015c};
    _Static_assert(sizeof sites/sizeof *sites==HOOK_COUNT,"hook coverage");
    assert(edited_register(0x123456)==UNKNOWN_HOOK);
    for(unsigned i=0;i<HOOK_COUNT;i++)for(int changed=0;changed<2;changed++){
        Binding binding={.edit=edited_register(sites[i])};
        int index=sites[i]==0x2f0c9c?1:sites[i]==0x6394b8?2:-1;
        assert(binding.edit==(sites[i]==0x2a5ce4?PACE_FEE:sites[i]==0x28015c?PACE_PUSH:index));
        RmCallHandle call={.args={123,456,789,987}};
        Chain chain={.b=&binding,.call=&call};
        active=&chain;
        Cpu c={0};
        for(int j=0;j<4;j++)c.r[j]=(j==index&&!changed)?call.args[j]:1000+j;
        assert(next_arm(host,&binding,&c)==RM_GUEST_RETURN&&c.r[0]==42);
        assert(call.writes==(index<0||!changed?0u:1u<<index));
        assert(call.reads==(index<0?0u:1u<<index));
        assert(call.continuations==1);
        active=NULL;
    }
    printf("%u hooks x unchanged/edited inputs. HP r1 and menu r2 only, no scratch writes, one chain call.\n",HOOK_COUNT);
    check_nested_floor(&api);
    check_pace(&api);
    for(unsigned i=0;i<sizeof settings;i++)settings[i]=i+1;
    const char *a="savedata:/rise_hammer_a.bin";
    assert(!open_cfg("savedata:/system","wb")&&!open_cfg(a,"rb"));
    for(nbytes=12;nbytes<=21;nbytes+=nbytes==12?8:1){
        assert(open_cfg(a,"rb"));
        assert(read_to(100,20)==(nbytes<20?nbytes:20));
        assert(read_to(120,1)==(nbytes>20));
        assert(!read_to(121,1)&&!close_file());
        assert(!memcmp(mem+100,settings,nbytes));
    }
    nbytes=-1;
    assert(open_cfg(a,"rb")&&!read_to(100,20)&&close_file()!=0);
    puts("Missing, legacy 12B, dual 20B, future 21B, failed read and non-Hammer file guards OK.");
    const char *b="savedata:/rise_hammer_b.bin";
    for(write_denied=1;write_denied>=0;write_denied--){
        Cpu w={0};
        memset(mem+100,0xcc,20);
        w.r[0]=100;w.r[1]=w.r[3]=1;w.r[2]=20;
        assert(open_cfg(b,"wb")&&!open_cfg(a,"rb"));
        assert(service(host,(void*)svc_fwrite,&w)==RM_GUEST_RETURN);
        assert(w.r[0]==(write_denied?0:20)&&!close_file());
        assert((!memcmp(settings,mem+100,20))==!write_denied);
    }
    for(clicked=0;clicked<2;clicked++){
        strcpy((char*)mem+256,"Separate sprint and charge##hmSplit");
        for(unsigned enabled=0;enabled<2;enabled++){
            mem[128]=enabled;
            assert(edit(svc_igCheckbox,128)==clicked&&mem[128]==(enabled^clicked));
            assert(edit(svc_igRadioButton_Bool,enabled)==(clicked&&!enabled));
        }
        strcpy((char*)mem+256,"Apply and save##hmApply");
        assert(edit(svc_igButton,0)==clicked);
    }
    puts("Alternating file write, failed write, editor checkbox, radio selection and Apply button bridge OK.");
    return 0;
}
