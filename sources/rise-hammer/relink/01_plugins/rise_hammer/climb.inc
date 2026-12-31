/* Step transitions are present only on the leaves listed in step_from.
   GU has continuous triangles instead of Rise's StepClimbData. Query
   the current GU zone with the same floor resolver as GU 0x2a81dc.
   No relocation of a player or writes to the collision result buffer. */
static int climb_select(unsigned from,float height){
    const unsigned short *order=step_from[index_of[from]];
    for(unsigned j=0;j<3&&order[j];j++){
        unsigned i=order[j]-1,t=i%3;
        if(height>=step_band[t][0]&&height<=step_band[t][1])return (int)i;
    }
    return -1;
}
static float climb_floor(struct StepRay *r,float length){
    typedef float (__attribute__((pcs("aapcs-vfp"))) *Floor)(Word,Word,float*,float*,Word,uint8_t*,Word,Word,Word);
    float pos[4] __attribute__((aligned(16)))={r->x+r->dx*length,r->y+302.f,r->z+r->dz*length,0};
    uint8_t valid=0;
    float dy=((Floor)(uintptr_t)(base+0x1813bc))(r->site.world,r->actor,pos,0,r->area,&valid,0,0,0)-r->y;
    /* A miss normally continues into locomotion or the slide check.
       If GU changed the pose, suppress that continuation as well. */
    r->lost=!same_step_ray(r);
    if(r->lost||!valid||!(dy>=-18.f&&dy<=step_band[2][1]))return -10000.f;
    return dy;
}
/* A smooth uphill path can flatten enough to look like a small step
   at the three original probes. Locate the steepest part of that rise.
   Arena faces sampled with normal Y > .5 rise at most sqrt(3) per unit.
   Allow 2 for sampling error. A genuine discontinuity spans less than
   9 cm after at most three subdivisions of the 68 cm gait probe. */
static bool short_riser(struct StepRay *r,float reach,float near,float top){
    float lo=0.f,hi=reach,low=0.f,high=near;
    if(top-near>near){lo=reach;hi=100.f;low=near;high=top;}
    for(unsigned i=0;i<3;i++){
        if(high-low>2.f*(hi-lo))return true;
        float mid=(lo+hi)*.5f;
        float y=climb_floor(r,mid);
        if(!(y>=-18.f&&y<=step_band[2][1]))return false;
        if(y-low>=high-y){hi=mid;high=y;}
        else{lo=mid;low=y;}
    }
    return high-low>2.f*(hi-lo);
}
static bool start_climb(struct StepRay *r,unsigned choice,float height){
    const unsigned id[]={566,567,816,4311,4313,4316};
    Word a=r->actor;
    unsigned from=bound(a)?node:232;
    if(choice>=6)return false;
    play(a,id[choice],0,10);
    if(!step_ready(a,r->area,&r->site)){r->lost=true;return false;}
    if(!bound(a)||node!=id[choice]){
        r->lost=!same_step_ray(r);
        return false;
    }
    climb.actor=a;climb.area=r->area;climb.index=choice;
    climb.origin=r->y;climb.height=height;climb.site=r->site;
    climb.offset=0;
    forge_log(1,"[hammer] climb from=%u to=%u h100=%u area=%u",from,node,(unsigned)(height*100.f+.5f),climb.area);
    return true;
}
static bool scan_climb(struct StepRay *ray,unsigned from){
    /* GU dispatches 1:137 with the oblique shelf still 54 cm ahead.
       Probe through the same 60 cm clearance during rolls and charges.
       The walking callback also needs the next 8 cm of its stride. */
    float reach=gait(from)?68.f:60.f;
    float near=climb_floor(ray,reach);
    /* An oblique approach can leave GU's capsule on a rising apron
       60..68 cm before a tall ledge. Only borrow that last stride
       across a vertical face, never to start a low or middle step. */
    bool apron=reach==60.f&&near>0.f&&near<step_band[0][0];
    if(apron){
        float rim=climb_floor(ray,68.f);
        if(!(rim-near>step_band[1][0]))return false;
        near=rim;
    }
    if(!(near>=step_band[0][0]&&near<=step_band[2][1]))return false;
    float top=climb_floor(ray,100);
    if(top<-18.f)return false;
    float end=climb_floor(ray,140);
    if(ray->lost)return false;
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] scan stair=%u near=%d top=%d end=%d x=%d y=%d z=%d",from,
        (int)near,(int)top,(int)end,(int)ray->x,(int)ray->y,(int)ray->z);
#endif
    /* The top of a tall step can be beyond the one-metre sample.
       Check the final 14 cm of the shelf separately. Do not accept
       a continuously rising wall or a height above the source bands. */
    if(top>=step_band[1][0]&&end>top+24.f&&end>=step_band[2][0]&&end<=step_band[2][1]){
        float lip=climb_floor(ray,126);
        if(lip<-18.f)return false;
        if(lip>=step_band[2][0]&&lip<=step_band[2][1]&&end>=lip-8.f&&end<=lip+8.f)
            top=lip;
    }
    /* Require a crest. A long continuous ramp, a wall without a ledge,
       a hole in the collision mesh, or a different area belongs to GU. */
    if(!(top>=near-18.f&&end>=top-25.f&&end<=top+24.f&&end<=step_band[2][1]))return false;
    if((end-top)*100.f>=top*36.f)return false; /* constant grade */
    int choice=climb_select(from,top);
    if(apron&&choice!=2&&choice!=5)return false;
    if((choice==0||choice==3)&&!short_riser(ray,reach,near,top))return false;
    return choice>=0&&start_climb(ray,(unsigned)choice,top);
}
static int try_climb_from(Word a,unsigned from){
    if(!step_from[index_of[from]][0]||B(a,0x2505)||air.flying||!(B(a,0x2749)&1)||
       !alive(a)||F(a,0x1c)<=0.f||B(a,0x1062)||B(a,0x31e0))return false;
    unsigned area=B(a,0x1054);
    bool roll=from==236||from==4269||from==2982;
    if(!area||area>=32||(!roll&&H(a,0x1410)<50))return false;
    uint16_t yaw=H(a,0xfec);
    if(!roll&&back((int16_t)(intent(a,false)-yaw)))return false;
    Word world=U(base,0x21270e0);
    if(!world||(world&3))return false;
    struct StepRay ray=ground_ray(a,area,world,yaw);
    if(scan_climb(&ray,from))return true;
    return ray.lost?GROUND_LOST:false;
}
/* Keep the existing leaf probe callable by the terrain replay. */
static __attribute__((noinline)) int try_climb(Word a){return try_climb_from(a,node);}
/* At the lip GU can request 1:137/138 from 1:0 before walk() runs.
   Rise 232 uses Stick 3 -> 248, whose three first-step leaves all
   have the climb gates. Never use the last completed move as a source. */
static bool step_request(Word a){
#ifdef HM_TRACE_CLOCKS
    if(!bound(a)){
        Word q=pad();
        forge_log(1,"[hammer] GU step idle active=%u busy=%u rest=%u slot=%u stick=%u yaw=%u aim=%u draw=%u held=%u press=%u dt=%u air=%u modal=%u",
            active,B(a,5),resting(a),H(a,0x4b4),H(a,0x1410),H(a,0xfec),H(a,0x14a0),B(a,0x2749),
            q?U(q,0x1d0):0,q?U(q,0x1e0):0,(unsigned)(F(a,0x1c)*1000.f),air.flying,menu_open()||forge_graphics_isMenuOpen());
    }
#endif
    if(menu_open()||forge_graphics_isMenuOpen())return false;
    if(bound(a)){
        /* GU 1:6 is also the carrier for the moving roll exit and
           Courage's retained roll. Use their own StepClimbData rows. */
        bool rolling=H(a,0x2506)==1&&H(a,0x250a)==6&&
                     (node==236||node==340||node==4269);
        return (rolling||gait(node))&&try_climb(a)>0;
    }
    /* GU raises byte 5 on its own 1:0 -> 1:138 request. The active
       carrier and the visible idle slot identify this transition. */
    if(active||H(a,0x250a)||resting(a)!=1||H(a,0x1410)<50)return false;
    Word p=pad();
    if(!p||(U(p,0x1d0)&(charge_key()|0x100|ZL))||
       (U(p,0x1e0)&(X|A|ROLL|Y|(split_keys?R:0))))return false;
    return try_climb_from(a,first_step(a))>0;
}
