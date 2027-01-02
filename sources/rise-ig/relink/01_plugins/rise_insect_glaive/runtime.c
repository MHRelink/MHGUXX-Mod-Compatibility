#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__ANDROID__) && defined(CB_RUNTIME_ONLY)
#define _GNU_SOURCE 1
#include <dlfcn.h>
#else
#error Unsupported Runtime Mod target
#endif
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include "mod_native.h"
#include "../rise_common/trio_owner.h"
#ifdef CB_RUNTIME_ONLY
typedef RmGuestFrame Cpu;
#endif
static const RmHostApi *host;

#include "../rise_switch_axe/runtime/platform.h"
#include "logic.h"
#include "../rise_switch_axe/runtime/memory.inc"
static uint32_t base_arm;
static RmGuestCallbackAddFn bind_fn;
static RmCallArmFn arm;
#include "../rise_hunting_horn/pace_rules.h"
#include "stride_entry.h"
static RmCallOriginFn stride_origin;
static RmF32GetFn get_amount;
static RmF32SetFn set_amount;
static uint32_t bind_guest(RmGuestCallbackFn fn,void *user,uint32_t original) {
    RmGuestCallback cb={sizeof cb,1,original,fn,user};
    uint32_t entry=0;
    return bind_fn(host,&cb,&entry)?0:entry;
}
/* IG edits only the temporary Item Box row, local art gain,
 * sprint amounts and the signed hunter HP delta in a guarded packet.
 * All four argument registers and stack arguments of every other
 * downstream module stay under the current Relink chain's ownership. */
enum { UNKNOWN_HOOK=-2, KEEP_ARGS=-1, HOOK_COUNT=26, PATCH_COUNT=11 };
static int edited_register(uint32_t offset){
    switch(offset){
    case 0x2a5ce4: return PACE_FEE;
    case 0x28015c: return PACE_PUSH;
    case 0x955c84: case 0x956aa0: case 0x954a68: return KEEP_ARGS;
    case 0x2ee508: case 0x2f4ee0: case 0x2f147c: return KEEP_ARGS;
    case 0x2f0c9c: case 0x2a2720: return 1;
    case 0x6394b8: return 2;
    case 0x0e79c8: case 0x0e7a6c: case 0x2878a0:
    case 0x2f7124: case 0x17cf40: case 0x16b15c: case 0x3078b8: case 0x482924:
    case 0x21a90: case 0x22350: case 0xab1bec:
    case 0x548b7c: case 0x5490fc: case 0x62fb78: case 0x633450:
        return KEEP_ARGS;
    default: return UNKNOWN_HOOK;
    }
}
typedef struct {uint32_t entry,next; int handle,edit; uint32_t site;} Binding;
static Binding hooks[HOOK_COUNT];
static unsigned used;
typedef struct Chain {Binding *b; RmCallHandle *call; int called; struct Chain *parent; uint32_t actor,site; RmF32 arg;} Chain;
static _Thread_local Chain *active;
static void around_arm(RmCallHandle *call,const RmHostApi *api,void *user) {
    Chain frame={.b=user,.call=call,.parent=active};
    if(!trio_admit(api,call,frame.b->site,13,0x1750450)){
        api->call_next(api,call);return;
    }
    if(frame.b->edit==PACE_FEE||frame.b->edit==PACE_PUSH){
        RmCallOrigin info={sizeof info,RM_CALL_ORIGIN_VERSION};
        frame.arg=(RmF32){sizeof(RmF32),1,RM_FP_ARGUMENT,0,0};
        if(stride_origin(api,call,&info)||get_amount(api,call,&frame.arg)||
           api->call_arg(api,call,0,&frame.actor)){
            api->call_next(api,call);return;
        }
        frame.site=info.entry_lr-api->game_base(api);
        if(frame.site==PACE_ESCAPE_PUSH){
            api->call_next(api,call);return;
        }
        if(frame.b->edit==PACE_PUSH&&info.entry_lr==base_arm+ENTRY_w13_walk_back)
            frame.site=PACE_ESCAPE_PUSH;
        if(!pace_site(frame.b->edit,frame.site,frame.arg.value)){
            api->call_next(api,call);return;
        }
    }
    /* Direct riding requests and unknown callers always pass through. */
    if(frame.b->site==0x2f7124){
        RmCallOrigin source={sizeof source,RM_CALL_ORIGIN_VERSION};
        if(stride_origin(api,call,&source)||source.entry_lr!=api->game_base(api)+0x29bd84){
            api->call_next(api,call);return;
        }
    }
    active=&frame;
    RmArmEntry spec={sizeof spec,1,frame.b->entry};
    /* Both camera callbacks always chain. A completed interpreter
       call does not prove that the guest continuation was reached.
       Other sites may intentionally handle the action themselves. */
    int failed_entry=arm(api,call,&spec);
    uint32_t site=frame.b->site;
    if(!frame.called&&(failed_entry||site==0x21a90||site==0x22350))
        api->call_next(api,call);
    active=frame.parent;
}
static int next_arm(const RmHostApi *api,void *user,Cpu *c) {
    Chain *f=active;
    if(!f || f->b!=user || f->called)return RM_GUEST_ORIGINAL;
    f->called=1;
    int edit=f->b->edit;
    if((edit==PACE_FEE||edit==PACE_PUSH)&&f->actor==c->r[0]){
        float value=pace_amount(edit,f->site,f->arg.value,c->r[1],c->r[2]);
        if(value!=f->arg.value){
            RmF32 arg=f->arg;arg.value=value;
            (void)set_amount(api,f->call,&arg);
        }
    }else if(edit>=0){
        uint32_t value;
        if(api->call_arg(api,f->call,edit,&value))return RM_GUEST_ORIGINAL;
        if(value!=c->r[edit]&&api->call_set_arg(api,f->call,edit,c->r[edit]))return RM_GUEST_ORIGINAL;
    }
    if(api->call_next(api,f->call))return RM_GUEST_ORIGINAL;
    api->call_result(api,f->call,&c->r[0]);
    return RM_GUEST_RETURN;
}

static uint32_t bind_arm(uint32_t target,uint32_t entry) {
    if(used>=HOOK_COUNT) return 0;
    Binding *b=hooks+used;
    b->site=target-host->game_base(host);
    b->edit=edited_register(b->site);
    if(b->edit==UNKNOWN_HOOK){host->log(host,3,"Insect Glaive hook signature not reviewed");return 0;}
    b->entry=entry;
    char msg[192];
    if(host->hook_add_addr(host,target,RM_HOOK_AROUND,0,around_arm,b,0,&b->handle)){
        snprintf(msg,sizeof msg,"hook %x failed: %.130s",target,host->last_error(host));
        host->log(host,3,msg);return 0;
    }
    b->next=bind_guest(next_arm,b,target);
    if(!b->next){host->hook_remove(host,b->handle);return 0;}
    used++;return b->next;
}
static char path[96];
static void *filedata;
static int filelen;
static unsigned filepos;
static int writing,io_failed;
static int open_cfg(const char *name,const char *mode) {
    if(filedata||writing||strncmp(name,"savedata:/",10))return 0;
    if(strcmp(mode,"rb")&&strcmp(mode,"wb"))return 0;
    const char *file=name+10;
    if(strcmp(file,"rise_ig_a.bin") && strcmp(file,"rise_ig_b.bin"))return 0;
    snprintf(path,sizeof path,"save_0/%s",name+10);
    filepos=0;
    filelen=io_failed=0;
    writing=mode[0]=='w';
    if(writing)return 1;
    if(!host->save_exists(host,path))return 0;
    /* Distinguish an inaccessible/future file from a missing file. Returning
     * a stream with a close error activates the existing read-only guard. */
    if(host->save_read(host,path,&filedata,&filelen,1048576))io_failed=1;
    return 1;
}
static int ready,failed,patches[PATCH_COUNT];
static unsigned npatch;
/* A failed host call leaves the handle live for rollback. Never pass
   another module's patch handle to patch_remove. */
static int release_patch(int handle){
    for(unsigned i=0;i<npatch;i++)if(patches[i]==handle){
        if(host->patch_remove(host,handle))return -1;
        patches[i]=patches[--npatch];
        return 0;
    }
    return -1;
}
static int menu_open;
static uint32_t ui_service(unsigned op,Cpu *c);
static int service(const RmHostApi *api,void *user,Cpu *c){
    uint32_t a=c->r[0],b=c->r[1],d=c->r[2],e=c->r[3],ret=0;
    unsigned op=(unsigned)(uintptr_t)user;
    char str[512],mode[512];
    switch(op){
    case svc_cb_mem_getMainTextAddr: ret=0x200000;break;
    case svc_memcpy:copy_mem(a,b,d,0);ret=a;break;
    case svc_cb_log:{
        /* Only substitute known integer words. Never pass a guest format
         * string or guest pointer as a native printf argument. */
        const char *p=guest_str(b,str);
        char line[768]; unsigned at=0,i=2;
        while(*p && at+32<sizeof line){
            if(*p!='%'){line[at++]=*p++;continue;}
            ++p;
            if(*p=='%'){line[at++]='%';++p;continue;}
            while(*p&&strchr("0123456789.",*p))++p;
            if(!*p||!strchr("uxdis",*p)||i>=24)break;
            uint32_t v=i<4?c->r[i]:LD32(c->sp+4*(i-4));i++;
            if(*p=='s'){
                const char *s=guest_str(v,mode);
                while(*s&&at+1<sizeof line)line[at++]=*s++;
            }else if(*p=='d'||*p=='i')at+=snprintf(line+at,32,"%d",(int)v);
            else at+=snprintf(line+at,32,*p=='x'?"%x":"%u",v);
            ++p;
        }
        line[at]=0;host->log(host,a,line);break;
    }
    case svc_cb_fs_mountSaveData: ret=1;break;
    case svc_cb_fs_unmountSaveData:break;
    case svc_cb_graphics_isMenuOpen:ret=menu_open;break;
    case svc_fopen:ret=open_cfg(guest_str(a,str),guest_str(b,mode));break;
    case svc_fread:
        if(!io_failed && filedata && b==1 && filelen>0 && filepos<(unsigned)filelen){
            unsigned n=(unsigned)filelen-filepos; if(n>d)n=d;
            if(!transfer(a,(unsigned char *)filedata+filepos,n,1)){filepos+=n;ret=n;}
            else io_failed=1;
        }
        break;
    case svc_fwrite:if(writing && b==1 && d<=1048576){
        void *buf=malloc(d);
        if(buf&&!transfer(a,buf,d,0)&&!host->save_write(host,path,buf,d))ret=d;
        free(buf);
    }break;
    case svc_fclose:
        if(filedata)host->asset_free(filedata);
        ret=io_failed?UINT32_MAX:0;
        filedata=NULL;writing=io_failed=filelen=0;filepos=0;break;
    case svc_cb_hook_create:
        copy_mem(a,0,24,1); uint32_t next=bind_arm(b,d);if(!next)failed=1;ST32(e,next); ret=a;break;
    case svc_cb_patch_create:
        copy_mem(a,0,20,1);
        if(e==4){ST32(a,b);ST32(a+4,4);ST32(a+8,LD32(d));}
        ret=a;break;
    case svc_cb_patch_enable:{
        int h;uint32_t ptr=LD32(a+8);
        if(npatch<PATCH_COUNT && !host->patch_add(host,LD32(a),&ptr,4,"Insect Glaive vtable",&h)){
            if(!ready)patches[npatch++]=h;
            ST32(a+12,h);ST32(a+16,1);
        }else {failed=1;host->log(host,3,host->last_error(host));}
        break;
    }
    case svc_cb_patch_disable:
        if(LD32(a+16)){
            if(release_patch((int)LD32(a+12)))failed=1;
            else ST32(a+16,0);
        }
        break;
    default:ret=ui_service(op,c);break;
    }
    c->r[0]=ret;return RM_GUEST_RETURN;
}
#include "wrist_scene.inc"
#include "wire_scene.inc"
#include "silk_scene.inc"
static void frame_arm(const RmHostApi *api,void *user,const char *name,double dt){
    static int started;
    if(!started){
        started=1;

        uint32_t ok=0;
        if(api->guest_exec(api,base_arm+ENTRY_init,NULL,0,&ok)||!ok||failed||used!=HOOK_COUNT||npatch!=PATCH_COUNT){

            while(used)api->hook_remove(api,hooks[--used].handle);
            for(unsigned i=npatch;i;i--)if(release_patch(patches[i-1]))
                api->log(api,3,"Insect Glaive vtable rollback failed, host cleanup required");
            char err[192];snprintf(err,sizeof err,"Sunbreak Insect Glaive init failed ok=%u failed=%d: %.110s",ok,failed,api->last_error(api));
            api->log(api,3,err);
            return;
        }
        ready=1;
        char info[96];snprintf(info,sizeof info,"Sunbreak Insect Glaive initialized hooks=%u patches=%u",used,npatch);
        api->log(api,1,info);
    }
    if(ready){
        if(api->guest_exec(api,base_arm+ENTRY_hm_update,NULL,0,NULL)){
            ig_scene.clock.actor=0;
            api->log(api,3,api->last_error(api));
        }else {wrist_draw(api,base_arm+ENTRY_ig_wrist);bug_draw(api);silk_draw(api);}
    }
}
#include "hud.inc"
RM_NATIVE_EXPORT int rmod_init(const RmHostApi *api) {
    if(!api||api->version!=17||api->size!=992)return -1;
    trio_panel=(TrioPanel){0};
    bind_fn=(RmGuestCallbackAddFn)cb_export(api,"rm_native_guest_callback_add");
    arm=(RmCallArmFn)cb_export(api,"rm_native_call_arm");
    RmHudAddFn add=(RmHudAddFn)cb_export(api,"rm_native_hud_add");
    stride_origin=(RmCallOriginFn)cb_export(api,"rm_native_call_origin");
    get_amount=(RmF32GetFn)cb_export(api,"rm_native_call_f32_get");
    set_amount=(RmF32SetFn)cb_export(api,"rm_native_call_f32_set");
    if(!arm||!bind_fn||!add||!stride_origin||!get_amount||!set_amount)return -1;
    uint32_t signature;
    if(api->guest_read_u32(api,0x1950450+0x2f8,&signature)||signature!=0x4ab670)return -1;
    host=api;
    base_arm=api->guest_alloc(api,sizeof image);
    if(!base_arm)return -1;
    if(wrist_open((RmSceneSubmitFnV1)sa_optional(api,"rm_native_scene_submit_v1"),
                  (RmSceneAtlasFnV1)sa_optional(api,"rm_native_scene_atlas_v1"))){
        image[ENTRY_ig_wrist]=1;
        api->log(api,1,"[ig] wrist scene ready");
    }
    wire_open(api);
    for(unsigned i=0;i<sizeof reloc/sizeof reloc[0];i++){
        uint32_t word;
        memcpy(&word,image+reloc[i],4);
        word+=base_arm;
        memcpy(image+reloc[i],&word,4);
    }
    for(unsigned i=0;i<svc_count;i++){
        uint32_t ptr=bind_guest(service,(void *)(uintptr_t)i,0);
        if(!ptr)return -1;
        memcpy(image+imports[i],&ptr,4);
    }
    for(unsigned i=0;i<sizeof image;i+=4096){
        unsigned n=sizeof image-i;
        if(api->guest_write_bytes(api,base_arm+i,image+i,n>4096?4096:n))return -1;
    }
    int h;
    if(setup_hud(api,add))return -1;
    return api->event_add(api,"host.frame",0,frame_arm,NULL,&h);
}
RM_NATIVE_EXPORT void rmod_shutdown(void){
    if(!host)return;
    if(filedata)host->asset_free(filedata);
    for(unsigned i=1;i<=nt;i++)if(tex[i].handle)host->ui_texture_destroy(tex[i].handle);
    if(viewport)host->guest_free(host,viewport);
    // The host removes its managed vtable patches and releases guest storage
    // at shutdown. Never recycle executable memory under a live detour.
    host=NULL;
}
