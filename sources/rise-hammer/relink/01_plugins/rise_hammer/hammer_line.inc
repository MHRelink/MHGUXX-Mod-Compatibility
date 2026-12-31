/* GU cm120_070. The two translation samples share world space endpoints.
   Only dispatch our private EFX, even when CB has already chained this entry. */
static Call hm_draw;
static struct {
    Word actor,manager,proof,child;
    unsigned family,area;
    float anchor[3],age;
    bool printed;
} thread_fx;

static void discard_threads(void){
    thread_fx.actor=thread_fx.manager=thread_fx.proof=thread_fx.child=0;
    for(unsigned i=0;i<8;i++)redirect_fx.proof[i]=redirect_fx.child[i]=0;
}
static bool thread_owned(Word a){
    return a&&thread_fx.actor==a&&thread_fx.area==B(a,0x1054)&&fx_ready()&&
        thread_fx.manager==U(base,0x18509e8)&&thread_fx.manager==U(base,0x188a0d4);
}
static Word thread_child(void){
    Word p=thread_fx.proof,c=thread_fx.child;
    if(!c&&p&&U(p,0)==base+0x1731578)c=U(p,0x150);
    if(!c||U(c,0)!=base+0x17317dc||U(c,0xf4)!=hfx.silk)return 0;
    thread_fx.proof=0;
    return thread_fx.child=c;
}
#include "hammer_aiki.h"
static float redirect_sum(float age,float coefficient){
    float speed=1.f,out=0.f;
    for(unsigned n=0;n<AIKI_RIBBON_MAX+AIKI_RIBBON_FADE&&age>=1.f;n++){
        out+=speed;speed*=coefficient;age-=1.f;
    }
    return out+speed*age;
}
static bool draw_redirect_thread(Word g,Word child){
    Word a=owner;
    if(!a||a!=redirect_fx.actor||!hm_redirect.automatic||node!=2984||!bound(a)||action_locked(a)||!fx_ready()||
       B(a,0x1054)!=redirect_fx.area||redirect_fx.manager!=U(base,0x18509e8)||
       redirect_fx.manager!=U(base,0x188a0d4))return false;
    float f=F(a,0x500);
    Word p=U(g,0xb0),off=H(g,0xd4);
    if(!(f>=0.f&&f<AIKI_RIBBON_MAX+AIKI_RIBBON_FADE)||!p||B(p,125)!=5||
       off<0x80||off>0x300)return false;
    unsigned i=0;
    for(;i<8;i++){
        Word proof=redirect_fx.proof[i];
        if(proof&&U(proof,0)==base+0x1731578&&U(proof,0x150)==child){
            redirect_fx.proof[i]=0;
            redirect_fx.child[i]=child;
        }
        if(redirect_fx.child[i]==child)break;
    }
    if(i==8)return false;
    float left=AIKI_RIBBON_MIN+(AIKI_RIBBON_MAX-AIKI_RIBBON_MIN)*((i*5+3)&7)/7.f+
               AIKI_RIBBON_FADE-f;
    if(left<=0.f)return false;
    float fade=left<AIKI_RIBBON_FADE?left/AIKI_RIBBON_FADE:1.f;
    float rise=aiki_ribbon_rise+aiki_ribbon_rise_jitter*(((int)(i*3&7)*2-7)/7.f);
    float out=aiki_ribbon_outward+aiki_ribbon_outward_jitter*(((int)(i*7&7)*2-7)/7.f);
    /* These emitters have five control points, each in two local origin
       spaces. Keep the hit's world origin while the hunter recoils. */
    for(unsigned j=0;j<5;j++){
        float t=f+1.f-(4-j)*1.5f*fade;
        if(t<0.f)t=0.f;
        float radius=aiki_ribbon_radius+out*redirect_sum(t,aiki_ribbon_outward_coef);
        uint16_t phase=redirect_fx.yaw+i*8192u+
            (unsigned)(aiki_ribbon_spin*redirect_sum(t,aiki_ribbon_spin_coef));
        float v[3]={radius*hm_hud_sine(phase),rise*redirect_sum(t,aiki_ribbon_rise_coef),
                    radius*hm_hud_sine(phase+16384)};
        for(unsigned s=0;s<2;s++)for(unsigned k=0;k<3;k++)
            F(p,off+16*(s*5+j)+4*k)=redirect_fx.center[k]+v[k]-F(p,0x20+16*s+4*k);
    }
    if(!(redirect_fx.reported&(1u<<i))){
        redirect_fx.reported|=1u<<i;
        if(redirect_fx.reported==255)forge_log(1,"[hammer] redirection trails drawn=8");
    }
    return true;
}
static Word draw_hm_thread(Word g,Word render,Word pass,Word out){
    /* A new ARC object can reuse our cached address before fx_load.
       Use only the current Effect's reference. A stale private thread
       is suppressible only for our exact EFL type and name. */
    Word effect=g&&(hfx.silk||redirect_fx.resource)?U(g,8):0;
    Word resource=effect?U(effect,0xf4):0;
    if(resource==redirect_fx.resource&&HM_STRIP(resource,HAMMER_RIBBON))
        return draw_redirect_thread(g,effect)?hm_draw(g,render,pass,out):0;
    if(resource!=hfx.silk||!HM_STRIP(resource,HAMMER_SILK))
        return hm_draw(g,render,pass,out);
    Word a=owner;
    if(!a||action_locked(a)||!thread_owned(a)||!bound(a)||thread_child()!=effect)return 0;
    Word p=U(g,0xb0),off=H(g,0xd4);
    if(!p||B(p,125)!=13||off<0x80||off>0x300)return 0;
    typedef Word (*Joint)(Word,Word,Word,Word);
    unsigned joint=thread_fx.family==2||thread_fx.family==3?12:8;
    Word wrist=((Joint)(uintptr_t)U(U(a,0),0xd0))(a,joint,0,0);
    if(!wrist)return 0;
    float start[3],d[3],span=0;
    for(unsigned i=0;i<3;i++){
        start[i]=F(wrist,48+4*i);
        float delta=start[i]-F(a,0x40+4*i);
        if(!(delta>=-320&&delta<=320))return 0;
        d[i]=thread_fx.anchor[i]-start[i];span+=d[i]*d[i];
    }
    if(!(span>100&&span<9000000))return 0;
    for(unsigned j=0;j<13;j++){
        float t=(float)j/12.f;
        float bend=t*(1.f-t)*(span<10000?6.f:20.f);
        uint16_t phase=(uint16_t)(thread_fx.age*2400.f+j*4096);
        float v[3]={bend*hm_hud_sine(phase),-bend,bend*hm_hud_sine(phase+16384)};
        for(unsigned s=0;s<2;s++)for(unsigned i=0;i<3;i++)
            F(p,off+16*(s*13+j)+4*i)=start[i]+d[i]*t+v[i]-F(p,0x20+16*s+4*i);
    }
    if(!thread_fx.printed){
        thread_fx.printed=true;
        forge_log(1,"[hammer] silk draw node=%u f=%u family=%u span2=%u",node,(unsigned)F(a,0x500),thread_fx.family,(unsigned)span);
    }
    return hm_draw(g,render,pass,out);
}
static void install_hammer_line(void){
    Word site=base+0xab1bec,x=U(site,0),y=U(site,4);
    if((x==0xe92d4800&&y==0xe5d0c046&&U(site,8)==0xe24cc001&&U(site,12)==0xe35c002f)||
       (x==0xe51ff004&&y&&!(y&3)))
        forge_hook_create((void*)(uintptr_t)site,(void*)draw_hm_thread,(void**)&hm_draw);
}
static __attribute__((noinline)) unsigned thread_window(unsigned m,float f){
    /* Bank 4 cast markers and common hand offsets from CB travel_wire.inc. */
    if(field_cast(node))return f>=(node==544?13:node==542?7:node==1094?5:10)?1:0;
    if(node==714||node==715)return 2;
    if(node==1125||node==1118)return f>=12?3:0;
    if(node==1124||node==1115)return f<(node==1124?30:16)?3:0;
    if(field.pulling&&field.age<field.release&&
       (node==1210||node==1211||node==1212||node==1213||node==1161||node==1162||
        node==1110||node==1111||node==1174||node==1175||node==1167||node==1166))return 1;
    if(m==177)return f>=12?4:0;
    if(m==178)return f<36?4:0;
    if(m==161||m==170)return f>=16?m:0;
    if(m==162||m==171)return m-1;
    if(m==163||m==172)return f<28?m-2:0;
    if(m==193)return f>=24&&f<move(node)->hits[1].start?5:0;
    if(m==194)return f>=3&&f<48?6:0;
    return 0;
}
static void hammer_line_step(Word a){
    unsigned k=a&&hm_draw&&hfx.silk&&hfx.handle?thread_window(motid[move(node)->clip],F(a,0x500)):0;
    bool keep=k&&k==thread_fx.family&&thread_owned(a);
    if(thread_fx.actor&&(!keep||thread_fx.age>=84.f)){
        if(thread_owned(owner)){
            Word c=thread_child();
            if(c&&U(U(c,0),0x70)==base+0x9bd2d4)call(0x9bd2d4,c,0,0,0);
        }
        thread_fx.actor=thread_fx.child=thread_fx.proof=0;
    }
    if(!k)return;
    if(!thread_fx.actor){
        float pos[3];
        for(unsigned i=0;i<3;i++)pos[i]=F(a,0x40+4*i);
        pos[1]+=100.f;
        if(!keep){
            uint16_t yaw=H(a,0xfec);
            /* Hammer MOT 1062 settles 336 GU units forward of entry.
               Anchor above the swing centre, never above the launch point. */
            float reach=k==2?(node==714?336:0):k==3?600:k==4?115:k==5?95:k==161?365:k==170?620:490;
            thread_fx.anchor[0]=pos[0]+reach*hm_hud_sine(yaw);
            thread_fx.anchor[1]=pos[1]+(k==2?237.245f:k==3?150:k==4?580:k==5?155:k==161?335:90);
            thread_fx.anchor[2]=pos[2]+reach*hm_hud_sine(yaw+16384);
            if(k==1)for(unsigned i=0;i<3;i++)thread_fx.anchor[i]=field.anchor[i];
        }
        thread_fx.proof=fx_at(a,27,pos);
        if(!thread_fx.proof)return;
        thread_fx.family=k;thread_fx.manager=hfx.manager;thread_fx.area=B(a,0x1054);
        thread_fx.actor=a;thread_fx.age=0;thread_fx.printed=false;
        if(!keep)fx_at(a,24,pos);
    }
    float age=thread_fx.age;
    thread_fx.age+=F(a,0x1c);
    /* Send a short packet toward the insect. No generator follows a stale wrist. */
    if(k!=2&&age<20.f&&(unsigned)(age/4)!=(unsigned)(thread_fx.age/4)){
        float t=thread_fx.age/24.f,point[3];
        for(unsigned i=0;i<3;i++){
            float from=F(a,0x40+4*i)+(i==1?100.f:0.f);
            point[i]=from+t*(thread_fx.anchor[i]-from);
        }
        fx_at(a,24,point);
    }
    if(age==0||(unsigned)(age/9)!=(unsigned)(thread_fx.age/9)){
        fx_at(a,14,thread_fx.anchor);
        fx_at(a,24,thread_fx.anchor);
    }
}
