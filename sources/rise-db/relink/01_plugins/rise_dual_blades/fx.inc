/* Effect requests originate in the simulation. Presentation samples the
 * final camera, never writes to it and does not advance gameplay clocks. */
struct DbFxKey {
    uint16_t mid,first,span,kind;
    float offset[3],angle,scale[3];
};
#include "db_fx_keys.h"
extern Word db_fx_frame(const struct DbFxPacket *,Word actor);
struct DbGlint {
    float due,xyz[3];
    unsigned slot;
};
static struct {
    struct DbFxPacket out;
    struct DbGlint glints[FX_MAX_KEYS];
    Word actor;
    unsigned area,next,mid,drawn,cast,warp,knots;
    float kick,land,hit,grind,pressure;
    bool live,ki,pending,hidden;
} fx;
static void fx_reset(void){
    struct DbFxPacket *p=&fx.out;
    p->epoch++;p->clock=0;p->lines=p->events=0;
    fx.mid=fx.actor=fx.warp=fx.cast=fx.knots=0;
    fx.kick=fx.land=fx.hit=fx.grind=fx.pressure=-100;
    fx.ki=fx.live=fx.pending=fx.hidden=false;scene_lines=0;
    for(unsigned i=0;i<ARRAY_SIZE(fx.glints);i++)fx.glints[i].slot=0;
    for(unsigned i=0;i<3;i++)p->inbound[i]=0;
}
static void fx_at(Word a,unsigned kind,const float *pos,float scale){
    struct DbFxPacket *p=&fx.out;
    if(!a||owner!=a||p->events>=FX_MAX_KEYS||blocked())return;
    struct DbFxEvent *e=&p->event[p->events++];
    e->kind=kind;e->span=0;e->lag=0;e->line=0;
    e->angle=H(a,0xfec)*.00009587379924f;
    for(unsigned j=0;j<3;j++){
        e->origin[j]=pos?pos[j]:F(a,0x40+4*j);
        e->scale[j]=scale;
    }
    if(kind==FX_RISE||kind==FX_KICK)fx.kick=p->clock;
    if(kind==FX_TOUCH)fx.land=p->clock;
    if(kind==FX_SHARP)fx.grind=p->clock+32.f;
    if(kind==FX_HIT)fx.hit=p->clock+4.f;
    /* The inbound ribbon follows the individual clocks in fx_recall.
       Only actual availability can spawn the wrist flash. */
    if(kind==FX_RETURN){e->lag=RETURN_LEAD;e->span=91;}
    if(kind==FX_GLINT||kind==FX_PIERCE||kind==FX_DETONATE||kind==FX_SEND||kind==FX_BLAST){
        /* 00_9180/81 distort on contact, 00_9900 waits nine frames.
           Keep separate points even for a pair of simultaneous hits. */
        for(unsigned i=0;i<ARRAY_SIZE(fx.glints);i++){
            struct DbGlint *g=fx.glints+i;
            if(g->slot)continue;
            g->slot=kind==FX_GLINT?10:kind==FX_PIERCE?11:kind==FX_DETONATE?12:9;
            g->due=p->clock+(kind==FX_GLINT?GLINT_DELAY:0);
            for(unsigned j=0;j<3;j++)g->xyz[j]=e->origin[j];
            break;
        }
    }
    if(kind==FX_START){fx.warp|=1;fx.pressure=p->clock;}
    TRACE("[db] fx=%u node=%u f=%u tick=%u",kind,node,(unsigned)F(a,0x500),(unsigned)p->clock);
}
static void fx_range(Word a,float f){
    if(!fx.mid)return;
    while(fx.next<ARRAY_SIZE(fx_keys)){
        const struct DbFxKey *k=fx_keys+fx.next;
        if(fx.mid!=k->mid||f<k->first)break;
        fx.next++;
        if(k->kind==FX_TOUCH&&fx.out.clock-fx.land<5.f)continue;
        if(k->kind==FX_STEP&&B(a,0x2505)&&F(a,0x44)-F(a,0x10f0)>65.f)continue;
        unsigned index=fx.out.events;
        fx_at(a,k->kind,0,1);
        if(fx.out.events==index)continue;
        struct DbFxEvent *e=fx.out.event+index;
        e->lag=f-k->first;e->span=k->span;e->angle+=k->angle;
        unsigned yaw=H(a,0xfec);
        float sn=hm_hud_sine(yaw),cs=hm_hud_sine(yaw+16384);
        e->origin[0]+=100*(k->offset[0]*cs+k->offset[2]*sn);
        e->origin[1]+=100*k->offset[1];
        e->origin[2]+=100*(k->offset[2]*cs-k->offset[0]*sn);
        for(unsigned j=0;j<3;j++)e->scale[j]=k->scale[j];
    }
}
static void fx_start(Word a,unsigned mid,float entry,float first,unsigned prev){
    fx.mid=mid;
    unsigned lo=0,hi=ARRAY_SIZE(fx_keys);
    while(lo<hi){
        unsigned i=(lo+hi)>>1;
        const struct DbFxKey *k=fx_keys+i;
        if(k->mid<mid||(k->mid==mid&&k->first<entry))lo=i+1;else hi=i;
    }
    fx.next=lo;
    fx_range(a,first);
    if(mid==213&&moves[prev].mid==221&&fx.out.clock-fx.pressure>12.f){
        /* The airborne entry can end at F36, before 221's F40 key.
           Let the release inherit the two-frame pressure onset. */
        fx_at(a,FX_START,0,.78f);
    }
    /* An accepted contact may leave the take-off MOT before its dust
       marker. Keep one real footprint, never add an extra attack. */
    if(mid==172&&prev==4269&&fx.out.clock-fx.kick>10.f)fx_at(a,FX_RISE,0,.6f);
    if(mid==188&&fx.out.clock-fx.kick>10.f)fx_at(a,FX_RISE,0,.53f);
    if(node==4236||node==4242){
        /* DrawWireBushidoJustEscapeEffect requests player EPV 4040,
           detached at Root + one metre. It is not a persistent tether. */
        float contact[3]={F(a,0x40),F(a,0x44)+100.f,F(a,0x48)};
        fx_at(a,FX_BLAST,contact,.86f);
    }
    if(mid==211&&entry<=0.f)fx_at(a,FX_POLISH,0,1.f);
    if(pioneer(node))fx_at(a,FX_TRAIL,0,.6f);
}
static void fx_finish_pin(Word a,struct Anchor *mark,unsigned slot,bool final){
    float p[3];
    if(!locate(a,mark,p))return;
    unsigned n=fx.out.events;
    fx_at(a,final?FX_DETONATE:FX_PIERCE,p,final?.86f:.48f);
    if(fx.out.events>n)fx.out.event[n].line=slot;
}
static void fx_pulse(Word a){
    unsigned first=fx.out.events;
    fx_at(a,FX_LEFT,0,.48f);fx_at(a,FX_RIGHT,0,.48f);
    /* The 20-frame wind-up belongs to the casting action. A successful
       evade starts at the release, even when it occurs late in the buff. */
    while(first<fx.out.events)fx.out.event[first++].lag=20;
    float contact[3]={F(a,0x40),F(a,0x44)+82,F(a,0x48)};
    fx_at(a,FX_SEND,contact,.55f);
}
static void fx_distortion(Word a,unsigned slot,const float *where){
    if(!silk.lenses||!silk.handle||silk.actor!=a)return;
    if(thread_view.actor==a&&silk_depth(where)<169.f)return;
    Word receipt=silk_spawn(a,slot,where);
    TRACE("[db] refraction=%u node=%u accepted=%u tick=%u",slot,node,receipt!=0,(unsigned)fx.out.clock);
    (void)receipt;
}
static void fx_recall(Word a,float dt){
    /* Rebase once on entry. Thereafter consume the same fraction as the
       actual cooldown. A takeoff/landing changes the recovery rate, but
       can never send an inbound bug backwards or grant a premature flash. */
    for(unsigned i=0;i<3;i++){
        float left=bug_left[i],*lead=fx.out.inbound+i;
        if(left<=0.f){*lead=0.f;continue;}
        float speed=db_wire_speed(a,recovery_bug[i]);
        if(*lead>0.f)*lead*=left/(left+dt*speed);
        else if(left<=RETURN_LEAD*speed){
            *lead=left/speed;
            TRACE("[db] recall slot=%u left100=%u tick=%u",i,(unsigned)(100.f*(*lead)),(unsigned)fx.out.clock);
        }
    }
}
static void fx_pose(Word a){
    struct DbFxPacket *p=&fx.out;
    p->mid=bound(a)?moves[node].mid:0;
    p->frame=p->mid?F(a,0x500):0;
    p->facing=H(a,0xfec)*.00009587379924f;
    p->turn=silk.phase*.00009587379924f;
    p->pitch=silk.lift;
    p->mode=(demon(a)?1u:0u)|(arch(a)?2u:0u)|(feral?4u:0u)|
        (burst_left>0?8u:0u)|(drawn(a)?16u:0u)|(page?32u:0u)|(B(a,0x2505)?64u:0u);
    p->hands=0;
    for(unsigned j=0;j<3;j++)p->root[j]=F(a,0x40+4*j);
    if(!wrist_point(a,1,p->cog)||p->cog[1]<p->root[1]+25.f){
        for(unsigned j=0;j<3;j++)p->cog[j]=p->root[j]+(j==1?91.f:0.f);
    }
    for(unsigned h=0;h<2;h++){
        if(wrist_point(a,h?12:8,p->arm[h]))p->hands|=1u<<h;
        else for(unsigned j=0;j<3;j++)p->arm[h][j]=p->cog[j];
    }
}
static void fx_step(Word a,float dt){
    if(!a||!hud_visible||quest_ended||area_paused){
        if(fx.live)fx_reset();
        return;
    }
    struct DbFxPacket *p=&fx.out;
    if(fx.actor&&(fx.actor!=a||fx.area!=B(a,0x1054)))fx_reset();
    fx.actor=a;fx.area=B(a,0x1054);fx.live=true;
    p->clock+=dt;p->serial++;
    /* The quest menu can leave gameplay ticking with no camera packet.
       Retire transient events and pose history, not the motion cursor or
       the buff. Resume ongoing lines without replaying their send cue. */
    if(blocked()){
        if(!fx.hidden){
            p->epoch++;
            TRACE("[db] scene hidden mid=%u tick=%u",fx.mid,(unsigned)p->clock);
        }
        fx.hidden=true;fx.pending=false;
        p->events=p->lines=fx.warp=scene_lines=0;
        for(unsigned i=0;i<ARRAY_SIZE(fx.glints);i++)fx.glints[i].slot=0;
        for(unsigned i=0;i<3;i++)p->inbound[i]=0;
        fx.hit=fx.grind=-100.f;
        fx.ki=demon(a);
        fx.cast=strand[0].visible&&!strand[0].variant&&silk_owned(strand)?strand[0].kind:0;
        fx.knots=fx.cast?3:0;
        return;
    }
    if(fx.hidden)TRACE("[db] scene resume node=%u tick=%u events=%u",node,(unsigned)p->clock,p->events);
    fx.hidden=false;
    fx_recall(a,dt);
    if(demon(a)!=fx.ki){
        fx.ki=demon(a);
        fx_at(a,fx.ki?FX_ON:FX_OFF,0,1);
    }
    if(fx.hit>=0&&fx.hit<=p->clock){
        if(bound(a)&&moves[node].mid>=217&&moves[node].mid<=219)fx.warp|=2;
        fx.hit=-1;
    }
    if(fx.grind>=0&&fx.grind<=p->clock){
        if(bound(a)&&moves[node].mid==211)fx.warp|=4;
        fx.grind=-1;
    }
    p->lines=0;
    unsigned cast=0,knots=0;
    for(unsigned i=0;i<THREAD_PAIRS;i++){
        struct Thread3D *t=&strand[i];
        if(!t->visible||!silk_owned(t))continue;
        struct DbFxLine *line=p->line+i;
        line->kind=t->kind;line->age=t->age;line->variant=t->variant;
        line->hand=t->arm==12;line->flight=t->flight;line->echo=0;
        if(i>=2){
            line->age=BIND_TIME-pins[i-2].time;
            line->echo=pins[i-2].echo;
        }
        for(unsigned k=0;k<THREAD_POINTS;k++)for(unsigned j=0;j<3;j++)line->xyz[k][j]=t->points[k][j];
        p->lines|=1u<<i;
        if(i<2&&!t->variant){
            bool fresh=fx.cast!=t->kind;
            if(!cast&&fresh&&t->kind!=THREAD_HANG)fx_at(a,FX_SEND,t->points[0],.56f);
            cast=t->kind;
            if(t->age>=t->flight){
                knots|=1u<<i;
                if(fresh||!(fx.knots&(1u<<i))){
                    unsigned n=p->events;
                    fx_at(a,FX_KNOT,t->points[THREAD_POINTS-1],cast==THREAD_SPIRAL?.29f:.36f);
                    if(n<p->events)p->event[n].line=i;
                }
            }
        }
    }
    fx.cast=cast;fx.knots=knots;
    for(unsigned i=0;i<ARRAY_SIZE(fx.glints);i++){
        struct DbGlint *g=fx.glints+i;
        if(!g->slot||p->clock<g->due)continue;
        if(g->slot==10){
            fx_pose(a);
            for(unsigned j=0;j<3;j++)g->xyz[j]=p->cog[j];
            g->xyz[1]+=8.5f;
        }
        if(g->slot==9||silk.glints)
            fx_distortion(a,g->slot==12&&!silk.pin_lenses?9:g->slot,g->xyz);
        g->slot=0;
    }
    if(fx.warp){
        fx_pose(a);
        for(unsigned j=0;j<3;j++)if(fx.warp&(1u<<j))fx_distortion(a,6+j,p->cog);
        fx.warp=0;
    }
}
static void fx_camera(Word view){
    Word a=owner;
    if(!a||a!=fx.actor||!fx.live||fx.hidden||!view||U(view,0x85c)!=a||!hud_visible||
       blocked()||B(a,0x1054)!=fx.area||fx.out.serial==fx.drawn)return;
    fx.drawn=fx.out.serial;
    /* The collision pass may already have replaced 213 with 217.
       Pair a freshly queued hit with that final pose and owner. */
    fx_pose(a);
    for(unsigned i=0;i<15;i++)fx.out.cam[i]=F(view,0x30+4*i);
    fx.pending=true;
}
/* The GPU can start consuming this scene while the game computes the
   next camera. Submit the last complete pose at the frame boundary. */
static void fx_present(Word a){
    if(!fx.pending)return;
    fx.pending=false;
    if(a&&a==fx.actor&&fx.live&&hud_visible&&!area_paused&&!quest_ended&&
       !blocked()&&B(a,0x1054)==fx.area)
        scene_lines=db_fx_frame(&fx.out,a)&15;
    else scene_lines=0;
    fx.out.events=0;
}
