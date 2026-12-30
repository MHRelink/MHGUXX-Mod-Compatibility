/* Positions are in the GU world. Joints 1..3 form the cord, 4..16
 * and 17..29 the unequal, independently weighted strands of charm081. */
typedef struct {V now,old;} Particle;
static Particle nodes[30];
static float phase,step=1,flow=1,glow=1;
static float fine[15][3];
static u32 last_type=15;
static const float sockets[15][3]={
    {0,0,-46}, {0,0,-9}, {0,0,-23}, {0,0,25}, {0,-7,20},
    {0,0,0}, {0,-15,-36}, {0,6,14}, {0,-4,48}, {0,0,-35},
    {-7,-7,-31}, {0,0,-14}, {0,0,20}, {0,0,-64}, {0,0,-64}
};
static float clamp(float t,float a,float b){return t<a?a:t>b?b:t;}
static float wave(float cycles){
    float x=cycles-(int)cycles;
    if(x<-.5f)x+=1;
    if(x>.5f)x-=1;
    float y=8*x*(1-2*__builtin_fabsf(x));
    return y*(.775f+.225f*__builtin_fabsf(y));
}
static V sub(V a,V b){return vec(a.x-b.x,a.y-b.y,a.z-b.z);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){
    return vec(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);
}
static V unit(V v,V alt){
    float d=dot(v,v);
    if(!(d>.000001f&&d<1.0e12f))return alt;
    return mul(v,1.f/__builtin_sqrtf(d));
}
static V mix(V a,V b,float t){return add(a,mul(sub(b,a),t));}
static bool inside(V v,float d){return dot(v,v)<d*d;}
static bool finite_point(V v){return inside(v,1000000);}
static int parent(int i){return i==17?3:i-1;}
static float segment(int i){
    if(i==1)return 2.5f;
    if(i==2)return 15;
    if(i==3)return 14.169f;
    return i<18?27:23;
}
static V socket(Matrix *hand,u32 w,u8 *resource){
    float z=sockets[w][2],min=F(resource,200),max=F(resource,216);
    if(min<0&&min>-500&&max>0&&max<500)z=clamp(z,min*.90f,max*.95f);
    return at(hand,sockets[w][0]+fine[w][0],sockets[w][1]+fine[w][1],z+fine[w][2]);
}
/* The reference's crystal floats at the guard. A standing hunter has a
 * loose, buoyant curl. While travelling the two streams follow the path,
 * one above and one below it. Preserve the wake for a moment after turns. */
static V last_feet, air;
static float stride,tension;
static float ease(float x){
    x=clamp(x,0,1);
    return x*x*(3-2*x);
}
/* Both strands leave one bead. Use one wind direction there and rotate
 * the two initial tangents apart. Transfer to separate gusts towards the
 * tips. The opening is in the hunter's frame, independent of the camera. */
static V steer(V side,V back,float t,int branch){
    float sign=branch==1?1.f:-1.f;
    V trail=unit(air,back);
    if(!branch){
        float drift=wave(phase*.37f-.06f),rise=wave(phase*.64f-.08f);
        V lift=add(mul(back,.64f),add(mul(side,.47f+.26f*flow*drift),vec(0,.38f+.22f*flow*rise,0)));
        return unit(mix(lift,trail,stride*.9f),back);
    }
    float independent=ease((t-.016f)/.38f);
    /* Both tails ride the same wake after the opening. When the hunter
     * slows, reduce the separating force before the curl has time to settle. */
    float outer=ease((t-.17f)/.33f);
    float together=outer*(.73f-.50f*tension);
    float split=sign*independent*(1-.83f*together);
    float rise=wave(phase*.64f-1.25f*t+.10f*split);
    float drift=wave(phase*.37f-.76f*t+.10f*split);
    float flutter=wave(phase*(branch==1?.97f:1.08f)-(1.88f+sign*.12f)*t+.18f*sign);
    float common=wave(phase*1.02f-1.91f*t);
    flutter+=.66f*together*(common-flutter);
    float swell=wave(phase*.77f-.97f*t+.04f*sign*independent);
    float arc=.85f*t+.14f*split*t*t+.108f*flow*wave(phase*.31f-.8f*t+.094f*split);
    float spread=.79f+.065f*split+.31f*flow*drift;
    float up=.095f+(.39f+.21f*flow)*wave(arc+.135f)+.395f*flow*rise;
    /* Let the shorter strand arc past the bead after braking before it
     * curls back. A slightly broader idle arc keeps the middle from folding
     * over its own root in the recovery. */
    float lift=.215f+.145f*(1-ease((t-.33f)/.35f));
    V idle=add(mul(side,spread+.94f*wave(arc+.27f)),vec(0,up+lift*split-.085f*sign*together,0));
    idle=add(idle,mul(back,.37f+.59f*wave(arc+.05f)+.38f*flow*flutter*independent));
    V run=add(trail,add(mul(side,.15f*split+.36f*flow*drift),
                    vec(0,split*(.105f+.55f*t*t)-.16f*sign*together+flow*(.30f*rise+.14f*swell+(.29f+.31f*t)*flutter*independent),0)));
    V path=unit(mix(unit(idle,back),unit(run,back),stride),back);
    if(independent>=1)return path;
    float tilt=flow*(.41f*wave(phase*.29f-.72f*t)+.15f*wave(phase*.56f-.94f*t));
    tilt=tilt*(.68f+.32f*stride)-.21f*(1-stride);
    V pole=add(vec(0,1,0),add(mul(side,tilt),mul(back,-.20f*(1-stride))));
    /* At steep angles, let the spread collapse continuously instead of
     * flipping the normal as the path crosses the pole. */
    V radial=sub(pole,mul(path,dot(pole,path)));
    radial=mul(radial,1.f/__builtin_sqrtf(dot(radial,radial)+.065f));
    float opening=.337f+.079f*stride+.257f*tension+
        flow*(.084f*wave(phase*.47f-.73f*t)+.046f*wave(phase*.82f-.98f*t));
    return unit(add(path,mul(radial,sign*(1-independent)*opening)),path);
}
static float stretch(int i){return i>=4?1.31f:i<3?.78f:1.f;}
static void reset_node(int i,V p){nodes[i].now=nodes[i].old=p;}
/* Integrate the drag of each link relative to its moving parent. A correction
 * to a distance constraint must not become the next link's free velocity. */
static V limited(V v,float radius){
    float d=dot(v,v);
    return d>radius*radius?mul(v,radius/__builtin_sqrtf(d)):v;
}
/* Start to turn before touching the floor. A sudden flip of the vertical
 * component is visible on the longer links at high size settings. Ease
 * towards the tangent and keep the actual segment length unchanged. */
static V above_floor(V dir,V incoming,V back,float height,float len){
    float limit=(7.f-height)/len;
    if(limit<0)limit*=.68f;
    const float edge=.24f;
    if(dir.y>=limit+edge)return dir;
    float a=clamp(.5f+.5f*(limit-dir.y)/edge,0,1);
    float y=clamp(dir.y+a*(limit-dir.y+edge*(1-a)),-1,1);
    V flat=vec(dir.x,0,dir.z);
    V along=unit(vec(incoming.x,0,incoming.z),back);
    if(inside(flat,.10f))flat=add(flat,mul(along,.10f-__builtin_sqrtf(dot(flat,flat))));
    float horizontal=1.f-y*y;
    float radius=horizontal>0?__builtin_sqrtf(horizontal):0;
    return add(mul(unit(flat,along),radius),vec(0,y,0));
}
static V slope[30],wind[30];
static void simulate(V anchor,V feet,V side,V back,bool fresh,float dt){
    nodes[0].old=nodes[0].now;
    nodes[0].now=anchor;
    for(int i=1;i<30;i++){
        int branch=i<4?0:i<17?1:2;
        float t=branch==0?0:(i-(branch==1?4:17))/12.f;
        int j=parent(i);
        V pivot=nodes[j].now;
        V target=steer(side,back,t,branch);
        /* Let curvature travel down each strand. Keep the mean force
         * unnormalised so opposing gusts die down before reversing. */
        if(branch&&!fresh){
            float follow=.30f-.15f*t+.19f*stride;
            target=mix(wind[i],target,follow*dt);
        }
        wind[i]=target;
        float len=segment(i)*size*stretch(i);
        V incoming=i==1?target:unit(sub(pivot,nodes[parent(j)].now),target);
        V p=nodes[i].now,axis=target,dir=target;
        if(!fresh){
            axis=unit(sub(p,nodes[j].old),incoming);
            V shift=sub(pivot,nodes[j].old);
            float root=branch?1-ease(t/.34f):0;
            /* The longer strand keeps more of the preceding bend. The
             * shorter one catches the new direction sooner. */
            float loose=branch?(1-root)*(branch==1?1.f:-1.f):0;
            float response=branch?.49f-.08f*root+.024f*loose:.23f;
            V lag=limited(mul(shift,-response/(len+(!branch?5:0))),.29f*dt);
            /* Only the transverse component rotates a link. */
            lag=sub(lag,mul(axis,dot(lag,axis)));
            dir=add(axis,add(lag,mul(slope[i],branch?.27f+.045f*loose:.51f)));
            dir=mix(dir,target,(branch?.147f+.054f*root-.012f*loose:.21f)*dt);
            dir=unit(mix(dir,incoming,(branch?.14f:.30f)*dt),incoming);
        }
        /* Apply the same constraints on first appearance and after a
         * teleport, so the following frame cannot snap an unconstrained tip. */
        if(i>=3){
            V q=add(pivot,mul(dir,len));
            V body=sub(q,feet);
            V horizontal=vec(body.x,0,body.z);
            if(body.y>16&&body.y<155&&inside(horizontal,26)){
                V away=unit(horizontal,back);
                q=add(q,mul(away,(26-dot(horizontal,away))*.65f));
            }
            if(!branch&&body.y<7)q.y+=7-body.y;
            dir=unit(sub(q,pivot),target);
        }
        if(branch){
            float projection=dot(dir,incoming);
            if(projection<.80f){
                V normal=unit(sub(dir,mul(incoming,projection)),side);
                dir=unit(add(mul(incoming,.80f),mul(normal,.60f)),incoming);
            }
            dir=above_floor(dir,incoming,back,pivot.y-feet.y,len);
        }
        V next=add(pivot,mul(dir,len));
        if(fresh){
            reset_node(i,next);
            slope[i]=vec(0,0,0);
        }else{
            slope[i]=limited(sub(dir,axis),.15f*dt);
            nodes[i].old=p;
            nodes[i].now=next;
        }
    }
}
static void skin(V side,V back,Joint *joint){
    V across[30];
    for(int i=0;i<30;i++){
        int j=i?parent(i):0;
        V p=nodes[i].now;
        V incoming=i?sub(p,nodes[j].now):sub(nodes[1].now,p);
        V out=(i==3||i==16||i==29)?incoming:sub(nodes[i+1].now,p);
        V z=unit(mul(add(incoming,out),-1),vec(0,1,0));
        V seed=i?across[j]:side;
        V y=unit(cross(z,seed),unit(cross(z,back),side));
        V x=cross(y,z);
        across[i]=x;
        float width=size*(i>=3?1.12f:1.f);
        p.w=1;
        /* The eyelet is modelled along -Y. The cord and ribbons extend down
         * -Z. Keep an untwisted basis for transport along the spine. */
        if(i==0){joint[i].pose=(Matrix){mul(x,width),mul(z,width),mul(y,-width),p};continue;}
        if(i>=4){
            float s=(i-(i<17?3:16))*(1.f/13);
            float roll=s*flow*.077f*wave(phase*.76f-1.11f*s+(i<17?.11f:.58f));
            V a=add(mul(x,wave(roll+.25f)),mul(y,wave(roll)));
            y=cross(z,a);x=a;
        }
        joint[i].pose=(Matrix){mul(x,width),mul(y,width),mul(z,size*stretch(i)),p};
    }
}
/* Measured envelope midpoints of the World meshes relative to their bind
 * axes in tenths of a model unit. The narrow core thus stays on the silk. */
static const signed char centerline[28][2]={
    {0,0},{6,1},{1,-4},{-11,-15},{-10,-10},{-6,-7},{2,-2},{16,-5},
    {20,-9},{5,-10},{-8,-24},{-4,5},{-1,-26},{-1,-26},
    {0,0},{6,7},{1,14},{-11,27},{-10,21},{-8,19},{4,3},{3,13},
    {21,12},{19,20},{-3,25},{-8,34},{-4,5},{-1,36}
};
static void light_pose(V side,V back,Joint *joint){
    /* GU 1.4.0 active camera, same fields as camera_center_ray. Never
     * rotate the physical crystal or the original strands towards the eye. */
    u8 *system=PTR(base,0x2126504);
    u8 *cam=system?PTR(system,84):NULL;
    V eye=cam?VAL(V,cam,64):vec(0,0,0);
    bool found=cam&&finite_point(eye)&&inside(sub(eye,nodes[0].now),5000);
    V sight=found?unit(sub(VAL(V,cam,96),eye),back):back;
    V right=unit(cross(sight,vec(0,1,0)),side);
    for(int branch=0;branch<2;branch++){
        for(int k=0;k<14;k++){
            int n=14*branch+k;
            int i=k?(branch?16:3)+k:3;
            Matrix m=joint[i].pose;
            V z=unit(m.z,back);
            V pos=at(&m,.1f*centerline[n][0],.1f*centerline[n][1],0);
            V view=found?unit(sub(pos,eye),sight):sight;
            V y=unit(cross(view,right),vec(0,1,0));
            V x=cross(y,view);
            /* Foreshorten only the component along the projected tangent.
             * At end-on angles the samples otherwise pile up in a white
             * point. No shared strip edge can fold over a neighboring one. */
            V projected=sub(z,mul(view,dot(z,view)));
            float s=__builtin_sqrtf(dot(projected,projected));
            V near=unit(projected,y);
            float angle=clamp((s-.07f)/.72f,0,1);
            float gain=.29f+.71f*angle*angle*(3-2*angle);
            /* Compress the length of the kernels (hence the integrated
             * brightness) when looking nearly along the two streams. */
            float shrink=1-clamp(s*glow*gain,.045f,1.30f);
            x=sub(x,mul(near,shrink*dot(near,x)));
            y=sub(y,mul(near,shrink*dot(near,y)));
            pos.w=1;
            float width=size*1.12f*(.72f+.28f*gain);
            joint[30+n].pose=(Matrix){mul(x,width),mul(y,width),mul(view,size),pos};
        }
    }
}
static bool pose(Matrix *hand){
    u32 w=current;
    if(w>=15)return false;
    V feet=VAL(V,owner,64),anchor=socket(hand,w,PTR(primary,0xf0));
    if(!finite_point(feet)||!finite_point(anchor)||!inside(sub(anchor,feet),460)||
       !(dot(hand->x,hand->x)>.0001f))return false;
    float yaw=VAL(u16,owner,4076)*(1.f/65536.f);
    V back=vec(-wave(yaw),0,-wave(yaw+.25f));
    V side=vec(-back.z,0,back.x);
    bool reset=!tick||frame-tick>6||w!=last_type||!inside(sub(anchor,nodes[0].now),155);
    last_type=w;
    float dt=step;
    V delta=mul(sub(last_feet,feet),1.f/dt);delta.y=0;
    last_feet=feet;
    air=reset?vec(0,0,0):mix(air,limited(delta,12),.14f*dt);
    float speed=__builtin_sqrtf(dot(air,air));
    /* Tension dies before the wake when braking. This stops the roots
     * flaring apart while the rest of the ribbon is still catching up. */
    tension=clamp(speed/6.4f,0,1);
    float drive=clamp((speed-.15f)/3.25f,0,1);
    stride=reset?0:clamp(stride+(drive-stride)*(drive>stride?.15f:.045f)*dt,0,1);
    int n=dt>1.35f?2:1;
    V from=nodes[0].now;
    for(int k=1;k<=n;k++){
        phase+=dt*(1.f/60)/n;
        if(phase>=100)phase-=100;
        simulate(k==n?anchor:mix(from,anchor,.5f),feet,side,back,reset,dt/n);
    }
    Joint *joint=VAL(Joint*,charm,0x494);
    skin(side,back,joint);
    light_pose(side,back,joint);
    VAL(Matrix,charm,0xb0)=joint[0].pose;
    VAL(V,charm,0x40)=joint[0].pose.p;
    VAL(V,charm,0x190)=joint[0].pose.p;
    F(charm,0x19c)=520*size;
#if TRACE
    if(!draws||draws%120==119){
        NOTE("feet %d,%d,%d root %d,%d,%d ends %d,%d,%d %d,%d,%d yaw %u dt %d",
            (int)feet.x,(int)feet.y,(int)feet.z,(int)anchor.x,(int)anchor.y,(int)anchor.z,
            (int)nodes[15].now.x,(int)nodes[15].now.y,(int)nodes[15].now.z,
            (int)nodes[29].now.x,(int)nodes[29].now.y,(int)nodes[29].now.z,
            VAL(u16,owner,4076),(int)(100*step));
    }
#endif
    return true;
}
