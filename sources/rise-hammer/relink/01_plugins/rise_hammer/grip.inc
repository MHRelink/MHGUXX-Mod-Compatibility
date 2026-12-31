/* Restore native mount before the next pass. */
static Call original_place;
static struct {
    Word actor,model,vt,gear,link,local[8],prev,joint,kind,cache,scale[3];
    Word applied[8],hand,style,applied_scale[3];
    bool scaled;
} mount;
static struct {Word actor,model,vt,gear,link,local[8],kind,scale[3];} back_pose;
static unsigned place_serial;
static float grip_number(Word bits){
    union {Word bits;float value;} v={bits};
    return v.value;
}
/* GU may normalize our quaternion again between two model passes.
   Accept at most four ULPs only if all four rounding intervals admit
   the same scale. A single edited component is never a normalization.
   Compare scale - 1 so that float rounding at 1 cannot hide a turn. */
static bool normalized_grip(Word model){
    float low=-0.0000005f,high=0.0000005f,unit=0.f;
    unsigned changed=0;
    for(unsigned i=0;i<4;i++){
        Word p=mount.applied[4+i],q=U(model,0x50+4*i);
        if((p^q)&0x80000000u)return false;
        p&=0x7fffffffu;q&=0x7fffffffu;
        if(!p&&!q)continue;
        if(p<0x00800000u||q<0x00800000u||p>0x3f800004u||q>0x3f800004u||
           (q>p?q-p:p-q)>4)return false;
        changed+=p!=q;
        float v=grip_number(p);
        unit+=v*v;
        /* Put p near 1 to avoid subnormal spacings at small angles. */
        Word offset=0x3f800000u-(p&0x7f800000u);
        p+=offset;q+=offset;
        float before=grip_number(p),now=grip_number(q),delta=now-before;
        float lo=(delta-(now-grip_number(q-1))*.5f)/before;
        float hi=(delta+(grip_number(q+1)-now)*.5f)/before;
        if(lo>low)low=lo;
        if(hi<high)high=hi;
        if(low>=high)return false;
    }
    return changed>=2&&unit>=.999999f&&unit<=1.000001f;
}
static bool own_grip(Word model){
    if(U(model,0x13cc)!=mount.hand)return false;
    for(unsigned i=0;i<4;i++)if(U(model,0x40+4*i)!=mount.applied[i])return false;
    for(unsigned i=4;i<8;i++)if(U(model,0x40+4*i)!=mount.applied[i])return normalized_grip(model);
    return true;
}
static void record_grip(Word model, Word hand){
    mount.hand=hand;
    mount.style=U(model,0x13d4);
    for(unsigned i=0;i<8;i++)mount.applied[i]=U(model,0x40+4*i);
    for(unsigned i=0;i<3;i++)mount.applied_scale[i]=U(model,0x60+4*i);
}
static void attach(Word model,Word a,Word joint){
    ((Call)(uintptr_t)U(U(model,0),0x48))(model,a,joint,0);
}
/* At a late Redirection contact the normal model pass has already
   published the old world matrix. attach changes the parent and the
   local transform, but GU will not compose them again until F1.
   Use this sample's actual wrist, preserving model scale and W lanes. */
static Word left_wrist(Word a){
    Word palette=U(a,0x494),map=U(a,0x498);
    if(!palette||!map)return 0;
    unsigned index=B(map,8);
    return index!=255&&index<U(a,0x490)?palette+160*index+16:0;
}
static void redirect_world(Word model,Word arm){
    float x=F(model,0x50),y=F(model,0x54),z=F(model,0x58),w=F(model,0x5c);
    float basis[3][3]={
        {1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)},
        {2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)},
        {2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)}
    };
    for(unsigned j=0;j<3;j++){
        float u=F(arm,4*j),v=F(arm,16+4*j),t=F(arm,32+4*j);
        for(unsigned i=0;i<3;i++)
            F(model,0xb0+i*16+j*4)=F(model,0x60+i*4)*(basis[i][0]*u+basis[i][1]*v+basis[i][2]*t);
        F(model,0xe0+j*4)=F(arm,48+4*j)+F(model,0x40)*u+F(model,0x44)*v+F(model,0x48)*t;
    }
}
static bool ledge_grip(Word a);
/* The original may change equipment, dispatch a nested placement or
   retire the displayed motion. Check the current references first. */
struct GripPass {
    Word serial,vt,gear,link,resource,area,source,slot,group,action,mode;
    Word active_slot,frame,palette,map,count;
    bool drawn;
};
static bool current_grip(Word a,Word model,const struct GripPass *p){
    return place_serial==p->serial && a==owner && !action_locked(a) &&
        U(a,0x23a0)==model && U(model,0x30)==a && U(model,0)==p->vt &&
        U(p->vt,0x48)==p->link && U(a,0x13c4)==p->gear && U(a,0xf18)==p->resource &&
        B(a,0x1054)==p->area && node==p->source && H(a,0x4b4)==p->slot &&
        H(a,0x2506)==p->group && H(a,0x250a)==p->action &&
        B(a,0x2505)==p->mode && drawn(a)==p->drawn && active==p->active_slot &&
        U(a,0x500)==p->frame && U(a,0x494)==p->palette &&
        U(a,0x498)==p->map && U(a,0x490)==p->count;
}
static bool late_grip_unchanged(Word model,Word a){
    if(mount.actor!=a||mount.model!=model||!own_grip(model)||
       U(model,0x13c8)!=mount.joint||U(model,0x13d4)!=mount.style||U(model,0x1408))return false;
    for(unsigned i=0;i<3;i++)if(U(model,0x60+i*4)!=mount.applied_scale[i])return false;
    return true;
}
static unsigned grip_rest(Word a){
    unsigned rest=resting(a);
    /* GU 1:137/138 can finish on 5001 without calling bind. Use the
       same wrist for the model pass immediately before recover_idle. */
    if(!rest&&native_drawn_idle(a)&&F(a,0x500)<1.f&&motion_source(a,0))rest=1;
    return rest;
}
static Word place_impl(Word model,Word a,Word c,Word d,bool regrip){
    if(!a||!model||a!=owner||model!=U(a,0x23a0)||U(model,0x30)!=a)
        return regrip?0:original_place(model,a,c,d);
    bool live=!action_locked(a);
    Word vt=U(model,0),gear=U(a,0x13c4),link=vt?U(vt,0x48):0;
    unsigned serial=++place_serial;
    if(!link||!gear){
        if(mount.actor==a&&mount.model==model)mount.actor=0;
        if(back_pose.actor==a&&back_pose.model==model)back_pose.actor=0;
        return regrip?0:original_place(model,a,c,d);
    }
    const struct GripPass pass={serial,vt,gear,link,U(a,0xf18),B(a,0x1054),node,
        H(a,0x4b4),H(a,0x2506),H(a,0x250a),B(a,0x2505),active,U(a,0x500),
        U(a,0x494),U(a,0x498),U(a,0x490),drawn(a)};
    unsigned rest=regrip||!live?0:grip_rest(a);
    if(back_pose.actor==a&&(back_pose.model!=model||back_pose.vt!=vt||
       back_pose.gear!=gear||back_pose.link!=link))back_pose.actor=0;
#ifdef HM_TRACE_CLOCKS
    if(H(a,0x2506)==1&&((!H(a,0x250a)&&H(a,0x2508)==1&&H(a,0x250c)==137&&F(a,0x500)<3.f)||
       (H(a,0x250a)==137&&F(a,0x500)>=34.f)))
        forge_log(1,"[hammer] idle model action=%u mode=%u slot=%u rest=%u f100=%u",H(a,0x250a),
            B(a,0x2505),H(a,0x4b4),rest,(unsigned)(F(a,0x500)*100.f));
#endif
    bool on=live&&((bound(a)&&!travelling(node))||rest||ledge_grip(a));
    Word wrist=regrip&&on?left_wrist(a):0;
    if(regrip&&(!on||rest||node!=2984||!drawn(a)||!wrist))return 0;
    if(mount.actor==a&&mount.model==model){
        /* Release before calling attach: it may itself re-enter place. A
           different hand or changed transform belongs to the next owner.
           GU also updates the ancillary fields and scale independently. */
        mount.actor=0;
        if(mount.vt==vt&&mount.gear==gear&&mount.link==link&&own_grip(model)&&
            (live||(roster_player()==a&&local_hammer(a)))){
            for(unsigned i=0;i<8;i++)U(model,0x40+i*4)=mount.local[i];
            if(mount.scaled)for(unsigned i=0;i<3;i++){
                if(U(model,0x60+4*i)==mount.applied_scale[i])U(model,0x60+4*i)=mount.scale[i];
            }
            if(U(model,0x13c8)==mount.joint)U(model,0x13c8)=mount.prev;
            U(model,0x13cc)=mount.joint;
            if(U(model,0x13d4)==mount.style)U(model,0x13d4)=mount.kind;
            if(!U(model,0x1408))U(model,0x1408)=mount.cache;
            if(!on&&mount.joint<255)attach(model,a,mount.joint);
        }else return regrip?0:original_place(model,a,c,d);
    }
    Word result=regrip?0:original_place(model,a,c,d);
    if(!live||!current_grip(a,model,&pass))return result;
    if(rest?grip_rest(a)!=rest:on&&!bound(a)&&!ledge_grip(a))return result;
    /* Keep GU's own back transform for this exact equipment. WeaponHold
       chooses the parent. Never reuse a wrist curve under a different bone. */
    if(U(model,0x13cc)==2&&!drawn(a)&&!B(a,0x2505)&&!rest&&!on&&
       (H(a,0x2506)==1||H(a,0x2506)==2)&&!H(a,0x250a)&&F(model,0x60)>0.f){
        back_pose.actor=a;back_pose.model=model;back_pose.vt=vt;back_pose.gear=gear;
        back_pose.link=link;back_pose.kind=U(model,0x13d4);
        for(unsigned i=0;i<3;i++)back_pose.scale[i]=U(model,0x60+i*4);
        for(unsigned i=0;i<8;i++)back_pose.local[i]=U(model,0x40+i*4);
    }
    if(!on)return result;
    unsigned clip=rest?rest-1:move(node)->clip;
    float frame=F(a,0x500);
    unsigned last=lengths[clip]-1;
    unsigned index=frame>0?(frame>=last?last:(unsigned)frame):0;
    unsigned pos=gripBase[clip]+index,id=grip_id[pos],joint=grip[id].joint;
    if(joint==2&&(back_pose.actor!=a||back_pose.model!=model)){
        if(U(model,0x13cc)==2)attach(model,a,2);
        return result;
    }
    mount.actor=a;mount.model=model;mount.vt=vt;mount.gear=gear;mount.link=link;
    mount.prev=U(model,0x13c8);mount.joint=U(model,0x13cc);
    mount.kind=U(model,0x13d4);mount.cache=U(model,0x1408);
    for(unsigned i=0;i<8;i++)mount.local[i]=U(model,0x40+i*4);
    mount.scaled=back_pose.actor==a&&back_pose.model==model&&
        ((rest==2&&frame<SCALE_DRAW)||(rest==3&&frame>=SCALE_SHEATHE)||
         (rest==4&&frame>=SCALE_RUN_SHEATHE));
    if(mount.scaled)for(unsigned i=0;i<3;i++){
        mount.scale[i]=U(model,0x60+4*i);
        U(model,0x60+4*i)=back_pose.scale[i];
    }
    if(joint==2){
        for(unsigned i=0;i<8;i++)U(model,0x40+4*i)=back_pose.local[i];
        U(model,0x13c8)=mount.joint;U(model,0x13cc)=2;
        U(model,0x13d4)=back_pose.kind;U(model,0x1408)=0;
        record_grip(model,2);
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
    /* This freestanding guest has VFP but no errno-based libm fallback. */
    float norm=1.f;
    if(mag>0){
        float len;
        __asm__("vsqrt.f32 %0, %1":"=t"(len):"t"(mag));
        norm=1.f/len;
    }
    for(unsigned i=0;i<4;i++)F(model,0x50+i*4)=q[i]*norm;
    U(model,0x13c8)=mount.joint;U(model,0x13cc)=joint;
    U(model,0x13d4)=1;U(model,0x1408)=0;
    record_grip(model,joint);
    attach(model,a,joint);
    if(regrip&&joint==8&&current_grip(a,model,&pass)&&bound(a)&&
       late_grip_unchanged(model,a)&&left_wrist(a)==wrist)
        redirect_world(model,wrist);
    return result;
}
#ifdef HM_TRACE_CLOCKS
/* The external sampler can see the new clock while GU still has the
   old model. Keep the local grip, L wrist and weapon origin from one
   pass together. Raw float words preserve the first tick precisely. */
static void trace_draw_model(Word a,unsigned pass){
    if(!a||a!=owner||node!=4131||!bound(a)||F(a,0x500)>3.25f)return;
    Word model=U(a,0x23a0),w=left_wrist(a);
    if(!model||U(model,0x30)!=a||!w)return;
    forge_log(1,"[hammer] wrist=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
        pass,U(a,0x500),U(model,0x13cc),mount.actor==a&&mount.model==model,
        U(model,0x40),U(model,0x44),U(model,0x48),
        U(w,0),U(w,4),U(w,8),U(w,16),U(w,20),U(w,24),
        U(w,32),U(w,36),U(w,40),U(w,48),U(w,52),U(w,56),
        U(model,0xe0),U(model,0xe4),U(model,0xe8));
}
#endif
static Word place(Word model,Word a,Word c,Word d){
    Word result=place_impl(model,a,c,d,false);
#ifdef HM_TRACE_CLOCKS
    if(a&&a==owner&&model&&model==U(a,0x23a0)){
        trace_draw_model(a,0);
        if(H(a,0x2506)==4&&H(a,0x250a)==1&&H(a,0x4b4)>=0x500)
            forge_log(1,"[hammer] ledge model node=%u slot=%u mode=%u f100=%u joint=%u carry=%u",
                node,H(a,0x4b4),B(a,0x2505),(unsigned)(F(a,0x500)*100.f+.5f),U(model,0x13cc),ledge_grip(a));
    }
#endif
    return result;
}
/* Collision resolves after GU placed the scroll model. At F0 it can
   still be on the back. Reattach once to the new motion's wrist without
   advancing the model pass or replaying another mod's placement hook. */
static void redirect_grip(Word a){
    place_impl(U(a,0x23a0),a,0,0,true);
}
