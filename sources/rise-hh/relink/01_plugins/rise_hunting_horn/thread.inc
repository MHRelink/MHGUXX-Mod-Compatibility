/* GU's type 1 emitter stores two sets of control points relative to
 * separate particle origins. Only a verified HH instance is editable. */
static Call original_thread;
#include "insect_frame.h"
#include "bug_motion.h"
static struct BugFrame insect __attribute__((used));
enum CordKind { C_NONE,C_DASH,C_HANG,C_ESCAPE,C_SLIDE,C_LEAP,C_QUAKE };
static struct {
    Word actor,manager,proof,child;
    unsigned area,kind;
    float at[3],age,wrist[3];
    float clock,origin[3];
    bool sampled;
    bool visible;
} cord;
static bool own_cord(Word a){
    return a&&owner==a&&cord.actor==a&&cord.manager==fx.manager&&current_bank()&&
           cord.area==B(a,0x1054)&&!action_locked(a);
}
static const float *hang_point(Word a){
    return cord.kind==C_HANG&&field.holding&&own_cord(a)?cord.at:0;
}
static Word cord_effect(void){
    Word p=cord.proof,c=cord.child;
    if(!c&&p&&U(p,0)==base+0x1731578)c=U(p,0x150);
    if(!c||U(c,0)!=base+0x17317dc||U(c,0xf4)!=fx.line)return 0;
    cord.proof=0;
    return cord.child=c;
}
static void clear_cord(void){
    if(own_cord(owner)){
        Word c=cord_effect();
        if(c&&U(U(c,0),0x70)==base+0x9bd2d4)call(0x9bd2d4,c,0,0,0);
    }
    cord.actor=cord.proof=cord.child=0;
    cord.kind=C_NONE;
}
static void place_thread(Word g,Word effect){
    Word a=owner;
    if(!own_cord(a)||!bound(a)||cord_effect()!=effect)return;
    Word p=U(g,0xb0),off=H(g,0xd4);
    if(!p||B(p,125)!=13||off<0x80||off>0x300)return;
    unsigned kind=cord.kind;
    unsigned joint=kind==C_HANG||kind==C_ESCAPE?12:8;
    Word arm=((Call)(uintptr_t)U(U(a,0),0xd0))(a,joint,0,0);
    if(!arm)return;
    float x[3],v[3],square=0;
    for(unsigned i=0;i<3;i++){
        x[i]=F(arm,48+4*i);
        float gap=x[i]-F(a,0x40+4*i);
        if(!(gap>=-350&&gap<=350))return;
        v[i]=(insect.actor==a&&insect.kind==kind?insect.position[i]:cord.at[i])-x[i];square+=v[i]*v[i];
    }
    cord.sampled=false;
    if(!(square>100&&square<9000000))return;
    for(unsigned i=0;i<3;i++)cord.wrist[i]=x[i];
    cord.sampled=true;
    for(unsigned i=0;i<13;i++){
        float t=i/12.f;
        float slack=t*(1.f-t)*(kind==C_QUAKE?9.f:kind==C_HANG?13.f:23.f);
        unsigned angle=(unsigned)(cord.age*1950)+i*4096;
        float bend[]={slack*hm_hud_sine(angle),-slack,slack*hm_hud_sine(angle+16384)};
        for(unsigned set=0;set<2;set++)for(unsigned j=0;j<3;j++)
            F(p,off+(set*13+i)*16+4*j)=x[j]+v[j]*t+bend[j]-F(p,32+16*set+4*j);
    }
    if(!cord.visible){
        cord.visible=true;
        TRACE("[hh] cord drawn=%u node=%u joint=%u square=%u",kind,node,joint,(unsigned)square);
    }
}
static Word draw_thread(Word g,Word render,Word pass,Word out){
    Word effect=g?U(g,8):0;
    /* Native teardown may queue one last draw after +9bd2d4. Relinquish
       point placement while leaving the render chain and its result intact. */
    if(fx.line&&effect&&U(effect,0xf4)==fx.line)place_thread(g,effect);
    return original_thread(g,render,pass,out);
}
static bool install_thread(void){
    if(!morph_weapon_entry(0xab1bec,0xe92d4800,0xe5d0c046))return false;
    if(U(base,0xab1bec)!=0xe51ff004&&(U(base,0xab1bf4)!=0xe24cc001||U(base,0xab1bf8)!=0xe35c002f))return false;
    forge_hook_create((void*)(base+0xab1bec),(void*)draw_thread,(void**)&original_thread);
    return original_thread!=0;
}
static unsigned cord_window(float f){
    if(casting(node))return f>=(node==488?13:node==486?7:node==1033?5:10)?C_DASH:0;
    if(field.pulling&&field.age<field.release)return C_DASH;
    if(field.holding)return C_HANG;
    if(recovering(node))return f>=6?C_ESCAPE:0;
    if(node==1054||node==1063)return f<(node==1054?16:30)?C_ESCAPE:0;
    if(node==4024&&f>=24&&f<116)return C_SLIDE;
    if((node==4110&&f>=1)||(node==4116&&f<22))return C_LEAP;
    if(node==4059&&anchor.target&&f<80)return C_QUAKE;
    return C_NONE;
}
static struct {Word actor;float age,from[3];} departing;
static bool wrist_now(Word a,unsigned kind,float p[3]){
    Word q=U(U(a,0),0xd0);
    unsigned joint=kind==C_HANG||kind==C_ESCAPE?12:8;
    Word h=q?((Call)(uintptr_t)q)(a,joint,0,0):0;
    if(!h)return false;
    for(unsigned i=0;i<3;i++){
        p[i]=F(h,48+4*i);
        float gap=p[i]-F(a,0x40+4*i);
        if(!(gap>=-350&&gap<=350))return false;
    }
    return true;
}
// Retire on the same actor and in the same area only. A transition,
// another cast or a resource handoff cannot inherit the previous ribbon.
static void return_wing(Word a,float dt){
    if(!departing.actor)return;
    float hand[3];
    Word m=U(base,0x184d750);
    if(!insect.enabled||a!=departing.actor||owner!=a||!bound(a)||action_locked(a)||
       insect.area!=B(a,0x1054)||!m||U(m,0x54)!=insect.camera||U(insect.camera,0x85c)!=a||
       !wrist_now(a,insect.kind,hand)||(departing.age+=dt)>=10){
        departing.actor=0;return;
    }
    float t=departing.age*.1f;
    float u=t*t*(3-2*t);
    for(unsigned i=0;i<3;i++)insect.position[i]=departing.from[i]+u*(hand[i]-departing.from[i]);
    insect.position[1]+=t*(1-t)*120;
    for(unsigned i=0;i<3;i++)insect.hand[i]=hand[i];
    insect.release=t;insect.age+=dt;insect.actor=a;
}
static bool wing_pose(Word a){
    if(!insect.enabled||!own_cord(a)||cord.kind==C_QUAKE)return false;
    Word m=U(base,0x184d750),camera=m?U(m,0x54):0;
    if(!camera||U(camera,0x85c)!=a||!wrist_now(a,cord.kind,insect.hand))return false;
    float age=cord.clock;
    if(!(age>=0&&age<100000.f))return false;
    float phase=age-80.f*(unsigned)(age/80.f);
    unsigned k=(unsigned)phase;
    if(k>=80)return false;
    float d[3];
    for(unsigned i=0;i<3;i++)
        d[i]=86.f*(bug_offset[k][i]+(phase-k)*(bug_offset[k+1][i]-bug_offset[k][i]));
    float sn=insect.sn,cs=insect.cs;
    float off[]={-cs*d[0]-sn*d[2],d[1],sn*d[0]-cs*d[2]};
    // Keep the outer wings clear of the stock health bar in the default
    // hanging camera. No changes to field.anchor, cord.at or the camera.
    if(cord.kind==C_HANG)off[1]-=34.f;
    float t=age/9.f;
    if(t>1||cord.kind==C_HANG)t=1;
    t=t*(2-t);
    for(unsigned i=0;i<3;i++){
        float start=cord.origin[i];
        insect.position[i]=start+t*(cord.at[i]+off[i]-start);
    }
    insect.camera=camera;insect.area=cord.area;insect.age=age;
    insect.kind=cord.kind;insect.release=0;insect.actor=a;
    return true;
}
static void move_cord(Word a,float dt){
    unsigned kind=a&&bound(a)&&fx.line&&current_bank()?cord_window(F(a,0x500)):0;
    if(kind==C_QUAKE&&!tether_point(a,cord.at))kind=0;
    bool keep=kind&&cord.kind==kind&&own_cord(a);
    if(!kind&&cord.actor&&insect.enabled&&insect.kind==cord.kind&&insect.camera&&
       insect.area==cord.area&&own_cord(a)&&bound(a)&&cord.kind!=C_QUAKE&&insect.age==cord.clock){
        departing.actor=a;departing.age=0;
        for(unsigned i=0;i<3;i++)departing.from[i]=insect.position[i];
    }
    if(cord.actor&&(!keep||cord.age>=105.f))clear_cord();
    if(!kind){return_wing(a,dt);return;}
    departing.actor=0;
    if(!cord.actor){
        float from[]={F(a,0x40),F(a,0x44)+100.f,F(a,0x48)};
        if(kind==C_DASH)for(unsigned i=0;i<3;i++)cord.at[i]=field.anchor[i];
        else if(!keep&&kind!=C_QUAKE){
            unsigned yaw=H(a,0xfec);
            float ahead=kind==C_HANG?359:kind==C_ESCAPE?480:kind==C_SLIDE?700:190;
            float up=kind==C_HANG?235:kind==C_ESCAPE?160:kind==C_SLIDE?105:465;
            cord.at[0]=from[0]+ahead*hm_hud_sine(yaw);
            cord.at[1]=from[1]+up;
            cord.at[2]=from[2]+ahead*hm_hud_sine(yaw+16384);
        }
        bool scene=insect.enabled&&kind!=C_QUAKE;
        Word proof=scene?0:light(a,FX_LINE,from);
        if(!scene&&!proof)return;
        cord.actor=a;cord.kind=kind;cord.proof=proof;cord.manager=fx.manager;
        cord.area=B(a,0x1054);cord.age=0;cord.visible=cord.sampled=false;
        if(!keep){
            cord.clock=0;
            ++insect.sequence;
            unsigned yaw=H(a,0xfec);
            insect.sn=hm_hud_sine(yaw);insect.cs=hm_hud_sine(yaw+16384);
            insect.camera=0;
            if(!insect.enabled||!wrist_now(a,kind,cord.origin))
                for(unsigned i=0;i<3;i++)cord.origin[i]=from[i];
            light(a,FX_LINK,from);
        }
    }
    float elapsed=cord.age;
    cord.age+=dt;cord.clock+=dt;
    if(kind==C_QUAKE){
        if(!elapsed||(unsigned)(elapsed/12)!=(unsigned)(cord.age/12))light(a,FX_SPIKE,cord.at);
        return;
    }
    unsigned beat=(unsigned)(cord.age/5);
    bool solid=wing_pose(a);
    if(!solid&&!cord.proof&&!cord.child){
        float from[]={F(a,0x40),F(a,0x44)+100.f,F(a,0x48)};
        cord.proof=light(a,FX_LINE,from);
    }
    if(solid&&(cord.proof||cord.child)){
        Word old=cord_effect();
        if(old&&U(U(old,0),0x70)==base+0x9bd2d4)call(0x9bd2d4,old,0,0,0);
        cord.proof=cord.child=0;
    }
    if(!solid&&(!elapsed||(unsigned)(elapsed/5)!=beat))
        light(a,beat&1?FX_WING:FX_WIRE,cord.at);
    // One validated wrist sample per update. Never allocate in the draw hook.
    if(solid&&kind!=C_HANG&&cord.clock>=9&&cord.clock-dt<9)light(a,FX_ARRIVE,insect.position);
    if(!solid&&cord.sampled&&kind!=C_HANG&&elapsed<24&&
       (unsigned)(elapsed/3)!=(unsigned)(cord.age/3)){
        float t=cord.age/24.f;
        if(t>1)t=1;
        float at[3];
        for(unsigned i=0;i<3;i++)at[i]=cord.wrist[i]+t*(cord.at[i]-cord.wrist[i]);
        light(a,FX_DUST,at);
        if(t>=1){
            light(a,FX_ARRIVE,cord.at);
            for(unsigned j=0;j<4;j++){
                unsigned angle=j*16384+4096;
                float dot[]={cord.at[0]+42*hm_hud_sine(angle),cord.at[1]+43*hm_hud_sine(angle+16384),cord.at[2]};
                light(a,FX_SPRAY,dot);
            }
        }
    }
    cord.sampled=false;
}
static void lights_tick(Word a,float dt){
    if(!a||action_locked(a)){departing.actor=0;return;}
    if(!dt){
        if(cord.actor&&bound(a))wing_pose(a);
        else return_wing(a,0);
        return;
    }
    if(cord.actor&&!current_bank()){
        cord.actor=cord.proof=cord.child=0;
        cord.kind=C_NONE;
    }
    load_lights();
    if(!current_bank()){departing.actor=0;return;}
    move_cord(a,dt);
    const struct Cocoon *objects[]={&bead,&bloom};
    for(unsigned j=0;j<2;j++){
        const struct Cocoon *q=objects[j];
        if(q->remaining<=0||B(a,0x1054)!=q->area){fx.seed[j]=0;continue;}
        if((fx.seed[j]-=dt)>0)continue;
        fx.seed[j]=12;
        float at[]={q->pos[0],q->pos[1]+60.f,q->pos[2]};
        unsigned id=j?(q->age<BLOOM_START?FX_WAIT:FX_EGG0+egg_rank(q->energy)):FX_SEED;
        light(a,id,at);
        light(a,j?FX_BLOOM:FX_COCOON,at);
    }
}
