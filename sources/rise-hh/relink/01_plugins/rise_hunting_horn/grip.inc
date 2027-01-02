/* Restore native mount before the next pass. */
static Call original_place;
static float length3(float square);
static struct {
    Word actor,model,vt,gear,link,local[8],prev,joint,kind,cache,scale[3];
    Word applied[8],hand,applied_kind,applied_scale[3];
    bool scaled;
} mount;
static struct {Word actor,model,vt,gear,link,local[8],kind,scale[3];} back_pose;
static unsigned place_serial;
struct GripPass {
    struct MotionStamp motion;
    Word actor,model,vt,gear,link,anim,pool,body,frame,palette,remap,count;
    unsigned serial,source,cell,rest;
    bool drawn;
    uint8_t air;
};
static void attach(Word model,Word a,Word joint){
    ((Call)(uintptr_t)U(U(model,0),0x48))(model,a,joint,0);
}
/* On a native get-up GU can bind its idle before restoring DRAWN. */
static bool needs_drawn_idle(Word a){
    return !active&&!action_locked(a)&&drawn(a)&&!B(a,0x2505)
        &&H(a,0x2506)==1&&!H(a,0x250a)&&H(a,0x4b4)==0x501;
}
static unsigned grip_rest(Word a){
    unsigned rest=resting(a);
    if(!rest&&needs_drawn_idle(a)&&F(a,0x500)<1.f&&clip_ready(a,clip_for[idle_mid(a)]))
        rest=clip_for[idle_mid(a)]+1;
    return rest;
}
static bool grip_current(const struct GripPass *p){
    Word a=p->actor,m=p->model;
    if(p->serial!=place_serial||a!=owner||p->body!=U(a,0)||p->source!=node||
       p->cell!=active||p->pool!=bank||p->gear!=U(a,0x13c4)||p->anim!=U(a,0xf18)||
       m!=U(a,0x23a0)||U(m,0x30)!=a||U(m,0)!=p->vt||U(p->vt,0x48)!=p->link||
       U(a,0x494)!=p->palette||U(a,0x498)!=p->remap||U(a,0x490)!=p->count||
       !same_motion(a,p->motion)||U(a,0x500)!=p->frame||drawn(a)!=p->drawn||
       B(a,0x2505)!=p->air||action_locked(a))return false;
    return p->rest?grip_rest(a)==p->rest:!active||bound(a);
}
/* GU may normalize the quaternion after attach. Every changed
   component must scale in the same direction, and all four rounding
   intervals must contain a common scale. A single edit is never ours. */
static bool same_rotation(Word model){
    unsigned changed=0;
    int direction=0;
    for(unsigned i=0;i<4;i++){
        Word old=mount.applied[4+i],now=U(model,0x50+4*i);
        /* MOT149 stores -0 in q.x. GU publishes +0 after attach.
           Ignore only the sign of exact zero, never a nonzero edit. */
        if(old==now||!((old|now)&0x7fffffffu))continue;
        if(((old^now)&0x80000000u)||(old&0x7fffffffu)<0x00800000u||
           (old>now?old-now:now-old)>4)return false;
        int side=now>old?1:-1;
        if(direction&&side!=direction)return false;
        direction=side;changed++;
    }
    if(!changed)return true;
    if(changed==1)return false;
    float lo=-1.e-6f,hi=1.e-6f,norm=0.f;
    for(unsigned i=0;i<4;i++){
        union Bits {Word bits;float value;};
        Word x=mount.applied[4+i]&0x7fffffffu,y=U(model,0x50+4*i)&0x7fffffffu;
        if(x>0x3f800004u||y>0x3f800004u)return false;
        if(x<0x00800000u)continue;
        union Bits a={x},b={y},prev={y-1},next={y+1};
        norm+=a.value*a.value;
        /* Work in twice the relative change so a half ULP at 1 is
           representable. Use the actual spacing at powers of two. */
        float diff=2.f*(b.value-a.value);
        float low=(diff-(b.value-prev.value))/a.value;
        float high=(diff+(next.value-b.value))/a.value;
        if(low>lo)lo=low;
        if(high<hi)hi=high;
        if(lo>hi)return false;
    }
    return norm>=.999999f&&norm<=1.000001f;
}
static bool same_grip(Word model){
    if(U(model,0x13cc)!=mount.hand)return false;
    for(unsigned i=0;i<4;i++)if(U(model,0x40+i*4)!=mount.applied[i])return false;
    return same_rotation(model);
}
static bool restore_grip(const struct GripPass *p,bool on){
    Word a=p->actor,m=p->model;
    if(mount.actor!=a||mount.model!=m)return true;
    /* A pose belongs to its joint. Metadata and each scale component
       can change independently without replacing the pose. Disarm
       before the link callback, which may start another placement. */
    mount.actor=0;
    if(mount.vt!=p->vt||mount.gear!=p->gear||mount.link!=p->link||!same_grip(m))return false;
    for(unsigned i=0;i<8;i++)U(m,0x40+4*i)=mount.local[i];
    if(mount.scaled)for(unsigned i=0;i<3;i++){
        if(U(m,0x60+4*i)==mount.applied_scale[i])U(m,0x60+4*i)=mount.scale[i];
    }
    if(U(m,0x13c8)==mount.joint)U(m,0x13c8)=mount.prev;
    U(m,0x13cc)=mount.joint;
    if(U(m,0x13d4)==mount.applied_kind)U(m,0x13d4)=mount.kind;
    if(!U(m,0x1408))U(m,0x1408)=mount.cache;
    if(!on&&mount.joint<255)attach(m,a,mount.joint);
    return true;
}
static Word apply_grip(const struct GripPass *p,Word joint,Word kind,Word result,bool late){
    Word a=p->actor,m=p->model;
    U(m,0x13c8)=mount.joint;U(m,0x13cc)=joint;
    U(m,0x13d4)=kind;U(m,0x1408)=0;
    mount.hand=joint;mount.applied_kind=kind;
    for(unsigned i=0;i<8;i++)mount.applied[i]=U(m,0x40+4*i);
    for(unsigned i=0;i<3;i++)mount.applied_scale[i]=U(m,0x60+4*i);
    attach(m,a,joint);
    if(!late)return result;
    /* Late placement also owns the matrix. Never use the old palette
       for a model or pose that the link handler has just replaced. */
    if(!grip_current(p)||mount.actor!=a||mount.model!=m||!same_grip(m)||
       U(m,0x13c8)!=mount.joint||U(m,0x13d4)!=kind||U(m,0x1408))return 0;
    for(unsigned i=0;i<3;i++)if(U(m,0x60+4*i)!=mount.applied_scale[i])return 0;
    return 1;
}
static Word place_pass(Word model,Word a,Word c,Word d,bool late){
    if(!a||!model||a!=owner||model!=U(a,0x23a0)||U(model,0x30)!=a)
        return late?0:original_place(model,a,c,d);
    Word vt=U(model,0),gear=U(a,0x13c4),link=vt?U(vt,0x48):0;
    unsigned serial=++place_serial;
    bool locked=action_locked(a);
    if(!gear||!link||(locked&&(!verified.equipment||context_changed()||
                              binding_changed(a)||!current_hunter(a)))){
        if(mount.actor==a&&mount.model==model)mount.actor=0;
        return late?0:original_place(model,a,c,d);
    }
    unsigned rest=locked?0:grip_rest(a);
    bool on=!locked&&((bound(a)&&motid[move(node)->clip]<1000)||rest);
    if(late&&!on)return 0;
    const struct GripPass pass={motion_stamp(a),a,model,vt,gear,link,U(a,0xf18),bank,U(a,0),
        U(a,0x500),U(a,0x494),U(a,0x498),U(a,0x490),serial,node,active,rest,drawn(a),B(a,0x2505)};
    bool ours=restore_grip(&pass,on);
    Word result=late?0:original_place(model,a,c,d);
    if(!ours||locked||!grip_current(&pass))return result;
    /* Keep GU's own back transform for this exact equipment. WeaponHold
       chooses the parent. Never reuse a wrist curve under a different bone. */
    if(U(model,0x13cc)==2&&!drawn(a)&&!B(a,0x2505)&&!rest&&!on&&
       (H(a,0x2506)==1||H(a,0x2506)==2)&&!H(a,0x250a)&&F(model,0x60)>0.f){
        back_pose.actor=a;back_pose.model=model;back_pose.kind=U(model,0x13d4);
        back_pose.vt=vt;back_pose.gear=gear;back_pose.link=link;
        for(unsigned i=0;i<3;i++)back_pose.scale[i]=U(model,0x60+i*4);
        for(unsigned i=0;i<8;i++)back_pose.local[i]=U(model,0x40+i*4);
    }
    if(!on)return result;
    unsigned clip=rest?rest-1:move(node)->clip;
    float frame=F(a,0x500);
    unsigned last=lengths[clip]-1;
    unsigned index=frame>0?(frame>=last?last:(unsigned)frame):0;
    unsigned pos=gripBase[clip]+index,id=grip_id[pos],joint=grip[id].joint;
    bool back=back_pose.actor==a&&back_pose.model==model&&back_pose.gear==gear&&
              back_pose.vt==vt&&back_pose.link==link;
    if(joint==2&&!back){
        if(U(model,0x13cc)==2)attach(model,a,2);
        return result;
    }
    mount.actor=a;mount.model=model;mount.vt=vt;mount.gear=gear;mount.link=link;
    mount.prev=U(model,0x13c8);mount.joint=U(model,0x13cc);
    mount.kind=U(model,0x13d4);mount.cache=U(model,0x1408);
    for(unsigned i=0;i<8;i++)mount.local[i]=U(model,0x40+i*4);
    mount.scaled=back&&
        ((rest==2&&frame<70)||(rest==3&&frame>=50)||
         (rest==4&&frame>=38));
    if(mount.scaled)for(unsigned i=0;i<3;i++){
        mount.scale[i]=U(model,0x60+4*i);
        U(model,0x60+4*i)=back_pose.scale[i];
    }
    if(joint==2){
        for(unsigned i=0;i<8;i++)U(model,0x40+4*i)=back_pose.local[i];
        return apply_grip(&pass,2,back_pose.kind,result,late);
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
    /* MOT149 has a constant left-hand offset. GU blends the arm, but
       not this mount. Ease the two ends against the drawn idle on the
       same joint. Evaluate from the clock, never from the last pass. */
    if(motid[clip]==149&&joint==8&&(frame<6.f||frame>last-6.f)){
        unsigned idle=grip_id[gripBase[clip_for[1]]];
        if(grip[idle].joint==joint){
            float t=frame<6.f?frame:last-frame;
            t=t>0.f?t/6.f:0.f;
            other=pose;pose=grip[idle].v;
            frac=t*t*(3.f-2.f*t);
        }
    }
    for(unsigned i=0;i<3;i++)F(model,0x40+i*4)=pose[i]+(other[i]-pose[i])*frac;
    float dot=0,mag=0,q[4];
    for(unsigned i=3;i<7;i++)dot+=pose[i]*other[i];
    for(unsigned i=0;i<4;i++){
        q[i]=pose[i+3]*(1.f-frac)+other[i+3]*(dot<0?-frac:frac);
        mag+=q[i]*q[i];
    }
    float norm=mag>0?1.f/length3(mag):1.f;
    for(unsigned i=0;i<4;i++)F(model,0x50+i*4)=q[i]*norm;
    return apply_grip(&pass,joint,1,result,late);
}
static Word place(Word model,Word a,Word c,Word d){
    return place_pass(model,a,c,d,false);
}
/* A local redirect after GU's model pass needs only the new sample.
 * The normal model pass owns every subsequent frame. */
static void late_grip(Word a,unsigned joint){
    Word model=U(a,0x23a0),pal=U(a,0x494),remap=U(a,0x498);
    if(!model||U(model,0x30)!=a||!pal||!remap||B(remap,joint)==255||
       B(remap,joint)>=U(a,0x490))return;
    Word index=B(remap,joint),count=U(a,0x490);
    if(!place_pass(model,a,0,0,true)||U(model,0x13cc)!=joint||
       pal!=U(a,0x494)||remap!=U(a,0x498)||count!=U(a,0x490)||B(remap,joint)!=index)return;
    Word arm=pal+160*index+16;
    float x=F(model,0x50),y=F(model,0x54),z=F(model,0x58),w=F(model,0x5c);
    float rotation[3][3]={
        {1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)},
        {2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)},
        {2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)}
    };
    for(unsigned k=0;k<3;k++){
        float p=F(arm,48+4*k);
        for(unsigned j=0;j<3;j++)p+=F(model,0x40+4*j)*F(arm,16*j+4*k);
        F(model,0xe0+4*k)=p;
        for(unsigned i=0;i<3;i++){
            float v=0;
            for(unsigned j=0;j<3;j++)v+=rotation[i][j]*F(arm,16*j+4*k);
            F(model,0xb0+16*i+4*k)=F(model,0x60+4*i)*v;
        }
    }
    TRACE("[hh] regrip frame=%u joint=%u",(unsigned)F(a,0x500),U(model,0x13cc));
}
static void redirect_grip(Word a){
    if(!a||a!=owner||node!=2930||!bound(a)||!drawn(a)||action_locked(a)||
       !H(a,0x13d6)||F(a,0x500)!=0.f||B(a,0x2505)||B(a,0x1054)==0xff)return;
    unsigned clip=move(node)->clip;
    if(motid[clip]!=618||grip[grip_id[gripBase[clip]]].joint!=12)return;
    late_grip(a,12);
}
/* A buffered draw can fire during the world update after GU placed
   the weapon on the back. Correct only the accepted MOT345 first
   sample, and only while GU still reports that exact old parent. */
static void moving_draw_grip(Word a){
    if(!a||a!=owner||node!=4005||!bound(a)||!drawn(a)||!draw_attack||
       !H(a,0x13d6)||B(a,0x2505)||B(a,0x31e0)||B(a,0x1054)==0xff||
       action_locked(a))return;
    const struct Move *m=move(node);
    Word model=U(a,0x23a0);
    if(!model||U(model,0x30)!=a||U(model,0x13cc)!=2||
       motid[m->clip]!=345||F(a,0x500)!=m->rate||!(m->rate>=0&&m->rate<lengths[m->clip])||
       grip[grip_id[gripBase[m->clip]+(unsigned)m->rate]].joint!=12)return;
    late_grip(a,12);
}
static void loop_grip(Word a,unsigned mid,float frame){
    if(!a||a!=owner||!drawn(a)||active||mount.actor!=a||mount.model!=U(a,0x23a0)||
       !H(a,0x13d6)||B(a,0x2505)||B(a,0x1054)==0xff||H(a,0x2506)!=2||
       H(a,0x250a)||F(a,0x500)!=frame||(mid!=4&&mid!=138))return;
    unsigned clip=clip_for[mid];
    if(resting(a)!=clip+1||!(frame>=0&&frame<lengths[clip])||
       grip[grip_id[gripBase[clip]+(unsigned)frame]].joint!=8)return;
    late_grip(a,8);
}
#ifdef HH_TRACE
/* Diagnostic only. Compare a visible matrix to consecutive publications
   without changing the palette, the grip, or the animation clock. */
static Word pose_tag(Word matrix){
    Word tag=0;
    for(unsigned i=0;i<16;i++)tag=tag*31u+U(matrix,4*i);
    return tag;
}
/* External samples can straddle the palette and world passes without
   seeing a new animation time. Inspect both GU frame boundaries too. */
static void check_pose_boundary(Word a,unsigned pass){
    if(!a||a!=owner||context_changed())return;
    float f=F(a,0x500);
    bool slap=node==3982&&bound(a);
    unsigned slot=H(a,0x4b4);
    bool draw_clip=!active&&(slot==0x500+slots[clip_for[2]]||slot==0x500+slots[clip_for[3]]);
    if(!(f>=0.f&&(slap?f<lengths[move(node)->clip]:draw_clip||f<=1.25f)))return;
    bool redirect=bound(a)&&(node==2930||node==4005);
    unsigned cell=0,joint=12;
    if(slap){
        cell=move(node)->clip;
        joint=grip[grip_id[gripBase[cell]+(unsigned)f]].joint;
        if(joint!=8)return;
    }else if(!redirect){
        if(active||(H(a,0x2506)!=1&&H(a,0x2506)!=2))return;
        unsigned rest=resting(a);
        if(!rest||motid[rest-1]>=1000||f>=lengths[rest-1])return;
        cell=rest-1;
        joint=grip[grip_id[gripBase[cell]+(unsigned)f]].joint;
        if(joint!=2&&joint!=8&&joint!=12)return;
    }
    Word model=U(a,0x23a0),pal=U(a,0x494),remap=U(a,0x498);
    if(!model||U(model,0x30)!=a||!pal||!remap||B(remap,joint)==255||
       B(remap,joint)>=U(a,0x490))return;
    Word arm=pal+160*B(remap,joint)+16;
    float squared=0;
    for(unsigned k=0;k<3;k++){
        float p=F(arm,48+4*k);
        for(unsigned j=0;j<3;j++)p+=F(model,0x40+4*j)*F(arm,16*j+4*k);
        float diff=p-F(model,0xe0+4*k);
        squared+=diff*diff;
    }
    unsigned error=(unsigned)(length3(squared)*10000.f+.5f);
    if(redirect){
        TRACE("[hh] wrist pass=%u f100=%u joint=%u err10000=%u",pass,(unsigned)(f*100.f),
              U(model,0x13cc),error);
        return;
    }
    /* Observe the two GU passes without writing a pose. A sampled F0
       can span palette changes even when both clock reads match. */
    float x=F(model,0x50),y=F(model,0x54),z=F(model,0x58),w=F(model,0x5c);
    float basis[3][3]={
        {1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y)},
        {2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x)},
        {2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y)}
    };
    float peak=0;
    for(unsigned i=0;i<3;i++)for(unsigned k=0;k<3;k++){
        float v=0;
        for(unsigned j=0;j<3;j++)v+=basis[i][j]*F(arm,16*j+4*k);
        float diff=__builtin_fabsf(F(model,0xb0+16*i+4*k)-F(model,0x60+4*i)*v);
        if(diff>peak)peak=diff;
    }
    if(pass==2&&!redirect)
        TRACE("[hh] publication serial=%u mot=%u frame=%x parent=%x world=%x",
              place_serial,motid[cell],U(a,0x500),pose_tag(arm),pose_tag(model+0xb0));
    if(slap){
        TRACE("[hh] slap pass=%u f100=%u joint=%u err10000=%u axis100000=%u",
              pass,(unsigned)(f*100.f),U(model,0x13cc),error,(unsigned)(peak*100000.f+.5f));
        return;
    }
    if(draw_clip&&f>1.25f){
        TRACE("[hh] draw pass=%u mot=%u f100=%u expected=%u joint=%u err10000=%u axis100000=%u",
              pass,motid[cell],(unsigned)(f*100.f),joint,U(model,0x13cc),error,(unsigned)(peak*100000.f+.5f));
        return;
    }
    if(joint==2){
        TRACE("[hh] passive back pass=%u mot=%u f100=%u expected=%u joint=%u err10000=%u axis100000=%u",
              pass,motid[cell],(unsigned)(f*100.f),joint,U(model,0x13cc),error,(unsigned)(peak*100000.f+.5f));
        return;
    }
    TRACE("[hh] passive wrist pass=%u mot=%u f100=%u expected=%u joint=%u err10000=%u axis100000=%u",
          pass,motid[cell],(unsigned)(f*100.f),joint,U(model,0x13cc),error,(unsigned)(peak*100000.f+.5f));
}
#endif
