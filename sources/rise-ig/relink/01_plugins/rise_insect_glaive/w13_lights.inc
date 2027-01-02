/* Isolated W13 group-2 requests. Native marks and kinsect signals stay
 * on GU's existing banks. Neither contact nor movement depends on FX. */
#include "ig_vfx.h"
#ifdef IG_FX_TRACE
#define IGV_LOG(...) forge_log(1,__VA_ARGS__)
#else
#define IGV_LOG(...) ((void)0)
#endif
static struct {
    Word mgr,store,arc,table,handle,line,rows,child_table,child_line,observed;
    Word arc_tables,arc_handles,arc_refs;
    unsigned colors;
    uint8_t retry;
} igv;
/* 3268d8 increments manager->refs[slot] even on an existing table.
 * The resource service can change independently of that registration. */
static struct {
    Word manager,tables,handles,refs,pel,handle;
} igv_lease;
static bool igv_registered(Word m,Word table){
    if(!m||m!=igv_lease.manager||m!=U(base,0x18509e8)||m!=U(base,0x188a0d4)||
       U(m,0)!=base+0x1731534||!table||igv_lease.pel!=table||!igv_lease.handle)return false;
    Word t=U(m,0x60),h=U(m,0x64),r=U(m,0x68),entry=igv_lease.handle;
    if(!h||!t||!r||t!=igv_lease.tables||h!=igv_lease.handles||r!=igv_lease.refs||
       entry<h||(entry-h)%8)return false;
    unsigned slot=(entry-h)/8;
    return slot<U(m,0x5c)&&U(t,4*slot)==table&&U(entry,4)==slot&&U(r,4*slot)>0;
}
static bool igv_path(Word p,const char *name){
    for(unsigned j=0;j<63;j++){
        unsigned ch=B(p,8+j);
        if((ch=='\\'?'/':ch)!=(unsigned)name[j])return false;
        if(!ch)return true;
    }
    return false;
}
/* GU permits a texture and its descriptor to have the same extensionless
   path. Check the dynamic type before reading subclass fields. */
static bool igv_arc(Word arc){
    return arc&&U(arc,0)==base+0x1792808&&igv_path(arc,"arc/forge/rise_ig_fx")&&
           (B(arc,0x50)&0x51)==1&&U(arc,0x68)==IGV_PARTS;
}
static bool igv_table(Word p){
    return p&&U(p,0)==base+0x175261c&&igv_path(p,"effect/pel/rise_ig/core");
}
static bool igv_line(Word p){
    return p&&U(p,0)==base+0x1793aa4&&igv_path(p,"effect/rise_ig/line");
}
static __attribute__((noinline)) bool igv_ready(void){
    if(!igv.handle||!igv.table||!igv.line||!igv.store||!igv.mgr||
       igv.mgr!=U(base,0x18509e8)||igv.mgr!=U(base,0x188a0d4)||
       igv.store!=U(base,0x2126a64)||U(igv.mgr,0)!=base+0x1731534)return false;
    if(igv.handle!=igv_lease.handle||!igv_registered(igv.mgr,igv.table))return false;
    /* Don't use a pool handle as authority for the renderer. The two
       named members must still be the rows of this exact private ARC. */
    return igv.rows&&igv_arc(igv.arc)&&U(igv.arc,0x64)==igv.rows&&
        igv.child_table<4*IGV_PARTS&&igv.child_line<4*IGV_PARTS&&
        !((igv.child_line|igv.child_table)&3)&&igv.child_line!=igv.child_table&&
        U(igv.rows,igv.child_table)==igv.table&&U(igv.rows,igv.child_line)==igv.line&&
        igv_table(igv.table)&&igv_line(igv.line)&&
        (B(igv.table,0x50)&0x51)==1&&(B(igv.line,0x50)&0x51)==1;
}
static bool igv_capacity(Word m,Word pel){
    /* GU +3268D8 searches all entries for this PEL before occupying
       the first empty slot. It then increments the reference using the
       handle's stored index, which need not match a half-replaced row. */
    unsigned count=U(m,0x5c),empty=count;
    Word t=U(m,0x60),h=U(m,0x64),r=U(m,0x68);
    if(!count||count>65535||!t||!h||!r||((t|h|r)&3))return false;
    for(unsigned j=0;j<count;j++){
        Word p=U(t,4*j);
        if(p==pel)return U(h,8*j+4)==j&&U(r,4*j)!=0xffffffffu;
        if(!p&&empty==count)empty=j;
    }
    return empty<count&&!U(r,4*empty);
}
static __attribute__((noinline)) void igv_load(void){
    /* Suppress a renamed member in place. Do not register the same slot
       again or permanently disable a temporarily unrecognizable row. */
    if(igv_ready())return;
    Word m=U(base,0x18509e8),s=U(base,0x2126a64);
    /* A missing pointer while the pool is being updated cannot identify
       a replacement. Retain the registration until a live pool returns. */
    if(!m||!s||m!=U(base,0x188a0d4)||U(m,0)!=base+0x1731534||
       !U(m,0x5c)||!U(m,0x60)||!U(m,0x64)||!U(m,0x68))return;
    if(m!=igv.mgr||s!=igv.store||igv.handle){
        /* A reconstructed pool may invalidate its backing ARC too, even
           when both manager addresses are recycled in place. */
        if(s!=igv.store||m!=igv.mgr)igv.arc=0;
        if(igv_lease.manager!=m)igv_lease.handle=0;
        igv.mgr=m;igv.store=s;igv.rows=igv.table=igv.line=igv.handle=0;
        igv.retry=0;
    }
    /* The pool may be rebuilt on a later tick than a lost ready bit.
       Keep its backing identity even while no live handle is exposed. */
    if(igv.arc_tables!=U(m,0x60)||igv.arc_handles!=U(m,0x64)||igv.arc_refs!=U(m,0x68)){
        igv.arc=0;igv.retry=0;
        igv.arc_tables=U(m,0x60);igv.arc_handles=U(m,0x64);igv.arc_refs=U(m,0x68);
    }
    if(igv_lease.handle&&!igv_registered(m,igv_lease.pel)){
        /* Do not take another GU reference during a partial table update.
           A recycled or released slot, in contrast, needs a new lookup. */
        Word h=igv.arc_handles,old=igv_lease.handle;
        if(igv_lease.tables==igv.arc_tables&&igv_lease.handles==h&&
           igv_lease.refs==igv.arc_refs&&old>=h&&!((old-h)%8)){
            unsigned n=(old-h)/8;
            if(n>=U(m,0x5c)||(U(igv.arc_tables,4*n)==igv_lease.pel&&U(igv.arc_refs,4*n)))return;
        }
        igv_lease.handle=igv.arc=0;igv.retry=0;
    }
    if(!igv.arc){
        if(igv.retry){igv.retry--;return;}
        typedef Word (*Lookup)(Word,Word,const char*,Word);
        Word v=U(s,0);
        if(!v||!U(v,0x30))return;
        igv.arc=((Lookup)(uintptr_t)U(v,0x30))(s,base+0x2124df0,"arc/forge/rise_ig_fx",1);
    }
    if(!igv.arc){igv.retry=59;return;}
    if(!igv_arc(igv.arc))return;
    Word r=U(igv.arc,0x64);
    if(!r)return;
    unsigned bank_index=IGV_PARTS,line_index=IGV_PARTS;
    for(unsigned j=0;j<IGV_PARTS;j++){
        Word p=U(r,j*4);
        if(!p||(B(p,0x50)&0x51)!=1)return;
        if(igv_table(p)){
            if(bank_index!=IGV_PARTS)return;
            bank_index=j;
        }else if(igv_line(p)){
            if(line_index!=IGV_PARTS)return;
            line_index=j;
        }
    }
    if(line_index==IGV_PARTS||bank_index==IGV_PARTS)return;
    igv.rows=r;igv.child_table=4*bank_index;igv.child_line=4*line_index;
    igv.table=U(r,igv.child_table);igv.line=U(r,igv.child_line);
    if(!igv_registered(m,igv.table)){
        if(!igv_capacity(m,igv.table))return;
        igv_lease.handle=call(0x3268d8,m,igv.table,0,0);
        igv_lease.manager=m;igv_lease.pel=igv.table;
        igv_lease.tables=U(m,0x60);igv_lease.handles=U(m,0x64);igv_lease.refs=U(m,0x68);
    }
    igv.handle=igv_lease.handle;
    if(!igv_ready()){
        igv.table=igv.handle=igv.line=0;return;
    }
    IGV_LOG("[ig] lights ready members=%u requests=%u",IGV_PARTS,IGV_N);
}
static bool igv_valid(Word a){
    return a&&owner==a&&!ig_locked(a)&&U(a,0)==base+VT&&
        B(a,0x1054)!=255&&(int16_t)H(a,0x13d6)>0&&igv_ready();
}
static Word igv_emit(Word a,unsigned id,const float *pos){
    if(id>=IGV_N||!igv_valid(a))return 0;
    for(unsigned j=0;j<3;j++)if(!(pos[j]>-200000.f&&pos[j]<200000.f))return 0;
    uint8_t block[0x110] __attribute__((aligned(16)));
    Word q=(Word)(uintptr_t)block;
    call(0x40b10,q,0,0,0);
    U(q,8)=2;U(q,20)|=1;U(q,44)=0;
    for(unsigned j=0;j<3;j++)F(q,32+j*4)=pos[j];
    typedef Word (*Make)(Word,Word,Word,Word,Word,Word);
    Word inst=((Make)(uintptr_t)U(U(a,0),0x138))(a,igv.handle,2,IGV_BASE+id,q,U(a,0x3310));
    call(0x40b50,q,0,0,0);
    IGV_LOG("[ig] emit id=%u node=%u ok=%u xyz=%d,%d,%d",id,node,!!inst,(int)pos[0],(int)pos[1],(int)pos[2]);
    return inst;
}
/* Use the confirmed collision's world point while the work is still live.
   Its storage is reused for the next attack. Do not follow a later pose. */
static void aerial_flash(Word a,Word h,bool dive){
    if(!igv.handle||!h||area_paused)return;
    float p[3]={F(h,0x20),F(h,0x24),F(h,0x28)};
    float dx=p[0]-F(a,0x40),dy=p[1]-F(a,0x44),dz=p[2]-F(a,0x48);
    if(!(dx*dx+dy*dy+dz*dz<=550.f*550.f))return;
    if(dive&&silk_hit(a,p[0],p[1],p[2],0))return;
    igv_emit(a,dive?IGV_WAVE:IGV_KICK,p);
    if(dive)igv_emit(a,IGV_FLARE,p);
}
static void igv_position(Word a,float *p,float x,float y,float z){
    unsigned angle=H(a,0xfec);
    float sn=hm_hud_sine(angle),cs=hm_hud_sine(angle+16384);
    p[0]=F(a,0x40)+cs*x+sn*z;p[1]=F(a,0x44)+y;p[2]=F(a,0x48)-sn*x+cs*z;
}
static void throw_light(Word a,float x,float y,float z,bool impact){
    if(!igv.handle||area_paused)return;
    float p[]={x,y,z};
    igv_emit(a,impact?IGV_STRIKE:IGV_AWAKE,p);
}
static void extract_fx(Word a,const float *p,bool take){
    if(!igv.handle)return;
    igv_emit(a,take?IGV_COLLECT:IGV_HARVEST,p);
}
static void silk_pop(Word,const float *,unsigned);
static void dust_fx(Word a,const float *p,unsigned req,unsigned kind){
    if(kind==2) silk_pop(a,p,req);
    if(!igv.handle)return;
    if(req==7){igv_emit(a,IGV_VORTEX,p);return;}
    static const uint8_t fx[][4]={
        {IGV_VENOM,IGV_PARA,IGV_BLAST,IGV_MEND},
        {IGV_DRAW_VENOM,IGV_DRAW_PARA,IGV_DRAW_BLAST,IGV_DRAW_MEND},
        {IGV_POP_VENOM,IGV_POP_PARA,IGV_POP_BLAST,IGV_POP_MEND}
    };
    unsigned type=req>=12?req-11:req;
    if(type<1||type>4||kind>=ARRAY_SIZE(fx))return;
    igv_emit(a,fx[kind][type-1],p);
    if(kind==2&&req>=12&&req<=14)igv_emit(a,IGV_MERGE,p);
}
static void igv_flash(Word a,unsigned id,float x,float y,float z){
    if(!igv.handle||!a)return;
    float p[3];igv_position(a,p,x,y,z);igv_emit(a,id,p);
}
/* Only a committed page change owns these accents. Let an interrupted
   animation retire the pending accents without rolling back the book. */
static struct {Word actor;unsigned area,move,ink;float last;} scroll_trail;
static void scroll_light(Word a,bool counter){
    if(!igv_valid(a)||area_paused||!bound(a))return;
    scroll_trail.actor=a;scroll_trail.area=B(a,0x1054);scroll_trail.move=node;
    scroll_trail.ink=page?IGV_BLUE_SPARK:IGV_RED_SPARK;
    scroll_trail.last=F(a,0x500);
    igv_flash(a,page?IGV_BOOK_BLUE:IGV_BOOK_RED,0,105,0);
    if(counter){
        igv_flash(a,IGV_PARRY,0,114,18);
        igv_flash(a,IGV_FLARE,0,114,18);
    }
}
static void scroll_scatter(Word a,float dt){
    if(!scroll_trail.actor)return;
    if(a!=scroll_trail.actor||!igv_valid(a)||!bound(a)||node!=scroll_trail.move||
       B(a,0x1054)!=scroll_trail.area){scroll_trail.actor=0;return;}
    if(!(dt>0.f))return;
    float f=F(a,0x500),old=scroll_trail.last;
    if(!(f>=old)){scroll_trail.actor=0;return;}
    float start=node==2947?0.f:30.f;
    for(unsigned i=0;i<4;i++){
        float at=start+3+4*i;
        if(old<at&&f>=at){
            float x=58.f+15.f*i;
            igv_flash(a,scroll_trail.ink,x,65+35*i,-16);
            igv_flash(a,scroll_trail.ink,-x,150-22*i,18);
        }
    }
    scroll_trail.last=f;
    if(f>=start+15)scroll_trail.actor=0;
}
static struct {unsigned mid;float cursor;} igv_motion;
static bool igv_scene_enabled(void);
static void igv_advance(Word a,float f){
    if(f<=igv_motion.cursor)return;
    for(unsigned j=0;j<ARRAY_SIZE(ig_visual_cues);j++){
        const struct IGVisualCue *c=ig_visual_cues+j;
        if(c->mid==igv_motion.mid&&c->at>igv_motion.cursor&&c->at<=f){
            igv_flash(a,c->fx,c->x,c->fx==IGV_SAND?30:c->fx==IGV_WAVE?64:98,c->z);
        }
    }
    /* Stamp only during actual travel. The previous sample stays in world
       space, so a changed heading never swings the entire trail around. */
    bool plunge=node==4137;
    if(((plunge&&!igv_scene_enabled())||node==4107||node==4109)&&!area_paused&&igv.handle){
        float old=igv_motion.cursor;
        if(f<=(plunge?26.f:18.f)&&(old<0.f||(unsigned)(old/3)!=(unsigned)(f/3)))
            igv_flash(a,plunge?IGV_PLUNGE:IGV_SLASH,0,plunge?163:105,plunge?0:-32);
    }
    igv_motion.cursor=f;
}
static void igv_start(Word a,unsigned mid,float entry,float first){
    scroll_trail.actor=0;
    igv_motion.mid=mid;igv_motion.cursor=entry-.01f;
    igv_advance(a,first);
    if(silk(node)>=0)igv_flash(a,IGV_PULL,-30,132,26);

}
enum IGSpan {IGS_OFF,IGS_DASH,IGS_HANG,IGS_ESCAPE,IGS_LEAP,IGS_SWOOP,IGS_RETURN,IGS_DIVE,IGS_THROW};
static struct {
    Word actor,handle,table,line,evidence,child;
    unsigned area,kind;
    float at[3],life;
    bool drew,origin_ok;
    float origin[3];
} ig_span;
#include "wire_pose.inc"
static Call igv_draw_next;
static bool igv_same_span(void){
    return ig_span.actor&&ig_span.actor==owner&&ig_span.handle==igv.handle&&
        ig_span.table==igv.table&&ig_span.line==igv.line&&igv_valid(owner)&&
        ig_span.area==B(owner,0x1054);
}
static Word igv_child(void){
    Word ent=ig_span.evidence,obj=ig_span.child;
    if(!obj&&ent&&U(ent,0)==base+0x1731578)obj=U(ent,0x150);
    if(!obj||U(obj,0)!=base+0x17317dc||U(obj,0xf4)!=ig_span.line)return 0;
    ig_span.evidence=0;ig_span.child=obj;
    return obj;
}
static void igv_release(void){
    ig_span.origin_ok=false;
    if(igv_same_span()){
        Word obj=igv_child();
        if(obj&&U(U(obj,0),0x70)==base+0x9bd2d4)call(0x9bd2d4,obj,0,0,0);
    }
    if(ig_span.actor)IGV_LOG("[ig] strand end type=%u age=%u drew=%u",ig_span.kind,(unsigned)ig_span.life,ig_span.drew);
    ig_span.actor=ig_span.evidence=ig_span.child=0;ig_span.kind=IGS_OFF;
}
static void igv_plot(Word packet,Word renderer){
    Word a=owner;
    if(!igv_same_span()||!bound(a)||igv_child()!=renderer)return;
    Word verts=U(packet,0xb0),offset=H(packet,0xd4);
    if(!verts||B(verts,125)!=13||offset<128||offset>768||offset%4)return;
    unsigned k=ig_span.kind;
    unsigned joint=(k==IGS_HANG||k==IGS_ESCAPE)?12:8;
    Word wrist=((Call)(uintptr_t)U(U(a,0),0xd0))(a,joint,0,0);
    if(!wrist)return;
    float start[3],d[3],sq=0;
    for(unsigned j=0;j<3;j++){
        start[j]=F(wrist,48+4*j);
        float diff=start[j]-F(a,0x40+4*j);
        if(!(diff>=-350&&diff<=350))return;
        d[j]=(insect.enabled&&insect.actor==a&&wing.kind==k?insect.position[j]:ig_span.at[j])-start[j];sq+=d[j]*d[j];
    }
    if(!(sq>100&&sq<9000000))return;
    for(unsigned j=0;j<3;j++)ig_span.origin[j]=start[j];
    ig_span.origin_ok=true;
    /* The renderer interpolates two origin-relative sets. Preserve all W
       components, and let the next callback submit the draw exactly once. */
    for(unsigned i=0;i<13;i++){
        float t=i/12.f,amt=t*(1.f-t)*(k==IGS_HANG?10.f:21.f);
        unsigned phase=(unsigned)(ig_span.life*1385)+i*4579;
        float drift[]={amt*hm_hud_sine(phase),-amt,amt*hm_hud_sine(phase+16384)};
        for(unsigned j=0;j<3;j++){
            float v=start[j]+t*d[j]+drift[j];
            for(unsigned side=0;side<2;side++)
                F(verts,offset+16*(side*13+i)+4*j)=v-F(verts,32+side*16+4*j);
        }
    }
    if(!ig_span.drew){
        ig_span.drew=true;
        IGV_LOG("[ig] strand draw type=%u node=%u joint=%u sq=%u",k,node,joint,(unsigned)sq);
    }
}
static Word igv_draw(Word packet,Word scene,Word pass,Word result){
#ifdef IG_TRACE
    if(trace_contact_draw&&packet){
        trace_contact_draw=false;
        contact_sample(owner,2);
    }
#endif
    if(ig_span.actor&&igv.line&&packet){
        Word item=U(packet,8);
        if(item&&U(item,0xf4)==igv.line)igv_plot(packet,item);
    }
    return igv_draw_next(packet,scene,pass,result);
}
static bool igv_install(void){
    if(!morph_weapon_entry(0xab1bec,0xe92d4800,0xe5d0c046))return false;
    if(U(base,0xab1bec)!=0xe51ff004&&(U(base,0xab1bf4)!=0xe24cc001||U(base,0xab1bf8)!=0xe35c002f))return false;
    forge_hook_create((void*)(base+0xab1bec),(void*)igv_draw,(void**)&igv_draw_next);
    return igv_draw_next!=0;
}
static unsigned igv_kind(Word a){
    if(!bound(a))return IGS_OFF;
    float f=F(a,0x500);
    if(field.holding)return IGS_HANG;
    if(field_cast(node)&&f>=(node==511?13:node==528?7:node==1093?5:10))return IGS_DASH;
    if(field.pulling&&field.age<field.release)return IGS_DASH;
    if(recovery_start(node)&&f>=6)return IGS_ESCAPE;
    if((node==4010||node==4012)&&f>=2)return IGS_LEAP;
    if(node==4011&&f<18)return IGS_LEAP;
    if(glide_starter(node)&&f>=(node==4209?GLIDE_GROUND:node==4207?GLIDE_AIR:0))return IGS_SWOOP;
    if(glide_loop(node))return IGS_SWOOP;
    if((node==3991||node==3993||node==3994)&&f>=4&&f<=27)return IGS_RETURN;
    if((node==4135||node==4140)&&f>=4&&f<26)return IGS_DIVE;
    if(node==4218)return IGS_THROW;
    return IGS_OFF;
}
static void igv_endpoint(Word a,unsigned kind){
    float *at=ig_span.at;
    if(kind==IGS_DASH){
        for(unsigned j=0;j<3;j++)at[j]=field.anchor[j];
    }else if(kind==IGS_SWOOP||kind==IGS_THROW){
        float dx=flight_x-F(a,0x40),dy=flight_y-F(a,0x44),dz=flight_z-F(a,0x48);
        if(directed&&dx*dx+dy*dy+dz*dz<=6000000.f){
            at[0]=flight_x;at[1]=flight_y;at[2]=flight_z;
        }else igv_position(a,at,0,150,1000);
    }else if(kind==IGS_HANG)igv_position(a,at,0,335,359);
    else if(kind==IGS_LEAP)igv_position(a,at,0,525,392);
    else if(kind==IGS_RETURN)igv_position(a,at,0,352,-392);
    else if(kind==IGS_DIVE)igv_position(a,at,0,449,28);
    else igv_position(a,at,0,260,480);
}
static const float *igv_hang(Word a){
    return a==owner&&field.holding&&ig_span.kind==IGS_HANG&&igv_same_span()?ig_span.at:0;
}
#include "w13_trails.inc"
#include "silk_pose.inc"
static void igv_tick(Word a,float dt){
    if(!a||ig_locked(a)||!hud_visible){wing.actor=0;scroll_trail.actor=0;igv_trails_clear();igv_release();return;}
    scroll_scatter(a,dt);
    if(ig_span.actor&&!igv_same_span()){wing.actor=0;igv_release();}
    if(dt<=0)return;
    igv_load();
    unsigned colors=extracts(a);
    unsigned gain=igv.observed==a?colors&~igv.colors:0;
    igv.observed=a;igv.colors=colors;
    if(!igv_valid(a)){wing.actor=0;igv_trails_clear();return;}
    igv_trails(a,dt,colors);
    if(gain){
        /* +2860 bits 18/19/20 follow GU red/orange/white, independent of
           sprite order or the colour held by an insect still in flight. */
        static const uint8_t flare[]={IGV_RED,IGV_ORANGE,IGV_WHITE};
        if(colors==7)igv_flash(a,IGV_TRIPLE,-25,119,4);
        else for(unsigned j=0;j<3;j++)if(gain&(1u<<j))igv_flash(a,flare[j],-29,128+j*9,13);
    }
    unsigned kind=igv_kind(a);
    bool same=kind&&kind==ig_span.kind&&igv_same_span();
    if(same&&kind==IGS_SWOOP&&directed)igv_endpoint(a,kind);
    if(ig_span.actor&&(!same||ig_span.life>=104.f))igv_release();
    if(!kind){wing_return(a,dt);return;}
    if(!ig_span.actor){
        float origin[3];igv_position(a,origin,0,111,0);
        if(!same)igv_endpoint(a,kind);
        Word proof=igv_emit(a,IGV_LINE,origin);
        if(!proof)return;
        ig_span.actor=a;ig_span.handle=igv.handle;ig_span.table=igv.table;ig_span.line=igv.line;
        ig_span.area=B(a,0x1054);ig_span.kind=kind;ig_span.evidence=proof;
        ig_span.life=0;ig_span.drew=false;
        if(!same)igv_emit(a,kind==IGS_RETURN?IGV_RETURN:IGV_PULL,origin);
    }
    bool solid=wing_cast(a,!same,dt);
    float age=ig_span.life;
    ig_span.life+=dt;
    /* Use only the last verified draw of this strand. Draw passes may
       repeat per game tick, so spawn motes on the gameplay clock. */
    if(!solid&&ig_span.origin_ok&&kind!=IGS_HANG&&age<48.f&&
       (unsigned)(age/3)!=(unsigned)(ig_span.life/3)){
        unsigned step=(unsigned)(ig_span.life/3);
        float t=(1+(step-1)%8)/9.f;
        float p[3];
        for(unsigned j=0;j<3;j++)p[j]=ig_span.origin[j]+t*(ig_span.at[j]-ig_span.origin[j]);
        p[0]+=12*hm_hud_sine(step*12037);p[2]+=12*hm_hud_sine(step*12037+16384);
        igv_emit(a,IGV_SILK_SPARK,p);
    }
    ig_span.origin_ok=false;
    if(!solid&&(!age||(unsigned)(age/5)!=(unsigned)(ig_span.life/5)))
        igv_emit(a,((unsigned)(ig_span.life/5)&1)?IGV_WING:IGV_BUG,ig_span.at);
}
#undef IGV_LOG
