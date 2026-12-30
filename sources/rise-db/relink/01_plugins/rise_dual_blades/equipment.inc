/* The two models are placed independently by GU. Restore the previous
 * native result before running the next native placement pass. */
struct Mount {
    Word actor,model,joint,prev,kind,cache,local[8],scale[3];
    bool scaled;
};
static struct Mount mount[2],back[2];
static unsigned field_pose_index(Word a);
static bool backs_ready(Word a){
    return back[0].actor==a&&back[1].actor==a&&back[0].model==U(a,0x23a0)&&back[1].model==U(a,0x23a4);
}
static Call original_place;
static void attach(Word model,Word a,Word joint){
    ((Call)(uintptr_t)U(U(model,0),0x48))(model,a,joint,0);
}
static unsigned resting(Word a){
    unsigned pose=field_pose_index(a);
    if(pose)return pose;
    unsigned g=H(a,0x2506),n=H(a,0x250a),s=H(a,0x4b4);
    if(s<0x500||s>=0x600||quest_ended||area_paused)return 0;
    /* GU changes the action before it binds the next motion. At the lip
       the last stride or roll is still visible for one placement pass.
       Resolve that exact w11 clip without extending movement ownership. */
    bool lip=g==4&&n<=1&&!B(a,5)&&B(a,0x2505)==2;
    if(lip){
        unsigned prev=H(a,0x2508);
        if(prev!=1&&prev!=2&&prev!=16)return 0;
    }else if((g!=1&&g!=2)||n>3)return 0;
    unsigned cell=s-0x500;
    if(cell>=6&&cell<=8){
        if(!lip)return 0;
        Word ptr=U(bank,8+4*cell);
        if(!ptr||ptr!=proxy[cell-6])return 0;
        for(unsigned i=0;i<CLIP_COUNT;i++)
            if(slot[i]>=256&&U(bank,8+4*slot[i])==ptr)return i+1;
        return 0;
    }
    for(unsigned i=0;i<CLIP_COUNT;i++){
        if(slot[i]==cell)return i+1;
    }
    return 0;
}
static void save_pose(Word model,Word a,struct Mount *p){
    p->actor=a;p->model=model;
    p->prev=U(model,0x13c8);p->joint=U(model,0x13cc);
    p->kind=U(model,0x13d4);p->cache=U(model,0x1408);
    for(unsigned i=0;i<8;i++)p->local[i]=U(model,0x40+i*4);
    for(unsigned i=0;i<3;i++)p->scale[i]=U(model,0x60+i*4);
}
/* A gauntlet fits the forearm. Applying L/R_Weapon_00's reverse grip
 * to it inverts the cuff and moves the palm 14/15 cm. Read each *drawn*
 * model, not the weapon's stats, carry type, or the other hand's skin. */
static bool wrist_fit(Word model,unsigned hand){
    if(U(model,0x13d0)!=16u+hand)return false;
    Word res=U(model,0xf0);
    if(res<0x200000||res>=0xff000000||(res&3))return false;
    static const char pattern[]="weapon/w11/sou000/sou_l000";
    unsigned id=0;
    for(unsigned i=0;i<sizeof pattern;i++){
        unsigned c=B(res,8+i);
        if(i>=14&&i<17){
            if(c<'0'||c>'9'||c!=B(res,8+i+9))return false;
            id=10*id+c-'0';
        }else if(i==22){
            if(c!=(hand?'r':'l'))return false;
        }else if(i<23||i==26){
            if(c=='\\')c='/';
            if(c!=(unsigned)pattern[i])return false;
        }
    }
    switch(id){
        case 131:case 144:return hand==0; /* claw and straight sword */
        case 164:return hand==1; /* Cypher rear bar, other side is hidden */
        case 12:case 52: /* Brachydios forearm guards */
        case 48:case 49: /* drill housings */
        case 39:case 44:case 90: /* Gore, Shagaru, Chaotic */
        case 85:case 142:case 162: /* paired fists, paws, mittens */
            return true;
        default:return false;
    }
}
static Word place(Word model,Word a,Word c,Word d){
    if(!a||!model||a!=owner||U(model,0x30)!=a)return original_place(model,a,c,d);
    unsigned hand=model==U(a,0x23a0)?0:model==U(a,0x23a4)?1:2;
    if(hand>1)return original_place(model,a,c,d);
    struct Mount *m=mount+hand,*b=back+hand;
    unsigned rest=resting(a);
    bool on=bound(a)||rest;
    if(m->actor==a&&m->model==model){
        for(unsigned i=0;i<8;i++)U(model,0x40+i*4)=m->local[i];
        if(m->scaled)for(unsigned i=0;i<3;i++)if(U(model,0x60+4*i)==b->scale[i])U(model,0x60+4*i)=m->scale[i];
        U(model,0x13c8)=m->prev;U(model,0x13cc)=m->joint;
        U(model,0x13d4)=m->kind;U(model,0x1408)=m->cache;
        if(!on&&m->joint<255)attach(model,a,m->joint);
        m->actor=0;
    }
    Word result=original_place(model,a,c,d);
    if(U(model,0x13cc)==1&&!drawn(a)&&!B(a,0x2505)&&!on&&
       (H(a,0x2506)==1||H(a,0x2506)==2)&&!H(a,0x250a)&&F(model,0x60)>0.f)save_pose(model,a,b);
    if(!on)return result;
    unsigned idx=bound(a)?clip:rest-1;
    /* A common motion in w11 is still seen as a weapon-bank clip by GU.
       Its default joint 2 puts the two blades through the chest. Capture
       each model's real back transform on the native first idle. */
    bool stowed=motion[idx]>=1000&&!drawn(a);
    if(motion[idx]>=1000)idx=clip_for[demon(a)?117:1]-1;
    float frame=F(a,0x500);
    unsigned last=length[idx]-1,sample=frame>0?(frame>=last?last:(unsigned)frame):0;
    unsigned pos=gripBase[idx]+2*sample+hand;
    const struct Grip *g=poses+gripId[pos];
    unsigned joint=stowed?1:g->joint;
    if(!joint||joint==1){
        if(joint==0&&drawn(a))g=poses+gripId[gripBase[clip_for[demon(a)?117:1]-1]+hand],joint=g->joint;
        else if(b->actor!=a||b->model!=model)return result;
        else joint=1;
    }
    bool fitted=joint==(hand?12u:8u)&&wrist_fit(model,hand);
    save_pose(model,a,m);
    m->scaled=b->actor==a&&b->model==model&&(joint==1||motion[idx]==2||motion[idx]==3||motion[idx]==9);
    if(m->scaled)for(unsigned i=0;i<3;i++)U(model,0x60+4*i)=b->scale[i];
    if(joint==1){
        for(unsigned i=0;i<8;i++)U(model,0x40+4*i)=b->local[i];
    }else if(fitted){
        /* GU W11 classes 16/17 in drawn idle, demon, and attack. The
         * motion still chooses the handoff frame and native back pose. */
        static const float palm[2][7]={
            {7.9f,-.7f,-6.f,0.f,0.f,0.f,1.f},
            {-7.f,-.4f,-6.5f,0.f,0.f,-1.f,0.f}
        };
        for(unsigned i=0;i<3;i++)F(model,0x40+4*i)=palm[hand][i];
        for(unsigned i=0;i<4;i++)F(model,0x50+4*i)=palm[hand][3+i];
    }else{
        const float *x=g->v;
        const struct Grip *after=sample<last?poses+gripId[pos+2]:g;
        float w=after->joint==joint&&sample<last&&frame>0?frame-sample:0.f;
        const float *y=w>0?after->v:x;
        for(unsigned i=0;i<3;i++)F(model,0x40+4*i)=x[i]+(y[i]-x[i])*w;
        float dot=0,mag=0,q[4];
        for(unsigned i=3;i<7;i++)dot+=x[i]*y[i];
        for(unsigned i=0;i<4;i++){
            q[i]=x[i+3]*(1.f-w)+y[i+3]*(dot<0?-w:w);
            mag+=q[i]*q[i];
        }
        float norm=mag>0?1.f/__builtin_sqrtf(mag):1.f;
        for(unsigned i=0;i<4;i++)F(model,0x50+i*4)=q[i]*norm;
    }
    U(model,0x13c8)=m->joint;U(model,0x13cc)=joint;
    U(model,0x13d4)=joint==1?b->kind:(fitted&&hand?0:1);U(model,0x1408)=0;
    attach(model,a,joint);
    return result;
}
#ifdef DB_TRACE
/* Observe both models after the placement passes. Sampling a model from
   outside the tick can catch its temporary native transform mid-restore. */
static void trace_grips(Word a){
    static Word previous[9];
    Word l=U(a,0x23a0),r=U(a,0x23a4);
    if(!l||!r||U(l,0x30)!=a||U(r,0x30)!=a)return;
    Word now[]={a,H(a,0x2506),H(a,0x250a),B(a,5),B(a,0x2505),H(a,0x4b4),drawn(a),
                U(l,0x13cc),U(r,0x13cc)};
    bool changed=false;
    for(unsigned i=0;i<ARRAY_SIZE(now);i++){
        if(previous[i]!=now[i])changed=true;
        previous[i]=now[i];
    }
    if(changed)TRACE("[db] grip %u/%u p=%u phys=%u clip=%u drawn=%u joints=%u/%u prev=%u/%u",
                     now[1],now[2],now[3],now[4],now[5],now[6],now[7],now[8],H(a,0x2508),H(a,0x250c));
}
#endif
