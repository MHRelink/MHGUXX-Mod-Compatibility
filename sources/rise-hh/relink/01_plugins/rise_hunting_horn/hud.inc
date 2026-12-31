/* Same FreeRender service as the LS and CB. No shared runtime pointer,
   native palette replacement or draw detour. Only the game update touches
   the actor and the active page. A render never advances gameplay clocks. */
#ifndef HH_VEC2
#define HH_VEC2
typedef struct {float x,y;} Vec2;
#endif
enum { HH_HUD_WIRES=3 };
_Static_assert(sizeof bug_left / sizeof bug_left[0]==HH_HUD_WIRES&&
               sizeof bug_max / sizeof bug_max[0]==HH_HUD_WIRES,"Hunting Horn wire HUD slots");
static float scroll_hud_age,hm_hud_fill[HH_HUD_WIRES];
static bool hm_hud_zh;
static const char *hm_charge_chord,*hm_spin_chord;
static float hm_hud_sine(uint16_t angle){
    int a=(int16_t)angle;
    if(a>16384)a=32768-a;
    if(a< -16384)a=-32768-a;
    float x=(float)a*(3.14159265f/32768.f),y=x*x;
    /* Shared by the air impulse. Keep the cardinal axes at unit length. */
    return x*(1.f+y*(-1.f/6.f+y*(1.f/120.f+y*(-1.f/5040.f+y*(1.f/362880.f-y/39916800.f)))));
}
#include "hm_gauge.inc"

struct SongStatus {float fraction;bool ending;};
/* +2af834 tests the live timer. Never infer a duration from the last
   keypress. GU can extend or replace this effect outside the HH code. */
static struct SongStatus song_status(Word actor,unsigned song){
    const struct SongStatus off={0.f,false};
    if(!actor||song>=ARRAY_SIZE(song_clock)||!song_clock[song][0][1])return off;
    float left=0.f,cap=0.f;
    for(unsigned i=0;i<2;i++){
        unsigned slot=song_clock[song][i][0],grade=song_clock[song][i][1];
        if(!grade)break;
        if(B(actor,0x29dc+slot)<grade)return off;
        float now=F(actor,0x29fc+4*slot),max=F(actor,0x2a70+4*slot);
        if(!(now>0.f&&now<=65535.f&&max>0.f&&max<=65535.f))return off;
        if(!i||now<left){left=now;cap=max;}
    }
    return (struct SongStatus){left>=cap?1.f:left/cap,left<=600.f};
}
struct HmGauge {
    unsigned notes[4],songs[3],tones[3],n,used,gauge;
    struct SongStatus self,status[3];
    float fill[HH_HUD_WIRES],burst,age,fade,boost;
    unsigned book,x,a,guide;
    bool zh,mod,ground,zr,echo,trio,show_hints,show_icon,out,slap;
};
static struct HmGauge hm_views[2];
static unsigned hm_front;
/* Use the A32 DMB sequence supported by both the guest and the simulator. */
static void publish_hud(unsigned index){
    __atomic_thread_fence(__ATOMIC_RELEASE);
    __atomic_store_n(&hm_front,index,__ATOMIC_RELAXED);
}

static bool install_hud(void){
    /* Relink provides the renderer. Let it allocate its texture only once,
       with an active ImGui context on the first visible frame. */
    publish_hud(0);
    return base!=0;
}

static void update_horn_hud(float step){
    static Word actor;
    static float fade,age,hints;
    static unsigned last_page;
    static bool last_mod;
    if(!owner||!hud_visible||forge_graphics_isMenuOpen()||menu_open()){
        publish_hud(0);
        if(!owner||owner!=actor)actor=0;
        hints=0.f;last_mod=false;
        return;
    }
    if(!(step>0.f&&step<=6.f))step=0.f;
    if(actor!=owner){
        actor=owner;
        fade=0.f;age=11.f;hints=0.f;
        last_page=page;last_mod=false;
    }
    if(page!=last_page){age=0.f;last_page=page;}
    else if(age<11.f)age+=step;
    fade+=step;
    if(fade>SCROLL_FADE_FRAMES)fade=SCROLL_FADE_FRAMES;
    Word p=pad(),o=U(base,0x1897f78),q=U(base,0x1838eb8),ui=q?U(q,0):0;
    unsigned lang=ui?U(ui,0x24):7;
    bool mod=p&&(U(p,0x1d0)&0x400),out=(B(owner,0x2749)&1)!=0;
    if(!out)hints=0.f;
    else if(mod||last_mod)hints=300.f;
    else if(hints>0.f)hints-=step;
    last_mod=mod;
    unsigned back=__atomic_load_n(&hm_front,__ATOMIC_RELAXED)==1?2:1;
    struct HmGauge *v=&hm_views[back-1];
    v->show_hints=!(prefs.split[selected]&HH_HIDE_HINTS);
    v->show_icon=!(prefs.split[selected]&HH_HIDE_ICON);
    v->book=page;v->x=silk_x;v->a=silk_a;
    v->age=age;v->fade=fade;
    v->zh=lang==7||lang==8;
    v->mod=mod;v->ground=!B(owner,0x2505);
    v->zr=split_keys||(o&&B(o,0x446e));
    v->echo=echo;v->trio=score.trio;v->gauge=score.gauge;
    v->n=score.count;v->used=score.used;
    for(unsigned j=0;j<4;j++)v->notes[j]=score.note[j];
    v->self=song_status(owner,0);
    for(unsigned j=0;j<3;j++){
        v->songs[j]=songs[j];v->tones[j]=tones[j];
        if(out&&v->show_hints){
            v->status[j]=song_status(owner,songs[j]);
#ifdef HH_TRACE
            static unsigned before[3];
            unsigned state=v->status[j].ending?2:v->status[j].fraction>0.f;
            if(before[j]!=state){
                TRACE("[hh] meter lane=%u song=%u state=%u pct100=%u",j,songs[j],state,
                      (unsigned)(v->status[j].fraction*10000.f+.5f));
                before[j]=state;
            }
#endif
        }
    }
    v->out=out;v->slap=melodic_slap;v->boost=infernal;
    v->guide=!v->ground?GUIDE_HIDDEN:mod?(out?GUIDE_SILKBIND:GUIDE_FIELD):
             hints>0.f?GUIDE_WEAPON:GUIDE_HIDDEN;
    for(unsigned i=0;i<HH_HUD_WIRES;i++){
        float left=bug_left[i],total=bug_max[i];
        /* A queued second cost can exceed one recharge interval. */
        v->fill[i]=left<=0.f?1.f:left<total?1.f-left/total:0.f;
    }
    v->burst=shock_time;
    publish_hud(back);
}

#include "meter.inc"
EXPORT void forge_onImGuiFreeRender(void){
    unsigned front=__atomic_load_n(&hm_front,__ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if(!front||forge_graphics_isMenuOpen())return;
    const Viewport *view=igGetMainViewport();
    void *draw=igGetForegroundDrawList_Nil(),*font=igGetFont();
    if(!view||!draw||!font||view->size.y<100.f)return;
    const struct HmGauge *v=&hm_views[front-1];
    hm_hud_zh=v->zh;
    scroll_hud=v->book+1;scroll_hud_age=v->age;
    scroll_hud_view.book=v->show_icon;
    scroll_hud_view.button_hints=v->ground&&v->show_hints;
    scroll_hud_view.entrance=v->fade;
    scroll_hud_view.modifier=v->mod;
    scroll_hud_view.guide=v->show_hints?v->guide:GUIDE_HIDDEN;
    unsigned ready=0;
    for(unsigned i=0;i<HH_HUD_WIRES;i++){
        hm_hud_fill[i]=v->fill[i];ready+=v->fill[i]>=1.f;
    }
    hm_commands(v,ready);
    /* Use the same viewport and bottom anchor as Rise LS. */
    draw_scroll_icon(draw,font,view);
    horn_meter(draw,font,view,v);
}
