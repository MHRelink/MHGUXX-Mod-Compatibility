/* A spin attaches on a real aerial Demon Flurry hit. Sample the upper
 * envelope of the live monster's spheres and capsules along its axis.
 * Order the samples in monster coordinates so they survive a turn. */
enum { RIDE_VOLUMES=96 };
/* Sunbreak ArialSpinData uses seconds, a 0.23 s entry and a 12 m/s
 * endpoint chord. GU uses 100 units per metre and 60 Hz motion frames. */
#define RIDE_ENTRY (.23f*60.f)
#define RIDE_SPEED (12.f*100.f/60.f)
struct Volume {float z,x,y,r;};
static struct {
    Word enemy,header,launch_target;
    int sign;
    float along,limit,age,scale,level,lateral,behind,speed,deadline;
    unsigned rows,picks,cycles;
    bool pending,terminal,launch_wait;
    struct Volume points[RIDE_VOLUMES*3];
} ride;
static float absolute(float x){return x<0?-x:x;}
#include "spine.inc"
static void leave_ride(void){
    ride.enemy=ride.launch_target=0;ride.pending=ride.launch_wait=false;ride.picks=ride.cycles=0;
    spine.live=false;
}
/* On a glancing launch the GU body is often several widths off the
   subsequent hit line. Nudge a queued A toward the body we actually hit.
   Release control on any steering input or if the target pulls away. */
static void approach_back(Word a,float dt){
    if(!ride.launch_target)return;
    if(!air.live||(node!=4270&&node!=4171)||blocked()||H(a,0x1410)>=50||
            !live_enemy(a,ride.launch_target)){
        ride.launch_target=0;return;
    }
    if(node==4270&&(!queue.g||queue.id!=4171))return;
    float dx=F(ride.launch_target,0x40)-F(a,0x40),dz=F(ride.launch_target,0x48)-F(a,0x48);
    float fx=hm_hud_sine(H(a,0xfec)),fz=hm_hud_sine(H(a,0xfec)+16384);
    float forward=fx*dx+fz*dz,lateral=fz*dx-fx*dz;
    if(!(forward> -135.f&&forward<880.f&&absolute(lateral)<465.f)){
        ride.launch_target=0;return;
    }
    float side=lateral*.038f;
    if(side>5.5f)side=5.5f;
    if(side< -5.5f)side=-5.5f;
    float advance=forward>150.f?2.2f+(forward-150.f)*.009f:forward>40.f?.6f+(forward-40.f)*.0145f:.6f;
    if(advance>4.8f)advance=4.8f;
    float amt=dt*.24f;
    if(amt>1.f)amt=1.f;
    F(a,0x1010)+=(advance*fx+side*fz-F(a,0x1010))*amt;
    F(a,0x1018)+=(advance*fz-side*fx-F(a,0x1018))*amt;
}
static bool take_volume(Word row,float front,float right,Word target){
    unsigned kind=H(row,4);
    if(kind>2||H(row,0)>=255||!(F(row,0x10)>2&&F(row,0x10)<900))return false;
    Word a=pin_joint_matrix(target,H(row,0));
    Word b=kind==2&&H(row,2)<255?pin_joint_matrix(target,H(row,2)):a;
    if(!a||!b)return false;
    float start[3],end[3],v=0;
    for(unsigned k=0;k<3;k++){
        start[k]=F(row,0x14+4*k);end[k]=F(row,0x20+4*k);
        v+=F(a,4*k)*F(a,4*k);
    }
    float radius=F(row,0x10)*pin_length(v);
    if(!(radius>5&&radius<1800))return false;
    float p[3],q[3];
    for(unsigned k=0;k<3;k++){
        p[k]=pin_transform(a,start,k);
        q[k]=kind?pin_transform(b,end,k)-p[k]:0;
    }
    if(!ride.age||spine.live)spine_capsule(row,a,b,p,q,radius);
    for(unsigned n=0;n<(kind?3:1);n++){
        float x=p[0]+n*.5f*q[0]-F(target,0x40);
        float z=p[2]+n*.5f*q[2]-F(target,0x48);
        float y=p[1]+n*.5f*q[1];
        float along=(x*front+z*right)*ride.sign,cross=x*right-z*front;
        if(!(absolute(y-F(target,0x44))<4000&&absolute(along)<8000&&absolute(cross)<4000))continue;
        if(absolute(cross)>1.8f*radius+100.f*ride.scale)continue;
        if(ride.picks<ARRAY_SIZE(ride.points))ride.points[ride.picks++]=(struct Volume){along,cross,y,radius};
    }
    return true;
}
static bool scan_back(Word a,float *sample,bool initial){
    Word target=ride.enemy;
    if(!live_enemy(a,target)||!ride.header||!ride.rows||ride.rows>RIDE_VOLUMES)return false;
    uint16_t yaw=H(target,0xfec);
    float fx=hm_hud_sine(yaw),fz=hm_hud_sine(yaw+16384);
    ride.picks=0;
    spine.mask=spine.high=spine.tip=0;
    for(unsigned i=0;i<ride.rows;i++)take_volume(ride.header+16+44*i,fx,fz,target);
    if(initial)spine.live=spine_fit(a);
    if(spine.live){
        if(!spine_sample(sample))return false;
        ride.level=sample[1];
        return true;
    }
    if(ride.picks<3)return false;
    float start=10000.f,last=-10000.f;
    for(unsigned i=0;i<ride.picks;i++){
        const struct Volume *v=ride.points+i;
        if(v->z<start)start=v->z;
        if(v->z>last)last=v->z;
    }
    if(!(last-start>140.f))return false;
    if(initial){
        /* A hit near the outer end should take the longer way over its
           spine. An outward velocity here would immediately leave it. */
        if(last-ride.along<.29f*(last-start)){
            ride.sign=-ride.sign;
            ride.along=-ride.along;
            float z=start;start=-last;last=-z;
            for(unsigned i=0;i<ride.picks;i++)ride.points[i].z=-ride.points[i].z;
        }
        if(ride.along<start)ride.along=start;
        if(ride.along>last-100.f)ride.along=last-100.f;
        ride.limit=last;
    }else ride.limit+=.25f*(last-ride.limit);
    float top=-100000.f,edge=0,cross=0;
    for(unsigned i=0;i<ride.picks;i++){
        const struct Volume *v=ride.points+i;
        float d=absolute(v->z-ride.along);
        float y=v->y+pin_length(d<v->r?v->r*v->r-d*d:0.f);
        if(d>v->r+140.f*ride.scale)continue;
        float rank=y-.65f*absolute(v->x)-(d>v->r?1.7f*(d-v->r):0.f);
        if(rank<=top)continue;
        top=rank;edge=y;cross=v->x;
    }
    if(top==-100000.f)return false;
    float over=ride.along*ride.sign;
    if(initial){ride.level=edge;ride.lateral=cross;}
    else{
        float dy=edge-ride.level,dx=cross-ride.lateral,dt=delta(a);
        ride.level+=dy>22.f*dt?22.f*dt:dy< -14.f*dt?-14.f*dt:dy;
        ride.lateral+=dx>11.f*dt?11.f*dt:dx< -11.f*dt?-11.f*dt:dx;
    }
    sample[0]=F(target,0x40)+fx*over+fz*ride.lateral;
    sample[1]=ride.level;
    sample[2]=F(target,0x48)+fz*over-fx*ride.lateral;
    return true;
}
static void time_ride(const float *start){
    float distance=ride.limit-ride.along;
    float chord=distance;
    if(spine.live){
        const struct SpinePin *last=spine_at(ride.sign<0?spine.count-1:0);
        chord=wire_length(last->x-start[0],last->y-start[1],last->z-start[2]);
    }
    /* Keep the source duration on a regular curve. If the tail folds
       back on the head, bound arc speed instead of cutting across it. */
    float duration=(chord>distance*.70f?chord:distance*.70f)/RIDE_SPEED;
    ride.speed=distance/duration;
    ride.deadline=RIDE_ENTRY+2.f*duration+30.f;
    ride.terminal=false;
    TRACE("[db] route distance=%d chord=%d speed100=%u travel100=%u guard=%u",
        (int)distance,(int)chord,(unsigned)(ride.speed*100),(unsigned)(duration*100),(unsigned)ride.deadline);
}
static void ride_contact(Word a,Word enemy,Word work){
    if(node==4269&&!ride.launch_target&&live_enemy(a,enemy))ride.launch_target=enemy;
    if(ride.enemy||!air.live||(node!=4168&&node!=4170)||!live_enemy(a,enemy))return;
    Word shape=U(work,0xac),h=0;
    if(shape<0x200000||shape>0xff000000||(shape&3))return;
    /* BDD v20110219 is a 16-byte header followed by 44-byte records.
       Only step back by complete records from the resolved hit. */
    for(unsigned i=0;i<RIDE_VOLUMES;i++){
        Word probe=shape-16-44*i;
        if(U(probe,0)==0x444442&&U(probe,4)==0x20110219&&U(probe,8)>i&&U(probe,8)<=RIDE_VOLUMES){
            h=probe;break;
        }
    }
    if(!h)return;
    ride.rows=U(h,8);ride.header=h;
    ride.enemy=enemy;ride.scale=1.f;
    Word matrix=pin_joint_matrix(enemy,H(shape,0));
    if(matrix){
        float x=F(matrix,0),y=F(matrix,4),z=F(matrix,8);
        float k=pin_length(x*x+y*y+z*z);
        if(k>.25f&&k<5.f)ride.scale=k;
    }
    uint16_t yaw=H(enemy,0xfec);
    float dot=hm_hud_sine(H(a,0xfec)-yaw+16384);
    float along=(F(work,0x20)-F(enemy,0x40))*hm_hud_sine(yaw)+(F(work,0x28)-F(enemy,0x48))*hm_hud_sine(yaw+16384);
    ride.sign=absolute(dot)>.28f?(dot>=0?1:-1):(along>0?-1:1);
    ride.along=along*ride.sign;
    ride.age=ride.behind=0;ride.cycles=0;
    spine.hitx=F(work,0x20);spine.hitz=F(work,0x28);
    spine.yaw=H(a,0xfec);
    float pos[3];
    TRACE("[db] touch n=%u row=%u root=%d,%d,%d yaw=%u actor=%d,%d,%d hit=%d,%d,%d",node,
         (shape-h-16)/44,(int)F(enemy,0x40),(int)F(enemy,0x44),(int)F(enemy,0x48),yaw,
         (int)F(a,0x40),(int)F(a,0x44),(int)F(a,0x48),(int)F(work,0x20),(int)F(work,0x24),(int)F(work,0x28));
    /* A real second hit is still required. Allow a taller step only
       when we found a connected neck/body/tail and are close in XZ. */
    bool found=scan_back(a,pos,true);
    float dx=found?pos[0]-F(a,0x40):0,dz=found?pos[2]-F(a,0x48):0;
    float height=found?pos[1]-F(a,0x44):0;
    float reach=spine.live?555.f:500.f;
    if(!found||height>(spine.live?440.f*ride.scale+65.f:320.f)||
        (height>320.f&&wire_length(dx,0,dz)>340.f*ride.scale)||
        wire_length(dx,height-102.f,dz)>reach*ride.scale){
        TRACE("[db] back reject y=%d level=%d points=%u",(int)F(a,0x44),(int)ride.level,ride.picks);
        leave_ride();return;
    }
    time_ride(pos);
    ride.pending=true;
    TRACE("[db] back start target=%x rows=%u points=%u sign=%d from=%d to=%d y=%d",enemy,ride.rows,ride.picks,
        ride.sign,(int)ride.along,(int)ride.limit,(int)pos[1]);
}
static bool ride_step(Word a,float f,float dt){
    if(node!=4269)approach_back(a,dt);
    if(ride.pending){
        ride.pending=false;
        play(a,4317,0,8);
        impulse(a,H(a,0xfec),0,0,0);
        return true;
    }
    if(node==4313&&f>=20.f&&air.used==0.f){
        /* On GU's shorter monsters the original downward impulse left
           only 1-4 updates in the air. Keep the F20 exit and a readable
           falling interval for a directed follow-up. */
        impulse(a,H(a,0xfec),-12,17,-1);return false;
    }
    if(node!=4316&&node!=4317)return false;
    float pos[3];ride.age+=dt;
    bool keep=ride.age<ride.deadline&&scan_back(a,pos,false);
    bool tail=spine.live&&spine.order[spine.segment]>=SPINE_TAIL;
    float lag=0;
    if(keep){
        uint16_t yaw=H(ride.enemy,0xfec)+(ride.sign<0?32768:0);
        steer(a,spine.live?spine.yaw:yaw,turn_step(.20f,dt));
        if(pos[1]<F(a,0x10f0)+145.f)pos[1]=F(a,0x10f0)+145.f;
        if(!B(a,0x2505)&&air.live){
            B(a,0x2505)=2;B(a,0x2ed3)=1;
        }
        lag=wire_length(pos[0]-F(a,0x40),pos[1]-102.f-F(a,0x44),pos[2]-F(a,0x48));
        if(node==4316&&lag>200.f*ride.scale)ride.behind+=dt;
        else ride.behind=0;
        float cap=(tail?52.f:42.f)*ride.scale;
        float ticks=RIDE_ENTRY-ride.age+dt;
        if(ticks<dt)ticks=dt;
        if(ticks>1.f&&lag<cap*ticks)cap=lag/ticks;
        keep=ride.behind<12.f&&follow_point(a,pos,-102.f,(spine.live?585.f:520.f)*ride.scale,cap);
        if(((unsigned)ride.age%10)==1)
            TRACE("[db] back pos age=%u target=%d,%d,%d actor=%d,%d,%d left=%d",(unsigned)ride.age,
               (int)pos[0],(int)pos[1],(int)pos[2],(int)F(a,0x40),(int)F(a,0x44),(int)F(a,0x48),(int)(ride.limit-ride.along));
    }
    /* Finish is a parent-state condition. It can also fire during
       MOT 199. Let the last movement reach the tip before releasing. */
    bool end=keep&&(spine.live?spine_end():ride.along>=ride.limit);
    if(!keep||(end&&ride.terminal&&lag<70.f*ride.scale)){
        TRACE("[db] back exit locked=%u loops=%u ticks=%u z=%d segment=%u lag=%d end=%u guard=%u",keep,ride.cycles,(unsigned)ride.age,
            (int)ride.along,spine.live?spine.segment:0,(int)lag,end,ride.age>=ride.deadline);
        leave_ride();play(a,4313,0,4);impulse(a,H(a,0xfec),3,8,0);
        return true;
    }
    ride.terminal=end;
    if(!end&&ride.age>RIDE_ENTRY&&lag<200.f*ride.scale){
        float elapsed=ride.age-RIDE_ENTRY;
        float step=(elapsed<dt?elapsed:dt)*ride.speed;
        if(lag>115.f*ride.scale)step*=.5f;
        if(spine.live)spine_advance(step);
        else ride.along=step<ride.limit-ride.along?ride.along+step:ride.limit;
    }
    if(f>=length[clip]-1){
        ride.cycles++;
        TRACE("[db] back loop=%u along=%d xyz=%d,%d,%d",ride.cycles,(int)ride.along,(int)pos[0],(int)pos[1],(int)pos[2]);
        /* At 30 FPS MOT 200 advances four samples at once. Carry the
           overshoot into the next 18-sample turn, alternating five and
           four updates instead of stretching every turn to five. */
        float carry=node==4316?f-length[clip]:0.f;
        transition(a,4316,carry>0.f&&carry<4.f?carry:0.f,4,false);
    }
    return true;
}
