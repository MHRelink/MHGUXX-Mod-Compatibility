/* Common trees 50/1..4 and 50/6..7. GU still evaluates the skeleton,
   layer weights, root motion, floor contact and collision. */
static float field_atan(float ratio);
enum {PACE_ROWS=21,PACE_STRIDE=36,PACE_JOINTS=19,PACE_CACHE_STRIDE=52};
static Call native_pose[2];
static struct GroundMix {
    Word actor,pool,area;
    float angle,side;
    unsigned evaluated[2],roots,refused;
#ifdef HH_TRACE
    unsigned start[2],steps,mask,joints;
#endif
} terrain;
struct MotionPair {
    Word base,first,second;
    float weight;
    unsigned end;
};
static float pace_limit(float v,float lim){
    return v>lim?lim:v< -lim?-lim:v;
}
static Word body_rows(unsigned mid){
    unsigned clip=clip_for[mid];
    if(!clip||motid[clip]!=mid||!clip_ready(owner,clip))return 0;
    Word m=pace_ptr(slots[clip]);
    if(!m||(m&3u)||U(m,4)!=PACE_ROWS||U(m,8)!=lengths[clip])return 0;
    Word table=U(m,0);
    return table&&U(table,0)==0xff000403u&&U(table,8)==16u*lengths[clip]&&
           U(table,12)?table:0;
}
static bool terrain_match(Word a){
    return a&&terrain.actor==a&&terrain.pool==bank&&terrain.area==B(a,0x1054);
}
static void terrain_tick(Word a,unsigned mid,float dt){
    if((mid!=2011&&mid!=2038)||!body_rows(mid)||!body_rows(2012)||!body_rows(2013)){
        terrain.actor=0;return;
    }
    if(!terrain_match(a)){
        terrain.actor=a;terrain.pool=bank;terrain.area=B(a,0x1054);
        terrain.angle=terrain.side=0;
    }
    float ny=F(a,0x1084),angle=0;
    if(ny>.01f&&ny<=1.01f&&!B(a,0x1062)&&!B(a,0x2ed4)){
        uint16_t h=H(a,0xfec);
        float dot=F(a,0x1080)*hm_hud_sine(h)+F(a,0x1088)*hm_hud_sine(h+16384u);
        if(dot>=-1.01f&&dot<=1.01f&&dot!=0.f)angle=field_atan(dot/ny);
    }
    if(!(dt>0.f&&dt<=6.f))return;
    /* Signed tree weight. Positive is downhill. Limit angle change
       to pi per second, then move the 0..1 tree coordinate by dt. */
    terrain.angle+=pace_limit(angle-terrain.angle,3.14159265f*dt/60.f);
    float target=pace_limit(terrain.angle/.64278761f,1.f);
    terrain.side+=pace_limit(target-terrain.side,dt/30.f);
}
static float ground_rate(Word a,unsigned mid){
    float speed=pace_rate(mid);
    bool tree=(mid==2011||mid==2038)&&terrain_match(a);
    if(tree&&mid==2011){
        float downhill=.65f*(1.f+terrain.side);
        if(downhill>speed)speed=downhill;
    }
    /* +273C is applied later by GU. Avoid a second terrain
       correction while retaining the other native multipliers. */
    if(tree||mid==2122||mid==2117){
        float native=F(a,0x273c);
        if(native>=.5f&&native<=2.f)speed/=native;
    }
    return speed;
}
static bool terrain_pair(Word a,unsigned mid,struct MotionPair *out){
    unsigned family=pace_family(mid);
    if(family<4){
        /* Both leaves already use the destination heading. The bound
           clip can be either side of the interval. Keep the angle
           captured before GU turned the actor, including a 2/1 -> 2/2
           rebind. Pure cardinal starts keep their original rows. */
        unsigned angle=pace.start_angle;
        if(angle>32768||!(angle&16383u))return false;
        unsigned base=(family<2?2005u:2023u)+3u*(family&1u);
        unsigned left=base+(angle>>14);
        if(mid!=left&&mid!=left+1)return false;
        Word lo=body_rows(left),hi=body_rows(left+1);
        Word row=mid==left?lo:hi;
        if(!lo||!hi||U(pace_ptr(pace.cell),0)!=row)return false;
        *out=(struct MotionPair){row,lo,hi,(angle&16383u)*(1.f/16384.f),family<2?30u:40u};
        return true;
    }
    float side=terrain.side;
    if((mid!=2011&&mid!=2038)||!terrain_match(a)||!(side<0||side>0)||
       side < -1.f||side>1.f)return false;
    Word flat=body_rows(mid),edge=body_rows(side<0?2012:2013);
    if(!flat||!edge||U(pace_ptr(pace.cell),0)!=flat)return false;
    *out=(struct MotionPair){flat,flat,edge,side<0?-side:side,51};
    return true;
}
/* The W12 encoder emits dense type 3 XYZ and type 6 signed 14-bit
   rotations. Interpolate the two adjacent keys before mixing leaves.
   Normalization and sign correction never cross the old parent. */
struct TrackValue { float v[4]; };
static bool norm_track(struct TrackValue *q){
    float n=0;
    for(unsigned j=0;j<4;j++)n+=q->v[j]*q->v[j];
    if(!(n>.0001f&&n<4.f))return false;
    float k=1.f/__builtin_sqrtf(n);
    for(unsigned j=0;j<4;j++)q->v[j]*=k;
    return true;
}
/* Angle in [0, pi/2]. Use an angular interpolation only between
   directional leaves. Adjacent motion keys retain GU's nlerp. */
static float pace_sin(float a){
    float t=a*a;
    return a*(1.f+t*(-1.f/6.f+t*(1.f/120.f+t*(-1.f/5040.f+t*(1.f/362880.f-t/39916800.f)))));
}
static bool blend_track(struct TrackValue *q,const struct TrackValue *p,float w,bool rot,bool turn){
    float dot=0;
    if(rot)for(unsigned j=0;j<4;j++)dot+=q->v[j]*p->v[j];
    float c=dot<0?-dot:dot,x=1.f-w,y=w;
    if(turn&&rot&&c<.9995f){
        float s=__builtin_sqrtf(1.f-c*c);
        float a=c>.000001f?field_atan(s/c):1.570796327f;
        x=pace_sin(x*a)/s;y=pace_sin(y*a)/s;
    }
    if(dot<0)y=-y;
    for(unsigned j=0;j<4;j++)q->v[j]=q->v[j]*x+p->v[j]*y;
    return !rot||norm_track(q);
}
static int unpack14(Word n){return ((int32_t)(n<<18))>>18;}
static bool motion_key(Word keys,unsigned index,unsigned end,bool rot,struct TrackValue *out){
    if(!rot){
        Word p=keys+index*16;
        if(U(p,12)!=(index<end))return false;
        for(unsigned j=0;j<3;j++){
            float v=F(p,j*4);
            if(!(v>=-4096.f&&v<=4096.f))return false;
            out->v[j]=v;
        }
        out->v[3]=1.f;
        return true;
    }
    Word p=keys+index*8;
    Word lo=U(p,0),hi=U(p,4);
    if((hi>>24)!=(index<end))return false;
    out->v[0]=unpack14(hi>>10)*(1.f/4096.f);
    out->v[1]=unpack14((hi<<4)|(lo>>28))*(1.f/4096.f);
    out->v[2]=unpack14(lo>>14)*(1.f/4096.f);
    out->v[3]=unpack14(lo)*(1.f/4096.f);
    return norm_track(out);
}
static bool motion_value(Word row,unsigned end,float frame,bool rot,struct TrackValue *out){
    Word keys=U(row,12);
    if(!keys||B(row,0)!=(rot?6:3)||B(row,1)!=(rot?0:1)||
       U(row,8)!=(end+1)*(rot?8:16)||U(row,32))return false;
    unsigned t=(unsigned)frame;
    if(!motion_key(keys,t,end,rot,out))return false;
    if(t==end||frame==t)return true;
    struct TrackValue next;
    return motion_key(keys,t+1,end,rot,&next)&&blend_track(out,&next,frame-t,rot,false);
}
/* The type 1/2 decoder reads a four-float reference at +16. No
   pointer to a stack allocation can escape through the live cache. */
struct ConstantRow { Word flags,weight,size,keys;struct TrackValue value;Word bounds; };
_Static_assert(sizeof(struct ConstantRow)==PACE_STRIDE,"W12 reference track");
static struct {
    Word actor,cache;
    bool held;
    unsigned count;
    struct { Word cursor,old;struct ConstantRow row; } saved[PACE_ROWS-1];
} posed;
static void unpose(Word a){
    if(!a||posed.actor!=a)return;
    if(U(a,0x5e0)==posed.cache&&U(a,0x490)==PACE_JOINTS){
        for(unsigned i=0;i<posed.count;i++){
            Word p=posed.saved[i].cursor;
            if(U(p,0)==(Word)(uintptr_t)&posed.saved[i].row)
                U(p,0)=posed.saved[i].old;
        }
    }
    posed.actor=posed.count=0;
}
/* Commit a whole pose only if all 20 joint cursors still belong to
   their original rows. The two callers have different motion owners. */
static bool install_pose(Word a,Word cache,unsigned count){
    if(count!=PACE_ROWS-1||U(a,0x5e0)!=cache||U(a,0x490)!=PACE_JOINTS)return false;
    for(unsigned i=0;i<count;i++)
        if(U(posed.saved[i].cursor,0)!=posed.saved[i].old)return false;
    posed.actor=a;posed.cache=cache;posed.count=count;
    for(unsigned i=0;i<count;i++)
        U(posed.saved[i].cursor,0)=(Word)(uintptr_t)&posed.saved[i].row;
    return true;
}
static bool prepare_pose(Word a,const struct MotionPair *mix){
    Word cache=U(a,0x5e0);
    float f=F(a,0x514);
#ifdef HH_TRACE
    terrain.joints=U(a,0x490);terrain.mask=0;
#endif
    if(!cache||U(a,0x490)!=PACE_JOINTS||!(f>=0.f&&f<=mix->end))return false;
    unsigned count=0,mask=0;
    for(unsigned bone=0;bone<PACE_JOINTS;bone++){
        for(unsigned axis=0;axis<2;axis++){
            Word cursor=cache+bone*PACE_CACHE_STRIDE+axis*16,row=U(cursor,0);
            if(row<=mix->base||row-mix->base>=PACE_STRIDE*PACE_ROWS)continue;
            unsigned offset=row-mix->base,index=offset/PACE_STRIDE;
            if(!index||index*PACE_STRIDE!=offset||B(row,1)!=axis||
               (mask&(1u<<index))||count>=ARRAY_SIZE(posed.saved))return false;
            Word first=mix->first+offset,second=mix->second+offset;
            if(U(first,0)!=U(row,0)||U(second,0)!=U(row,0))return false;
            struct ConstantRow *target=&posed.saved[count].row;
            struct TrackValue other;
            if(!motion_value(first,mix->end,f,!axis,&target->value)||
               !motion_value(second,mix->end,f,!axis,&other)||
               !blend_track(&target->value,&other,mix->weight,!axis,mix->end!=51))return false;
            target->flags=(U(row,0)&~255u)|(axis?1u:2u);
            target->weight=U(row,4);
            posed.saved[count].cursor=cursor;posed.saved[count].old=row;
            mask|=1u<<index;
#ifdef HH_TRACE
            terrain.mask=mask;
#endif
            count++;
        }
    }
    return pace_current(a)&&U(pace_ptr(pace.cell),0)==mix->base&&install_pose(a,cache,count);
}
#include "crest.inc"
static Word terrain_pose(unsigned side,Word a,Word b,Word c,Word d){
    Call next=native_pose[side];
    if(!a||a!=owner||posed.held)return next(a,b,c,d);
    if(a==crest.actor&&H(a,0x2506)==1&&H(a,0x250a)==140)
        return crest_pose(next,a,b,c,d);
    if(!pace.start_angle&&(!terrain_match(a)||!terrain.side))return next(a,b,c,d);
    unsigned mid=pace_current(a);
    struct MotionPair mix;
    if(!mid||!terrain_pair(a,mid,&mix)||blocked())return next(a,b,c,d);
    posed.held=true;
    bool applied=prepare_pose(a,&mix);
    if(applied){
#ifdef HH_TRACE
        if(mix.end!=51)terrain.start[side]++;
        else
#endif
        terrain.evaluated[side]++;
    }
    else terrain.refused++;
    Word result=next(a,b,c,d);
    if(applied)unpose(a);
    posed.held=false;
    return result;
}
static Word pose_first(Word a,Word b,Word c,Word d){return terrain_pose(0,a,b,c,d);}
static Word pose_second(Word a,Word b,Word c,Word d){return terrain_pose(1,a,b,c,d);}
static bool install_terrain(void){
    if(!morph_weapon_entry(0x955c84,0xe92d4ff0,0xe28db01c)||
       !morph_weapon_entry(0x956aa0,0xe92d4ff0,0xe28db01c)||
       !morph_weapon_entry(0xafe6d4,0xe92d47f0,0xed2d8b02))return false;
    forge_hook_create((void*)(base+0x955c84),(void*)pose_first,(void**)&native_pose[0]);
    forge_hook_create((void*)(base+0x956aa0),(void*)pose_second,(void**)&native_pose[1]);
    return native_pose[0]&&native_pose[1];
}
