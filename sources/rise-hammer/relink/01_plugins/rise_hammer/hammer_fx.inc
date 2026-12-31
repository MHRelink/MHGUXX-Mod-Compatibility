/* Same private group-2 PEL registration as Rise CB. Only the private silk strip needs a live handle. */
static struct {
    Word arc,manager,handle,silk;
    float last,pulse,accent;
    unsigned pending;
    uint8_t retry;
    bool palette;
    unsigned aura;
    Word store,pel,rows,pel_row,silk_row,ribbon_row,table,handles,refs;
    bool registered;
} hfx;
static struct {
    Word resource,actor,manager,proof[8],child[8];
    unsigned area,yaw,reported;
    float center[3];
} redirect_fx;
#define FX_ARCHIVE "arc/forge/rise_hammer_fx"
#define HAMMER_SILK "effect/rise_hm/silk"
#define HAMMER_RIBBON "effect/rise_hm/aiki2"
/* GU +3268d8 returns manager->handles + slot*8. Registering a PEL
   already in the table increments its reference count too. A moved
   ARC row must not acquire a second lease on an unchanged PEL. */
static struct {Word manager,pel,handle;} registered_fx;
static void discard_threads(void);
static bool fx_slot(Word manager,Word pel,Word handle){
    if(!manager||!handle||!pel||manager!=U(base,0x18509e8)||
       manager!=U(base,0x188a0d4)||U(manager,0)!=base+0x1731534)return false;
    Word table=U(manager,0x60),handles=U(manager,0x64),refs=U(manager,0x68);
    /* At +3269f4 GU increments a 32-bit count per slot. Require the
       same live arrays before reading the slot, even if the manager
       itself has not moved. The game alone owns those counters. */
    if(!table||!handles||!refs||table!=hfx.table||handles!=hfx.handles||refs!=hfx.refs||
       handle<handles||((handle-handles)&7))return false;
    unsigned index=(handle-handles)/8;
    return index<U(manager,0x5c)&&U(table,index*4)==pel&&U(handle,4)==index&&U(refs,index*4);
}
static bool fx_member(Word p){return p&&(B(p,0x50)&0x51)==1;}
/* Before acquiring a PEL, mirror GU's first matching row at +326924.
   GU trusts handle+4 when incrementing the reference count. An index
   left over from another row would credit an unrelated effect. This
   scan runs only on acquisition, never during normal rendering. */
static bool fx_can_register(Word pel,unsigned capacity){
    unsigned first=capacity;
    for(unsigned i=0;i<capacity;i++){
        Word entry=U(hfx.table,4*i);
        if(entry==pel)return U(hfx.handles,8*i+4)==i;
        if(!entry&&first==capacity)first=i;
    }
    /* +326964 takes the first unoccupied row. Do not inherit a count
       still being released for the previous resource in that row. */
    return first<capacity&&!U(hfx.refs,4*first);
}
static bool fx_ready(void){
    if(!hfx.handle||!hfx.store||U(base,0x2126a64)!=hfx.store||
       !fx_slot(hfx.manager,hfx.pel,hfx.handle))return false;
    /* Validate the current list before reading any cached object. A silk
       generator and a Redirection ribbon have independent resources. */
    Word arc=hfx.arc,rows=hfx.rows;
    return HM_ARCHIVE(arc,FX_ARCHIVE)&&fx_member(arc)&&rows&&
        U(arc,0x64)==rows&&U(arc,0x68)==(hfx.palette?64u:61u)&&
        U(rows,hfx.pel_row)==hfx.pel&&U(rows,hfx.silk_row)==hfx.silk&&
        U(rows,hfx.ribbon_row)==redirect_fx.resource&&
        fx_member(hfx.pel)&&U(hfx.pel,0)==base+0x175261c&&
        fx_member(hfx.silk)&&fx_member(redirect_fx.resource)&&
        HM_RESOURCE_NAME(hfx.pel,"effect/pel/pl/rise_hm")&&
        HM_STRIP(hfx.silk,HAMMER_SILK)&&HM_STRIP(redirect_fx.resource,HAMMER_RIBBON);
}
static void fx_detach(void){
    hfx.rows=hfx.pel=hfx.silk=hfx.handle=0;
    hfx.pending=hfx.aura=0;hfx.pulse=0;hfx.palette=false;
    redirect_fx.resource=redirect_fx.actor=redirect_fx.manager=0;
    discard_threads();
}
static __attribute__((noinline)) void fx_load(void){
    Word manager=U(base,0x18509e8),resources=U(base,0x2126a64);
    bool active_pool=manager&&resources&&manager==U(base,0x188a0d4)&&U(manager,0)==base+0x1731534;
    Word table=active_pool?U(manager,0x60):0,handles=active_pool?U(manager,0x64):0;
    Word refs=active_pool?U(manager,0x68):0;
    /* Keep the pool identity even while a member is pending and no
       render handle is published. A reload can span several frames. */
    if(manager!=hfx.manager||resources!=hfx.store||table!=hfx.table||handles!=hfx.handles||refs!=hfx.refs){
        fx_detach();
        hfx.store=resources;hfx.manager=manager;hfx.arc=0;hfx.retry=0;
        hfx.table=table;hfx.handles=handles;hfx.refs=refs;hfx.registered=false;
    }
    if(!table||!handles||!refs)return;
    if(hfx.handle&&fx_ready())return;
    if(hfx.handle)fx_detach();
    unsigned capacity=U(manager,0x5c);
    if(!capacity)return;
    if(hfx.registered&&!fx_slot(manager,registered_fx.pel,registered_fx.handle)){
        /* Keep a valid reference through a partial handle rebuild.
           A smaller transient capacity also hides the old row. */
        unsigned i=(registered_fx.handle-handles)/8;
        if(i>=capacity||(U(table,4*i)==registered_fx.pel&&U(refs,4*i)))return;
        hfx.registered=false;hfx.arc=0;hfx.retry=0;
    }
    if(hfx.retry){hfx.retry--;return;}
    if(!hfx.arc){
        typedef Word (*Load)(Word,Word,const char*,Word);
        Word vt=U(resources,0);
        if(!vt||!U(vt,0x30))return;
        hfx.arc=((Load)(uintptr_t)U(vt,0x30))(resources,base+0x2124df0,FX_ARCHIVE,1);
        if(!hfx.arc){hfx.retry=59;return;}
    }
    /* The ARC can be repurposed while the PEL registration remains live. */
    if(!HM_ARCHIVE(hfx.arc,FX_ARCHIVE)){hfx.arc=0;return;}
    if(!fx_member(hfx.arc))return;
    Word objects=U(hfx.arc,0x64),count=U(hfx.arc,0x68);
    if(!objects||(count!=61&&count!=64))return;
    unsigned bank=count,line=count,ribbon=count;
    for(unsigned i=0;i<count;i++){
        Word p=U(objects,4*i);
        if(!fx_member(p))return;
        if(U(p,0)==base+0x175261c&&HM_RESOURCE_NAME(p,"effect/pel/pl/rise_hm"))bank=i;
        if(HM_STRIP(p,HAMMER_SILK))line=i;
        if(HM_STRIP(p,HAMMER_RIBBON))ribbon=i;
    }
    if(bank==count||line==count||ribbon==count)return;
    Word pel=U(objects,4*bank);
    Word handle=registered_fx.handle;
    if(registered_fx.manager!=manager||registered_fx.pel!=pel||!fx_slot(manager,pel,handle)){
        if(!fx_can_register(pel,capacity)){hfx.retry=59;return;}
        handle=call(0x3268d8,manager,pel,0,0);
        if(!fx_slot(manager,pel,handle)){hfx.retry=59;return;}
        registered_fx.manager=manager;registered_fx.pel=pel;registered_fx.handle=handle;
    }
    hfx.pel_row=4*bank;hfx.silk_row=4*line;hfx.ribbon_row=4*ribbon;
    hfx.rows=objects;hfx.pel=pel;hfx.silk=U(objects,hfx.silk_row);
    redirect_fx.resource=U(objects,hfx.ribbon_row);
    hfx.palette=count==64;hfx.handle=handle;hfx.registered=true;
    forge_log(1,"[hammer] fx ready members=%u",count);
}
#undef FX_ARCHIVE
static __attribute__((noinline)) Word fx_at(Word a,unsigned id,const float *at){
    if(!a||a!=owner||U(a,0)!=base+VT||action_locked(a)||
       (int16_t)H(a,0x13d6)<=0||!fx_ready()||id>=(hfx.palette?34u:31u))return 0;
    for(unsigned i=0;i<3;i++)if(!(at[i]>-200000.f&&at[i]<200000.f))return 0;
    uint8_t storage[0x110] __attribute__((aligned(16)));
    Word request=(Word)(uintptr_t)storage;
    call(0x40b10,request,0,0,0);
    U(request,8)=2;U(request,20)|=1;U(request,44)=0;
    for(unsigned i=0;i<3;i++)F(request,32+4*i)=at[i];
    typedef Word (*Spawn)(Word,Word,Word,Word,Word,Word);
    Word proof=((Spawn)(uintptr_t)U(U(a,0),0x138))(a,hfx.handle,2,0x4700+id,request,U(a,0x3310));
    call(0x40b50,request,0,0,0);
    if(!proof||(id<21&&(id%4||id>=12)))forge_log(1,"[hammer] fx=%u node=%u live=%u",id,node,!!proof);
    return proof;
}
static void fx_cog(Word a,float *center){
    Word resolve=U(U(a,0),0xd0);
    Word cog=resolve?((Call)(uintptr_t)resolve)(a,0,0,0):0;
    bool valid=cog&&F(cog,52)>F(a,0x44)+10.f&&F(cog,52)<F(a,0x44)+191.f;
    for(unsigned k=0;k<3&&valid;k++){
        float d=F(cog,48+4*k)-F(a,0x40+4*k);
        valid=d>=-240.f&&d<=240.f;
    }
    for(unsigned k=0;k<3;k++)center[k]=valid?F(cog,48+4*k):F(a,0x40+4*k)+(k==1?92.f:0.f);
}
static void fx_redirect(Word a){
    if(!hfx.handle||!redirect_fx.resource)return;
    redirect_fx.actor=a;
    redirect_fx.manager=hfx.manager;
    redirect_fx.area=B(a,0x1054);
    redirect_fx.yaw=H(a,0xfec);
    redirect_fx.reported=0;
    float *center=redirect_fx.center;
    fx_cog(a,center);
    Word first=fx_at(a,28,center),second=fx_at(a,29,center);
    unsigned count=0;
    for(unsigned j=0;j<8;j++){
        redirect_fx.child[j]=0;
        redirect_fx.proof[j]=fx_at(a,30,center);
        count+=!!redirect_fx.proof[j];
    }
    forge_log(1,"[hammer] redirection fx flashes=%u trails=%u",!!first+!!second,count);
}
static unsigned fx_tint(void){return strength?(brave()?8:4):0;}
static Word fx_light(Word a,unsigned id,bool body){
    if(!hfx.handle)return 0;
    Word w=U(a,0x23a0);
    float point[3];
    if(body&&(id==0||id==4||id==8||id>=31)){
        fx_cog(a,point);
    }else if(body){
        for(unsigned i=0;i<3;i++)point[i]=F(a,0x40+4*i);
        point[1]+=92.f;
    }else{
        if(!w||U(w,0x30)!=a||!(B(a,0x2749)&1))return 0;
        for(unsigned i=0;i<3;i++){
            point[i]=F(w,0xe0+4*i)+128.f*F(w,0xd0+4*i);
            float delta=point[i]-F(a,0x40+4*i);
            if(!(delta>=-480.f&&delta<=480.f))return 0;
        }
    }
    /* Lift billboards out of the solid head, along the actual camera. */
    Word cam=U(base,0x184d750),view=cam?U(cam,0x54):0;
    if(id!=20&&view&&U(view,0x85c)==a){
        uint16_t pitch=H(view,0x9d8),yaw=H(view,0x9dc);
        float dist=body?38.f:63.f,flat=dist*hm_hud_sine(pitch+16384);
        point[0]+=flat*hm_hud_sine(yaw);
        point[1]-=dist*hm_hud_sine(pitch);
        point[2]+=flat*hm_hud_sine(yaw+16384);
    }
    Word proof=fx_at(a,id,point);
    if(id<12&&id%4==1)fx_at(a,21+id/4,point);
    if(id==13||id==16)fx_at(a,id==13?25:26,point);
    return proof;
}
static void fx_stop_aura(void){
    hfx.pulse=0;
    hfx.aura=0;
}
#include "hm_release_fx.h"
/* Switch 2afc038. The attack EPV changes on entry, independently from
   the charge timer and from hit confirmation. Reuse its matching hue. */
static __attribute__((noinline)) void fx_release(Word a,unsigned prev,unsigned id){
    if(!hfx.handle||!hfx.palette)return;
    unsigned key=attack_aura[index_of[id]];
    if(!key||(prev==4079&&id==4078)||(prev==4084&&id==4080))return;
    unsigned tier=key==4?wire_level:key-1;
    if(tier>2)return;
    unsigned cue=strength?31+tier:tier*4;
    Word proof=fx_light(a,cue,true);
    forge_log(1,"[hammer] release fx=%u node=%u tier=%u alt=%u live=%u",cue,id,tier,strength,!!proof);
}
static void fx_charge_tick(Word a,bool alt,unsigned tier,float dt){
    if(!hfx.handle||dt<=0||tier>2)return;
    /* EPV 110..112 (normal), 100..102 (Strength, Courage, spinning).
       Keep head flashes separate. The old 61-member bank had only
       head pulses, keyed by stance instead of level. */
    unsigned id=hfx.palette?(alt?31+tier:tier*4):fx_tint();
    hfx.pulse-=dt;
    if(hfx.pulse<=0||hfx.aura!=id+1){
        Word proof=fx_light(a,id,hfx.palette);
        if(hfx.aura!=id+1)forge_log(1,"[hammer] aura=%u node=%u alt=%u level=%u cog=%u live=%u",id,node,alt,tier+1,hfx.palette,!!proof);
        hfx.aura=id+1;hfx.pulse=tier==2?4.f:tier?6.f:9.f;
    }
}
static __attribute__((noinline)) void fx_frame(Word a,float f,float dt){
    if(!hfx.handle||dt<=0)return;
    float old=hfx.last;
    if(f<old)old=-1.f;
    hfx.last=f;
    unsigned mid=motid[move(node)->clip];
    if(hfx.pending&&f>=hfx.accent){
        fx_light(a,hfx.pending,false);
        hfx.pending=0;
    }
    if(move(node)->flags&1)fx_charge_tick(a,strength,level,dt);
    else if(node!=4475)fx_stop_aura();
    if(mid==174&&old<2&&f>=2){fx_light(a,12,true);fx_light(a,13,false);}
    if((mid==619||mid==1250||mid==1251)&&old<32&&f>=32)fx_light(a,page?5:19,true);
    if(mid==193&&old<move(node)->hits[1].start&&f>=move(node)->hits[1].start){fx_light(a,15,true);fx_light(a,16,false);}
    if(mid==141||mid==157||mid==159||mid==196||mid==197){
        float key=mid==141?15:mid==157?6:4;
        unsigned tint=mid==141?4:mid==157?0:mid==196?4:8;
        if(old<key&&f>=key){fx_light(a,tint+2,true);fx_light(a,tint+1,false);}
    }
    if(mid==1250||mid==1251||mid==161||mid==170||mid==177||mid==194||mid==155||mid==163||mid==164||mid==172||mid==178||mid==190||mid==192||
       (mid>=615&&mid<=619)){
        if(mid!=178&&old<2&&f>=2)fx_light(a,15,true);
        if(f>=10&&f<=42&&(int)(old/10)!=(int)(f/10))
            fx_light(a,mid>=615?24:14,mid==161||mid==170||mid==177||mid==194||mid>=615);
    }
}
static void fx_strike(Word a,unsigned power,float frame,float left){
    if(!hfx.handle)return;
    unsigned mid=motid[move(node)->clip];
    if(mid==193){fx_light(a,24,false);return;}
    fx_light(a,mid==173||mid==175?25:mid==164||mid==178||mid==172||mid==163?24:21+fx_tint()/4,false);
    if(mid>=101&&mid<=149&&power>=40)fx_light(a,20,true);
    if(mid==173||mid==175){fx_light(a,12,false);return;}
    if(mid==180){fx_light(a,17,false);fx_light(a,16,false);return;}
    if(mid==178||mid==192||mid==155||mid==172||mid==164||mid==190){
        fx_light(a,15,false);
        if(power>=80)fx_light(a,16,false);
    }else if(power>=75){
        /* At contact start the model palette still shows the windup.
           Sample the actual weapon during the active part of the swing. */
        if(left<=2.f)fx_light(a,fx_tint()+3,false);
        else{
            hfx.accent=frame+(left>=8.f?4.f:left*.5f);
            hfx.pending=fx_tint()+3;
        }
    }
    else if(power>=30)fx_light(a,18,false);
}
