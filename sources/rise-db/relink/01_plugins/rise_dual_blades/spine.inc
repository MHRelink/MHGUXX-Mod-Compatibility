/* A wyvern can curl its tail across its flanks. A single projection
   onto its facing direction cannot order the contacts in that pose.
   Use only joints referenced by the actual BDD, not a monster id,
   model pointer or a guessed joint count. Other rigs use scan_back. */
enum { SPINE_ROOT=11, SPINE_TAIL=12, SPINE_TIP=27, SPINE_COUNT=28 };
struct SpinePin {float x,y,z,r;};
static struct {
    struct SpinePin pin[SPINE_COUNT];
    unsigned mask,layout,high,tip,order[SPINE_COUNT],count,segment;
    float fraction,hitx,hitz;
    uint16_t yaw;
    bool live;
} spine;
static unsigned spine_slot(unsigned j){
    if(j==3)return 0;                          /* head */
    if(j>=100&&j<=108)return 109-j;           /* neck */
    if(j==2)return 10;
    if(!j)return SPINE_ROOT;
    if(j>=140&&j<=154)return SPINE_TAIL+j-140;
    return SPINE_COUNT;
}
static void spine_joint(unsigned joint,Word matrix,const float *end,float radius){
    unsigned slot=spine_slot(joint);
    if(slot>=SPINE_TIP)return;
    float x=F(matrix,48),y=F(matrix,52),z=F(matrix,56);
    float dx=x-end[0],dz=z-end[2];
    if(!(dx*dx+dz*dz<16000000.f&&absolute(y-end[1])<3000.f))return;
    /* Keep the center on the joint. A spine plate, arm or lifted wing
       must not drag the line sideways to the highest collision sphere. */
    float offset=end[1]-y;
    if(offset<0)offset=0;
    if(offset>.5f*radius)offset=.5f*radius;
    float top=y+offset+radius;
    unsigned bit=1u<<slot;
    if(!(spine.mask&bit)||top>spine.pin[slot].y)
        spine.pin[slot]=(struct SpinePin){x,top,z,radius};
    spine.mask|=bit;
    if(slot>spine.high)spine.high=slot;
}
static void spine_capsule(Word row,Word a,Word b,const float *p,const float *q,float r){
    unsigned j=H(row,0),k=H(row,4);
    spine_joint(j,a,p,r);
    if(!k)return;
    float end[]={p[0]+q[0],p[1]+q[1],p[2]+q[2]};
    if(k==2){spine_joint(H(row,2),b,end,r);return;}
    unsigned n=spine_slot(j);
    if(n<SPINE_TAIL||n>=SPINE_TIP||n<spine.tip)return;
    if(n==spine.tip&&r<=spine.pin[SPINE_TIP].r)return;
    spine.tip=n;
    spine.pin[SPINE_TIP]=(struct SpinePin){end[0],end[1]+r,end[2],r};
}
static struct SpinePin *spine_at(unsigned index){return spine.pin+spine.order[index];}
static float spine_span(unsigned index){
    struct SpinePin *p=spine_at(index),*q=spine_at(index+1);
    return wire_length(q->x-p->x,q->y-p->y,q->z-p->z);
}
static bool spine_fit(Word a){
    unsigned core=1u|(1u<<10)|(7u<<SPINE_TAIL);
    if((spine.mask&core)!=core||!(spine.mask&0x3fe))return false;
    for(unsigned k=SPINE_TAIL;k<=spine.high;k++)if(!(spine.mask&(1u<<k)))return false;
    spine.count=0;
    for(unsigned k=0;k<SPINE_TIP;k++)if(spine.mask&(1u<<k))spine.order[spine.count++]=k;
    if(spine.tip==spine.high){
        spine.order[spine.count]=SPINE_TIP;
        if(spine_span(spine.count-1)>65.f*ride.scale)spine.count++;
    }
    float best=1.e9f,at=0,total=0;
    for(unsigned i=0;i+1<spine.count;i++){
        struct SpinePin *p=spine_at(i),*q=spine_at(i+1);
        float x=q->x-p->x,z=q->z-p->z,span=spine_span(i);
        if(!(span>=0&&span<750.f*ride.scale))return false;
        float dx=spine.hitx-p->x,dz=spine.hitz-p->z;
        float length2=x*x+z*z;
        float t=length2>1.f?(x*dx+z*dz)/length2:0.f;
        t=t<0?0:t>1?1:t;
        dx-=x*t;dz-=z*t;
        float dy=p->y+(q->y-p->y)*t-F(a,0x44)-102.f;
        float dist=dx*dx+dz*dz+.1f*dy*dy;
        if(dist<best){
            best=dist;spine.segment=i;spine.fraction=t;
            at=total+span*t;
        }
        total+=span;
    }
    if(!(total>350.f*ride.scale&&total<5000.f*ride.scale&&best<1.e9f))return false;
    if(at<.29f*total)ride.sign=-1;
    else if(at>.71f*total)ride.sign=1;
    ride.along=0;ride.limit=ride.sign<0?total-at:at;
    spine.layout=spine.mask;
    TRACE("[db] spine pins=%u first=%u at=%d total=%d dir=%d",spine.count,spine.segment,(int)at,(int)total,ride.sign);
    return true;
}
/* Keep a fraction of a specific bone pair. During a turn, re-evaluate
   both ends instead of projecting the hunter to a new nearest segment. */
static bool spine_sample(float *point){
    if(spine.layout!=spine.mask||(spine.order[spine.count-1]==SPINE_TIP&&spine.tip!=spine.high))return false;
    struct SpinePin *p=spine_at(spine.segment),*q=spine_at(spine.segment+1);
    float t=spine.fraction;
    float x=q->x-p->x,z=q->z-p->z;
    if(!(spine_span(spine.segment)<850.f*ride.scale))return false;
    point[0]=p->x+x*t;point[1]=p->y+(q->y-p->y)*t;point[2]=p->z+z*t;
    if(x*x+z*z>1.f)spine.yaw=wire_aim_heading(-ride.sign*x,-ride.sign*z,spine.yaw);
    return true;
}
static bool spine_end(void){
    return ride.sign<0?(spine.segment+2==spine.count&&spine.fraction>=1.f):
        (!spine.segment&&spine.fraction<=0.f);
}
static void spine_advance(float step){
    while(step>0&&!spine_end()){
        float span=spine_span(spine.segment);
        float left=(ride.sign<0?1.f-spine.fraction:spine.fraction)*span;
        if(left>step){
            spine.fraction-=ride.sign*step/span;
            ride.along+=step;
            return;
        }
        step-=left;ride.along+=left;
        spine.fraction=ride.sign<0?1.f:0.f;
        if(spine_end())return;
        spine.segment=ride.sign<0?spine.segment+1:spine.segment-1;
        spine.fraction=ride.sign<0?0.f:1.f;
        TRACE("[db] spine next=%u along=%d age=%u",spine.segment,(int)ride.along,(unsigned)ride.age);
    }
}
