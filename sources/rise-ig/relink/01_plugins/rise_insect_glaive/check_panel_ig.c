/* Native bridge only, linked against the same Relink ABI as runtime.c.
   Simulates focus, close and partial UI calls without a live game. */
#include <assert.h>
#include "runtime.c"
static unsigned serial,focus_calls,closed,rendered,refused,notes;
static int visible,bad_exec,bad_add;
static float expected_x,expected_y;
static unsigned begin[16];
static int attach(const RmHostApi *api,const char *name,RmActionFn fn,void *arg,int *out){
    assert(!strcmp(name,"Sunbreak Insect Glaive")&&fn==editor&&!arg&&out&&!*out);
    if(bad_add){*out=79;return -1;}
    visible=*out=++serial;
    return 0;
}
static int sized(const RmHostApi *api,const char *name,RmActionFn fn,void *arg,
                 int input,int positioned,float x,float y,int fixed,float w,float h,int *out){
    assert(input&&positioned&&fixed&&x==16&&y==12&&w==expected_x&&h==expected_y);
    assert(x+w<=editor_width&&y+h<=editor_height);
    return attach(api,name,fn,arg,out);
}
static int close_window(const RmHostApi *api,int id){
    assert(id>0&&id==(int)serial);
    closed++;
    if(id!=visible)return -1;
    visible=0;
    return 0;
}
static int focus_window(const RmHostApi *api,int id,int front){
    assert(front==1&&id>0&&id<=(int)serial);focus_calls++;
    return id==visible;
}
static void note(const RmHostApi *api,const char *s){assert(s&&*s);notes++;}
static void problem(const RmHostApi *api,int priority,const char *s){assert(priority==3&&s&&*s);refused++;}
static const char *err(const RmHostApi *api){return "rejected";}
static int enter_guest(const RmHostApi *api,uint32_t address,const uint32_t *args,int count,uint32_t *out){
    assert(address==base_arm+ENTRY_hm_editor&&count==1&&args&&!out&&rendered<16);
    begin[rendered++]=*args;return bad_exec?-1:0;
}
int main(void){
    RmHostApi api={0};
    api.ui_panel_add=attach;api.ui_panel_remove=close_window;
    api.guest_exec=enter_guest;api.ui_text=note;
    api.log=problem;api.last_error=err;
    open_editor(&api,NULL);editor(&api,NULL);
    assert(panel==1&&rendered==0&&notes==1);
    ready=1;bad_exec=1;editor(&api,NULL);bad_exec=0;editor(&api,NULL);editor(&api,NULL);
    assert(begin[0]&&begin[1]&&!begin[2]&&notes==2);
    visible=0;open_editor(&api,NULL);assert(closed==1&&panel==2);
    editor(&api,NULL);assert(begin[3]);
    api.ui_panel_add_ex=sized;focus_panel=focus_window;
    editor_width=1280;editor_height=720;expected_x=440;expected_y=690;
    visible=0;open_editor(&api,NULL);assert(focus_calls==2&&panel==3);
    editor(&api,NULL);editor(&api,NULL);assert(begin[4]&&!begin[5]);
    open_editor(&api,NULL);editor(&api,NULL);
    assert(focus_calls==3&&panel==3&&serial==3&&begin[6]&&closed==1);
    visible=0;editor_width=960;editor_height=540;expected_y=516;
    open_editor(&api,NULL);assert(panel==4&&focus_calls==5);
    visible=0;editor_width=400;editor_height=400;expected_x=368;expected_y=376;
    open_editor(&api,NULL);assert(panel==5&&focus_calls==7);
    visible=0;bad_add=1;open_editor(&api,NULL);
    assert(!panel&&refused==1&&serial==5);
    focus_panel=NULL;bad_add=0;
    open_editor(&api,NULL);open_editor(&api,NULL);assert(panel==7&&closed==2);
    puts("pass IG panel: no extension, 720p/540p/400px, focus, stale handle, first successful frame, host rejection");
    return 0;
}
