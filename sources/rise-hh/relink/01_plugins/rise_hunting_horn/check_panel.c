/* The real W12 SDK panel and button code with a synthetic host. */
#include "mod_native.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static const RmHostApi *host;
static int ready=1;
static const uint32_t base_arm=0x4000000,ENTRY_hh_editor=0xa234;
#include "test_panel.h"

static char guest[1024],label[512];
static int press,draws,adds,legacy,focuses,removes,opens,logs,err;
static int live;
static int read_bytes(const RmHostApi *api,uint32_t p,void *o,int n){
    if(p>sizeof guest||n<0||(size_t)n>sizeof guest-p)return -1;
    memcpy(o,guest+p,n);
    return 0;
}
static int button(const RmHostApi *api,const char *s){
    assert(strlen(s)<sizeof label);
    strcpy(label,s);
    draws++;
    return press;
}
static int execute(const RmHostApi *api,uint32_t addr,const uint32_t *arg,int n,uint32_t *out){
    assert(n==1&&addr==base_arm+ENTRY_hh_editor&&!out&&*arg<=1);
    opens+=*arg;
    return 0;
}
static int add(const RmHostApi *api,const char *s,RmActionFn fn,void *u,int *h){
    assert(!u&&fn==editor&&!strcmp(s,"Sunbreak Hunting Horn"));
    legacy++;
    *h=live=8;
    return 0;
}
static int add_ex(const RmHostApi *api,const char *s,RmActionFn fn,void *u,
    int input,int pos,float x,float y,int size,float w,float h,int *out){
    assert(!u&&fn==editor&&!strcmp(s,"Sunbreak Hunting Horn"));
    assert(input&&pos&&size&&x==16&&y==12&&w>=340&&h>=456&&x+w<960&&y+h<540);
    adds++;
    *out=err?0:(live=8+adds);
    return err;
}
static int remove_panel(const RmHostApi *api,int handle){
    removes++;
    assert(handle==live);
    live=0;
    return 0;
}
static int focus(const RmHostApi *api,int handle,int request){
    focuses++;
    assert(request==1&&handle>0);
    return handle==live;
}
static const char *reason(const RmHostApi *api){return "denied";}
static void log_error(const RmHostApi *api,int level,const char *msg){
    assert(level==3&&!strcmp(msg,"denied"));
    logs++;
}
int main(void){
    RmHostApi api={.guest_read_bytes=read_bytes,.ui_button=button,.guest_exec=execute,
        .ui_panel_add_ex=add_ex,.ui_panel_add=add,.ui_panel_remove=remove_panel,.last_error=reason,.log=log_error};
    host=&api;
    focus_panel=focus;
    open_editor(host,NULL);
    assert(adds==1&&focuses==1&&panel==9);
    editor(host,NULL);editor(host,NULL);assert(opens==1);
    open_editor(host,NULL);editor(host,NULL);
    assert(adds==1&&focuses==2&&opens==2&&!removes);
    live=0;open_editor(host,NULL);
    assert(adds==2&&focuses==4&&panel==10&&!removes);
    live=0;err=-1;open_editor(host,NULL);
    assert(adds==3&&focuses==5&&!panel&&logs==1);
    focus_panel=NULL;api.ui_panel_add_ex=NULL;
    open_editor(host,NULL);open_editor(host,NULL);
    assert(legacy==2&&removes==1&&panel==8);
    strcpy(guest+51,"##hh0");strcpy(guest+258,"Melody Mode: Performance|Melody Mode: Echo");
    assert(panel_choice(51,258,1)==1&&!strcmp(label,"Melody Mode: Echo  2/2###hh0"));
    press=1;
    assert(panel_choice(51,258,1)==0);
    strcpy(guest+51,"ZL+A##hh4");strcpy(guest+258,"震打|共鸣音珠|炸裂音珠");
    for(int j=0;j<3;j++){
        assert(panel_choice(51,258,j)==(j+1)%3);
        assert(strstr(label,"ZL+A")&&strstr(label,"###hh4"));
        if(j==1)assert(!strcmp(label,"ZL+A  共鸣音珠  2/3###hh4"));
    }
    assert(draws==5);
    assert(panel_choice(51,258,3)==3&&panel_choice(51,1010,1)==1&&panel_choice(1024,258,1)==1);
    const char *bad[]={"one","bad|","bad||x","bad|x|y|z","bad|x#id"};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){
        strcpy(guest+258,bad[i]);assert(panel_choice(51,258,0)==0);
    }
    assert(draws==5);
    puts("W12 SDK panel: explicit bounds, focus and reuse, closed and denied handles, optional fallback, localized cycling, invalid reads and labels");
    return 0;
}
