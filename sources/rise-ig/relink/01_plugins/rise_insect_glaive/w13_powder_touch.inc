/* The 001 receiver is a separate sphere. GU +1706a8 stores world
   primitives in 32-byte records. Use only the range of an attack that
   is actually registered in this collision pass. */
static bool dust_primitive(Word row,const float *p){
    unsigned type=B(row,0);
    float r=F(row,4);
    if(!type||type>3||!(r>0.f&&r<10000.f))return false;
    float x=p[0]-F(row,8),y=p[1]-F(row,12),z=p[2]-F(row,16);
    if(type>1){
        float dx=F(row,20)-F(row,8),dy=F(row,24)-F(row,12),dz=F(row,28)-F(row,16);
        float len=dx*dx+dy*dy+dz*dz;
        if(!(len>=0.f&&len<1.e9f))return false;
        float t=len>0.f?(dx*x+dy*y+dz*z)/len:0.f;
        if(type==3&&(t<0.f||t>1.f)){
            /* Finite cylinder. Outside the end planes test the rim. */
            float u=t<0.f?t:t-1.f,height2=u*u*len;
            if(!(height2<=CLOUD_TOUCH*CLOUD_TOUCH))return false;
            float rx=x-dx*t,ry=y-dy*t,rz=z-dz*t;
            float radial=wire_length(rx,ry,rz);
            if(!(radial>=0.f))return false;
            float gap=radial>r?radial-r:0.f;
            return gap*gap+height2<=CLOUD_TOUCH*CLOUD_TOUCH;
        }
        t=clampf(t,0.f,1.f);
        x-=dx*t;y-=dy*t;z-=dz*t;
    }
    r+=CLOUD_TOUCH;
    return x*x+y*y+z*z<=r*r;
}
static unsigned dust_shapes(Word a,Word h,unsigned limit){
    if(!B(h,5)||!(F(h,0x5c)<=0.f)||B(h,7)!=dust.area||!U(h,12))return 0;
    Word source=U(h,12);
    if(source==a){
        unsigned ch=h==work_at(a,0)?0:h==work_at(a,1)?1:2;
        if(ch>=2||!bound(a)||!ours(a,h,contacts+ch))return 0;
    }else if(B(h,16)!=1||B(h,0x3a)==65||source==dust.kin)return 0;
    unsigned off=U(h,0x1c),idx=U(h,0x88);
    Word obj=U(h,0x84);
    if(off>=limit||!obj||(obj&3)||idx>=65536)return 0;
    Word raw=U(obj,0x64);
    unsigned size=U(obj,0x54);
    if(!raw||(raw&3)||size<24||size>0x1000000||U(raw,0)!=0x535448||
       idx>=U(raw,8)||idx>=(size-16)/8)return 0;
    unsigned n=U(raw,16+idx*8),at=U(raw,20+idx*8);
    return n&&n<=limit-off&&at<=size&&n<=(size-at)/48?n:0;
}
static void dust_touch(Word a,Word m){
    if(!dust_local(a,dust.kin)||blocked()||m!=U(base,0x1857830)||pulse_linked)return;
    unsigned pending=0,limit=U(m,0x2830);
    if(!limit||limit>64)return;
    for(unsigned i=0;i<ARRAY_SIZE(dust.cloud);i++){
        struct DustCloud *c=dust.cloud+i;
        if(c->req&&c->age>=CLOUD_DUST_WAIT)pending|=1u<<i;
    }
    if(!pending)return;
    Word h=U(m,0x2020);
    for(unsigned j=0;pending&&h&&j<512;j++,h=U(h,0x2c)){
        if((h&3)||h>=0xff000000||
           (h<0x200000&&h!=work_at(a,0)&&h!=work_at(a,1)))return;
        unsigned count=dust_shapes(a,h,limit);
        for(unsigned s=0;s<count;s++){
            Word row=m+0x2030+32*(U(h,0x1c)+s);
            for(unsigned i=0;i<ARRAY_SIZE(dust.cloud);i++)if(pending&(1u<<i)){
                struct DustCloud *c=dust.cloud+i;
                if(!dust_primitive(row,c->pos))continue;
                TRACE("[ig] dust strike req=%u source=%u id=%u type=%u shape=%u age=%u",
                      c->req,B(h,16),H(h,0x34),B(row,0),s,(unsigned)c->age);
                dust_explode(a,c);
                pending&=~(1u<<i);
            }
        }
    }
}
