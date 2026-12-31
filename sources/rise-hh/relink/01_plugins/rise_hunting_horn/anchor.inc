/* Earthshaker keeps the contact in the struck joint's coordinates.
 * Do not hold the HTS/BDD pointer across ticks. A stretched capsule uses
 * the closest point along the segment and the two animated endpoints. */
struct Tether {
    Word target,status,palette,map;
    unsigned area,joint[2];
    float local[2][3],blend;
};
static struct Tether anchor;
static bool enemy_here(Word a,Word target){
    Word list=U(base,0x1851fe0);
    if(!list||!target||!a)return false;
    for(unsigned i=0;i<10;i++)if(U(list,0x1c+i*4)==target)
        return B(a,0x1054)!=0xff&&B(target,0x1054)==B(a,0x1054)&&(int32_t)U(target,0x17b0)>0;
    return false;
}
static Word enemy_joint(Word target,unsigned j){
    if(j!=255){
        unsigned count=U(target,0x490);
        Word map=U(target,0x498);
        if(j>254||!map||!U(target,0x494)||!count||count>256||B(map,j)==255||B(map,j)>=count)return 0;
    }
    Call get=(Call)(uintptr_t)U(U(target,0),j==255?0x54:0xd0);
    return get(target,j==255?~0u:j,0,0);
}
static float project(Word mat,const float *offset,unsigned i){
    float sum=F(mat,48+4*i);
    for(unsigned j=0;j<3;j++)sum+=F(mat,16*j+4*i)*offset[j];
    return sum;
}
static bool offset_local(Word mat,const float *point,float *out){
    for(unsigned j=0;j<3;j++){
        float dot=0,square=0;
        for(unsigned k=0;k<3;k++){
            float axis=F(mat,16*j+4*k);
            dot+=axis*(point[k]-F(mat,48+4*k));square+=axis*axis;
        }
        if(!(square>.00001f))return false;
        out[j]=dot/square;
    }
    return true;
}
static bool tie(Word a,Word target,Word shape,const float *p){
    if(!shape||!enemy_here(a,target)||!U(target,0x1428))return false;
    unsigned j=H(shape,0),other=H(shape,2);
    Word first=enemy_joint(target,j);
    if(!first){j=255;first=enemy_joint(target,j);}
    if(!first)return false;
    Word second=j!=255&&H(shape,4)==2?enemy_joint(target,other):0;
    float world[3],span[3],blend=0;
    for(unsigned i=0;i<3;i++)world[i]=p[i];
    if(second){
        float d=0,l=0,start[3],end[3];
        for(unsigned i=0;i<3;i++){
            start[i]=F(shape,0x14+i*4);
            end[i]=F(shape,0x20+i*4);
        }
        for(unsigned i=0;i<3;i++){
            float x=project(first,start,i);
            span[i]=project(second,end,i)-x;
            d+=span[i]*(p[i]-x);l+=span[i]*span[i];
        }
        if(l>.001f&&d>0)blend=d>=l?1.f:d/l;
        if(blend>0){
            for(unsigned i=0;i<3;i++)world[i]=p[i]+(1.f-blend)*span[i];
            if(!offset_local(second,world,anchor.local[1]))return false;
            for(unsigned i=0;i<3;i++)world[i]=p[i]-blend*span[i];
        }
    }
    if(!offset_local(first,world,anchor.local[0]))return false;
    anchor.area=B(a,0x1054);anchor.target=target;
    anchor.status=U(target,0x1428);anchor.palette=U(target,0x494);anchor.map=U(target,0x498);
    anchor.joint[0]=j;anchor.joint[1]=other;anchor.blend=blend;
    TRACE("[hh] anchor target=%x joint=%u/%u blend=%u",target,j,other,(unsigned)(blend*100));
    return true;
}
static bool tether_point(Word a,float *p){
    Word target=anchor.target;
    if(!enemy_here(a,target)||B(a,0x1054)!=anchor.area||U(target,0x1428)!=anchor.status||
       U(target,0x494)!=anchor.palette||U(target,0x498)!=anchor.map)return false;
    Word first=enemy_joint(target,anchor.joint[0]),second=0;
    if(!first)return false;
    if(anchor.blend>0){
        second=enemy_joint(target,anchor.joint[1]);
        if(!second)return false;
    }
    for(unsigned i=0;i<3;i++){
        p[i]=project(first,anchor.local[0],i);
        if(second)p[i]+=anchor.blend*(project(second,anchor.local[1],i)-p[i]);
        if(!(p[i]>-1e7f&&p[i]<1e7f))return false;
    }
    return true;
}
