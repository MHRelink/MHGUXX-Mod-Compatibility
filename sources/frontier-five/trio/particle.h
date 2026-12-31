// Read the extensions already stored in our EFLs. Layout and sampling follow
// mhfz-sdk/effects/{birth,model,wide}. Only the private W02/03 model
// namespaces use these fields. Never change the shared EFL or the global RNG.
typedef struct {
    char path[34];
    uint16_t table;
    char birth[3];uint8_t variant;
    U group;uint16_t index,count;
    U reserved[2];
    char draw[3];uint8_t flags;
    float softness;
} ModelFields;
_Static_assert(sizeof(ModelFields)==64,"particle model fields");
enum { SAME_SIZE=1, WIDE=2, ALONG_VIEW=8, WINDOW=16, NO_FOG=32, NO_WRITE=64 };
static bool model_fields(U generator,U *params,ModelFields *fields){
    if(!ptr(generator)||rm_guest_read_bytes(generator+52,params,4)||!ptr(*params)||
       rm_guest_read_bytes(*params+80,fields,sizeof *fields))return false;
    const char *s=fields->path;
    for(U i=0;i<16;i++)if(s[i]!="effect\\twinsmod_"[i])return false;
    if(!((s[16]=='h'&&s[17]=='m')||(s[16]=='l'&&s[17]=='a')))return false;
    if(s[18]!='\\'||s[19]!='m'||s[20]<'0'||s[20]>'9')return false;
    U i=21;
    while(i<25&&s[i]>='0'&&s[i]<='9')i++;
    if(s[i])return false;
    if(fields->birth[0]!='F'||fields->birth[1]!='Z'||fields->birth[2]!='R'){
        fields->variant=0;
        fields->count=0;
    }
    return true;
}
typedef struct {U pos,basis;} Cursors;
typedef struct {U group;uint16_t next,count;bool reverse;Cursors seed;} Pending;
static Pending siblings[16];
// Do not carry a partly accepted emission through a hunt or area change.
void clear_particle_windows(void){
    for(U i=0;i<16;i++)siblings[i].count=0;
}
static void window_seed(U generator,const ModelFields *f){
    if(f->index>=f->count||f->count<2||f->count>255)return;
    static U cursor;
    Pending *p=0;
    for(U i=0;i<16;i++){
        if(siblings[i].count&&siblings[i].group==f->group){p=siblings+i;break;}
    }
    if(!p)p=siblings+(cursor++&15);
    if(p->group==f->group&&p->count==f->count&&p->next==f->index){
        if(rm_guest_write_bytes(generator+72,&p->seed,8)){p->count=0;return;}
    }else{
        p->count=0;
        if(rm_guest_read_bytes(generator+72,&p->seed,8))return;
        p->group=f->group;p->count=f->count;p->reverse=f->index==f->count-1;
    }
    p->next=p->reverse?f->index-1:f->index+1;
    if(p->next>=p->count)p->count=0;
}
RM_EXPORT("stock_birth") void stock_birth(int cid){
    U generator=rm_call_arg(cid,0),node=rm_call_arg(cid,1),params;
    ModelFields f;
    if(!actor||!ptr(node)||!model_fields(generator,&params,&f)){
        rm_call_next(cid);return;
    }
    if(f.count>1)window_seed(generator,&f);
    rm_call_next(cid);
    if((f.variant&SAME_SIZE)&&rm_call_result(cid)==1){
        U x;
        if(!rm_guest_read_bytes(node+272,&x,4)){
            Cursors same={x,x};
            rm_guest_write_bytes(node+276,&same,8);
        }
    }
}
// Random velocity, angular velocity and size variation are cumulative
// coefficients at 30 Hz. The intermediate GU pose gets half of each step.
static bool variation(const ModelFields *fields,U params,U node,U channel,Vec *out){
    U off=fields->table;
    if(!(fields->variant&WIDE)||off<320||off>65536-44)return false;
    struct { U delay;uint16_t count,ticks; } header;
    U age,spin;uint16_t color;
    if(rm_guest_read_bytes(params+off,&header,8)||!header.count||header.ticks>1||
       off+8+36*header.count>65536||rm_guest_read_bytes(node+20,&age,4)||age<=header.delay||
       rm_guest_read_bytes(node+160,&spin,4)||rm_guest_read_bytes(node+258,&color,2))return false;
    age-=header.delay;
    U index=header.ticks?age-1:(age-1)/2;
    U i=index<header.count?index:header.count-1u;
    U field=params+off+8+i*36+12*channel;
    Vec spread;
    if(!point(field,&spread))return false;
    if(!header.ticks&&(age&1)&&index<header.count){
        Vec prior={0};
        if(i&&!point(field-36,&prior))return false;
        spread=mul(add(spread,prior),.5f);
    }
    U r=spin*0x9e3779b9u;
    U at=(((r<<7)|(r>>25))^color)+channel*3;
    float scale[3]={spread.x,spread.y,spread.z};
    for(U k=0;k<3;k++)if(scale[k]){
        U v;
        if(rm_guest_read_bytes(base+0x177ef60+4*((at+k)&4095),&v,4))return false;
        scale[k]*=((int)(v&1023)-512)*.002f;
    }
    *out=(Vec){scale[0],scale[1],scale[2]};return true;
}
static float changed_size(float value,float delta){
    return value!=0&&value+delta>0?value+delta:0;
}
RM_EXPORT("stock_advance") void stock_advance(int cid){
    if(!actor||rm_call_result(cid)!=1)return;
    U params,generator=rm_call_arg(cid,0),node=rm_call_arg(cid,1),bits;
    ModelFields f;
    if(!ptr(node)||!model_fields(generator,&params,&f)||!(f.variant&WIDE)||
       rm_guest_read_bytes(node+12,&bits,4))return;
    U lane=node+((bits>>20)&16);
    Vec angles,scale,spin,growth;
    if(!point(lane+96,&angles)||!point(lane+208,&scale)||
       !variation(&f,params,node,1,&spin)||!variation(&f,params,node,2,&growth))return;
    // A9A280 sampled absolute keys in this lane. Never alter the previous lane.
    if(dot(spin,spin)>0){
        angles=add(angles,spin);
        rm_guest_write_bytes(lane+96,&angles,12);
    }
    if(dot(growth,growth)>0){
        scale=(Vec){changed_size(scale.x,growth.x),changed_size(scale.y,growth.y),changed_size(scale.z,growth.z)};
        rm_guest_write_bytes(lane+208,&scale,12);
    }
}

// GU 1.4.0 A956F4 has four calls to C90380. Each supplies the transform
// at SP+B0 and colour at SP+9C, with the current effect, view and generator
// saved at SP+38, +3C and +44. Reject the distinct A96FB8 layout. Keep the
// native call, including its FP arguments, and restore the packet on return.
static bool model_packet(int cid){
    U transform=rm_call_arg(cid,3),color=rm_call_arg(cid,4),context=rm_call_arg(cid,1);
    U particle=rm_call_arg(cid,6);
    if(!ptr(transform)||transform<0x10100||!ptr(context)||!ptr(particle)||particle<0x10018||
       color!=transform-20)return false;
    U saved[4],params;
    ModelFields fields;
    if(rm_guest_read_bytes(transform-120,saved,16)||saved[0]!=(U)rm_call_arg(cid,0)||saved[1]!=context||
       !model_fields(saved[3],&params,&fields)||fields.draw[0]!='F'||fields.draw[1]!='Z'||fields.draw[2]!='F')return false;
    U mask=fields.flags,node=particle-24;
    if(mask&WINDOW){
        Vec scale;
        if(!point(node+224,&scale))return false;
        if(!scale.x&&!scale.y&&!scale.z){rm_call_skip(cid,0);return true;}
    }
    U mode,view,surface=0,volume=rm_call_arg(cid,7);
    if(rm_guest_read_bytes(context+360,&mode,4)||rm_guest_read_bytes(context+0xd7c,&view,4))return false;
    view&=~15u;
    bool change=false,normal=!(mode&0x2080000);
    bool soft=fields.softness>0&&fields.softness<10000;
    if(normal&&soft&&ptr(view)){
        U targets,depth;
        if(!rm_guest_read_bytes(context+480,&targets,4)&&ptr(targets)&&
           !rm_guest_read_bytes(targets+640,&depth,4)&&depth){
            surface=(U)(fields.softness*4993.f+.5f);
            if(!surface)surface=1;
        }
    }
    Bone original,m;
    if((fields.variant&WIDE)||(mask&11)){
        if(rm_guest_read_bytes(transform,&original,64))return false;
        m=original;
        Vec delta;
        if(variation(&fields,params,node,0,&delta)&&dot(delta,delta)>0){
            m.p=add(m.p,delta);change=true;
        }
        if((mask&ALONG_VIEW)&&ptr(view)){
            float depth;Vec z; // GU 885824 gives the camera-to-world transform at +B0.
            if(!rm_guest_read_bytes(params+272,&depth,4)&&__builtin_fabsf(depth)<100000&&point(view+0xd0,&z)){
                m.p=add(m.p,mul(z,depth));change=true;
            }
        }
        if(mask&3){
            U flip=0;
            if(fields.birth[0]=='F'&&fields.birth[1]=='Z'&&fields.birth[2]=='R'){
                uint16_t v;
                if(!rm_guest_read_bytes(node+258,&v,2))flip=v;
            }else{
                float v[2];
                if(!rm_guest_read_bytes(node+272,v,8))flip=(v[0]>=.5f)|((v[1]>=.5f)<<1);
            }
            if(mask&flip&1){m.x=mul(m.x,-1);m.a=-m.a;change=true;}
            if(mask&flip&2){m.y=mul(m.y,-1);m.b=-m.b;change=true;}
        }
        if(change&&rm_guest_write_bytes(transform,&m,64))return false;
    }
    U prevFlags=0,prevSort=0;bool flags=false,sort=false;
    bool test=soft||(mask&NO_WRITE);
    if(normal){
        if(surface&&rm_call_set_arg(cid,7,surface))surface=0;
        if((test||(mask&NO_FOG))&&!rm_guest_read_bytes(particle+4,&prevFlags,4)){
            U bits=prevFlags;
            if(test)bits&=~0x18u;
            if(mask&NO_FOG)bits|=0x1000;
            flags=bits!=prevFlags&&write_u(particle+4,bits,4);
        }
        if(test&&!surface&&!volume){
            uint8_t alpha;
            if(!rm_guest_read_bytes(color+3,&alpha,1)&&alpha==255&&
               !rm_guest_read_bytes(context+356,&prevSort,4)&&(prevSort&31)!=15&&(prevSort&31)!=17)
                sort=write_u(context+356,(prevSort&~31u)|17,4);
        }
    }
    rm_call_next(cid);
    if(sort)write_u(context+356,prevSort,4);
    if(flags)write_u(particle+4,prevFlags,4);
    if(surface)rm_call_set_arg(cid,7,volume);
    if(change)rm_guest_write_bytes(transform,&original,64);
    return true;
}
RM_EXPORT("stock_draw") void stock_draw(int cid){
    if(!actor||!model_packet(cid))rm_call_next(cid);
}
