/* The floor is always resolved by GU. Only W13's own binding may
   carry the display-height delta between two native floor queries.
   Cancelling the step never repositions a different actor or zone. */
static struct StairState {
    Word actor,bank,gear;
    unsigned area,index,leaf;
    float origin,rise,offset,last;
} stair;
static bool stair_context(Word a){
    return a&&a==owner&&a==stair.actor&&bank&&bank==stair.bank&&U(a,0)==base+VT&&
           !U(a,0x13c8)&&stair.area==B(a,0x1054)&&U(a,0x13c4)==stair.gear;
}
static void stair_restore(Word a){
    if(stair_context(a)&&!B(a,0x2505)&&stair.offset>0&&F(a,0x44)==stair.last)
        F(a,0x44)-=stair.offset;
    stair.offset=0;
}
static void stair_end(Word a){
    if(!a||stair.actor!=a)return;
    stair_restore(a);
    stair.actor=0;
}
static void stair_lift(Word a){
    unsigned i=stair.index;
    if(!stair_context(a)||!bound(a)||i>=3||B(a,0x2505)||B(a,0x31e0)||
       (stair.leaf!=node&&!(stair.leaf==779&&node==780))||!drawn(a)||ig_locked(a))return;
    float frame=F(a,0x500);
    if(!(frame>=0.f&&frame<=length[clip]))return;
    unsigned idx=node==780?clip_id(73)-1:clip;
    if(idx>=CLIP_COUNT)return;
    unsigned last=length[idx]-1;
    if(node==780)frame+=last-18.f;
    const unsigned char *times=stair.leaf>=2797?rim_frames[i]:step_frames[i];
    unsigned end=times[0],stand=times[1];
    if(frame>=stand){stair.actor=0;return;}
    if(frame<=0||!(F(a,0x10f0)>=stair.origin-8.f))return;
    unsigned k=frame>=last?last:(unsigned)frame;
    unsigned j=rootBase[idx]+k;
    float pose=rootY[j];
    if(k<last)pose+=(rootY[j+1]-pose)*(frame-k);
    float ratio=clampf(pose/(1000.f*(i+1)),0.f,1.f);
    float margin=frame<=end?10.f:10.f*(stand-frame)/(stand-end);
    float y=stair.origin+ratio*(stair.rise+margin);
    float extra=y-F(a,0x44);
    /* GU can slide tangentially at a high lip before the capsule clears
       it. The permitted 8 cm dip at the foot of the step changes the
       distance from the floor, never the world-space target height.
       Count only the measured floor dip, not an external actor edit. */
    float dip=clampf(stair.origin-F(a,0x10f0),0.f,8.f);
    if(!(extra>0.f&&extra<=stair.rise+11.f+dip))return;
    stair.offset=extra;stair.last=y;
    F(a,0x44)=y;
}
/* GU +2a81dc also queries +1813bc. Use local sample buffers only.
   A continuous ramp or a missing landing shelf is not a step. */
struct StairRay {
    Word a,world;
    unsigned area;
    float x,y,z,dx,dz;
    bool valid;
};
static float stair_floor(struct StairRay *ray,float dist){
    if(!ray->valid||ray->world!=U(base,0x21270e0)||owner!=ray->a||
       B(ray->a,0x1054)!=ray->area){
        ray->valid=false;
        return -10000.f;
    }
    typedef float (__attribute__((pcs("aapcs-vfp"))) *Query)(Word,Word,float*,float*,Word,uint8_t*,Word,Word,Word);
    float p[4] __attribute__((aligned(16)))={ray->x+ray->dx*dist,ray->y+302.f,ray->z+ray->dz*dist,0};
    uint8_t ok=0;
    float level=((Query)(uintptr_t)(base+0x1813bc))(ray->world,ray->a,p,0,ray->area,&ok,0,0,0);
    float rise=level-ray->y;
    if(!ok||!(rise>=-18.f&&rise<=302.f))ray->valid=false;
    return ray->valid?rise:-10000.f;
}
/* As for the hunting horn, narrow the largest rise on a prospective
   shelf. A 6 cm interval on a walkable face (normal.y >= .5) cannot
   rise more than 10.4 cm. Keep some tolerance for the native floor. */
static bool stair_edge(struct StairRay *ray,float lo,float hi,float start,float end){
    while(ray->valid&&end-start>12.f){
        if(hi-lo<=6.f)return true;
        float mid=.5f*(lo+hi),height=stair_floor(ray,mid);
        if(height-start>=end-height){hi=mid;end=height;}
        else{lo=mid;start=height;}
    }
    return false;
}
static unsigned stair_id(unsigned from,float y){
    if(!(y>=30.f&&y<=302.f))return 0;
    if(from==2945)return y>=280.f?779:y>=180.f?533:532;
    return y<=180.f?532:y<=280.f?533:779;
}
static bool stair_try(Word a,unsigned from){
    unsigned rim=from==233?0:from==234?1:from==238?2:3;
    bool rolling=from==235||from==2945||rim<3;
    if(!rolling&&from!=232&&from!=247)return false;
    bool first=a&&from==247&&H(a,0x2506)==1&&!H(a,0x250a)&&resting(a)==1;
    if(!a||a!=owner||!bank||!drawn(a)||air.live||B(a,0x2505)||B(a,0x1062)||B(a,0x31e0)||
       !delta(a)||!buttons.valid||((buttons.bits|buttons.edge)&0x100)||buttons.pair||queue.g||
       (rolling&&(!bound(a)||node!=from))||(!rolling&&(active||(!first&&H(a,0x2506)!=2)||H(a,0x250a)))||
       blocked())return false;
    Word world=U(base,0x21270e0);
    unsigned area=B(a,0x1054);
    if(!area||area>=32||!world||(world&3))return false;
    /* Only this optional terrain probe depends on GU +1813bc. A changed
       entry must leave the native step decision and height untouched. */
    if(!morph_weapon_entry(0x1813bc,0xe92d41f0,0xe24dd010))return false;
    uint16_t yaw=H(a,0xfec);
    uint16_t heading=yaw+(rim==0?16384u:rim==1?49152u:rim==2?32768u:0u);
    if(!rolling){
        int side=(int16_t)(intent(a,false)-yaw);
        if(H(a,0x1410)<50||side>=24576||side<=-24576)return false;
    }
    float x=hm_hud_sine(heading),z=hm_hud_sine(heading+16384u),y=F(a,0x44);
    struct StairRay ray={a,world,area,F(a,0x40),y,F(a,0x48),x,z,true};
    float lead=0.f,base_y=0.f,first_dist=rolling?50.f:68.f,crest=100.f;
    float near=stair_floor(&ray,first_dist);
    /* The arena's southern lip can lie between the roll's 50 cm
       sample and the walk's 68 cm sample. A gap is never a foothold. */
    if(rolling&&ray.valid&&near<30.f){
        lead=first_dist;base_y=near;first_dist=68.f;
        near=stair_floor(&ray,first_dist);
    }
    if(first)TRACE("[ig] step idle near=%d y=%d busy=%d",(int)near,(int)y,B(a,5));
    if(!stair_id(from,near))return false;
    float top=stair_floor(&ray,crest);
    float end=stair_floor(&ray,140.f);
    if(top>=180.f&&end>top+24.f&&end>=280.f&&end<=302.f){
        float lip=stair_floor(&ray,126.f);
        if(lip>=280.f&&lip<=302.f&&end>=lip-8.f&&end<=lip+8.f){top=lip;crest=126.f;}
    }
    if(!(top>=near-18.f&&end>=top-25.f&&end<=top+24.f&&end<=302.f&&
         (end-top)*100.f<top*36.f))return false;
    if(!stair_edge(&ray,lead,first_dist,base_y,near)&&
       !stair_edge(&ray,first_dist,crest,near,top))return false;
    unsigned next=stair_id(from,top);
    if(!next||area!=B(a,0x1054)||world!=U(base,0x21270e0)||blocked()||
       (rolling&&(!bound(a)||from!=node)))return false;
    unsigned i=next==532?0u:next==533?1u:2u;
    if(rim<3){
        next=rim_climbs[rim][i];
        /* The graph's zero-speed prefix only changes the facing. */
        if(!turn_into(a,next,heading,0,10,false))return false;
    }else if(!play(a,next,0,10,false))return false;
    if(bound(a)&&node==next){
        stair=(struct StairState){a,bank,U(a,0x13c4),area,i,next,y,top,0,0};
        TRACE("[ig] step from=%u to=%u near=%d top=%d end=%d area=%u",from,next,
              (int)near,(int)top,(int)end,area);
    }
    return true;
}
/* The GU selector may request a step on the first movement tick,
   before a 2/0 callback and even with byte 5 set. Confirm the actual
   idle/start row and the shelf. A bare pose or a previous roll cannot
   claim a different native transition. */
static unsigned gait_mid(Word a);
static bool stair_request(Word a,Word g,Word n,Word p){
    if(g!=1||(n!=137&&n!=138)||p!=12||active||H(a,0x250a)||!drawn(a)||
       H(a,0x1410)<50||blocked())return false;
    unsigned state=H(a,0x2506),m=state==2?gait_mid(a):0;
    if(!((state==1&&resting(a)==1)||(m>=4&&m<=7)))return false;
    sample_pad(a,delta(a));
    if(!buttons.valid||buttons.spent||((buttons.bits|buttons.edge)&(R|ZR|ZL|X|A|Y|ROLL|0x100)))
        return false;
    return stair_try(a,m==4?232:247);
}
static int rim_side(unsigned id){
    if(id==2801||id==2813||id==2825)return -1;
    if(id==2805||id==2809||id==2821)return 1;
    return 0;
}
static bool rim_backup(unsigned id){return id==2798||id==2818||id==2829;}
static bool rim_join(unsigned id){
    return id==2803||id==2807||id==2811||id==2815||id==2823||id==2827;
}
