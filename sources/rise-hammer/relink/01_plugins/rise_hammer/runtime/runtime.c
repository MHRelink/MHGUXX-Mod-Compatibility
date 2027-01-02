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
#include "../../rise_common/trio_owner.h"
#ifdef CB_RUNTIME_ONLY
typedef RmGuestFrame Cpu;
#endif
static const RmHostApi *host;

#include "../../rise_switch_axe/runtime/platform.h"
#include "logic.h"
#include "../pace_rules.h"
#include "../../rise_switch_axe/runtime/memory.inc"
static uint32_t base_arm;
static RmGuestCallbackAddFn bind_fn;
static RmCallArmFn arm;
static RmCallOriginFn call_origin;
static RmF32GetFn float_arg;
static RmF32SetFn set_float_arg;
static uint32_t bind_guest(RmGuestCallbackFn fn,void *user,uint32_t original) {
    RmGuestCallback cb={sizeof cb,1,original,fn,user};
    uint32_t entry=0;
    return bind_fn(host,&cb,&entry)?0:entry;
}
/* Two integer argument edits and two site-specific s0 argument edits.
 * In particular, collision(manager) and art_bind(hunter) are one-word
 * calls. r1-r3 may contain arbitrary ARM temporaries at the call site.
 * The art gain wrapper suppresses its own awards, never edits the amount. */
enum { UNKNOWN_HOOK=-2, KEEP_ARGS=-1, HOOK_COUNT=25 };
static int edited_register(uint32_t offset) {
    switch(offset){
    case 0x2a5ce4: return PACE_FEE;
    case 0x28015c: return PACE_PUSH;
    case 0x2f0c9c: return 1; /* signed HP debit inside Dash Breaker */
    case 0x6394b8: return 2; /* description row of our Item Box menu */
    case 0x0e79c8: case 0x0e7a6c: /* Hunter Art ID / SP */
    case 0x2878a0: case 0x2a2720: /* bind / points */
    case 0x16b15c: /* collision pass for extra impacts */
    case 0x169548: /* physical multiplier, hard-float result in s0 */
    case 0x021a90: case 0x022350: /* restore own view fields / apply final offsets */
    case 0x2ee508: case 0x2f4ee0: case 0x2f147c: /* damage, flinch, armor */
    case 0x2e846c: case 0x954a68: /* floor / root motion */
    case 0x955c84: case 0x956aa0: /* temporary leg cursors, all arguments preserved */
    case 0x3078b8: case 0xab1bec: /* weapon placement / silk */
    case 0x548b7c: case 0x5490fc: /* Item Box open, tick */
    case 0x62fb78: case 0x633450: /* two Status views */
        return KEEP_ARGS;
    default: return UNKNOWN_HOOK;
    }
}
typedef struct {uint32_t target,entry,next; int handle,edit; uint32_t site;} Binding;
static Binding hooks[HOOK_COUNT];
static unsigned used;
typedef struct Chain {
    Binding *b; RmCallHandle *call; int called; struct Chain *parent;
    uint32_t site,actor;
    RmF32 arg;
} Chain;
static _Thread_local Chain *active;
static int pace_origin(const RmHostApi *api,Chain *frame){
    RmCallOrigin origin={.size=sizeof origin,.version=RM_CALL_ORIGIN_VERSION};
    int edit=frame->b->edit;
    if(call_origin(api,frame->call,&origin))return 0;
    frame->site=origin.entry_lr-api->game_base(api);
    /* The instruction at +2e6b94 is not a normal call return. */
    if(frame->site==PACE_ESCAPE_PUSH)return 0;
    if(edit==PACE_PUSH&&origin.entry_lr==base_arm+ENTRY_hm_walk_back)frame->site=PACE_ESCAPE_PUSH;
    frame->arg=(RmF32){sizeof(RmF32),1,RM_FP_ARGUMENT,0,0};
    return !float_arg(api,frame->call,&frame->arg)&&pace_site(edit,frame->site,frame->arg.value)&&
           !api->call_arg(api,frame->call,0,&frame->actor)&&frame->actor;
}
static void around_arm(RmCallHandle *call,const RmHostApi *api,void *user) {
    Chain frame={.b=user,.call=call,.parent=active};
    if(!trio_admit(api,call,frame.b->site,2,0x174ac20)){
        api->call_next(api,call);return;
    }
    if((frame.b->edit==PACE_FEE||frame.b->edit==PACE_PUSH)&&!pace_origin(api,&frame)){
        api->call_next(api,call);return;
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
        /* The guest supplies an action and debit in temporary registers.
           Never copy either to the call. A rejected s0 write still chains. */
        RmF32 arg=f->arg;
        arg.value=pace_amount(edit,f->site,arg.value,c->r[1],c->r[2]);
        if(arg.value!=f->arg.value)(void)set_float_arg(api,f->call,&arg);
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
    for(unsigned i=0;i<used;i++)if(hooks[i].target==target)return 0;
    Binding *b=hooks+used;
    b->site=target-host->game_base(host);
    b->edit=edited_register(b->site);
    if(b->edit==UNKNOWN_HOOK){host->log(host,3,"Hammer hook signature not reviewed");return 0;}
    b->target=target;b->entry=entry;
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
    if(strcmp(file,"rise_hammer_a.bin") && strcmp(file,"rise_hammer_b.bin"))return 0;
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
enum { VTABLE_COUNT=8 };
static int ready,failed,patches[VTABLE_COUNT];
static unsigned npatch;
/* The guest undoes the successfully installed prefix if a later vtable
   check fails. Remove those handles from the host rollback list too. */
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
        if(!ready && npatch<VTABLE_COUNT && !host->patch_add(host,LD32(a),&ptr,4,"Hammer vtable",&h)){
            patches[npatch++]=h;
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
static void frame_arm(const RmHostApi *api,void *user,const char *name,double dt){
    static int started;
    if(!started){
        started=1;

        uint32_t ok=0;
        if(api->guest_exec(api,base_arm+ENTRY_init,NULL,0,&ok)||!ok||failed||used!=HOOK_COUNT||npatch!=VTABLE_COUNT){

            while(used)api->hook_remove(api,hooks[--used].handle);
            while(npatch)api->patch_remove(api,patches[--npatch]);
            char err[192];snprintf(err,sizeof err,"Sunbreak Hammer init failed ok=%u failed=%d: %.110s",ok,failed,api->last_error(api));
            api->log(api,3,err);
            return;
        }
        ready=1;
        char info[96];snprintf(info,sizeof info,"Sunbreak Hammer initialized hooks=%u patches=%u",used,npatch);
        api->log(api,1,info);
    }
    if(ready && api->guest_exec(api,base_arm+ENTRY_hm_update,NULL,0,NULL))api->log(api,3,api->last_error(api));
}
#include "hud.inc"
RM_NATIVE_EXPORT int rmod_init(const RmHostApi *api) {
    if(!api||api->version!=17||api->size!=992)return -1;
    trio_panel=(TrioPanel){0};
    bind_fn=(RmGuestCallbackAddFn)cb_export(api,"rm_native_guest_callback_add");
    arm=(RmCallArmFn)cb_export(api,"rm_native_call_arm");
    call_origin=(RmCallOriginFn)cb_export(api,"rm_native_call_origin");
    float_arg=(RmF32GetFn)cb_export(api,"rm_native_call_f32_get");
    set_float_arg=(RmF32SetFn)cb_export(api,"rm_native_call_f32_set");
    RmHudAddFn add=(RmHudAddFn)cb_export(api,"rm_native_hud_add");
    if(!arm||!bind_fn||!add||!call_origin||!float_arg||!set_float_arg)return -1;
    uint32_t signature;
    if(api->guest_read_u32(api,0x194ac20+0x2f8,&signature)||signature!=0x13765e0)return -1;
    host=api;
    base_arm=api->guest_alloc(api,sizeof image);
    if(!base_arm)return -1;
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
