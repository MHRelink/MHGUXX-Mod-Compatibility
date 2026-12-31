/* The RE stair labels do not exist in GU. Classify a reachable shelf
   with GU's current-zone floor query. No edits to the source triangles,
   horizontal position, normal, collision flags or item/climbing state. */
static struct {
    Word actor;
    const struct StairPath *path;
    unsigned area,heading;
    float start,lift,at,height,floor;
} stair;
static bool probing_step;
/* On a diagonal GU ledge, the command on the second clip can open
   while the previous lift still spans an entire step. Keep the input,
   not an artificial floor. Release on actual support, loss of lift or
   motion end. Never extend the authored motion or change its target. */
static bool awaiting_shelf(Word a,const struct Move *m,float f){
    if((node!=752&&node!=756)||a!=stair.actor||!stair.path)return false;
    /* A pending hit or loss of the ground must not release the old
       command on the outgoing hunter, or later on a recovered one. */
    if(stair.area!=B(a,0x1054)||B(a,0x2505)||B(a,0x1062)||B(a,0x31e0)){
        reset_input();
        return true;
    }
    return f<m->end&&stair.lift>30.f&&F(a,0x44)==stair.at&&F(a,0x10f0)<stair.at-30.f;
}
static void lower_step(Word a){
    if(!a||a!=stair.actor)return;
    if(stair.lift>0.f&&a==owner&&B(a,0x1054)==stair.area&&!B(a,0x2505)&&
       F(a,0x44)==stair.at&&(!verified.equipment||current_hunter(a)))F(a,0x44)=stair.floor;
    stair.lift=0.f;
}
static void leave_step(Word a){
    lower_step(a);
    stair.actor=0;stair.path=0;
}
static void raise_step(Word a){
    if(a!=stair.actor||!stair.path||!bound(a)||a!=owner||action_locked(a)||
       B(a,0x1054)!=stair.area||B(a,0x2505)||B(a,0x1062))return;
    const struct StairPath *p=stair.path;
    if(p->node!=node&&!(p->node==755&&node==756)&&!(p->node==751&&node==752))return;
    unsigned mid=motid[move(p->node)->clip];
    const struct StairTrack *t=0;
    for(unsigned i=0;i<ARRAY_SIZE(stair_tracks);i++)if(stair_tracks[i].mid==mid){t=stair_tracks+i;break;}
    if(!t)return;
    float f=F(a,0x500);
    if(node!=p->node)f+=t->last-move(p->node)->entry;
    if(!(f>p->start&&f<p->stand&&F(a,0x10f0)>=stair.start-8.f))return;
    unsigned i=f>=t->last?t->last:(unsigned)f;
    const short *samples=stair_y+t->offset;
    float sample=samples[i];
    if(i<t->last)sample+=(samples[i+1]-sample)*(f-i);
    float margin=f<=p->end?10.f:10.f*(p->stand-f)/(p->stand-p->end);
    float rise=sample*(stair.height+margin)/((float)p->reference*10.f);
    float lift=stair.start+rise-F(a,0x44);
    /* GU may resolve the foot of a tall ledge slightly downhill.
       Keep the same absolute Y target and the existing -8 cm cut.
       The actor's own Y cannot authorize a longer lift. */
    float dip=stair.start-F(a,0x10f0);
    if(dip<0.f||(U(a,0x2514)&0x400u))dip=0.f;
    if(dip>8.f)dip=8.f;
    if(!(lift>0.f&&lift<=stair.height+11.f+dip))return;
    stair.lift=lift;
    stair.floor=F(a,0x44);
    stair.at=stair.floor+lift;
    F(a,0x44)=stair.at;
}
static void step_transition(Word a,unsigned id,bool cmd){
    if(stair.actor!=a)return;
    /* A two-part ascent is continuous. Keep its last raised sample
       through horizontal collision. floor_check lowers it exactly
       once just before GU measures the new floor. Dropping it now can
       put the hunter inside the lip as 755 switches to 756. */
    if(!cmd&&move(node)->target==id&&bound(a)&&
       ((node==751&&id==752)||(node==755&&id==756)))return;
    lower_step(a);
    unsigned prev=motid[move(node)->clip],next=motid[move(id)->clip];
    /* Both lateral exits have an Angle event on MOT463. The second
       leaf retains the existing motion frame. MOT462 turns in its
       own authored root curve. The two large-step joins keep height. */
    if(!cmd&&move(node)->target==id){
        if(prev==463&&next==463)face(a,stair.heading);
        if(prev>=459&&prev<=461&&next==463)return;
    }
    stair.actor=0;stair.path=0;
}
static const struct StairEntry *step_entry(unsigned src,float frame){
    for(unsigned i=0;i<ARRAY_SIZE(stair_entry);i++){
        const struct StairEntry *e=stair_entry+i;
        if(e->src==src&&frame>=e->first&&frame<=e->last)return e;
    }
    return 0;
}
static const struct StairPath *step_path(const struct StairEntry *e,float height){
    if(e)for(unsigned j=0;j<3;j++){
        const struct StairPath *p=stair_path+e->choice[j];
        if(height>=p->low&&height<=p->high)return p;
    }
    return 0;
}
struct StepProbe {
    Word world,actor,record;
    struct MotionStamp motion;
    unsigned heading;
    float x,y,z,dx,dz,floor,frame;
};
/* All points belong to a single GU pose. A returned height can be
   valid for the old position after an intervening push or reaction. */
static bool step_origin(const struct StepProbe *s){
    Word a=s->actor;
    return a==owner&&U(base,0x21270e0)==s->world&&U(a,0x13c4)==s->record&&
        same_motion(a,s->motion)&&H(a,0xfec)==s->heading&&
        (int16_t)H(a,0x13d6)>0&&!B(a,0x2505)&&!B(a,0x1062)&&!B(a,0x31e0)&&
        F(a,0x40)==s->x&&F(a,0x44)==s->y&&F(a,0x48)==s->z&&
        F(a,0x10f0)==s->floor&&F(a,0x500)==s->frame&&!action_locked(a);
}
static float step_height(const struct StepProbe *s,float distance){
    if(!step_origin(s))return -10000.f;
    typedef float (__attribute__((pcs("aapcs-vfp"))) *Probe)(Word,Word,float*,float*,Word,uint8_t*,Word,Word,Word);
    float pos[4] __attribute__((aligned(16)))={s->x+s->dx*distance,s->y+302.f,s->z+s->dz*distance,0};
    uint8_t ok=0;
    float y=((Probe)(uintptr_t)(base+0x1813bc))(s->world,s->actor,pos,0,s->motion.area,&ok,0,0,0);
    return ok?y-s->y:-10000.f;
}
static bool step_edge(const struct StepProbe *s,float lo,float hi,float y0,float y1){
    /* The arena's northern ramp rises 45 cm in a metre and then
       flattens slightly. Look for a local edge, not total elevation.
       A single walkable triangle (normal.y >= .5) can rise at most
       10.4 cm in 6 cm. Reject holes or an overhang at an intermediate
       sample. Extra queries run only on a plausible crest. */
    while(y1-y0>12.f){
        if(hi-lo<=6.f)return true;
        float mid=(lo+hi)*.5f,ym=step_height(s,mid);
        if(!(ym>=-18.f&&ym<=302.f))return false;
        if(ym-y0>=y1-ym){hi=mid;y1=ym;}
        else{lo=mid;y0=ym;}
    }
    return false;
}
static float step_shelf(const struct StepProbe *s,bool rolling){
    float first=rolling?50.f:68.f,crest=100.f;
    float near=step_height(s,first);
    if(!(near>=30.f&&near<=302.f))return 0.f;
    float top=step_height(s,100.f),end=step_height(s,140.f);
    if(!(top>=30.f&&top<=302.f&&end>=10.f&&end<=302.f))return 0.f;
    if(top>=180.f&&end>=280.f&&end>top+24.f){
        float edge=step_height(s,126.f);
        if(edge>=280.f&&edge<=302.f&&end-edge>=-8.f&&end-edge<=8.f){top=edge;crest=126.f;}
    }
    /* Reject holes and continuous ramps. A crest can be slightly
       sloped, but should flatten out after the first metre. */
    if(top<near-18.f||end<top-25.f||end>top+24.f||(end-top)*100.f>=top*36.f)return 0.f;
    bool close=near>=top-near;
    if(close&&step_edge(s,0.f,first,0.f,near))return top;
    if(step_edge(s,first,crest,near,top))return top;
    return !close&&step_edge(s,0.f,first,0.f,near)?top:0.f;
}
static unsigned gait_source(Word a){
    if(!free_ground(a)||H(a,0x2506)!=2)return 0;
    if(drawn(a)){
        if(starting_gait(a))return 247;
        return body_cell(a,4)||body_cell(a,138)?232:0;
    }
    unsigned mid=pace_current(a);
    if(pace_family(mid)<2||pace_roll_exit(mid))return 68;
    if(mid==2029)return 69;
    if(pace_run(mid))return 1841;
    if(pace_dash(mid))return 1844;
    if(mid==2117)return 1847;
    return 0;
}
static unsigned step_request_source(Word a){
    unsigned src=gait_source(a);
    if(src||!free_ground(a)||H(a,0x2506)!=1||H(a,0x250a)||B(a,5)!=1||H(a,0x1410)<50)return src;
    Word device=pad();
    if(!device||(U(device,0x1d0)&0x100u)||(U(device,0x1e0)&(X|A|Y|ROLL|ZL|ZR)))return 0;
    if(drawn(a))return body_cell(a,1)||body_cell(a,137)?247:0;
    unsigned cell=H(a,0x4b4);
    return cell==63||cell==65?68:0;
}
static bool try_step(Word a,unsigned src,float frame){
    if(!src||probing_step||a!=owner||!a||stair.actor||air.live||B(a,0x2505)||
       B(a,0x1062)||B(a,0x31e0)||!delta(a)||!H(a,0x13d6))return false;
    const struct StairEntry *e=step_entry(src,frame);
    if(!e||reserve.edge||chord.key||field.pending||pace_press.key)return false;
    unsigned area=B(a,0x1054);
    Word world=U(base,0x21270e0);
    if(!world||(world&3)||!area||area>=32||blocked())return false;
    bool roll=dodge_id(src)||sheathed_roll(src)||src==279;
    unsigned heading=H(a,0xfec);
    if(!roll&&(H(a,0x1410)<50||reverse_gait((int16_t)(intent(a,false)-heading))))return false;
    unsigned yaw=(uint16_t)(heading+e->angle);
    struct StepProbe probe={world,a,U(a,0x13c4),motion_stamp(a),heading,
        F(a,0x40),F(a,0x44),F(a,0x48),hm_hud_sine(yaw),hm_hud_sine(yaw+16384),
        F(a,0x10f0),F(a,0x500)};
    probing_step=true;
    float height=step_shelf(&probe,roll);
    probing_step=false;
    const struct StairPath *path=step_path(e,height);
    if(!path||!step_origin(&probe)||
       (active?(!bound(a)||node!=src):step_request_source(a)!=src))return false;
    bool armed=motid[move(path->node)->clip]<1000;
    if(armed!=drawn(a))return false;
    reset_field();
    enter(a,path->node,0,10,false);
    if(!bound(a)||node!=path->node)return false;
    if(e->angle)face(a,yaw);
    stair.actor=a;stair.path=path;stair.area=area;stair.heading=heading;
    stair.start=probe.y;stair.height=height;stair.lift=0.f;
    TRACE("[hh] stair src=%u to=%u at100=%u turn=%u h100=%d area=%u",src,node,(unsigned)(frame*100),e->angle,(int)(height*100),area);
    return true;
}
