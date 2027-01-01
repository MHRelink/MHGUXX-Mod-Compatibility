// Guest draw commands use the softfp AAPCS. The native HUD uses screen pixels.
static const RmHudFrame *hud;
static uint32_t viewport;
static struct {int w,h,handle;uint32_t pixels;} tex[16];
static unsigned nt;
static float as_f(uint32_t u){float f;memcpy(&f,&u,4);return f;}
static const char *span(uint32_t a,uint32_t end,char buf[512]){
    if(!a)return "";
    if(!end)return guest_str(a,buf);
    unsigned n=end>=a && end-a<512 ? end-a:0;
    if(transfer(a,buf,n,0))n=0;
    buf[n]=0;return buf;
}
static unsigned drawn;
/* In the 1.0-preview modal settings window an ImGui Combo can close
 * before the next click. These W12 choices contain just two or three
 * entries. Use one stable button for each, without creating a popup. */
static unsigned cycle_choice(const char *heading,char *options,unsigned current){
    const char *id=strstr(heading,"##");
    if(!id||!id[2]||!host->ui_button)return current;
    char *items[3];
    unsigned count=0;
    for(char *at=options;at;){
        if(count==3||!*at)return current;
        char *next=strchr(at,'|');
        if(next)*next++=0;
        if(!*at||strchr(at,'#'))return current;
        items[count++]=at;
        at=next;
    }
    if(count<2||current>=count)return current;
    char label[384];
    int n=snprintf(label,sizeof label,"%.*s%s%s  %u/%u###%s",(int)(id-heading),heading,
                   id==heading?"":"  ",items[current],current+1,count,id+2);
    if(n<=0||(unsigned)n>=sizeof label)return current;
    return host->ui_button(host,label)?(current+1)%count:current;
}
static unsigned panel_choice(uint32_t title,uint32_t entries,unsigned current){
    char heading[512],options[512];
    if(!title||!entries||guest_str(title,heading)!=heading||guest_str(entries,options)!=options)
        return current;
    return cycle_choice(heading,options,current);
}
#define U(n) ((n)<4?c->r[n]:LD32(c->sp+4*((n)-4)))
#define F(n) as_f(U(n))
#define COL(n) __builtin_bswap32(U(n))
static uint32_t ui_service(unsigned op,Cpu *c){
    uint32_t a=U(0),b=U(1),d=U(2),e=U(3);
    char buf[512];

    switch(op){
    case svc_igCollapsingHeader_TreeNodeFlags:return 1;
    case svc_hh_choice:return panel_choice(a,b,d);
    case svc_igButton:return host->ui_button(host,guest_str(a,buf));
    case svc_igTextUnformatted:host->ui_text(host,span(a,b,buf));return 0;
    case svc_igCheckbox:{
        int value=LD8(b)!=0,next=host->ui_checkbox(host,guest_str(a,buf),value);
        ST8(b,next!=0);return next!=value;
    }
    }
    if(!hud)return 0;
    switch(op){
    case svc_igGetMainViewport:return viewport;
    case svc_igGetForegroundDrawList_Nil:case svc_igGetFont:return 1;
    case svc_ImTextureData_ImTextureData:return nt<15?++nt:0;
    case svc_ImTextureData_Create:
        if(a<=nt&&d&&e&&d<=2048&&e<=2048){
            tex[a].w=d;tex[a].h=e;tex[a].pixels=host->guest_alloc(host,d*e*4);
        }break;
    case svc_ImTextureData_GetPixels:return a<=nt?tex[a].pixels:0;
    case svc_igRegisterUserTexture:
        if(a<=nt && tex[a].pixels){
            size_t n=tex[a].w*tex[a].h*4u;
            void *pixels=malloc(n);
            if(pixels&&!transfer(tex[a].pixels,pixels,n,0))
                tex[a].handle=host->ui_texture_raw(host,pixels,tex[a].w,tex[a].h);
            free(pixels);
            host->guest_free(host,tex[a].pixels);tex[a].pixels=0;
            host->log(host,tex[a].handle?1:3,tex[a].handle?"HUD atlas registered":"HUD atlas failed");
        }break;
    case svc_ImTextureData_destroy:
        if(a<=nt && tex[a].handle)host->ui_texture_destroy(tex[a].handle);
        if(a<=nt && tex[a].pixels)host->guest_free(host,tex[a].pixels);
        if(a==nt&&nt){memset(tex+a,0,sizeof *tex);nt--;}break;
    case svc_ImTextureData_GetTexRef:copy_mem(a,0,16,1);ST32(a,b);return a;
    case svc_ImDrawList_AddImage:
        if(d<=nt&&tex[d].handle){
            hud->image(tex[d].handle,F(6),F(7),F(8),F(9),F(10),F(11),F(12),F(13),COL(14));
            if(!drawn++)host->log(host,1,"HUD first atlas image");
        }break;
    case svc_ImDrawList_AddRectFilled:hud->rect(F(1),F(2),F(3),F(4),COL(5),F(6));break;
    case svc_ImDrawList_AddCircleFilled:hud->circle(F(1),F(2),F(3),COL(4));break;
    case svc_ImDrawList_AddTriangleFilled:hud->triangle(F(1),F(2),F(3),F(4),F(5),F(6),COL(7));break;
    case svc_ImDrawList_AddText_FontPtr:hud->text(F(3),F(4),F(2),COL(5),span(U(6),U(7),buf));break;
    case svc_ImFont_CalcTextSizeA:{
        float extent[2];hud->measure(F(2),span(U(5),U(6),buf),extent,extent+1);
        transfer(a,extent,8,1);return a;
    }
    }
    return 0;
}
static void draw_cb(const RmHostApi *api,void *user,const RmHudFrame *frame){
    if(!ready)return;
    menu_open=frame->menu_open;
    hud=frame;
    api->guest_write_bytes(api,viewport+16,&frame->width,8);
    if(api->guest_exec(api,base_arm+ENTRY_render,NULL,0,NULL)){
        static int once;if(!once++)api->log(api,3,api->last_error(api));
    }
    hud=NULL;
}
typedef int (*HornPanelFocus)(const RmHostApi *,int,int);
static HornPanelFocus focus_panel;
static int panel;
static uint32_t opening;
static void editor(const RmHostApi *api,void *user){
    if(!ready){
        api->ui_text(api,"狩猎笛未就绪，请检查 Relink 日志。 / Hunting Horn unavailable. Check the Relink log.");
        return;
    }
    if(!api->guest_exec(api,base_arm+ENTRY_hh_editor,&opening,1,NULL))opening=0;
    else api->ui_text(api,"无法读取狩猎笛设置。 / Hunting Horn settings unavailable.");
}
static void open_editor(const RmHostApi *api,void *user){
    opening=1;
    /* Only the host can distinguish our live panel from a closed or
       recycled slot. Its focus request also puts Settings behind us. */
    if(panel&&focus_panel&&focus_panel(api,panel,1)>0)return;
    if(panel&&!focus_panel&&api->ui_panel_remove)api->ui_panel_remove(api,panel);
    panel=0;
    /* Without an explicit origin, Relink offsets each successive mod
       by 40px. An editor with a rectangle is clamped and scrollable. */
    int status=api->ui_panel_add_ex?
        api->ui_panel_add_ex(api,"Sunbreak Hunting Horn",editor,NULL,1,1,16,12,1,376,488,&panel):
        api->ui_panel_add(api,"Sunbreak Hunting Horn",editor,NULL,&panel);
    if(status||panel<1){
        panel=0;
        api->log(api,3,api->last_error(api));
    }else if(focus_panel)focus_panel(api,panel,1);
}
static int setup_hud(const RmHostApi *api,RmHudAddFn add){
    RmHudSpec spec={sizeof spec,1,draw_cb,NULL};
    int h;
    focus_panel=(HornPanelFocus)sa_optional(api,"rm_native_panel_focus_v1");
    viewport=api->guest_alloc(api,24);
    if(!viewport || !add || add(api,&spec,&h))return -1;
    return api->setting_action(api,"hh_settings","mods","Sunbreak Hunting Horn","Skills, scrolls and controls",open_editor,NULL)<1?-1:0;
}
