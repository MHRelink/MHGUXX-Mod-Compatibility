// GU uses 65536 units per turn. Stay freestanding on the 35b4798 WASM ABI.
// Reduce atan to |t| <= tan(pi/8) before summing the alternating series.
static U bearing(float y,float x){
    double a=__builtin_fabsf(y),b=__builtin_fabsf(x);
    if(!(a+b>0&&a+b<1.e15))return 0;
    bool steep=a>b;
    double t=steep?b/a:a/b,turn=0;
    if(t>.414213562373095){t=(t-1)/(t+1);turn=8192;}
    double t2=t*t,sum=1./19;
    for(int i=17;i>0;i-=2)sum=1./i-t2*sum;
    turn+=t*sum*10430.378350470453;
    if(steep)turn=16384-turn;
    if(x<0)turn=32768-turn;
    return (uint16_t)(int)(y<0?-turn:turn);
}
static float degrees(U a){return (uint16_t)a*(360.f/65536.f);}
static Vec rotation(U pitch,U yaw,U roll){return (Vec){degrees(pitch),degrees(yaw),degrees(roll)};}
static Vec transformed(const Bone *m,Vec v){
    return add(m->p,add(mul(m->x,v.x),add(mul(m->y,v.y),mul(m->z,v.z))));
}
static void circle(float a,float b,float *s,float *c){
    float n=__builtin_sqrtf(a*a+b*b);
    *s=n?a/n:0;*c=n?b/n:1;
}
static Vec joint_angles(const Bone *m,bool inverted){
    Vec x=unit(m->x),y=unit(m->y),z=unit(m->z);
    if(inverted){
        // FZ mode 2 negates the sampled basis, extracts local XYZ, then
        // reconstructs the rotation. GU expects Ry * Rx * Rz below.
        float sy=x.z<-1?-1:x.z>1?1:x.z,cy=__builtin_sqrtf(1-sy*sy);
        float sx,cx,sz,cz;
        if(cy>0.00000011921f){
            circle(-y.z,-z.z,&sx,&cx);circle(-x.y,-x.x,&sz,&cz);
        }else{
            sx=0;cx=-1;circle(-sy*y.x,-y.y,&sz,&cz);
        }
        x=(Vec){cy*cz,cy*sz,-sy};
        y=(Vec){sx*sy*cz-cx*sz,sx*sy*sz+cx*cz,sx*cy};
        z=(Vec){cx*sy*cz+sx*sz,cx*sy*sz-sx*cz,cx*cy};
    }
    float h=__builtin_sqrtf(z.x*z.x+z.z*z.z);
    bool normal=h>0.00000011921f;
    return rotation(bearing(-z.y,h),normal?bearing(z.x,z.z):bearing(-x.z,x.x),normal?bearing(x.y,y.y):0);
}
