#ifdef IG_TRACE
static unsigned debug_mid,debug_grip;
#endif
/* Restore native mount before the next pass. */
static Call original_place;
static struct {Word actor,model,vt,gear,link,local[8],prev,joint,kind,cache,applied[8],hand,applied_kind;} mount;
static struct {Word actor,model,vt,gear,link,local[8],kind;} back_pose;
static unsigned place_serial;
/* A changing time between two independent passes is expected. A time
   change inside one callback means the next pose is no longer ours. */
struct GripSample {
    Word actor,model,vt,link,gear,resource,pool,frame,palette,remap,count;
    unsigned serial,prior,cell,slot;
    uint16_t mode,sub;
    uint8_t area,physics;
    bool armed;
};
static bool same_sample(const struct GripSample *p){
    Word a=p->actor,m=p->model;
    return p->serial==place_serial&&a==owner&&p->prior==node&&p->slot==active&&
           U(a,0x23a0)==m&&U(m,0x30)==a&&U(m,0)==p->vt&&U(p->vt,0x48)==p->link&&
           U(a,0x13c4)==p->gear&&U(a,0xf18)==p->resource&&bank==p->pool&&
           H(a,0x2506)==p->mode&&H(a,0x250a)==p->sub&&H(a,0x4b4)==p->cell&&
           B(a,0x1054)==p->area&&B(a,0x2505)==p->physics&&drawn(a)==p->armed&&
           U(a,0x500)==p->frame&&U(a,0x494)==p->palette&&U(a,0x498)==p->remap&&
           U(a,0x490)==p->count&&!ig_locked(a);
}
static void remember_hand(Word model,Word joint){
    mount.hand=joint;
    mount.applied_kind=U(model,0x13d4);
    for(unsigned i=0;i<8;i++)mount.applied[i]=U(model,0x40+i*4);
}
/* Express a float near p in half-ULPs of p. The two-ULP limit below
   puts every neighbor at most one exponent away, even at a power of 2. */
static int half_units(Word bits,unsigned exponent){
    if(bits<0x00800000u)return (int)(bits<<1);
    return (int)(((bits&0x7fffffu)|0x800000u)<<((bits>>23)+1-exponent));
}
/* GU can re-normalize a quaternion between two placements. Intersect
   the rounding intervals for one common scale. Use scale minus one
   in units of 1/(4*mantissa), so integer comparison is exact and the
   products fit in signed 32 bits (numerators have magnitude <= 20). */
static bool normalized_hand(Word model){
    int low=0,high=0,ld=1,hd=1;
    unsigned changes=0;
    for(unsigned i=0;i<4;i++){
        Word p=mount.applied[i+4],q=U(model,0x50+i*4);
        if((p^q)&0x80000000u)return false;
        p&=0x7fffffffu;q&=0x7fffffffu;
        if(!p&&!q)continue;
        if(p==q||p<0x00800000u||q<0x00800000u||p>0x3f800002u||q>0x3f800002u||
           (q>p?q-p:p-q)>2)return false;
        unsigned e=p>>23;
        int m=(int)((p&0x7fffffu)|0x800000u);
        int v=half_units(q,e)-4*m;
        int lo=v+half_units(q-1,e),hi=v+half_units(q+1,e);
        if(!changes||lo*ld>low*m){low=lo;ld=m;}
        if(!changes||hi*hd<high*m){high=hi;hd=m;}
        if(low*hd>=high*ld)return false;
        changes++;
    }
    return changes>=2;
}
static bool our_hand(Word model){
    if(U(model,0x13cc)!=mount.hand)return false;
    for(unsigned i=0;i<4;i++)if(mount.applied[i]!=U(model,0x40+i*4))return false;
    for(unsigned i=4;i<8;i++)if(mount.applied[i]!=U(model,0x40+i*4))return normalized_hand(model);
    return true;
}
static void attach(Word model,Word a,Word joint){
    ((Call)(uintptr_t)U(U(model,0),0x48))(model,a,joint,0);
}
static bool restore_hand(const struct GripSample *p,bool on){
    Word a=p->actor,m=p->model;
    if(mount.actor!=a||mount.model!=m)return true;
    /* Disarm before any link callback. When another handler took over,
       neither undo its placement nor reattach over it after GU returns. */
    mount.actor=0;
    if(mount.vt!=p->vt||mount.gear!=p->gear||mount.link!=p->link||!our_hand(m))return false;
    for(unsigned i=0;i<8;i++)U(m,0x40+i*4)=mount.local[i];
    if(U(m,0x13c8)==mount.joint)U(m,0x13c8)=mount.prev;
    U(m,0x13cc)=mount.joint;
    if(U(m,0x13d4)==mount.applied_kind)U(m,0x13d4)=mount.kind;
    if(!U(m,0x1408))U(m,0x1408)=mount.cache;
    if(!on&&mount.joint<255)attach(m,a,mount.joint);
    return true;
}
/* Keep freestanding ARM builds independent of the compiler's decision to
   emit an errno-setting libm fallback for the same quaternion norm. */
static float grip_sqrt(float value){
    float root;
    __asm__("vsqrt.f32 %0, %1" : "=t"(root) : "t"(value));
    return root;
}
#include "../rise_common/late_grip.h"
#ifdef IG_TRACE
/* A read from another thread may fall between GU's palette update and
   model pass. Sample the completed counter and two engine checkpoints
   without touching the matrices or invoking GU's placement twice. */
static bool trace_contact_draw;
static void contact_sample(Word a,unsigned phase){
    if(!a||a!=owner||(node!=4134&&node!=2947)||!bank||!active||
        U(a,0)!=base+VT||H(a,0x2506)!=16||H(a,0x4b4)!=0x500+active||
        !(F(a,0x500)>=0.f&&F(a,0x500)<=2.f))return;
    Word model=U(a,0x23a0),arm=rise_wrist_matrix(a,model,8);
    if(!arm)return;
    float sum=0.f;
    for(unsigned j=0;j<3;j++){
        float v=F(arm,48+4*j)+F(model,0x40)*F(arm,4*j)+
             F(model,0x44)*F(arm,16+4*j)+F(model,0x48)*F(arm,32+4*j)-F(model,0xe0+4*j);
        sum+=v*v;
    }
    unsigned error=sum>=0.f&&sum<1e8f?(unsigned)(grip_sqrt(sum)*100000.f+.5f):~0u;
    TRACE("[ig] mount phase=%u n=%u f100=%u joint=%u error1e5=%u",phase,node,
          (unsigned)(F(a,0x500)*100.f),U(model,0x13cc),error);
    if(phase!=2)trace_contact_draw=true;
}
#endif
static Word place_pass(Word model,Word a,Word c,Word d,bool late){
    if(!a||!model||a!=owner||model!=U(a,0x23a0)||U(model,0x30)!=a)
        return late?0:original_place(model,a,c,d);
    Word vt=U(model,0),gear=U(a,0x13c4),link=vt?U(vt,0x48):0;
    unsigned serial=++place_serial;
    bool locked=ig_locked(a);
    if(!gear||!link||(locked&&(!ready_actor(a)||local_hunter(false)!=a))){
        if(mount.actor==a&&mount.model==model)mount.actor=0;
        return late?0:original_place(model,a,c,d);
    }
    unsigned rest=locked||(late&&active)?0:resting(a);
    bool stowed=!locked&&!drawn(a)&&((rest&&motion[rest-1]>=1000)||
                 (bound(a)&&motion[clip]>=1000&&kick_id(node)));
    bool on=!locked&&((bound(a)&&motion[clip]<1000)||rest||stowed);
    if(late&&!on)return 0;
    const struct GripSample sample={a,model,vt,link,gear,U(a,0xf18),bank,U(a,0x500),
        U(a,0x494),U(a,0x498),U(a,0x490),serial,node,H(a,0x4b4),active,
        H(a,0x2506),H(a,0x250a),B(a,0x1054),B(a,0x2505),drawn(a)};
    bool retained=restore_hand(&sample,on);
    Word result=late?0:original_place(model,a,c,d);
    /* The next handler is free to replace a model, finish the move or
       place the same weapon again. Only its unchanged pass is ours. */
    if(!retained||locked||!same_sample(&sample)||
       (rest?resting(a)!=rest:on&&!bound(a)))return result;
    /* Keep GU's own back transform for this exact equipment. WeaponHold
       chooses the parent. Never reuse a wrist curve under a different bone. */
    if(U(model,0x13cc)==2&&!drawn(a)&&!B(a,0x2505)&&!rest&&!on&&
       (H(a,0x2506)==1||H(a,0x2506)==2)&&!H(a,0x250a)&&F(model,0x60)>0.f){
        back_pose.actor=a;back_pose.model=model;back_pose.kind=U(model,0x13d4);
        back_pose.vt=vt;back_pose.gear=gear;back_pose.link=link;

        for(unsigned i=0;i<8;i++)back_pose.local[i]=U(model,0x40+i*4);
    }
    if(!on)return result;
    unsigned current=rest?rest-1:clip;
    float frame=F(a,0x500);
    unsigned last=length[current]-1;
    unsigned index=frame>0?(frame>=last?last:(unsigned)frame):0;
    /* Common wall clips have no weapon grip curve. Never treat their
       zero table offset as an index into the drawn idle sequence. */
    unsigned pos=stowed?0:gripBase[current]+index,id=grip_id[pos],joint=stowed?2:grip[id].joint;
    if(joint==2&&(back_pose.actor!=a||back_pose.model!=model||back_pose.vt!=vt||
                  back_pose.gear!=gear||back_pose.link!=link)){
        if(U(model,0x13cc)==2)attach(model,a,2);
        return result;
    }
    mount.actor=a;mount.model=model;mount.vt=vt;mount.gear=gear;mount.link=link;
    mount.prev=U(model,0x13c8);mount.joint=U(model,0x13cc);
    mount.kind=U(model,0x13d4);mount.cache=U(model,0x1408);
    for(unsigned i=0;i<8;i++)mount.local[i]=U(model,0x40+i*4);
    /* W13 has no PlayerWeaponScaleChangeTrack. Keep the equipment
       scale and recover the actual model's stowed transform at the back. */
    if(joint==2){
        for(unsigned i=0;i<8;i++)U(model,0x40+4*i)=back_pose.local[i];
        U(model,0x13c8)=mount.joint;U(model,0x13cc)=2;
        U(model,0x13d4)=back_pose.kind;U(model,0x1408)=0;
        remember_hand(model,2);
        attach(model,a,2);
        return result;
    }
    const float *pose=grip[id].v;
    unsigned after=index<last?grip_id[pos+1]:id;
    /* A hold change takes effect at the integer sample. During the
       preceding fraction, interpolate the outgoing wrist up to that
       instant, without ever blending across parents. */
    if(grip[after].joint!=joint){
        for(unsigned i=0;i<sizeof grip_tail/sizeof *grip_tail;i++)
            if(grip_tail[i].frame==pos){after=grip_tail[i].pose;break;}
    }
    float frac=grip[after].joint==joint&&index<last&&frame>0?frame-index:0.f;
    const float *other=frac>0?grip[after].v:pose;
    for(unsigned i=0;i<3;i++)F(model,0x40+i*4)=pose[i]+(other[i]-pose[i])*frac;
    float dot=0,mag=0,q[4];
    for(unsigned i=3;i<7;i++)dot+=pose[i]*other[i];
    for(unsigned i=0;i<4;i++){
        q[i]=pose[i+3]*(1.f-frac)+other[i+3]*(dot<0?-frac:frac);
        mag+=q[i]*q[i];
    }
    float norm=mag>0?1.f/grip_sqrt(mag):1.f;
    for(unsigned i=0;i<4;i++)F(model,0x50+i*4)=q[i]*norm;
    U(model,0x13c8)=mount.joint;U(model,0x13cc)=joint;
    U(model,0x13d4)=1;U(model,0x1408)=0;
    remember_hand(model,joint);
    Word scale[3];
    if(late)for(unsigned i=0;i<3;i++)scale[i]=U(model,0x60+4*i);
    attach(model,a,joint);
    if(late){
        if(!same_sample(&sample)||mount.actor!=a||mount.model!=model||!our_hand(model)||
           (rest?resting(a)!=rest:!bound(a))||U(model,0x13c8)!=mount.joint||
           U(model,0x13d4)!=mount.applied_kind||U(model,0x1408))return 0;
        for(unsigned i=0;i<3;i++)if(scale[i]!=U(model,0x60+4*i))return 0;
        return 1;
    }
#ifdef IG_TRACE
    if(debug_grip!=joint||debug_mid!=motion[current]){
        debug_grip=joint;debug_mid=motion[current];
        TRACE("[ig] grip mid=%u f100=%u joint=%u model=%x orig=%u",debug_mid,
             (unsigned)(frame*100.f),joint,model,mount.joint);
    }
#endif
    return result;
}
static Word place(Word model,Word a,Word c,Word d){
    return place_pass(model,a,c,d,false);
}
/* The shared matrix helper accepts a void local callback. Run the
   fallible placement first, then request only matrix composition. */
static void local_already_set(Word model,Word a){(void)model;(void)a;}
static bool late_pose(Word a,unsigned joint){
    Word model=U(a,0x23a0),wrist=rise_wrist_matrix(a,model,joint);
    if(!wrist||!place_pass(model,a,0,0,true)||U(model,0x13cc)!=joint||
       rise_wrist_matrix(a,model,joint)!=wrist)return false;
    return rise_late_grip(a,joint,local_already_set);
}
/* Host-frame substitution may follow the native placement at F16 or
   F0 of an impact. Read the actual track at the entry frame. In this
   pass the common clip inherits W13 idle, never the previous attack. */
static void reaction_pose(Word a){
    if(!a||a!=owner||active||!drawn(a)||ig_locked(a))return;
    unsigned rest=resting(a);
    if(!rest||!clip_row(rest-1))return;
    float f=F(a,0x500);
    if(!(f>=0.f&&f<length[rest-1]))return;
    unsigned joint=grip[grip_id[gripBase[rest-1]+(unsigned)f]].joint;
    if(joint==8||joint==12)(void)late_pose(a,joint);
}
/* A contact can interrupt after GU placed the previous motion. A sheathed
 * Redirection still starts on the left wrist. Check the move and pose,
 * not the draw bit. Manual evades do not reach this callback. */
static void contact_pose(Word a){
    if(!bound(a)||clip>=CLIP_COUNT||F(a,0x500)!=0.f||
       (int16_t)H(a,0x13d6)<=0||B(a,0x1054)==255)return;
    if(!((node==2947&&motion[clip]==618)||(node==4134&&motion[clip]==154)))return;
    if(grip[grip_id[gripBase[clip]]].joint==8&&late_pose(a,8)){
#ifdef IG_TRACE
        contact_sample(a,0);
#endif
    }
}
