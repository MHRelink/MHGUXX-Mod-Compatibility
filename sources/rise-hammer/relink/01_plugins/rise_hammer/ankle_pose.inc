/* The common GU solver consumes local hip, knee and ankle quaternions.
   Only the six leg cursors are redirected during one pose evaluation. */
typedef Word U;
typedef struct {float v[4];} Vec;
typedef struct {Word type,flags[3];Vec value;Word tail;} Row;
static float smooth(float x){return x<0.f?0.f:x>1.f?1.f:x*x*(3.f-2.f*x);}
static float positive_root(float x){
    float y;
    __asm__("vsqrt.f32 %0, %1":"=t"(y):"t"(x));
    return y;
}
static float vertical_axis(Vec q){return 1.f-2.f*(q.v[0]*q.v[0]+q.v[2]*q.v[2]);}
static Vec compose(Vec a,Vec b){
    Vec q;
    for(unsigned i=0;i<3;i++){
        unsigned j=(i+1)%3,k=(i+2)%3;
        q.v[i]=a.v[3]*b.v[i]+a.v[i]*b.v[3]+a.v[j]*b.v[k]-a.v[k]*b.v[j];
    }
    q.v[3]=a.v[3]*b.v[3]-a.v[0]*b.v[0]-a.v[1]*b.v[1]-a.v[2]*b.v[2];
    return q;
}
#define R(a,o) F(a,o)
#define heading_sin hm_hud_sine
#define MOBILE_ITEM_RENDERER
#include "../base_movement/terrain.inc"
#undef MOBILE_ITEM_RENDERER
#undef heading_sin
#undef R

static Call hm_pose_a,hm_pose_b;
static bool supported_body(Word a){
    if(!a||a!=owner||!bank||!sample_root||!hm_pose_b||action_locked(a)||
       U(a,0)!=base+VT||B(a,0x2505)||B(a,0x1062)||B(a,0x2ed4)||B(a,0x31e0)||
       U(a,0x490)!=19||!U(a,0x5e0))return false;
    float ny=F(a,0x1084);
    if(!(ny>.72f&&ny<.9997f))return false;
    Word resource=U(a,0xf18);
    if(!resource||U(resource,0x64)!=bank||H(bank,6)!=BANK_COUNT)return false;
    /* The same local W02 also uses GU's common standing motions before
       drawing. Never take ownership of a different weapon or a menu pose. */
    if(H(a,0x2506)==1&&!H(a,0x250a)&&!(B(a,0x2749)&1)){
        unsigned s=H(a,0x4b4);
        if(s==1||s==63||s==65)return true;
    }
    if(resting(a))return true;
    if(pace_current(a))return true;
    /* Only evaluate ground attacks, locomotion and charge. Slides,
       aerial transitions and reaction animations keep the original pose. */
    if(!bound(a)||!drawn(a)||air.flying)return false;
    unsigned mid=motid[move(node)->clip];
    return (mid>=4&&mid<=16)||(node==566&&mid==71)||
           (mid>=101&&mid<=120)||(mid>=132&&mid<=149)||
           (mid>=157&&mid<=160)||(mid>=173&&mid<=175)||(mid>=195&&mid<=197)||
           (mid>=300&&mid<=329);
}
static bool leg_sample(Word row,float f,Row *out,unsigned track){
    struct RootCursor cursor={row,0.f,U(row,12),0};
    struct RootValue v=sample_root(&cursor,f);
    float norm=0;
    for(unsigned i=0;i<4;i++){
        if(!(v.v[i]>-250.f&&v.v[i]<250.f))return false;
        norm+=v.v[i]*v.v[i];
        out->value.v[i]=v.v[i];
    }
    out->type=track==1?1:2;
    out->flags[0]=out->flags[1]=out->flags[2]=out->tail=0;
    return track==1||(norm>.9f&&norm<1.1f);
}
/* GU +950f50 blends the source pose cached by +951728 with each new
   local rotation, after the ordinary motion layers.  Correct the blended
   foot position and solve for the input that produces that pose.  The
   source cache, joint palette and animation weights stay read-only. */
static float leg_dot4(Vec p,Vec q){
    return p.v[0]*q.v[0]+p.v[1]*q.v[1]+p.v[2]*q.v[2]+p.v[3]*q.v[3];
}
static bool leg_unit(Vec *q,float lower){
    float norm=leg_dot4(*q,*q);
    if(!(norm>=lower&&norm<1.05f))return false;
    float scale=1.f/positive_root(norm);
    for(unsigned i=0;i<4;i++)q->v[i]*=scale;
    return true;
}
static bool unblend_leg(Vec goal,Vec old,float w,Vec *out){
    /* Let k*goal = w*old + (1-w)*current for unit quaternions.
       Take the solution on the hemisphere GU actually uses. A target
       outside its reachable arc is left to the ordinary slope solver. */
    float d=leg_dot4(goal,old);
    float rem=1.f-w;
    float disc=rem*rem-w*w*(1.f-d*d);
    if(!(disc>0.f))return false;
    float k=w*d+positive_root(disc);
    if(!(k*d>w+.00001f))return false;
    for(unsigned j=0;j<4;j++)out->v[j]=(k*goal.v[j]-w*old.v[j])/rem;
    return leg_unit(out,.95f);
}
/* The two pose calls run BEFORE +951d08 decrements the blend clock.
   +510 is one sample old at that point. Predict +7c5814's cubic using
   the active layer's two controls. Leave all clocks and curves to GU. */
static float leg_source_weight(Word a){
    float prior=F(a,0x510),span=F(a,0x4f0),left=F(a,0x4f4),dt=F(a,0x1c);
    float p=F(a,0x51c),q=F(a,0x520);
    if(!(prior>0.f&&prior<=1.00001f&&dt>=0.f&&dt<=6.f&&
         left>dt&&left<=span&&span<65536.f&&p>=0.f&&p<=1.f&&q>=0.f&&q<=1.f))return 0.f;
    float t=(left-dt)/span,t2=t*t;
    return (t2*t)*(3.f*p-3.f*q+1.f)+3.f*p*t+t2*(3.f*q-6.f*p);
}
static __attribute__((noinline)) bool blend_support(Word a,Row *rows,float weight){
    unsigned count=U(a,0x4a4);
    if(!count||count>8||!(B(a,0x4b7)&1))return false;
    float w=leg_source_weight(a);
    if(!(w>.0001f&&w<.98f))return false;
    Word map=U(a,0x498),pool=U(a,0xf00),palette=U(a,0x494);
    if(!map||!pool||!palette)return false;
    Vec old[7],input[6];
    Row mixed[20];
    unsigned seen=0;
    for(unsigned i=0;i<7;i++){
        unsigned bone=i?13+i:0,ix=B(map,bone);
        if(ix>=19||(seen&(1u<<ix)))return false;
        seen|=1u<<ix;
        Word sample=pool+64*ix;
        if(U(sample,0)!=0||(B(palette+160*ix,0x90)&0x41))return false;
        Vec q=rows[bone].value;
        for(unsigned j=0;j<4;j++)old[i].v[j]=F(sample,0x10+4*j);
        if(!leg_unit(&old[i],.95f))return false;
        float sign=leg_dot4(old[i],q)<0.f?-1.f:1.f;
        for(unsigned j=0;j<4;j++){
            old[i].v[j]*=sign;
            q.v[j]=(1.f-w)*q.v[j]+w*old[i].v[j];
        }
        if(!leg_unit(&q,.4f))return false;
        mixed[bone].value=q;
        if(!i){
            for(unsigned j=0;j<3;j++){
                float p=F(sample,0x20+4*j);
                if(!(p>-250.f&&p<250.f))return false;
                mixed[1].value.v[j]=(1.f-w)*rows[1].value.v[j]+w*p;
            }
            mixed[1].value.v[3]=0.f;
        }
    }
    support_feet(a,mixed,weight,true);
    for(unsigned i=0;i<6;i++)
        if(!unblend_leg(mixed[14+i].value,old[1+i],w,&input[i]))return false;
    for(unsigned i=0;i<6;i++)rows[14+i].value=input[i];
    return true;
}
static __attribute__((noinline)) Word support_pose(Call native,Word a,Word b,Word c,Word d){
    if(!supported_body(a))return native(a,b,c,d);
    unsigned motion=H(a,0x4b4),cell=motion&255u;
    bool sheathed=motion<256;
    Word source=bank;
    if(sheathed){
        Word res=U(a,0xf04);
        if(!res||!(source=U(res,0x64))||H(source,6)<=cell)return native(a,b,c,d);
    }else if((motion>>8)!=5)return native(a,b,c,d);
    Word hdr=U(source,8+4*cell);
    if(!hdr||!U(hdr,0))return native(a,b,c,d);
    Word table=U(hdr,0),count=U(hdr,4),cache=U(a,0x5e0);
    float f=F(a,0x514);
    if(count<20||count>64||!(f>=0&&f<U(hdr,8)))return native(a,b,c,d);
    float weight=smooth((.9997f-F(a,0x1084))/.008f);
    unsigned idle=resting(a),run=pace_current(a);
    unsigned mid=sheathed?0:idle?motid[idle-1]:run?run:motid[move(node)->clip];
    if(mid==10)
        weight*=1.f-smooth((f-7.f)/5.f)+smooth((f-29.f)/9.f);
    if(!(weight>0.f))return native(a,b,c,d);
    struct RootCursor *ptr[6]={0},saved[6];
    unsigned mask=0;
    for(unsigned i=0;i<19;i++){
        struct RootCursor *p=(struct RootCursor *)(uintptr_t)(cache+0x34*i);
        if(p->row<table||p->row-table>=36*count||(p->row-table)%36)continue;
        unsigned k=B(p->row,3)-14;
        if(k>=6||B(p->row,1))continue;
        if(ptr[k])return native(a,b,c,d);
        ptr[k]=p;
        mask|=1u<<k;
    }
    if(mask!=63)return native(a,b,c,d);
    Row rows[20];
    for(unsigned i=0;i<2;i++){
        Word row=0;
        for(unsigned j=0;j<count;j++){
            Word p=table+j*36;
            if(!B(p,3)&&B(p,1)==i){row=p;break;}
        }
        if(!row||!leg_sample(row,f,&rows[i],i))return native(a,b,c,d);
    }
    for(unsigned i=0;i<6;i++)
        if(!leg_sample(ptr[i]->row,f,&rows[14+i],14+i))return native(a,b,c,d);
    /* Only these transitions can use the old pose. Once its contribution
       reaches zero the live hip is already correct, including the very
       first unmixed frame. Keep the solver's reference at the real hip. */
    bool transition=sheathed||run||(mid==10&&f<12.f)||(mid==8&&f<16.f)||
                    (mid==2&&f<9.f)||(mid==116&&f<12.f);
    if(!transition||!blend_support(a,rows,weight))
        support_feet(a,rows,weight,transition);
    for(unsigned i=0;i<6;i++){
        saved[i]=*ptr[i];
        ptr[i]->row=(Word)(uintptr_t)&rows[14+i];
    }
    Word result=native(a,b,c,d);
    if(U(a,0x5e0)==cache)
        for(unsigned i=0;i<6;i++)
            if(ptr[i]->row==(Word)(uintptr_t)&rows[14+i])*ptr[i]=saved[i];
    return result;
}
static Word pose_a(Word a,Word b,Word c,Word d){return terrain_pose(hm_pose_a,0,a,b,c,d);}
static Word pose_b(Word a,Word b,Word c,Word d){return terrain_pose(hm_pose_b,1,a,b,c,d);}
static bool pose_site(Word addr){
    return (U(addr,0)==0xe92d4ff0&&U(addr,4)==0xe28db01c)||
           (U(addr,0)==0xe51ff004&&U(addr,4)&&!(U(addr,4)&3));
}
static bool install_support(void){
    Word one=base+0x955c84,two=base+0x956aa0;
    if(!sample_root||!pose_site(one)||!pose_site(two))return false;
    forge_hook_create((void*)one,(void*)pose_a,(void**)&hm_pose_a);
    if(hm_pose_a)forge_hook_create((void*)two,(void*)pose_b,(void**)&hm_pose_b);
    return hm_pose_a&&hm_pose_b;
}
