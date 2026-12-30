/* Preserve the native field action for stamina, pathing, climb and item
 * requests. Rebind only an action we can identify and still own. */
static struct Gait {
    unsigned mid,cell;
    float first;
    int heading;
    bool fresh;
    unsigned goal;
    bool turning,crest;
    float trail,pivot_frame,advance_x,advance_z;
} stride;
static unsigned turn_origin;
static bool has_turn(unsigned mid){
    if(mid==2019||mid==2021)return true;
    return mid==15||mid==107||mid==196||mid==197||mid==208||mid==209||mid==307||mid==308||mid==310||
           mid==312||mid==313||mid==314;
}
static void slash_yaw(Word a,float f){
    if(!has_turn(moves[node].mid)||!(f>=0))return;
    unsigned last=length[clip]-1;
    unsigned k=f<last?(unsigned)f:last;
    const int *p=rootYaw+rootBase[clip]+k;
    float yaw=p[0];
    if(k<last)yaw+=(p[1]-p[0])*(f-k);
    face(a,turn_origin+(int)yaw);
}
static bool in_step(Word a){
    return stride.cell&&stride.cell==foot.cell&&H(a,0x2506)==2&&foot_bound(a);
}
static bool field_turn_start(unsigned mid){return mid>=2200&&mid<=2215;}
static bool field_start(unsigned mid){return mid==2005||mid==2008||mid==2023||mid==2026||field_turn_start(mid);}
static bool field_light(unsigned mid){return mid==2023||mid==2026||(mid>=2208&&mid<=2215);}
static bool field_pivot(unsigned mid){return mid==2016||mid==2041;}
static bool field_stop(unsigned mid){return mid==2014||mid==2030||mid==2031||mid==2039||mid==2040;}
static bool field_running(unsigned mid){return mid==2011||mid==2038||mid==2122||mid==2117;}
static bool field_running_swap(Word a){return in_step(a)&&field_running(stride.mid);}
static bool field_walking(unsigned mid){return mid==2029||mid==2082||mid==2083;}
static bool steady_gait(unsigned mid){
    return mid==2011||mid==2038||mid==2122||mid==2029;
}
static float gait_phase(unsigned from,unsigned to,float at){
    unsigned span=length[clip_for[from]-1]-1;
    if(!(at>=0.f&&at<span))return 0.f;
    return at*((float)(length[clip_for[to]-1]-1)/span);
}
static bool drawn_start(unsigned mid){
    return (mid>=5&&mid<=7)||mid==16||(mid>=119&&mid<=121)||mid==127||mid==303||mid==305;
}
static unsigned step_start(Word a){
    /* Movement stays camera-relative even on the alternative attack
       direction setting. Pick a pose using the same aim as steering. */
    int angle=(int16_t)(intent(a,false)-H(a,0xfec));
    int dir=angle>24576||angle< -24576?2:angle>8192?-1:angle< -8192?1:0;
    return demon(a)?(dir<0?120:dir==1?121:dir==2?127:119):(dir<0?6:dir==1?7:dir==2?16:5);
}
/* 127 starts by running out the previous stride. Join at the planted
   foot. Otherwise a neutral-to-back tap moves away from the stick. */
static float step_entry(unsigned mid){return mid==127?10.f:mid==16?16.f:4.f;}
static void steer(Word a,uint16_t target,unsigned limit){
    int d=(int16_t)(target-H(a,0xfec));
    if(d>(int)limit)d=limit;
    if(d<-(int)limit)d=-(int)limit;
    face(a,H(a,0xfec)+d);
}
/* The GU idle blend suppresses translation for the first two moving
   samples of a roll. Keep the pose blend. Only lift its root lock while
   GU samples this hunter's own dodge, as in the CB/SA movement hooks. */
static Call native_roll_root;
struct DbCursor {Word row;float frame;Word key,reserved;};
struct DbRoot {float x,y,z,w;};
typedef struct DbRoot (__attribute__((pcs("aapcs-vfp"))) *DbSample)(struct DbCursor*,float);
static DbSample db_sample;
static Word root_row(Word a){
    Word row=U(a,0x590);
    return db_sample&&row&&B(row,0)==3&&B(row,1)==4&&U(row,0xc)?row:0;
}
static struct DbRoot root_at(Word row,float f){
    struct DbCursor cursor={row,0.f,U(row,0xc),0};
    return db_sample(&cursor,f);
}
/* Local root samples are taken before GU applies terrain, stamina
   modifiers and collision. Never extrapolate a position from a wall
   slide. Only the two planar components belong to a roll. */
struct DbStep {float x,z;};
#include "db_pivots.h"
static struct DbStep pivot_point(const struct DbStep *points,float frame){
    unsigned i=(unsigned)frame;
    struct DbStep p=points[i];
    float u=frame-i;
    if(u>0.f){
        p.x+=u*(points[i+1].x-p.x);
        p.z+=u*(points[i+1].z-p.z);
    }
    return p;
}
/* The extracted planar curve is relative to the initial heading. GU
   applies the current heading during root sampling. Remove the authored
   turn once, leaving any later steering by the player in effect. */
static void pivot_sample(Word a,Word row){
    unsigned mid=stride.mid;
    const struct DbStep *points=mid==2016?pivot16:pivot41;
    float f=F(a,0x514),prev=stride.pivot_frame;
    unsigned last=(mid==2016?ARRAY_SIZE(pivot16):ARRAY_SIZE(pivot41))-1;
    if(!row||!(f>prev&&f<=last))return;
    stride.pivot_frame=f;
    if(f-prev>7.51f)return;
    struct DbStep p=pivot_point(points,prev),q=pivot_point(points,f);
    const int *rot=rootYaw+rootBase[clip_for[mid]-1];
    unsigned j=(unsigned)prev;
    unsigned angle=rot[j]+(int)((rot[j+1]-rot[j])*(prev-j));
    float sn=hm_hud_sine(angle),cs=hm_hud_sine(angle+16384);
    float x=(q.x-p.x)*cs-(q.z-p.z)*sn,z=(q.x-p.x)*sn+(q.z-p.z)*cs;
    /* Only GU's actual sprint carrier adds a forward walk step before
       sampling the motion. Cancel that measured delta in local space,
       never a fixed distance or a displacement from a different state. */
    if(mid==2041){
        unsigned yaw=H(a,0xfec);
        float s=hm_hud_sine(yaw),c=hm_hud_sine(yaw+16384);
        x-=stride.advance_x*c-stride.advance_z*s;
        z-=stride.advance_x*s+stride.advance_z*c;
    }
    struct DbRoot root=root_at(row,f);
    TRACE("[db] pivot mid=%u f100=%u x100=%d z100=%d extra=%d,%d",mid,(unsigned)(100*f),(int)(x*100),(int)(z*100),(int)(stride.advance_x*100),(int)(stride.advance_z*100));
    F(a,0x560)=root.x-x;F(a,0x568)=root.z-z;
}
static struct {
    unsigned cell,area,track;
    uint16_t tangent;
    struct DbStep link;
    float start,remaining,sampled;
} run_link;
static bool roll_run(unsigned n){
    return n==301||n==304||n==4095||n==4238||(n>=4070&&n<=4085);
}
static bool can_step(Word a){
    return delta(a)>0&&!B(a,0x2505)&&!B(a,0x31e0)&&!blocked();
}
/* 16/0 does not run GU's roll or w11 step controller. Keep one cursor
   per commanded dodge. Feed the extra XZ through the same root sampler
   as the imported motion, before rotation, ground and wall collision. */
static struct DbExtend {
    unsigned id,area;
    float sampled,until,speed,accel,slow;
} db_extend;
static void db_begin_extend(Word a,unsigned id,float entry){
    if(!db_sample||!(id==5||escape_id(id)||pioneer(id))||!can_step(a))return;
    if(!call(0x2864c4,a,166,0,0)&&!call(0x2864c4,a,267,0,0)&&
       !call(0x2864c4,a,285,0,0)&&!call(0x2864c4,a,318,0,0))return;
    db_extend=(struct DbExtend){.id=id,.area=B(a,0x1054),.sampled=entry};
    if(escape_id(id)&&id>=293){
        typedef float (__attribute__((pcs("aapcs-vfp"))) *Param)(Word,Word);
        Param param=(Param)(uintptr_t)(base+0x282870);
        db_extend.until=param(a,34);
        db_extend.speed=param(a,35);
        db_extend.accel=param(a,36);
        db_extend.slow=param(a,37);
        if(!(db_extend.until>0&&db_extend.speed>0&&db_extend.accel<0&&db_extend.slow>0))
            db_extend.id=0;
    }
    TRACE("[db] extend node=%u until=%u v100=%d a100=%d rate100=%u",db_extend.id,
          (unsigned)db_extend.until,(int)(db_extend.speed*100),(int)(db_extend.accel*100),
          (unsigned)(db_extend.slow*100));
}
static float db_extension(float f,bool side,bool back){
    if(db_extend.speed>0.f){
        /* 11c19f0 integrates v*dt + a*dt^2/2. GU's initial 0.8
           playback through frame 12 affects only the impulse clock
           here. Never change Sunbreak's i-frames or cancel frames. */
        float slow=f<db_extend.until?f:db_extend.until;
        float t=f-slow+slow/db_extend.slow;
        float stop=-db_extend.speed/db_extend.accel;
        if(t>stop)t=stop;
        return t*(db_extend.speed+.5f*db_extend.accel*t);
    }
    /* Forward 2bffc4 / 2cfabc, w11 sides 2e01ec, back 2e0204. */
    if(back)return 5.f*(f<28.f?f:28.f);
    return (side?4.f:5.f)*(f<=10.f?0.f:f<40.f?f-10.f:30.f);
}
static void db_extend_root(Word a){
    float f=F(a,0x514),old=db_extend.sampled;
    if(!(f>old&&f<length[clip]))return;
    db_extend.sampled=f;
    Word row=root_row(a);
    if(!row||B(a,0x1054)!=db_extend.area||f-old>6.01f*moves[node].speed)return;
    bool left=node==236||node==297||node==4036||node==4090||node==2946||node==2974;
    bool right=node==237||node==296||node==4037||node==4091||node==2944||node==2976;
    bool back=node==241||node==293||node==4041||node==4094||node==2945||node==2975;
    float add=db_extension(f,left||right,back)-db_extension(old,left||right,back);
    if(!(add>0.f))return;
    float x=left?1.f:right?-1.f:0.f,z=back?-1.f:left||right?0.f:1.f;
    if((left||right)&&pioneer(node)){
        /* Both lateral Swap Evades are diagonal in the source clips. */
        struct DbRoot p=root_at(row,0.f),q=root_at(row,length[clip]-1.f);
        float norm=wire_length(q.x-p.x,0,q.z-p.z);
        if(!(norm>0.f))return;
        x=(q.x-p.x)/norm;z=(q.z-p.z)/norm;
    }
    F(a,0x560)-=x*add;F(a,0x568)-=z*add;
}
static struct DbStep end_step(Word a){
    struct DbStep step={0};
    if(!can_step(a)||!(active?bound(a):in_step(a)))return step;
    Word row=root_row(a);
    unsigned idx=active?clip:clip_for[stride.mid]-1;
    if(idx>=CLIP_COUNT)return step;
    float frame=F(a,0x514),last=length[idx]-1.f;
    float span=delta(a)*(active?moves[node].speed:F(a,0x50c));
    if(!row||!(frame>=0&&frame<=last&&span>0&&span<=last))return step;
    /* Fractional updates can cross the end between samples. Preserve
       the duration of the step even when only a sliver is left. */
    float end=frame+span;
    if(end>last){end=last;frame=end-span;}
    struct DbRoot p=root_at(row,frame),q=root_at(row,end);
    step.x=q.x-p.x;step.z=q.z-p.z;
    return step;
}
static void begin_step(Word a,struct DbStep step){
    float r2=step.x*step.x+step.z*step.z,dt=delta(a);
    if(!(r2>.00001f&&r2<=1600.f*dt*dt))return;
    run_link.cell=H(a,0x4b4);run_link.area=B(a,0x1054);
    run_link.link=step;
    run_link.start=-1.f;
}
static void start_roll_sample(Word a,float entry){
    if(!db_sample||!can_step(a)||!(entry>=0&&entry+1.f<length[clip]))return;
    /* A command starts on F1. The binding has initialized both
       samples to F1, discarding the real F0->F1 root interval.
       At bind time +590 can still point to the outgoing motion. */
    run_link.cell=H(a,0x4b4);run_link.area=B(a,0x1054);
    run_link.start=entry;
}
static void request_run_link(Word a,unsigned dest,unsigned entry,unsigned blend){
    unsigned from=node;
    struct DbStep step=end_step(a);
    transition(a,dest,entry,blend,false);
    if(!bound(a)||node!=dest)return;
    begin_step(a,step);
    if(!run_link.cell)return;
    if(roll_run(dest)&&!has_turn(moves[dest].mid)&&from!=238&&from!=295&&from!=4092&&from!=4038){
        run_link.track=dest;
        run_link.tangent=H(a,0xfec)+wire_aim_heading(step.x,step.z,0);
        run_link.remaining=18.f;
    }
    TRACE("[db] run link from=%u heading=%u to=%u local100=%d,%d",
        from,H(a,0xfec),dest,(int)(step.x*100),(int)(step.z*100));
}
static void finish_walk(Word a,unsigned carrier){
    unsigned from=node;
    bool join=ground_roll(from)||escape_id(from)||roll_run(from);
    struct DbStep step=join?end_step(a):(struct DbStep){0};
    finish(a,2,carrier);
    if(join&&in_step(a)&&H(a,0x250a)==carrier){
        begin_step(a,step);
        TRACE("[db] loop link from=%u mid=%u local100=%d,%d",
            from,stride.mid,(int)(step.x*100),(int)(step.z*100));
    }
}
static bool align_root(Word a,Word row,unsigned cell,float dt){
    float f=F(a,0x514);
    unsigned idx=active?clip:clip_for[stride.mid]-1;
    if(!row||idx>=CLIP_COUNT||!(f>=0&&f<length[idx]))return false;
    struct DbRoot p=root_at(row,f);
    float x=p.x-F(a,0x560),z=p.z-F(a,0x568);
    if(cell){
        /* Only fill an empty interval on an actual new binding. If
           GU has already advanced it, use the native sample as is. */
        if(cell!=H(a,0x4b4)||!(x*x+z*z<.00001f))return false;
        if(run_link.start>=0.f){
            if(active){
                if(!(escape_id(node)||node==5)||absolute(f-run_link.start-1.f)>.01f)return false;
            }else if(!in_step(a)||absolute(f-stride.first)>.01f||run_link.start>=f)return false;
            struct DbRoot old=root_at(row,run_link.start);
            x=p.x-old.x;z=p.z-old.z;
            if(!(x*x+z*z<=1600.f))return false;
        }else{
            x=run_link.link.x;z=run_link.link.z;
        }
        run_link.sampled=f;
        TRACE("[db] step sample node=%u cell=%u f=%u local100=%d,%d",node,cell,
              (unsigned)f,(int)(x*100),(int)(z*100));
    }else{
        /* At the end of a sidestep the facing and the direction of
           travel differ. Relax that difference over the real run
           steps, leaving their lengths and the animation untouched. */
        /* +514 already includes the previous tick's advance. At the
           first normal tick after a hitch that interval can be much
           larger than the current dt. Validate the sampled interval,
           keeping the input turn on the current simulation clock. */
        float step=wire_length(x,0,z),span=f-run_link.sampled;
        if(!(span>0.f&&span<=6.01f*moves[node].speed&&step>.01f&&step<=18.f*span)
                ||run_link.remaining<=0||H(a,0x1410)<50)return false;
        run_link.sampled=f;
        int limit=turn_step(.2f,dt);
        uint16_t yaw=H(a,0xfec),actual=yaw+wire_aim_heading(x,z,0);
        int diff=(int16_t)(actual-run_link.tangent);
        if(diff<=limit&&diff>=-limit)return false;
        int d=(int16_t)(intent(a,false)-run_link.tangent);
        run_link.tangent+=d>limit?limit:d< -limit?-limit:d;
        run_link.remaining-=dt;
        x=step*hm_hud_sine(run_link.tangent-yaw);
        z=step*hm_hud_sine(run_link.tangent-yaw+16384);
        TRACE("[db] run tangent node=%u raw=%u heading=%u span100=%u dt100=%u step100=%u",
              node,actual,run_link.tangent,(unsigned)(100*span),(unsigned)(100*dt),(unsigned)(100*step));
    }
    F(a,0x560)=p.x-x;F(a,0x568)=p.z-z;
    return true;
}
static Word roll_root(Word a,Word b,Word c,Word d){
    if(!a||a!=owner)return native_roll_root(a,b,c,d);
    if(!active&&field_pivot(stride.mid)&&stride.first==0.f&&in_step(a)&&can_step(a))
        pivot_sample(a,root_row(a));
    unsigned cell=run_link.cell;
    run_link.cell=0;
    bool roll=(escape_id(node)||node==5)&&F(a,0x500)<4.f;
    bool extend=active&&db_extend.id&&db_extend.id==node;
    bool starting=!active&&stride.cell&&F(a,0x500)<stride.first+3.f*F(a,0x50c)&&
        (field_start(stride.mid)||drawn_start(stride.mid))&&in_step(a);
    if((!cell&&!run_link.track&&!roll&&!starting&&!extend)||!can_step(a)||!(bound(a)||starting||(cell&&in_step(a)))){
        run_link.track=0;
        if(extend)db_extend.sampled=F(a,0x514);
        return native_roll_root(a,b,c,d);
    }
    bool adjust=false;
    if(cell||run_link.track){
        adjust=B(a,0x1054)==run_link.area&&(!run_link.track||run_link.track==node)&&
               align_root(a,root_row(a),cell,delta(a));
        if(!adjust)run_link.track=0;
    }
    if(extend)db_extend_root(a);
    bool lift=(adjust||roll||starting)&&(U(a,0x4bc)&1);
    if(lift)U(a,0x4bc)&=~1u;
    Word result=native_roll_root(a,b,c,d);
    if(lift)U(a,0x4bc)|=1u;
    return result;
}
static void install_roll_root(void){
    Word site=base+0x954a68;
    if(U(base,0x951a24)==0xeb000c0f&&camera_site(site,0xe92d4ff0,0xe24dd004))
        forge_hook_create((void*)site,(void*)roll_root,(void**)&native_roll_root);
    if(native_roll_root&&U(base,0xafe6d4)==0xe92d47f0&&U(base,0xafe6d8)==0xed2d8b02)
        db_sample=(DbSample)(uintptr_t)(base+0xafe6d4);
    if(!db_sample)forge_log(2,"[db] using GU root timing for dodge transitions");
}
static void follow_run_lever(Word a,float dt){
    if(H(a,0x1410)<50||B(a,0x2505)||blocked())return;
    float speed;
    if(node==304||node==4095||node==4238||node==1850)speed=.2f;
    else if(node==1851)speed=.09f;
    else if(node>=4070&&node<=4085&&!has_turn(moves[node].mid))speed=.12f;
    else return;
    steer(a,intent(a,false),turn_step(speed,dt));
}
static float gait_speed(unsigned mid){
    if(mid==4)return 1.1f;
    if(field_start(mid))return field_light(mid)?1.25f:1.5f;
    return mid==2041?1.25f:1.f;
}
static unsigned gait_slot(Word a,unsigned mid){
    if(mid>=118&&mid<=121&&demon(a)&&!feral)mid+=800;
    return bind_slot(slot[clip_for[mid]-1]);
}
static unsigned field_first(Word a,bool light){
    int angle=(int16_t)(intent(a,false)-H(a,0xfec));
    unsigned arc=(angle<0?-angle:angle)+4096;
    unsigned quarter=arc/8192;
    if(!quarter)return light?2023:2005;
    return 2200+(light?8:0)+(angle<0?4:0)+quarter-1;
}
static unsigned field_gait(Word a,unsigned n,unsigned mot){
    bool light=H(a,0x1410)<110;
    switch(mot){
    case 3:case 42:case 2:return field_first(a,light);
    case 4:return n==2?2038:n==13?2122:light?2029:2011;
    case 38:return n==13?2122:2038;
    case 30:case 31:case 14:
        if(n!=3)return 0;
        return stride.mid==2038||stride.mid==2122?(F(a,0x500)>=26.f?2039:2040):
            field_walking(stride.mid)?(F(a,0x500)>=36.f?2031:2030):2014;
    case 29:return 2029;
    case 117:return 2117;
    default:return 0;
    }
}
static void mark_step(Word a,unsigned mid,unsigned cell,float entry){
    stride=(struct Gait){.mid=mid,.cell=cell,.first=entry,.heading=H(a,0xfec),.fresh=true};
    set_footing(a,mid,cell);
    stride.crest=mid==4&&H(a,0x250a)==30&&H(a,0x2508)==1&&H(a,0x250c)==137;
    /* F10 of the demon stop plants ankle 19 ahead of the body. Measure
       the incoming foot before the first blended pose, in actor space. */
    if(mid==122&&entry==10.f&&U(a,0x490)==19&&U(a,0x494)&&U(a,0x498)){
        unsigned index=B(U(a,0x498),19);
        if(index<19){
            Word pos=U(a,0x494)+index*160+64;
            float x=F(pos,0)-F(a,0x40),z=F(pos,8)-F(a,0x48);
            float back=-x*hm_hud_sine(stride.heading)-z*hm_hud_sine(stride.heading+16384);
            if(back>12.f&&back<105.f)stride.trail=back;
        }
    }
    /* A cut-in at F4/F10 or at the other planted foot has its own
       incoming interval. Do not extend a sprint after the stick is
       released. Use the braking clip's actual step instead. */
    if(db_sample&&entry>0.f&&can_step(a)&&
       (drawn_start(mid)||field_start(mid)||field_stop(mid)||mid==8||mid==122||
        mid==4||mid==118||steady_gait(mid))){
        float span=delta(a)*gait_speed(mid);
        run_link.cell=0x500+cell;run_link.area=B(a,0x1054);
        run_link.start=entry>span?entry-span:0.f;
    }
    if(!drawn(a)&&(field_turn_start(mid)||field_pivot(mid))){
        stride.goal=intent(a,false);
        stride.turning=true;
    }
    if(drawn(a)&&drawn_start(mid)&&H(a,0x1410)>=50){
        stride.goal=intent(a,false);
        stride.turning=mid==6||mid==7||mid==120||mid==121||mid==127||mid==16;
        TRACE("[db] gait start m=%u heading=%u goal=%u",mid,stride.heading,stride.goal);
    }
}
/* GU rotates the actor inside walk(), but the imported side starts also
   contain a measured turn. Apply the extracted heading once, over time.
   Stop following that curve immediately when the stick is redirected. */
static void drawn_steer(Word a,unsigned current,float f,float dt){
    face(a,current);
    unsigned dst=intent(a,false);
    int delta_yaw=(int16_t)(dst-current);
    int magnitude=delta_yaw<0?-delta_yaw:delta_yaw;
    if(!magnitude){stride.turning=false;return;}
    /* 235 / 4035 use AngleSpeed 1 in the run loop. A pivot or a
       directional start still follows its authored root curve. */
    unsigned limit=(stride.mid==4||stride.mid==118)?turn_step(.12f,dt):
        (unsigned)(dt*(magnitude>18000?5400.f:magnitude>9000?3550.f:2200.f));
    if(stride.turning){
        int changed=(int16_t)(dst-stride.goal);
        unsigned end=stride.mid==16?25:15;
        if(changed>3500||changed< -3500||f>=end)stride.turning=false;
        else{
            unsigned i=clip_for[stride.mid]-1;
            const int *rot=rootYaw+rootBase[i];
            float size=rot[end]-rot[(int)stride.first];
            if(size!=0&&f>=stride.first){
                unsigned j=(unsigned)f;
                float phase=(rot[j]+(f-j)*(rot[j+1]-rot[j])-rot[(int)stride.first])/size;
                phase=phase<0?0:phase>1?1:phase;
                int diff=(int16_t)(stride.goal-stride.heading);
                if(diff==-32768&&rot[end]>0)diff=32768;
                int want=stride.heading+(int)(phase*diff);
                steer(a,want,limit);
                return;
            }
            stride.turning=false;
        }
    }
    if(limit<1)limit=1;
    steer(a,dst,limit);
}
static void next_step(Word a,unsigned mid,float first,unsigned blend){
    unsigned cell=gait_slot(a,mid);
    if(!cell)return;
    bool carry=first==0.f&&(mid==4||mid==118||steady_gait(mid)||field_pivot(mid))&&in_step(a);
    struct DbStep step=carry?end_step(a):(struct DbStep){0};
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+cell,0x81,blend>2?blend-2.f:0.f,first,gait_speed(mid));
    mark_step(a,mid,cell,first);
    if(carry&&in_step(a))begin_step(a,step);
    TRACE("[db] step=%u entry=%u action=%u",mid,(unsigned)first,H(a,0x250a));
}
/* The start trees use an actual XYZ root and yaw. Rotate the hunter
   once. GU removes the authored yaw before transforming the velocity. */
static void sheathed_steer(Word a,unsigned old,float f,float dt){
    unsigned mid=stride.mid;
    face(a,old);
    unsigned dst=intent(a,false);
    int change=(int16_t)(dst-stride.goal);
    if(stride.turning&&(change>6144||change< -6144))stride.turning=false;
    if(stride.turning){
        unsigned idx=clip_for[mid]-1;
        float end=field_pivot(mid)?(mid==2041?30.f:16.f):field_light(mid)?34.f:26.f;
        if(f>=stride.first&&f<end){
            unsigned j=(unsigned)f;
            const int *rot=rootYaw+rootBase[idx];
            float first=rot[(unsigned)stride.first],size=rot[(unsigned)end]-first;
            if(size!=0){
                int diff=(int16_t)(stride.goal-stride.heading);
                if(diff== -32768&&size>0)diff=32768;
                float phase=(rot[j]+(rot[j+1]-rot[j])*(f-j)-first)/size;
                if(phase>1.f)phase=1.f;
                if(phase<0.f)phase=0.f;
                steer(a,stride.heading+(int)(phase*diff),(unsigned)(dt*5300.f+1));
                return;
            }
        }
        stride.turning=false;
    }
    int change_yaw=(int16_t)(dst-old);
    /* 1863 / 1864 / 1867 are AngleSpeed 0. Do not override the
       turn-in-place clips selected by after_step for a reversal. */
    steer(a,dst,steady_gait(mid)?turn_step(.09f,dt):
        (unsigned)(dt*((change_yaw>16384||change_yaw< -16384)?5300.f:3200.f)+1));
}
/* The movement controller owns steady travel. Join the loop at the
 * source frame, without replaying a second start when the stick stays
 * down. The request only lives until the next drawn walk bind. */
static void resume_walk(Word a,unsigned mid,unsigned entry,unsigned blend){
    if(demon(a)&&!db_has_stamina(a)){play(a,4198,0,10);return;}
    if(H(a,0x1410)<50||blocked()){
        finish(a,1,0);return;
    }
    TRACE("[db] join from=%u mid=%u first=%u",node,mid,entry);
    on_foot(a,mid,entry,blend);
}
static bool continue_run(Word a,float f){
    if(air.live||queue.g||pair.key||B(a,0x2505)||blocked())return false;
    if(H(a,0x1410)<50){
        if(node==304||(((node>=4237&&node<=4239)||node==4095)&&f>=4.f)){
            finish(a,1,0);return true;
        }
        return false;
    }
    int dir=side(a);
    const struct Jog *j=run_gate(node,f,dir);
    if(!j)return false;
    unsigned dest=j->to;
    if(dest==2968||dest==2969)dest=demon(a)?4035:250;
    unsigned mid=moves[dest].mid;
    TRACE("[db] run gate from=%u to=%u frame100=%u heading=%u dir=%d",node,dest,(unsigned)(f*100),H(a,0xfec),dir);
    if(dest==250||dest==4035)resume_walk(a,0,0,j->blend);
    else if(dest==806||dest==4136||dest==4141||dest==4142)
        resume_walk(a,mid,j->entry,j->blend);
    else if(escape_id(node))request_run_link(a,dest,j->entry,j->blend);
    else transition(a,dest,j->entry,j->blend,false);
    return true;
}
static bool before_step(Word a,unsigned magnitude){
    unsigned mid=stride.mid;
    if(!in_step(a)||blocked()||B(a,0x2505))return false;
    if(drawn(a)){
        if(magnitude<50&&mid!=8&&mid!=122){
            next_step(a,demon(a)?122:8,10.f,6);
            return true;
        }
        if(mid==8||mid==122){
            if(magnitude>=50){
                unsigned heading=H(a,0xfec);
                unsigned start=step_start(a);
                next_step(a,start,step_entry(start),6);
                drawn_steer(a,heading,step_entry(start),delta(a));
                return true;
            }
            if(F(a,0x500)+delta(a)>=length[clip_for[mid]-1]-1)finish(a,1,0);
            return true;
        }
        return false;
    }
    if(field_stop(mid)&&magnitude>=50){
        select_action(a,2,sprint_held(a)?2:1,0);
        return false;
    }
    if((field_start(mid)||field_walking(mid)||field_running(mid)||field_pivot(mid))&&magnitude<50&&H(a,0x250a)!=3){
        select_action(a,2,3,0);
        return false;
    }
    return false;
}
static void after_step(Word a,unsigned old_angle){
    if(!in_step(a)||blocked()||B(a,0x2505))return;
    unsigned mid=stride.mid,n=H(a,0x250a);
    float dt=delta(a),f=F(a,0x500);
    if(f>=4.f)stride.crest=false;
    unsigned mag=H(a,0x1410);
    if(!dt)return;
    if(drawn(a)){
        if(n||mid>=1000)return;
        int diff=(int16_t)(intent(a,false)-old_angle);
        if(mag>=50&&(mid==118||mid==4)&&(diff>24576||diff< -24576)){
            unsigned pivot=demon(a)?127:16;
            face(a,old_angle);
            f=step_entry(pivot);
            next_step(a,pivot,f,5);
        }else if(drawn_start(mid)&&f+dt>=length[clip_for[mid]-1]-1){
            /* The two lateral starts plant opposite feet. */
            next_step(a,demon(a)?118:4,mid==120||mid==6||mid==16?0:demon(a)?14:24,4);
        }
    }else if(mid>=2000){
        int diff=(int16_t)(intent(a,false)-old_angle);
        if((field_running(mid)||field_walking(mid))&&mag>=50&&!stride.fresh&&
                (diff>24576||diff< -24576)&&n!=3&&mid!=2117){
            bool sprint=mid==2038||mid==2122;
            face(a,old_angle);
            /* DB 1864 -> 1860 and 1867 -> 1852 both use map 0.
               The light-walk fallback is not one of those edges. */
            f=field_running(mid)?0.f:6.f;
            next_step(a,sprint?2041:2016,f,field_running(mid)?10:6);
        }else if((field_start(mid)&&f+dt*gait_speed(mid)>=(field_light(mid)?40:30))||
                 (field_pivot(mid)&&f+dt*gait_speed(mid)>=(mid==2016?44:length[clip_for[mid]-1]-1))){
            bool right=mid==2008||mid==2026||mid==2016||mid==2041||(field_turn_start(mid)&&((mid-2200)&4));
            f=right?0:mag>=110?26:36;
            unsigned dest=n==13?2122:n==2?2038:mag>=110?2011:2029;
            bool pivot_exit=stride.first==0.f&&((mid==2016&&dest==2011)||
                (mid==2041&&(dest==2038||dest==2122)));
            next_step(a,dest,f,pivot_exit?0:16);
        }else if((field_running(mid)||field_walking(mid))&&mag>=50&&n!=3){
            unsigned dest=n==13?2122:n==11?2117:n==2?2038:mag>=110?2011:2029;
            if(mid!=dest)next_step(a,dest,steady_gait(mid)&&steady_gait(dest)?gait_phase(mid,dest,f):0.f,8);
        }
    }
    if(!in_step(a))return;
    mid=stride.mid;
    if(mag>=50&&!field_stop(mid)&&mid!=8&&mid!=122){
        if(drawn(a))drawn_steer(a,old_angle,f,dt);
        else sheathed_steer(a,old_angle,f,dt);
    }
    stride.fresh=false;
    F(a,0x14b0)=F(a,0x50c)=gait_speed(mid);
    if(drawn(a))F(a,0x273c)=1.f;
}
static void late_idle(Word a){
    if(active||B(a,0x2505)||H(a,0x250a)||blocked())return;
    /* GU can drop its demon bit between the last stamina tick and the
       next idle callback. Do not leave its old walk or ready pose alive. */
    unsigned g=H(a,0x2506),s=H(a,0x4b4);
    if(!drawn(a)){
        if(g==1&&(s==1||s==63||s==65)&&backs_ready(a))idle_pose(a,2001,10);
        return;
    }
    if(!demon(a)&&((g==1&&(s==0x500+slot[clip_for[117]-1]||s==0x500+slot[clip_for[170]-1]||s==0x500+slot[clip_for[116]-1]))||
            (in_step(a)&&stride.mid>=117&&stride.mid<=127))){
        TRACE("[db] native drain exit idle=%u stamina=%d",s,(int)F(a,0x13e0));
        play(a,4198,0,10);return;
    }
    if(g!=1)return;
    if(s==0x501){idle_pose(a,rest_mid(a),8);return;}
    if(!foot_bound(a)||!demon(a)||!feral)return;
    foot.time+=delta(a);
    if(foot.state==4273&&foot.time>=120.f)idle_pose(a,116,10);
    else if(foot.state==4274&&F(a,0x500)+delta(a)>=length[clip_for[116]-1]-1)
        idle_pose(a,170,0);
}
