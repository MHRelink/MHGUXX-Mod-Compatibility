/* Private GU line emitters. The simulation publishes 3D samples. Only
   our own four EFX definitions reach the strip vertex override. */
enum { THREAD_POINTS=25, THREAD_PAIRS=4, THREAD_LIFE=90, THREAD_UID=0x4b80 };
struct WireCast {
    unsigned node,kind,count;
    float first,travel,release;
    struct {unsigned joint;float dest[3];} line[2];
};
#include "db_silk.h"
struct Thread3D {
    unsigned kind,arm,area,variant;
    Word actor,manager,child[2],receipt[2];
    float age,life,flight;
    bool visible,reported;
    float points[THREAD_POINTS][3];
};
static struct Thread3D strand[THREAD_PAIRS];
static struct {
    Word manager,arc,handle,resources[4],actor;
    unsigned area,used;
    float anchor[3],phase,honed,lift,length,arms[2][3];
    bool failed,lenses,glints,pin_lenses;
} silk;
/* Set only for individual curves accepted by the scene renderer. If the
   atlas or frame budget is unavailable GU retains its original strips. */
static unsigned scene_lines;
static void (*stock_strip)(Word,Word,Word,Word);
static bool silk_path(Word p,const char *name){
    for(unsigned i=0;i<64;i++){
        char c=B(p,8+i);
        if((c=='\\'?'/':c)!=name[i])return false;
        if(!c)return true;
    }
    return false;
}
static bool silk_load(void){
    Word manager=U(base,0x18509e8),files=U(base,0x2126a64);
    if(!stock_strip||!files||!manager||manager!=U(base,0x188a0d4)||U(manager,0)!=base+0x1731534||silk.failed)
        return false;
    if(silk.handle&&silk.manager==manager)return true;
    if(!silk.arc){
        typedef Word (*Load)(Word,Word,const char*,Word);
        silk.arc=((Load)(uintptr_t)U(U(files,0),0x30))(files,base+0x2124df0,"arc/rise_db/silk",1);
        if(!silk.arc){silk.failed=true;return false;}
    }
    if(B(silk.arc,0x50)&0x50){silk.failed=true;forge_log(2,"[db] silk archive unavailable");return false;}
    if(!(B(silk.arc,0x50)&1))return false;
    Word list=U(silk.arc,0x64),count=U(silk.arc,0x68),pel=0;
    if(!list||(count!=24&&count!=23&&count!=21&&count!=13))return false;
    static const char *const names[4]={"effect/rise_db/strand0","effect/rise_db/strand1",
        "effect/rise_db/strand2","effect/rise_db/strand3"};
    for(unsigned i=0;i<count;i++){
        Word p=U(list,4*i);
        if(!p||!(B(p,0x50)&1))return false;
        if(B(p,0x50)&0x50){silk.failed=true;return false;}
        if(U(p,0)==base+0x175261c&&silk_path(p,"effect/pel/pl/rise_db"))pel=p;
        for(unsigned j=0;j<4;j++)if(silk_path(p,names[j]))silk.resources[j]=p;
    }
    if(!pel||!silk.resources[0]||!silk.resources[1]||!silk.resources[2]||!silk.resources[3]){
        forge_log(2,"[db] incomplete silk bank");silk.failed=true;return false;
    }
    Word handle=call(0x3268d8,manager,pel,0,0);
    if(!handle||U(handle,4)>=U(manager,0x5c)){silk.failed=true;return false;}
    silk.manager=manager;silk.handle=handle;silk.lenses=count>=21;silk.glints=count>=23;silk.pin_lenses=count>=24;
    forge_log(1,"[db] silk ready members=%u",count);
    return true;
}
static Word silk_spawn(Word a,unsigned index,const float *where){
    if(a!=owner||!silk.handle||silk.manager!=U(base,0x18509e8)||silk.manager!=U(base,0x188a0d4))return 0;
    _Alignas(16) Word memory[68];
    Word req=(Word)(uintptr_t)memory;
    call(0x40b10,req,0,0,0);
    U(req,8)=2;U(req,20)|=1;U(req,44)=0;
    for(unsigned i=0;i<3;i++)F(req,32+4*i)=where[i];
    typedef Word (*Create)(Word,Word,Word,Word,Word,Word);
    Word receipt=((Create)(uintptr_t)U(U(a,0),0x138))(a,silk.handle,2,THREAD_UID+index,req,U(a,0x3310));
    call(0x40b50,req,0,0,0);
    return receipt;
}
static bool silk_owned(const struct Thread3D *t){
    return t->actor&&t->actor==owner&&t->manager==U(base,0x18509e8)&&t->manager==U(base,0x188a0d4)&&
        t->area==B(t->actor,0x1054);
}
static Word silk_child(struct Thread3D *t,unsigned layer){
    Word p=t->receipt[layer],child=t->child[layer];
    if(!child&&p&&U(p,0)==base+0x1731578)child=U(p,0x150);
    if(!child||U(child,0)!=base+0x17317dc||U(child,0xf4)!=silk.resources[t->variant+layer])return 0;
    t->receipt[layer]=0;
    return t->child[layer]=child;
}
static void end_thread(struct Thread3D *t){
    t->visible=false;
    if(silk_owned(t)){
        for(unsigned j=0;j<2;j++){
            Word child=silk_child(t,j);
            if(child&&U(U(child,0),0x70)==base+0x9bd2d4)call(0x9bd2d4,child,0,0,0);
        }
    }
    if(t->kind)TRACE("[db] silk end family=%u node=%u age=%u",t->kind,node,(unsigned)t->age);
    t->actor=t->kind=0;
    t->child[0]=t->child[1]=t->receipt[0]=t->receipt[1]=0;
}
static void reset_silk(bool scene){
    scene_lines=0;
    for(unsigned i=0;i<THREAD_PAIRS;i++)end_thread(strand+i);
    silk.actor=0;silk.phase=silk.honed=0;
    if(scene){
        thread_view.actor=0;
        silk.handle=silk.arc=silk.manager=0;silk.failed=false;
        for(unsigned i=0;i<4;i++)silk.resources[i]=0;
    }
}
static void render_strand(Word geometry,Word render,Word pass,Word out){
    Word effect=U(geometry,8);
    if(!effect||!silk.handle){stock_strip(geometry,render,pass,out);return;}
    Word resource=U(effect,0xf4);
    unsigned k=0;
    while(k<4&&resource!=silk.resources[k])k++;
    if(k==4){stock_strip(geometry,render,pass,out);return;}
    Word p=U(geometry,0xb0),off=H(geometry,0xd4);
    if(!p||B(p,125)!=THREAD_POINTS||off<0x80||off>0x300){
        stock_strip(geometry,render,pass,out);return;
    }
    for(unsigned i=0;i<THREAD_PAIRS;i++){
        struct Thread3D *t=strand+i;
        if(!t->visible||t->variant!=(k&~1u)||!silk_owned(t)||silk_child(t,k&1)!=effect)continue;
        if(scene_lines&(1u<<i))break;
        for(unsigned s=0;s<2;s++)
            for(unsigned j=0;j<THREAD_POINTS;j++)
                for(unsigned axis=0;axis<3;axis++)
                    F(p,off+16*(s*THREAD_POINTS+j)+axis*4)=t->points[j][axis]-F(p,32+16*s+4*axis);
        if(!t->reported){
            t->reported=true;
            TRACE("[db] silk drawn channel=%u family=%u node=%u f=%u from=%d,%d,%d to=%d,%d,%d",i,t->kind,node,
                (unsigned)F(owner,0x500),(int)t->points[0][0],(int)t->points[0][1],(int)t->points[0][2],
                (int)t->points[24][0],(int)t->points[24][1],(int)t->points[24][2]);
        }
        stock_strip(geometry,render,pass,out);return;
    }
    /* GU draws one last time after retirement. Collapse both buffers
       instead of skipping the rest of the shared render chain. */
    for(unsigned s=0;s<2;s++)
        for(unsigned j=0;j<THREAD_POINTS;j++)
            for(unsigned axis=0;axis<3;axis++)F(p,off+16*(s*THREAD_POINTS+j)+axis*4)=0.f;
    stock_strip(geometry,render,pass,out);
}
static void install_silk(void){
    Word site=base+0xab1bec;
    if((U(site,0)==0xe92d4800&&U(site,4)==0xe5d0c046&&U(site,8)==0xe24cc001&&U(site,12)==0xe35c002f)||
       (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3)))
        forge_hook_create((void*)site,(void*)render_strand,(void**)&stock_strip);
    if(!stock_strip)forge_log(2,"[db] world line renderer unavailable");
}

/* Reset and reissue a line before its native lifetime. A pin can
   outlive any number of individual hunter motions. */
static struct Thread3D *start_thread(Word a,unsigned slot_id,unsigned kind,unsigned arm,
                                    unsigned variant,float dt){
    struct Thread3D *t=strand+slot_id;
    bool keep=t->kind==kind&&t->variant==variant&&t->arm==arm&&silk_owned(t);
    float age=keep?t->age:0;
    if(!keep||t->life>=THREAD_LIFE){
        end_thread(t);
        t->kind=kind;t->actor=a;t->manager=silk.manager;t->area=B(a,0x1054);
        t->arm=arm;t->variant=variant;t->reported=false;t->life=0;
        float pos[]={F(a,0x40),F(a,0x44)+100.f,F(a,0x48)};
        for(unsigned j=0;j<2;j++)t->receipt[j]=silk_spawn(a,variant+j,pos);
        if(!t->receipt[0]&&!t->receipt[1]){end_thread(t);return 0;}
    }
    t->age=age+dt;t->life+=dt;
    silk.used|=1u<<slot_id;
    return t;
}
static bool wrist_point(Word a,unsigned arm,float *pos){
    Word joint=pin_joint_matrix(a,arm);
    if(!joint)return false;
    for(unsigned j=0;j<3;j++){
        pos[j]=F(joint,48+4*j);
        if(!(absolute(pos[j]-F(a,0x40+4*j))<340.f))return false;
    }
    return true;
}
static float portion(float t){return t>1.f?1.f:t<0.f?0.f:t;}
static float silk_depth(const float *p){
    float v=0;
    for(unsigned j=0;j<3;j++)v+=(p[j]-thread_view.eye[j])*thread_view.forward[j];
    return v;
}
static void silk_to(Word a,unsigned slot_id,unsigned family,unsigned arm,const float *target,float dt,
                    const struct WireCast *cast){
    float wrist[3];
    if(!wrist_point(a,arm,wrist))return;
    float dx=target[0]-wrist[0],dy=target[1]-wrist[1],dz=target[2]-wrist[2];
    float visible=1.f;
    if(thread_view.actor==a&&thread_view.area==B(a,0x1054)){
        float near=silk_depth(wrist),far=silk_depth(target);
        if(near<105.f)return;
        if(far<105.f)visible=(near-105.f)/(near-far);
    }
    float distance=wire_length(dx,dy,dz);
    if(!(distance>10&&distance<3250))return;
    struct Thread3D *t=start_thread(a,slot_id,family,arm,0,dt);
    if(!t)return;
    bool bind=family==THREAD_KUNAI;
    t->flight=cast?cast->travel:9.f;
    if(cast)t->age=F(a,0x500)-cast->first;
    float head=bind||family==THREAD_HANG?1.f:portion(t->age/t->flight);
    if(visible<head)head=visible;
    float bend=distance*(bind?.042f:.019f);
    if(bend>20.f)bend=20.f;
    if(!bind&&t->age<17.f)bend+=19.f*(1.f-t->age/17.f);
    if(cast)bend*=portion(head*2.f);
    for(unsigned i=0;i<THREAD_POINTS;i++){
        float u=i/24.f,q=u*head;
        float sag=4.f*u*(1.f-u)*bend;
        unsigned phase=(unsigned)(t->age*1830.f)+i*3600;
        t->points[i][0]=wrist[0]+dx*q+sag*hm_hud_sine(phase)*.54f;
        t->points[i][1]=wrist[1]+dy*q-sag*(bind?.83f:.37f);
        t->points[i][2]=wrist[2]+dz*q+sag*hm_hud_sine(phase+16384)*.54f;
    }
    t->visible=true;
    if(!(scene_lines&(1u<<slot_id))&&visible>=1.f&&
       (t->age<=dt||(!bind&&(unsigned)(t->age/9.f)!=(unsigned)((t->age-dt)/9.f))))
        silk_spawn(a,4,t->points[24]);
}
/* A pair of tapered ribbons winds about the approach vector. Carry
   pitch, radius and angular phase into the drill. Pull the bright end
   of each ribbon through its own animated wrist as the blades open. */
static void twist(Word a,unsigned family,float f,float dt){
    bool hone=family==THREAD_HONE||family==THREAD_FLASH;
    bool end=moves[node].mid==219;
    bool fresh=strand[0].kind!=family||strand[0].variant!=2||!silk_owned(strand);
    unsigned yaw=H(a,0xfec);
    float fx=hm_hud_sine(yaw),fz=hm_hud_sine(yaw+16384);
    float pitch=hone?1.f:thrust(node)?((node==4436||node==4439||node==4409||node==4406)?-.669f:.35f):.18f;
    float span=hone?122.f:thrust(node)?298.f:end?196.f:144.f;
    float ease=fresh?1.f:portion(dt*.21f);
    silk.lift+=ease*(pitch-silk.lift);
    silk.length+=ease*(span-silk.length);
    float lift=silk.lift,flat=pin_length(1.f-lift*lift);
    float radius=hone?95.f:thrust(node)?78.f:92.f+8.f*hm_hud_sine((unsigned)(drill.age*3040.f));
    float gain=1.f;
    if(end){
        gain=portion((39.f-f)/13.f);
        radius+=48.f*portion((f-16.f)/16.f);
    }
    if(family==THREAD_HONE)gain=portion((f-15.f)/9.f)*portion((83.f-f)/14.f);
    if(family==THREAD_FLASH)gain=portion(silk.honed/10.f);
    if(gain<.04f)return;
    float cx=F(a,0x40),cy=F(a,0x44)+(hone?92.f:87.f),cz=F(a,0x48);
    float centre[3]={cx,cy,cz};
    if(thread_view.actor==a&&thread_view.area==B(a,0x1054)){
        float view_gain=portion((silk_depth(centre)-104.f)/197.f);
        if(view_gain<.09f)return;
        gain*=view_gain;
    }
    for(unsigned side=0;side<2;side++){
        struct Thread3D *t=start_thread(a,side,family,side?12:8,2,dt);
        if(!t)continue;
        float wrist[3];
        bool has_wrist=wrist_point(a,t->arm,wrist);
        for(unsigned j=0;j<3;j++){
            float target=has_wrist?wrist[j]-centre[j]:0.f;
            silk.arms[side][j]+=(target-silk.arms[side][j])*(fresh?1.f:portion(dt*.36f));
        }
        float open=portion(t->age/5.f);
        float curl=hone?44900.f:thrust(node)?49500.f:end?57800.f-23100.f*portion((f-15.f)/20.f):62600.f;
        for(unsigned i=0;i<THREAD_POINTS;i++){
            float u=i/24.f;
            unsigned phase=(unsigned)silk.phase+side*32768u-(unsigned)(u*curl*open);
            float r=radius*gain*(.43f+.57f*hm_hud_sine(2600+(unsigned)(u*25100)));
            float across=r*hm_hud_sine(phase);
            float normal=r*hm_hud_sine(phase+16384);
            float along=(.53f-u)*silk.length*gain*open;
            float ahead=flat*along-lift*normal;
            float offset[3]={fx*ahead+fz*across,lift*along+flat*normal,fz*ahead-fx*across};
            float pull=(1.f-u)*(1.f-u)*(hone?.80f:end?.87f:.59f);
            for(unsigned j=0;j<3;j++)
                t->points[i][j]=centre[j]+offset[j]*(1.f-pull)+silk.arms[side][j]*pull*gain;
        }
        t->visible=true;
    }
    float rate=hone?2050.f:thrust(node)?4550.f:end?5850.f-3090.f*portion((f-13.f)/23.f):
        4950.f+1320.f*portion(drill.age/14.f);
    silk.phase+=dt*rate;
    while(silk.phase>=65536.f)silk.phase-=65536.f;
}
static unsigned cast_kind(float f){
    if(field.holding)return THREAD_HANG;
    if((field_cast(node)&&f>=6)||(field.pulling&&field.age<field.release))return THREAD_CAST;
    if(((node==1079||node==1086)&&f>=7)||((node==1076||node==1085)&&f<21))return THREAD_FALL;
    return THREAD_NONE;
}
/* The two Rasenzan registers are independent. For targeted casts,
   turn the destinations with the aim, then hand both wrists to twist.
   A Vault's anchor stays in the world while the hunter travels. */
static bool weapon_cast(Word a,float f,float dt){
    for(unsigned i=0;i<ARRAY_SIZE(wire_casts);i++){
        const struct WireCast *w=wire_casts+i;
        if(w->node!=node)continue;
        if(f<w->first||(w->release&&f>=w->release))return false;
        unsigned yaw=H(a,0xfec);
        float sn=hm_hud_sine(yaw),cs=hm_hud_sine(yaw+16384),cog[3];
        if(!wrist_point(a,1,cog)||cog[1]<F(a,0x44)+25.f)
            for(unsigned j=0;j<3;j++)cog[j]=F(a,0x40+4*j)+(j==1?91.f:0.f);
        for(unsigned k=0;k<w->count;k++){
            const float *v=w->line[k].dest;
            if(w->kind==THREAD_SPIRAL||strand[k].kind!=w->kind||!silk_owned(strand+k)){
                silk.anchor[0]=cog[0]+cs*v[0]+sn*v[2];
                silk.anchor[1]=cog[1]+v[1];
                silk.anchor[2]=cog[2]+cs*v[2]-sn*v[0];
                if(v[1]<0&&F(a,0x10f0)<cog[1]&&silk.anchor[1]<F(a,0x10f0)+9.f)
                    silk.anchor[1]=F(a,0x10f0)+9.f;
            }
            silk_to(a,k,w->kind,w->line[k].joint,silk.anchor,dt,w);
        }
        return true;
    }
    return false;
}
static void casting_line(Word a,unsigned k,float dt){
    bool start=strand[0].kind!=k||strand[0].variant!=0||!silk_owned(strand);
    if(start||k==THREAD_HANG){
        unsigned yaw=H(a,0xfec);
        float reach=k==THREAD_HANG?0:620;
        float up=k==THREAD_HANG?296:310;
        silk.anchor[0]=F(a,0x40)+reach*hm_hud_sine(yaw);
        silk.anchor[1]=F(a,0x44)+up;
        silk.anchor[2]=F(a,0x48)+reach*hm_hud_sine(yaw+16384);
        if(k==THREAD_CAST)for(unsigned j=0;j<3;j++)silk.anchor[j]=field.anchor[j];
    }
    silk_to(a,0,k,12,silk.anchor,dt,0);
}
static void silk_step(Word a,float dt){
    if(!a||!hud_visible||quest_ended){
        if(silk.actor)reset_silk(false);
        return;
    }
    if(silk.actor&&(silk.actor!=a||silk.area!=B(a,0x1054)))reset_silk(false);
    if(!silk_load())return;
    silk.actor=a;silk.area=B(a,0x1054);silk.used=0;
    if(bound(a)){
        float f=F(a,0x500);
        unsigned cast=cast_kind(f);
        if(cast)casting_line(a,cast,dt);
        else if(!weapon_cast(a,f,dt)){
            if(thrust(node)||drilling(node)||(moves[node].mid==219&&f<39.f))twist(a,THREAD_SPIRAL,f,dt);
            else if((node==4467||node==4468)&&f>=15&&f<=83)twist(a,THREAD_HONE,f,dt);
            else if(silk.honed>0)twist(a,THREAD_FLASH,f,dt);
        }
    }
    if(silk.honed>0)silk.honed-=dt;
    for(unsigned i=0;i<BIND_LIMIT;i++){
        float p[3];
        if(pins[i].mark.target&&pins[i].area==silk.area&&locate(a,&pins[i].surface,p))
            silk_to(a,2+i,THREAD_KUNAI,i?12:8,p,dt,0);
    }
    for(unsigned i=0;i<THREAD_PAIRS;i++)if(!(silk.used&(1u<<i))&&strand[i].kind)end_thread(strand+i);
}
static void hone_light(void){silk.honed=19.f;}
