/* Visual-only support on the local 19-joint GU hunter. Reuse the shared
   two-bone solver in its standalone mode, without the other mod's gait. */
typedef Word U;
typedef struct { float v[4]; } Vec;
typedef struct { Word type,flags[3]; Vec value; Word tail; } Row;
static float smooth(float x){return x<0?0:x>1?1:x*x*(3.f-2.f*x);}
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

static Call db_pose_a,db_pose_b;
static bool slope_motion(Word a){
    if(!a||a!=owner||!bank||!db_sample||!db_pose_b||quest_ended||area_paused||B(a,0x2505)||
       B(a,0x1062)||B(a,0x2ed4)||B(a,0x31e0))return false;
    float ny=F(a,0x1084);
    bool braking=!active&&foot.mid==122&&stride.trail>0.f&&in_step(a)&&F(a,0x514)<14.5f;
    if(!(ny>.72f&&(ny<.9997f||(braking&&ny<=1.001f))))return false;
    Word resource=U(a,0xf18);
    if(!resource||U(resource,0x64)!=bank)return false;
    if(foot_bound(a))return true;
    return bound(a)&&(escape_id(node)||ground_roll(node)||roll_run(node)||field_landing(node)||
                      node==4195||node==4198||
                      node==549||node==547||node==567||node==569||node==4152||node==4156);
}
/* In the low demon dash the trailing leg is nearly horizontal. Further
   flexing the knee cannot clear a steep uphill patch. Swing the entire
   trailing leg about its socket, preserving the knee bend and foot angle. */
static void dash_support(Word a,Row *rows,float weight){
    float sn=hm_hud_sine(H(a,0xfec)),cs=hm_hud_sine(H(a,0xfec)+16384);
    float x=F(a,0x1080),z=F(a,0x1088);
    LegVector normal={x*cs-z*sn,F(a,0x1084),x*sn+z*cs};
    float mag=leg_dot(normal,normal);
    if(!(mag>.96f&&mag<1.04f))return;
    normal=leg_add((LegVector){0},normal,1.f/positive_root(mag));
    Vec hip=rows[0].value,pos=rows[1].value;
    LegVector origin=leg_add((LegVector){pos.v[0],pos.v[1],pos.v[2]},leg_down(hip),18.6f);
    float hx=hip.v[0],hy=hip.v[1],hz=hip.v[2],hw=hip.v[3];
    LegVector right={1.f-2.f*(hy*hy+hz*hz),2.f*(hx*hy+hz*hw),2.f*(hx*hz-hy*hw)};
    for(unsigned i=14;i<=17;i+=3){
        Vec thigh=compose(hip,rows[i].value),shin=compose(thigh,rows[i+1].value);
        LegVector socket=leg_add(origin,right,i==14?10.f:-10.f);
        LegVector reach=leg_add(leg_add((LegVector){0},leg_down(thigh),40.f),leg_down(shin),36.f);
        float r2=leg_dot(reach,reach);
        if(!(r2>1600.f&&reach.z< -30.f))continue;
        float r=positive_root(r2);
        LegVector u=leg_add((LegVector){0},reach,1.f/r);
        float from=leg_dot(u,normal);
        /* GU blends in the last stride. On a descent this pulls the
           trailing heel down until the new dash owns the whole pose. */
        float ease=1.f-smooth((F(a,0x514)-5.f)/4.f);
        float goal=10.f+10.f*smooth(normal.z/.4f)*ease;
        float gap=(goal*normal.y-leg_dot(socket,normal))/r-from;
        if(!(gap>0.f&&from>-.85f&&from<.35f))continue;
        /* A dash on the arena's 0.914-Y descent needs about 34 units
           along the normal. Bound the turn even on steeper contacts. */
        float to=from+weight*(gap>.47f?.47f:gap);
        float scale=positive_root((1.f-to*to)/(1.f-from*from));
        LegVector v=leg_add(leg_add((LegVector){0},u,scale),normal,to-scale*from);
        Vec tilt=leg_turn(u,v);
        rows[i].value=compose(undo_turn(hip),compose(tilt,thigh));
        rows[i+2].value=compose(undo_turn(compose(tilt,shin)),compose(shin,rows[i+2].value));
    }
}
/* A foot travelling across the hips can pass through the floor in a
   quaternion crossfade. Fold the incoming leg about its existing
   knee axis. Counter-rotate the ankle, leaving its
   orientation and the planted leg intact. */
static void fold_swing_leg(Row *rows,float weight){
    Vec thigh=rows[17].value,shin=compose(thigh,rows[18].value);
    LegVector u=leg_down(thigh),v=leg_down(shin);
    float dot=leg_dot(u,v),n=1.f-dot*dot;
    if(!(n>.01f&&dot>-.6f))return;
    float t=.45f*weight*smooth((dot+.6f)/.91f);
    /* Two opposite rotations add 4*asin(t) to the knee angle. Leave
       some room before the thigh and shin could fold onto each other. */
    float limit=.98f*positive_root(.5f-.5f*positive_root(.5f-.5f*dot));
    if(t>limit)t=limit;
    float k=t/positive_root(n);
    Vec bend={{(u.y*v.z-u.z*v.y)*k,(u.z*v.x-u.x*v.z)*k,(u.x*v.y-u.y*v.x)*k,positive_root(1.f-t*t)}};
    Vec top=compose(undo_turn(bend),thigh),low=compose(bend,shin);
    rows[17].value=top;
    rows[18].value=compose(undo_turn(top),low);
    rows[19].value=compose(undo_turn(low),compose(shin,rows[19].value));
}
/* Cursors are scoped to a single skeleton evaluation. Never modify the
   actual motion list, the hip, the weapon bones, or the world transform. */
static Word slope_pose(Call native,Word a,Word b,Word c,Word d){
    if(!slope_motion(a)||U(a,0x490)!=19||!U(a,0x5e0))return native(a,b,c,d);
    unsigned cell=H(a,0x4b4)-0x500;
    if(cell>=256)return native(a,b,c,d);
    Word hdr=U(bank,8+4*cell);
    if(!hdr||!U(hdr,0))return native(a,b,c,d);
    Word table=U(hdr,0),count=U(hdr,4);
    if(count==22&&B(table,1)==3&&B(table,3)==255)table+=36;
    else if(count!=21)return native(a,b,c,d);
    if(B(table,1)!=4||B(table,3)!=255)return native(a,b,c,d);
    float f=F(a,0x514);
    if(!(f>=0&&f<U(hdr,8)))return native(a,b,c,d);
    float weight=smooth((.9997f-F(a,0x1084))/.008f);
    unsigned mid=active?motion[clip]:foot.mid;
    float brake=mid==122&&in_step(a)?smooth((stride.trail-12.f)/54.f)*(1.f-smooth((f-12.f)/2.5f)):0.f;
    if(brake>0)brake*=1.f+.11f*(1.f-smooth(f-11.f));
    /* The first running step after GU's climb swings the same ankle
       in reverse. Release before F4 and never repeat on later loops. */
    float crest=mid==4&&stride.crest&&in_step(a)?.65f*weight*(1.f-smooth((f-1.f)/2.f)):0.f;
    /* The push-off foot stays down through F7. Release before the
       shoulders roll under the hips and re-engage on the way out. */
    bool roll=mid==10||mid==2018;
    if(roll)weight*=1.f-smooth((f-7.f)/5.f)+smooth((f-29.f)/9.f);
    if(!(weight>0||brake>0))return native(a,b,c,d);
    Word cache=U(a,0x5e0);
    struct DbCursor *ptr[6]={0},saved[6];
    unsigned found=0;
    for(unsigned j=0;j<19;j++){
        struct DbCursor *p=(struct DbCursor *)(uintptr_t)(cache+j*0x34);
        if(p->row<table+15*36||p->row>=table+21*36)continue;
        unsigned k=p->row-(table+15*36);
        if(k%36||ptr[k/36])return native(a,b,c,d);
        ptr[k/36]=p;found++;
    }
    if(found!=6)return native(a,b,c,d);
    Row rows[20];
    static const uint8_t tracks[]={0,1,14,15,16,17,18,19};
    for(unsigned j=0;j<ARRAY_SIZE(tracks);j++){
        unsigned i=tracks[j];
        Word row=table+(i+1)*36;
        unsigned bone=i<2?0:i;
        if(B(row,3)!=bone||B(row,1)!=(i==1)||B(row,0)!=(i==1?3:6)||!U(row,12))
            return native(a,b,c,d);
        struct DbRoot v=root_at(row,f);
        rows[i].flags[0]=rows[i].flags[1]=rows[i].flags[2]=rows[i].tail=0;
        rows[i].value=(Vec){{v.x,v.y,v.z,v.w}};
        rows[i].type=i==1?1:2;
    }
    /* GU blends the last stride and the new roll after sampling these
       rows. This straightens the support knee most around F5-8. Add
       clearance in the solver only. The pelvis cursor is never replaced. */
    float hip_y=rows[1].value.v[1];
    if(roll||mid==204||mid==300){
        float margin=(mid==300?12.f:8.f)*(1.f-smooth((f-7.f)/5.f));
        rows[1].value.v[1]-=margin*smooth((.9997f-F(a,0x1084))/.02f);
    }
    support_feet(a,rows,weight,true);
    if(brake+crest>0)fold_swing_leg(rows,brake+crest);
    if(mid==204){
        rows[1].value.v[1]=hip_y;
        dash_support(a,rows,weight);
    }
    for(unsigned i=0;i<6;i++){
        saved[i]=*ptr[i];
        ptr[i]->row=(Word)(uintptr_t)&rows[14+i];
    }
#ifdef DB_TRACE
    static unsigned last;
    if(cell!=last){TRACE("[db] slope clip=%u ny=%u",cell,(unsigned)(F(a,0x1084)*1000));last=cell;}
#endif
    Word result=native(a,b,c,d);
    for(unsigned i=0;i<6;i++)*ptr[i]=saved[i];
    return result;
}
static Word slope_a(Word a,Word b,Word c,Word d){return slope_pose(db_pose_a,a,b,c,d);}
static Word slope_b(Word a,Word b,Word c,Word d){return slope_pose(db_pose_b,a,b,c,d);}
static void install_db_slope(void){
    Word one=base+0x955c84,two=base+0x956aa0;
    if(!db_sample||!camera_site(one,0xe92d4ff0,0xe28db01c)||!camera_site(two,0xe92d4ff0,0xe28db01c))return;
    forge_hook_create((void*)one,(void*)slope_a,(void**)&db_pose_a);
    if(db_pose_a)forge_hook_create((void*)two,(void*)slope_b,(void**)&db_pose_b);
}
