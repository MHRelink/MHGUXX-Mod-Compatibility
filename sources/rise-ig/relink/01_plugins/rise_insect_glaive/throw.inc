/* Sunbreak parameter values are emitted from PlayerUserDataIG_Insect.
   The native shell, its work ID, and the actual impact all have separate
   lifetimes. Never make a powered contact by selecting a monster. */
struct KinRegistration {Word table,shape;};
static struct KinRegistration kin_row(Word h){
    return (struct KinRegistration){U(h,0x84),U(h,0x88)};
}
static bool same_kin_row(Word h,struct KinRegistration row){
    return row.table&&row.table==U(h,0x84)&&row.shape==U(h,0x88);
}
static struct {
    bool thrown,contact,recall,armed,finished,tuned,seen;
    unsigned colors,hits,area,id,before;
    Word insect,target,gear;
    const struct ThrowSpec *spec;
    float time,delay,x,y,z,ox,oy,oz,path;
    unsigned mv,stun,exhaust,powered;
    float part;
    struct KinRegistration registration;
    bool chain;
} awake;
/* +168960 and +168e98 fill the HDP/HDF work with the source, area,
   shape table and mode. After +4a24b8, old contact fields can persist. */
static bool hit_actor(Word a,Word gear){
    return a&&a==owner&&U(a,0)==base+VT&&!U(a,0x13c8)&&!ig_locked(a)&&
           B(a,0x1054)!=255&&(int16_t)H(a,0x13d6)>0&&gear&&U(a,0x13c4)==gear&&
           B(gear,0x4d4)==13&&!B(gear,0x4d9);
}
static bool throw_work(Word k,Word h){
    return k&&h==k+0x13a8&&U(h,12)==k&&B(h,16)==6&&U(h,0x70)==owner&&
           B(h,7)==B(k,0x1054)&&B(h,0x6d)==1&&U(h,0x84);
}
static void untune(Word a){
    Word k=awake.insect;
    if(awake.tuned&&k==windup.insect&&same_kin_link(a,&windup)){
        Word h=k+0x13a8;
        if(throw_work(k,h)&&same_kin_row(h,awake.registration)&&H(h,0x34)==awake.id&&H(h,0x38)==awake.powered){
            H(h,0x38)=awake.mv;
            B(h,0x56)=awake.stun;
            B(h,0x59)=awake.exhaust;
            F(h,0x98)=awake.part;
        }
    }
    awake.tuned=false;
}
static void forget_throw(void){
    awake.chain=false;
    awake.insect=0;awake.spec=0;awake.target=0;
    awake.thrown=awake.contact=awake.armed=awake.finished=awake.tuned=awake.seen=false;
    awake.hits=awake.colors=0;awake.time=awake.delay=awake.path=0;
}
static const struct ThrowSpec *throw_profile(Word a,unsigned colors){
    Word equip=U(a,0x13c4);
    unsigned species=equip?B(equip,40):0;
    if(species>=ARRAY_SIZE(insect_family))species=0;
    unsigned count=(colors&1)+((colors>>1)&1)+((colors>>2)&1);
    unsigned blunt=equip&&H(equip,856)==1?0:1;
    if(!equip||(!H(equip,856)&&!species))blunt=0;
    return &throw_specs[(insect_family[species]*4+count)*2+blunt];
}
static void throw_light(Word a,float x,float y,float z,bool impact);
static bool silk_hit(Word,float,float,float,unsigned);
static bool release_throw(Word a){
    Word k=U(a,0x3338);
    if(!same_kin_link(a,&windup)||!at_arm(a)||node!=4215||!bound(a)||
       !same_kin_link(a,&windup)||!can_fly(a))return false;
    unsigned colors=extracts(a),id=H(k,0x13a8+0x34);
    if(!order(a,1)||node!=4215||!bound(a)||!same_kin_link(a,&windup))return false;
    awake.spec=throw_profile(a,colors);
    awake.insect=k;awake.gear=U(a,0x13c4);awake.area=B(a,0x1054);awake.before=id;
    awake.time=0;awake.thrown=true;awake.colors=colors;
    /* Let GU expire its own color effects. No direct stat or equipment write. */
    if(colors&1)F(a,0x3328)=0;
    if(colors&2)F(a,0x332c)=0;
    if(colors&4)F(a,0x3330)=0;
    TRACE("[ig] awakened color=%u species=%u req=%u count=%u gap=%u",colors,B(U(a,0x13c4),40),
        awake.spec->req,awake.spec->hits,awake.spec->interval);
    return true;
}
static bool tracking_throw(Word a){
    return awake.thrown&&!awake.finished&&hit_actor(a,awake.gear)&&bound(a)&&!blocked()&&
        (node==4215||node==4216)&&B(a,0x1054)==awake.area&&
        awake.insect==windup.insect&&same_kin_link(a,&windup);
}
/* Always start with a newly initialized native work. In particular, the
   second hit must not multiply the first hit's modifier a second time. */
static bool ready_throw_work(Word a){
    if(!tracking_throw(a))return false;
    Word k=awake.insect,h=k+0x13a8;
    if(H(k,0x15bc)!=1||H(k,0x15be)>1||!throw_work(k,h)||!B(h,5)||H(h,0x34)==awake.before)return false;
    if(awake.tuned)return H(h,0x34)==awake.id&&H(h,0x38)==awake.powered&&same_kin_row(h,awake.registration);
    if(awake.armed&&awake.seen)return false;
    const struct ThrowSpec *s=awake.spec;
    unsigned native=H(h,0x38);
    if(!s||native==0||native>=4096)return false;
    awake.id=H(h,0x34);awake.mv=native;awake.stun=B(h,0x56);awake.exhaust=B(h,0x59);
    awake.registration=kin_row(h);
    awake.part=F(h,0x98);awake.powered=(native*s->mv+GU_KIN_BASE/2)/GU_KIN_BASE;
    if(!awake.powered)awake.powered=1;
    H(h,0x38)=awake.powered;
    B(h,0x56)=s->stun;B(h,0x59)=s->exhaust;
    F(h,0x98)=awake.part*(s->part*.01f);
    if(!awake.armed){
        awake.ox=F(k,0x40);awake.oy=F(k,0x44);awake.oz=F(k,0x48);
    }
    awake.armed=awake.tuned=true;
    TRACE("[ig] throw work=%x id=%u base=%u mv=%u req=%u",h,awake.id,native,awake.powered,s->req);
    return true;
}
static void throw_contact(Word a){
    if(!tracking_throw(a)||!awake.tuned||awake.seen)return;
    Word k=awake.insect,h=k+0x13a8;
    if(!throw_work(k,h)||H(h,0x34)!=awake.id||!U(h,0xac)||!U(h,0xb0)||B(h,0xb4)!=1)return;
    awake.seen=true;awake.contact=true;awake.hits++;
    if(awake.chain&&awake.hits==1)burst_begin(a,k,2,awake.mv);
    awake.x=F(h,0x20);awake.y=F(h,0x24);awake.z=F(h,0x28);awake.target=U(h,0xb0);
    awake.delay=awake.spec->interval;
    TRACE("[ig] throw hit id=%u target=%x part=%u count=%u/%u point=%d,%d,%d",awake.id,
        awake.target,B(U(h,0xac),8),awake.hits,awake.spec->hits,(int)awake.x,(int)awake.y,(int)awake.z);
    bool first=awake.hits==1;
    silk_hit(a,awake.x,awake.y,awake.z,awake.hits);
    unsigned req=awake.spec->req;
    if(awake.hits>=awake.spec->hits){
        untune(a);awake.finished=true;
        call(0x4a24b8,k,0,0,0);
    }
    if(first){
        throw_light(a,awake.x,awake.y,awake.z,true);
        ig_pad_throw(a,req);
    }
}
static void throw_step(Word a,float dt){
    if(!tracking_throw(a)||!awake.armed)return;
    Word k=awake.insect,h=k+0x13a8;
    if(!throw_work(k,h)||!same_kin_row(h,awake.registration)||H(h,0x34)!=awake.id||H(k,0x15bc)!=1||H(k,0x15be)>1){
        untune(a);awake.finished=true;return;
    }
    if(awake.seen){
        awake.delay-=dt;
        if(awake.delay>0)return;
        /* Uses the same shell registration GU performs on take-off,
           including a fresh native ID, kinsect level and sharp/blunt type. */
        untune(a);awake.before=awake.id;
        call(0x4816c0,k,0,0,0);
        awake.seen=false;
        if(!ready_throw_work(a))awake.finished=true;
        return;
    }
    if(B(k,5)!=2||awake.contact||!B(h,5))return;
    float step=F(k,0x1c);
    if(!(step>0.f&&step<=6.f))return;
    float dx=F(k,0x40)-awake.ox,dy=F(k,0x44)-awake.oy,dz=F(k,0x48)-awake.oz;
    float dist;
    float square=dx*dx+dy*dy+dz*dz;
    __asm__("vsqrt.f32 %0, %1" : "=t"(dist) : "t"(square));
    if(!(dist>=0&&dist<500)){untune(a);awake.finished=true;return;}
    float before=awake.path;
    awake.path+=dist;
    float extra=clampf(THROW_SPEED*step-dist,0,THROW_LENGTH-awake.path>0?THROW_LENGTH-awake.path:0);
    if(extra>0&&dist>.01f){
        /* Native Kinsect motion and terrain test, before its next update. */
        typedef void (__attribute__((pcs("aapcs-vfp"))) *FlightMove)(Word,float);
        ((FlightMove)(uintptr_t)(base+0x48151c))(k,extra/step);
        if(call(0x481a78,k,0,0,0)){untune(a);awake.finished=true;return;}
        awake.path+=extra;
    }
    awake.ox=F(k,0x40);awake.oy=F(k,0x44);awake.oz=F(k,0x48);
    /* Sample actual travel once per 55 cm, after terrain correction. */
    if(dt>0.f&&before<THROW_LENGTH&&awake.path<=THROW_LENGTH&&
       ((before==0.f&&awake.path>0.f)||(unsigned)(before/55)!=(unsigned)(awake.path/55)))
        throw_light(a,awake.ox,awake.oy,awake.oz,false);
    if(awake.path>=THROW_LENGTH){
        untune(a);awake.finished=true;
        call(0x4a24b8,k,0,0,0);
    }
}

static bool throw_aim(Word a,float *x,float *y,float *z){
    if(!awake.contact)return kin_target(a,x,y,z);
    *x=awake.x;*y=awake.y-115.f;*z=awake.z;
    return true;
}
static void to_world(Word matrix,Word p,float v[3]){
    float x=F(p,0),y=F(p,4),z=F(p,8);
    for(unsigned j=0;j<3;j++){
        Word row=matrix+4*j;
        v[j]=x*F(row,0)+y*F(row,16)+z*F(row,32)+F(row,48);
    }
}
/* Request 52 carries no damage. Intersect the moving staff capsule
   with the 100-unit Kinsect contact volume at the confirmed impact.
   No second attack or unvalidated monster pointer is needed. */
static bool pursuit_touch(Word a,float f){
    if(!awake.contact||!awake.target||awake.area!=B(a,0x1054)||!U(a,0x498)||!U(a,0x494))return false;
    const struct Strike *s=strikes+move(node)->hit;
    if(s->req!=52||f<s->start||f>=s->start+s->len)return false;
    Word res=U(a,0x319c),hts=res?U(res,0x64):0;
    if(!hts||U(res,0x54)!=HTS_LEN)return false;
    unsigned n=shape_frame[s->shape+(unsigned)f];
    if(n>=HTS_COUNT||U(hts,16+8*n)!=1)return false;
    unsigned offset=U(hts,20+8*n);
    if(offset>HTS_LEN-48)return false;
    Word block=hts+offset;
    unsigned joint=H(block,0);
    if((joint!=8&&joint!=12)||H(block,2)!=joint||B(U(a,0x498),joint)==255)return false;
    Word matrix=call(0x53aad8,a,joint,0,0);
    if(!matrix)return false;
    float v[3],w[3];
    to_world(matrix,block+16,v);to_world(matrix,block+32,w);
    float dx=w[0]-v[0],dy=w[1]-v[1],dz=w[2]-v[2];
    float x=awake.x-v[0],y=awake.y-v[1],z=awake.z-v[2];
    float r=F(block,12)+100.f,len2=dx*dx+dy*dy+dz*dz;
    float t=len2>0?clampf((dx*x+dy*y+dz*z)/len2,0.f,1.f):0.f;
    x-=t*dx;y-=t*dy;z-=t*dz;
    return x*x+y*y+z*z<=r*r;
}
