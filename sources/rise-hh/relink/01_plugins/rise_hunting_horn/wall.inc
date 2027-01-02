/* Real GU vine contact, W12 only. Native 1/8 acquires the face,
   1/30 supplies collision and the crest test. Neither the hanging
   target nor the last known surface normal is a contact. */
static struct WallState {
    Word actor,bank,row,setup,anim;
    const struct WallPhase *phase;
    unsigned area,cell,source,entry,next_sound;
    uint8_t variant[HH_SE_COUNT];
    float prior,x,z,dx,dz,blocked,base_y,rise_requested;
    bool kick,rock,stopped;
    float nx,nz,miss,top,grade;
    float lip_x,lip_y,lip_z,lip_limit;
} wall;
static Word let_go;
static bool off_face;
static void reset_wall(void){
    crest.actor=0;
    wall.actor=wall.row=let_go=0;wall.phase=0;wall.rock=wall.stopped=false;off_face=false;
}
static bool wall_action(Word a,unsigned state){
    return H(a,0x2506)==1&&H(a,0x250a)==state;
}
static bool vine_surface(Word a){
    if(!a||a!=owner||!(U(a,0x2770)&0x40)||drawn(a)||B(a,0x31e0)||
       (int16_t)H(a,0x13d6)<=0||!B(a,0x1054)||B(a,0x1054)>=32)return false;
    float nx=F(a,0x2e90),ny=F(a,0x2e94),nz=F(a,0x2e98);
    float norm=nx*nx+nz*nz;
    return norm>.90f&&norm<1.1f&&ny>-.25f&&ny<.25f;
}
static bool wall_native(void){
    /* W12 +318 dispatches the attached branch to +2d0ab8(a,0,1).
       Keep GU's own +260 bit and +2a8384 ledge decision. */
    return U(base+VT,0x260)==base+0x2a302c&&U(base,0x2cc700)==0xea0010ec&&
           morph_weapon_entry(0x2a8384,0xe92d4070,0xed2d8b04)&&
           morph_weapon_entry(0x2d0ab8,0xe92d48f0,0xe1a04000);
}
static bool wall_local(Word a){
    return a&&a==wall.actor&&a==owner&&!active&&!action_locked(a)&&
           wall.area==B(a,0x1054)&&wall.bank==bank&&bank&&wall.anim==U(a,0xf18)&&
           !drawn(a)&&!B(a,0x31e0);
}
/* Contact can survive a change of animation player. Retire the old
   hold, then require a new press or new contact before joining again. */
static void wall_handoff(Word a){
    if(a&&a==wall.actor&&U(a,0xf18)!=wall.anim){
        wall.actor=0;wall.kick=false;let_go=a;
    }
}
// Ordinary walls have a collision manifold, but no GU vine state.
// Leave the native attached bit, normal, terrain and ledge decisions alone.
static bool rock_contact(Word a,float x,float z,float threshold){
    unsigned n=U(a,0x2bf4);
    if(n>10)return false;
    Word hit=0;
    for(unsigned i=0;i<n;i++){
        Word p=a+0x2c00+48*i;
        if(!(B(p,8)&1)||(B(p,8)&8))continue;
        float u=F(p,32),v=F(p,40),y=F(p,36);
        float length=u*u+v*v,d=u*x+v*z;
        /* Keep strict ground entry. A previously attached runner may
           follow a bevel whose upper edge recedes into the hill. */
        bool bevel=wall.rock&&wall.actor==a&&y>=.18f&&y<.37f;
        if(y>-.18f&&(y<.18f||bevel)&&length+y*y>.96f&&length+y*y<1.04f&&d>threshold){
            threshold=d;hit=p;
        }
    }
    if(!hit)return false;
    float len=wire_length(F(hit,32),0,F(hit,40));
    wall.nx=F(hit,32)/len;wall.nz=F(hit,40)/len;
    wall.grade=F(hit,36)/len;
    return true;
}
static bool running_rock(Word a){return wall.rock&&wall.actor==a;}
static bool run_action(Word a){
    return running_rock(a)?H(a,0x2506)==16&&!H(a,0x250a):wall_action(a,30);
}
static bool run_surface(Word a){
    return running_rock(a)?wall_local(a)&&wall.miss<3:vine_surface(a);
}
static float run_x(Word a){return running_rock(a)?wall.nx:F(a,0x2e90);}
static float run_z(Word a){return running_rock(a)?wall.nz:F(a,0x2e98);}
static bool wall_bound(Word a){
    if(!wall_local(a)||!run_action(a)||!wall.phase||!wall.row||
       H(a,0x4b4)!=0x500+wall.cell||(!wall.rock&&B(a,5)!=1))return false;
    unsigned clip=clip_for[wall.phase->mid];
    return clip_ready(a,clip)&&pace_ptr(slots[clip])==wall.row&&pace_ptr(wall.cell)==wall.row;
}
static bool wall_charging(Word a){
    return wall_bound(a)&&wall.phase->cost&&run_surface(a);
}
/* GU +2e7d34 supplies the surface at +2e7d58 to +284. +2e8330
   appends at most ten 48-byte entries. Use only a climbable face with
   the current normal. A floor material or a prior wall cannot stand in. */
static unsigned wall_texture(Word a){
    unsigned n=U(a,0x2bf4),best=0;
    if(!n||n>10||!run_surface(a))return 0;
    float align=.96f;
    for(unsigned i=0;i<n;i++){
        Word contact=a+0x2c00+48*i;
        if(!(B(contact,8)&(running_rock(a)?1:8)))continue;
        float x=F(contact,32),y=F(contact,36),z=F(contact,40);
        float d=x*x+y*y+z*z;
        if(!(d>.95f&&d<1.05f))continue;
        float dot=x*run_x(a)+(running_rock(a)?0:y*F(a,0x2e94))+z*run_z(a);
        if(dot>align){align=dot;best=B(contact,0);}
    }
    return best<ARRAY_SIZE(wall_material)?best:0;
}
static void wall_footfall(Word a,unsigned mid,float f){
    while(wall.next_sound<ARRAY_SIZE(wall_contact_keys)){
        const uint16_t *key=wall_contact_keys[wall.next_sound];
        if(key[0]!=mid||key[1]>f)break;
        ++wall.next_sound;
        unsigned mat=wall_texture(a);
        unsigned first=wall_material[mat][0],count=wall_material[mat][1];
        if(!count||first+count>HH_SE_COUNT)continue;
        unsigned request=first+wall.variant[first];
        if(sound(a,request)){
            wall.variant[first]=request+1<first+count?request+1-first:0;
            TRACE("[hh] wall contact=%u mid=%u key=%u request=%u",mat,mid,key[1],request);
        }
    }
}
static Word wall_buttons(void){
    Word p=pad();
    if(!p||blocked())return 0;
    Word bits=U(p,0x1d0)|U(p,0x1e0);
    return bits&0x100?0:bits;
}
static const struct WallPhase *wall_phase(unsigned id){
    static const struct WallPhase lip={.node=394,.mid=2420};
    if(id==394)return &lip;
    for(unsigned i=0;i<ARRAY_SIZE(wall_phases);++i)
        if(wall_phases[i].node==id)return wall_phases+i;
    return 0;
}
static bool wall_bind(Word a,unsigned next,unsigned start,unsigned mix){
    const struct WallPhase *phase=wall_phase(next);
    if(!phase||!wall_local(a)||!run_action(a)||!run_surface(a))return false;
    unsigned clip=clip_for[phase->mid];
    if(!clip_ready(a,clip)||start+1>=lengths[clip])return false;
    unsigned cell=pace_cell(a,phase->mid);
    if(!cell)return false;
    Word row=pace_ptr(cell);
    PlayMotion play=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    play(a,0,5000+cell,mix?0x81:0,mix>2?mix-2.f:0.f,(float)start,1.f);
    wall.phase=phase;wall.cell=cell;wall.row=row;
    wall.next_sound=0;
    while(wall.next_sound<ARRAY_SIZE(wall_contact_keys)){
        const uint16_t *key=wall_contact_keys[wall.next_sound];
        if(key[0]>phase->mid||(key[0]==phase->mid&&key[1]>start))break;
        ++wall.next_sound;
    }
    wall.prior=start;wall.kick=false;
    wall.base_y=F(a,0x44);wall.rise_requested=0.f;
    if(!wall_bound(a))return false;
    F(a,0x14b0)=F(a,0x14b4)=F(a,0x50c)=1.f;
    prevent_recovery(a,phase->cost!=0);
    TRACE("[hh] wall node=%u mot=%u entry=%u cell=%u cost=%u stamina=%u",
          next,phase->mid,start,cell,phase->cost,(unsigned)F(a,0x13e0));
    return true;
}
/* PlayerFsm2ConditionStick.evaluate +0x676d894. 16/17 intentionally
   intersect 51/52. The order of the W12 edges decides those overlaps.
   Work in degrees * 65536 to keep both ends of each interval inclusive. */
static bool wall_stick(unsigned cmd,uint16_t rel){
    unsigned angle=rel*360u;
    switch(cmd){
    case 16:return angle>=180u*65536u&&angle<=320u*65536u;
    case 17:return angle>=40u*65536u&&angle<=180u*65536u;
    case 26:return angle>=180u*65536u;
    case 50:return angle>=330u*65536u||angle<=30u*65536u;
    case 51:return angle>=260u*65536u&&angle<=330u*65536u;
    case 52:return angle>=30u*65536u&&angle<=80u*65536u;
    case 53:return angle>=180u*65536u&&angle<=260u*65536u;
    case 54:return angle>=80u*65536u&&angle<=180u*65536u;
    default:return false;
    }
}
static float inward(Word a,unsigned yaw){
    return run_x(a)*hm_hud_sine(yaw)+run_z(a)*hm_hud_sine(yaw+16384);
}
static bool wall_join(Word a,unsigned src){
    if(!vine_surface(a)||blocked()||!wall_native()||!bank||
       !(F(a,0x13e0)>0.f)||(active&&!bound(a)))return false;
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    uint16_t rel=intent(a,false)-H(a,0xfec);
    unsigned first=src==1844||src==1851?128:
                   wall_stick(50,rel)?382:wall_stick(26,rel)?384:385;
    if(!clip_ready(a,clip_for[wall_phase(first)->mid]))return false;
    Word old=H(a,0x4b4),pool=bank,area=B(a,0x1054),anim=U(a,0xf18);
    if(!wall_action(a,8)&&!wall_action(a,30)){
        raw_select(a,1,8,12);
        if(a!=owner||bank!=pool||B(a,0x1054)!=area||action_locked(a))return true;
        if(anim!=U(a,0xf18)){let_go=a;return true;}
        if(!wall_action(a,8)&&!wall_action(a,30))
            return g!=H(a,0x2506)||n!=H(a,0x250a);
        if(active){
            clear(a);
            F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        }
    }
    wall.stopped=wall.rock=false;wall.actor=a;wall.bank=pool;wall.area=area;wall.anim=anim;wall.entry=first;wall.source=src;
    wall.setup=old;wall.row=0;wall.phase=0;wall.kick=false;
    wall.dx=wall.dz=wall.blocked=0.f;
    let_go=0;
    TRACE("[hh] wall join=%u start=%u gu=%u/%u height=%d",src,first,g,n,(int)F(a,0x44));
    return true;
}
static void rock_leave(Word a){
    bool own=wall_local(a)&&run_action(a);
    wall.actor=0;wall.rock=false;let_go=a;
    if(!own)return;
    /* A failed climb can lose its contact for one landing tick.
       Holding the same direction must not immediately repeat it. */
    wall.stopped=true;wall.x=F(a,0x40);wall.z=F(a,0x48);
    TRACE("[hh] rock leave y=%d floor=%d stamina=%u",(int)F(a,0x44),(int)F(a,0x10f0),(unsigned)F(a,0x13e0));
    F(a,0x1010)=F(a,0x1018)=F(a,0x1014)=0;
    if(F(a,0x44)>F(a,0x10f0)+1)finish(a,4,1);
    else {B(a,0x2505)=B(a,0x2ed3)=0;finish(a,1,0);}
}
// A vertical blocker may extend far above a low fence. Ask GU for
// supporting terrain behind the contact before granting a wall run.
typedef float (__attribute__((pcs("aapcs-vfp"))) *RockProbe)(Word,Word,float*,float*,Word,uint8_t*,Word,Word,Word);
static bool rock_support(Word a){
    Word world=U(base,0x21270e0),area=B(a,0x1054);
    if(!world||(world&3))return false;
    struct MotionStamp stamp=motion_stamp(a);
    float x=F(a,0x40),y=F(a,0x44),z=F(a,0x48);
    for(unsigned i=0;i<3;i++){
        float reach=105.f+90.f*i;
        float pos[4] __attribute__((aligned(16)))={x-wall.nx*reach,y+6000,z-wall.nz*reach,0};
        uint8_t ok=0;
        float top=((RockProbe)(uintptr_t)(base+0x1813bc))(world,a,pos,0,area,&ok,0,0,0);
        if(a!=owner||action_locked(a)||area!=B(a,0x1054)||world!=U(base,0x21270e0)||
           !same_motion(a,stamp)||x!=F(a,0x40)||y!=F(a,0x44)||z!=F(a,0x48))return false;
        if(ok&&top>y+160&&top<=y+6000){
            wall.top=top;
            TRACE("[hh] rock support=%d reach=%d",(int)top,(int)reach);
            return true;
        }
    }
    return false;
}
static bool rock_start(Word a,unsigned src){
    if(!a||a!=owner||wall.actor||let_go==a||!bank||drawn(a)||blocked()||action_locked(a)||
       B(a,0x31e0)||!B(a,0x1054)||B(a,0x1054)>=32||!(F(a,0x13e0)>0)||
       H(a,0x1410)<50||!clip_ready(a,clip_for[1030]))return false;
    unsigned yaw=intent(a,false);
    if(!rock_contact(a,-hm_hud_sine(yaw),-hm_hud_sine(yaw+16384),.58f))return false;
    if(!rock_support(a)){let_go=a;return false;}
    Word anim=U(a,0xf18),area=B(a,0x1054),pool=bank;
    if(active)clear(a);
    if(H(a,0x2506)!=16)raw_select(a,16,0,0);
    if(owner!=a||action_locked(a)||pool!=bank||area!=B(a,0x1054)||anim!=U(a,0xf18)||
       H(a,0x2506)!=16||H(a,0x250a))return false;
    wall.stopped=false;wall.actor=a;wall.rock=true;wall.area=area;wall.anim=anim;wall.bank=pool;
    wall.miss=wall.dx=wall.dz=wall.blocked=0;wall.phase=0;wall.kick=false;
    face(a,wire_aim_heading(-wall.nx,-wall.nz,yaw));
    B(a,0x2505)=2;B(a,0x2ed3)=0;
    TRACE("[hh] rock start=%u y=%d yaw=%u",src,(int)F(a,0x44),H(a,0xfec));
    if(!wall_bind(a,128,0,6))rock_leave(a);
    return true;
}
static bool wall_intercept(Word a,unsigned src,float f,Word keys){
    if(!(U(a,0x2770)&0x40)){
        off_face=true;
        if(!bound(a)||!pad_state.read||field.pending||B(a,0x2505)!=2||
           !(keys&R)||keys&(ROLL|X|A|Y|ZR|0x100))return false;
        for(unsigned i=0;i<ARRAY_SIZE(wall_wire);i++)
            if(src==wall_wire[i])return rock_start(a,src);
        return false;
    }
    if(B(a,0x2505)!=2||!vine_surface(a)||!(F(a,0x44)>F(a,0x10f0)+1.f)||
       !pad_state.read||((keys|pad_state.held|pad_state.edge)&0x100)||!pad()||field.pending)return false;
    if((src>=2271&&src<=2272)||(src>=2753&&src<=2760)||src==2814||src==2815){
        if(!off_face)return false;
        src=src<=2272?386:src<=2756?392:src<=2760?390:439;
    }
    bool wire=false,fall=false;
    for(unsigned i=0;i<ARRAY_SIZE(wall_wire);i++)if(src==wall_wire[i])wire=true;
    for(unsigned i=0;i<ARRAY_SIZE(wall_fall);i++)if(src==wall_fall[i])fall=true;
    if(!wire&&!fall)return false;
    bool move=H(a,0x1410)>=50;
    float dot=inward(a,move?intent(a,false):H(a,0xfec));
    if((wire&&move&&dot>.1f)||(!wire&&dot>-.5f&&!(src==443&&f>=30.f)))return false;
    return wall_join(a,src);
}
static void wall_watch(Word a){
    if(crest.actor)crest_tick(a);
    wall_handoff(a);
    if(running_rock(a)){
        if(wall_local(a)&&run_action(a))return;
        wall.actor=0;wall.rock=false;let_go=a;
    }
    if(!active&&!wall.actor&&!(U(a,0x2770)&0x40)){
        Word held=wall_buttons();
        if(wall.stopped&&let_go==a){
            float x=F(a,0x40)-wall.x,z=F(a,0x48)-wall.z;
            if((held&R)&&H(a,0x1410)>=50&&wall.area==B(a,0x1054)&&x*x+z*z<100.f*100.f)
                return;
            wall.stopped=false;let_go=0;
        }
        if(!(held&R)||!U(a,0x2bf4))let_go=0;
        if(!B(a,0x2505)&&H(a,0x2506)==2&&H(a,0x250a)==2&&
           (held&R)&&!(held&(ZL|ZR|X|A|ROLL|Y)))rock_start(a,1844);
        return;
    }
    if(wall.actor&&(!wall_local(a)||(!wall_action(a,8)&&!wall_action(a,30))))wall.actor=0;
    if(active||(!wall.actor&&!let_go&&!(U(a,0x2770)&0x40)))return;
    Word keys=wall_buttons();
    if(!(keys&R))let_go=0;
    if(!vine_surface(a)){
        /* The native receiver may keep the old clip through the
           first 1/8 while re-establishing the contact bit. */
        if(wall.actor==a&&wall.setup&&wall_action(a,8)&&!wall.phase&&
           wall.setup==H(a,0x4b4)&&!(U(a,0x2770)&0x40)){
            wall.setup=0;
            return;
        }
        wall.actor=0;let_go=0;return;
    }
    if(!wall.actor){
        if(let_go==a||!(keys&R)||H(a,0x1410)<50||keys&(ZL|ZR|X|A|ROLL|Y))return;
        bool dash=H(a,0x2506)==2&&H(a,0x250a)==2;
        if(!dash&&!wall_action(a,8)&&!wall_action(a,30))return;
        if(dash&&inward(a,intent(a,false))>.1f)return;
        unsigned src=dash&&pace_current(a)==2028?1828:1844;
        if(!wall_join(a,src))return;
    }
    if(wall_local(a)&&wall_action(a,8)&&H(a,0x4b4)==36)raw_select(a,1,30,0);
}
static void wall_drop(Word a){
    if(running_rock(a)){rock_leave(a);return;}
    bool own=wall_local(a)&&wall_action(a,30);
    wall.actor=0;let_go=a;
    if(!own)return;
    release_recovery(a);
    raw_select(a,1,9,0);
}
static float wall_sample(const short *curve,unsigned base_idx,unsigned last,float f){
    if(!(f>=0.f))return 0.f;
    if(f>=last)return .1f*curve[base_idx+last];
    unsigned i=(unsigned)f;
    curve+=base_idx+i;
    return .1f*(curve[0]+(f-i)*(curve[1]-curve[0]));
}
static bool wall_move(Word a,float f){
    unsigned end=lengths[clip_for[wall.phase->mid]]-1,base_idx=wall.phase->root;
    float last=wall.prior,dt=delta(a);
    if(!dt)return true;
    if(!(f>=0.f&&f<=end+6.f&&last>=0.f&&last<=end+6.f))return false;
    bool wrap=f<last;
    if(wrap&&(!wall.phase->loop||last<end-6.f||f>6.f))return false;
    if(f-last+(wrap?end:0)>12.f)return false;
    float x=F(a,0x40),z=F(a,0x48);
    float want=wall.dx*wall.dx+wall.dz*wall.dz;
    if(want>1.f&&(x-wall.x)*wall.dx+(z-wall.z)*wall.dz<want*.15f)wall.blocked+=dt;
    else wall.blocked=0.f;
    if(wall.blocked>=5.f)return false;
    float along=wall_sample(wall_x,base_idx,end,f)-wall_sample(wall_x,base_idx,end,last);
    float rise=wall_sample(wall_y,base_idx,end,f)-wall_sample(wall_y,base_idx,end,last);
    if(wrap){
        along+=wall_sample(wall_x,base_idx,end,end);
        rise+=wall_sample(wall_y,base_idx,end,end);
    }
    /* The collision pass can cancel upward root motion while preserving
       contact (for example under a low overhang). Compare a full span
       of requested travel with actual progress, not a single plant.
       The crest and buffered kick tests have already run. */
    if(wall.phase->node==402){
        if(wall.rise_requested>=90.f){
            float y=F(a,0x44);
            if(y-wall.base_y<wall.rise_requested*.15f){
                TRACE("[hh] climb blocked rise=%d actual=%d",(int)wall.rise_requested,(int)(y-wall.base_y));
                return false;
            }
            wall.base_y=y;wall.rise_requested=0.f;
        }
        wall.rise_requested+=rise;
    }
    wall.x=x;wall.z=z;wall.prior=f;
    wall.dx=-run_z(a)*along;wall.dz=run_x(a)*along;
    F(a,0x40)=x+wall.dx;F(a,0x48)=z+wall.dz;F(a,0x44)+=rise;
    wall_footfall(a,wall.phase->mid,f);
    return true;
}
static void wall_kick(Word a,unsigned request){
    bool neutral=H(a,0x1410)<50;
    unsigned id=request==418?437:request==419?(neutral?2754:2753):(neutral?2759:2757);
    if(!clip_ready(a,move(id)->clip)){wall_drop(a);return;}
    uint16_t home=H(a,0xfec);
    uint16_t yaw=home+(request==418?32768:request==419?40960:24576);
    release_recovery(a);
    wall.actor=0;wall.rock=false;off_face=false;let_go=a;
    if(!start_field(a,id,10,false,true,yaw)){
        if(a==owner&&!action_locked(a)&&wall_action(a,30)){
            raw_select(a,1,9,0);
        }
        return;
    }
    pad_state.spent=true;
    if(id==437)impulse(a,yaw,0,0,0,0);
    else motion_impulse(a);
    TRACE("[hh] wall kick=%u yaw=%u neutral=%u",id,yaw,neutral);
}
static void wall_plant(Word a,float f,float dt){
    unsigned cut=move(437)->end;
    float start=F(a,0x500);
    if(!(dt>0&&start>=0&&start<=cut&&f>=start)){
        finish(a,4,1);return;
    }
    if(!(U(a,0x2770)&0x40))off_face=true;
    unsigned last=ARRAY_SIZE(recoil_z)-1;
    float dz=(wall_sample(recoil_z,0,last,f)-wall_sample(recoil_z,0,last,start))/dt;
    float dy=(wall_sample(recoil_y,0,last,f)-wall_sample(recoil_y,0,last,start))/dt;
    if(f<cut){
        unsigned yaw=H(a,0xfec);
        F(a,0x1010)=hm_hud_sine(yaw)*dz;
        F(a,0x1018)=hm_hud_sine(yaw+16384)*dz;
        F(a,0x1014)=dy;return;
    }
    /* 438 selects 439 on a neutral lever. Both 437 and the regular
       386 start use MOT34. Carry the live clip across the switch. */
    float age=air.age;
    if(H(a,0x1410)<50){
        if(!field_move(a,2814,0,10,false))return;
    }else{
        node=2271;
        TRACE("[hh] wall continue=%u f100=%u",node,(unsigned)(f*100));
    }
    motion_impulse(a);air.age=age;
}
static bool wall_press(Word a,Word buttons){
    Word p=pad();
    const struct WallPhase *phase=wall.phase;
    return p&&buttons&&phase&&phase->kick&&(U(p,0x1e0)&ROLL)&&
           !(buttons&(ZL|ZR|X|A|Y))&&F(a,0x500)+phase->pre>=phase->begin;
}
static bool wall_reserve(Word a,Word g,Word n,Word p){
    /* 1/42 can be proposed before GU's attached-action callback.
       Only hold an actual B press for a currently open W12 gate. */
    if(g!=1||n!=42||p||a!=wall.actor||!wall_bound(a)||!vine_surface(a)||
       !(F(a,0x13e0)>0.f)||!wall_native()||!wall_press(a,wall_buttons()))return false;
    wall.kick=true;
    return true;
}
static unsigned wall_successor(Word a,unsigned n,uint16_t rel){
    if(n==424)return wall_stick(51,rel)?423:387;
    if(n==427)return wall_stick(52,rel)?428:389;
    if(n!=440)return n;
    /* 440 compares the incoming direction with the contacted face.
       75..90 is the direct ascent. A glancing approach goes diagonal. */
    uint16_t yaw=H(a,0xfec)+rel;
    if(inward(a,yaw)<=-.96592583f)return 388;
    return wall_stick(26,rel)?423:428;
}
static bool run_step(Word a,Word *out){
    *out=0;
    float f=F(a,0x500);
    const struct WallPhase *p=wall.phase;
    unsigned end=p->cut?p->cut:lengths[clip_for[p->mid]]-1;
    if(!delta(a))return true;
    Word keys=wall_buttons();
    if(!keys||!(F(a,0x13e0)>0.f)){wall_drop(a);return true;}
    if(wall_press(a,keys))wall.kick=true;
    if(wall.kick&&f>=p->begin){wall_kick(a,p->kick);return true;}
    if((!(keys&R)||H(a,0x1410)<50)&&!wall.kick){wall_drop(a);return true;}
    if(!wall_move(a,f)){wall_drop(a);return true;}
    if(!wall_bound(a))return true;
    if(p->cost){
        /* +2a5ce4 applies the timestep and GU continuous-cost skills.
           This call site is not the ground dash LR. */
        typedef void (__attribute__((pcs("aapcs-vfp"))) *Cost)(Word,float);
        ((Cost)(uintptr_t)(base+0x2a5ce4))(a,-.2f*p->cost);
        if(!wall_bound(a))return true;
        if(!(F(a,0x13e0)>0.f)){wall_drop(a);return true;}
    }
    uint16_t rel=intent(a,false)-H(a,0xfec);
    if(!p->loop&&f>=end){
        if(!wall_bind(a,wall_successor(a,p->to,rel),p->entry,p->blend))wall_drop(a);
        return true;
    }
    if(wall.kick)return true;
    for(unsigned j=p->first;j<p->first+p->count;j++){
        const struct WallTurn *t=wall_turns+j;
        if(f<t->begin)continue;
        if(wall_stick(t->cmd,rel)){
            if(!wall_bind(a,t->to,t->entry,t->blend))wall_drop(a);
            break;
        }
    }
    return true;
}


/* W12 394 (field MOT420). Ordinary rock has no native vine target.
   Cover the longest root path, including the plant after a neutral
   stick, and abandon the sample if a collision callback changed it. */
struct LipProbe {
    Word world,frame;
    const struct WallPhase *phase;
    float x,y,z,nx,nz;
};
static bool lip_origin(Word a,const struct LipProbe *p){
    return running_rock(a)&&wall_bound(a)&&wall.phase==p->phase&&
           U(base,0x21270e0)==p->world&&U(a,0x500)==p->frame&&
           F(a,0x40)==p->x&&F(a,0x44)==p->y&&F(a,0x48)==p->z&&
           wall.nx==p->nx&&wall.nz==p->nz;
}
static bool lip_clear(Word a,const struct LipProbe *p,float start,float y0,float end,float y1,float *limit){
    Word site=base+0x1831cc;
    if(!((U(site,0)==0xe92d4070&&U(site,4)==0xe24dd018)||
         (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3))))return false;
    typedef Word (*Ray)(Word,Word,float*,float*,Word,float*,float*,Word,Word);
    float from[4] __attribute__((aligned(16)))={p->x-p->nx*start,y0,p->z-p->nz*start,0};
    float to[4] __attribute__((aligned(16)))={p->x-p->nx*end,y1,p->z-p->nz*end,0};
    float hit[4] __attribute__((aligned(16)))={0},normal[4] __attribute__((aligned(16)))={0};
    Word rc=((Ray)(uintptr_t)site)(p->world,a,from,to,wall.area,hit,normal,0,2);
    if(!lip_origin(a,p))return false;
    if(!rc)return true;
    /* A second steep wall can leave a usable shelf. Stop before the
       collision radius instead of carrying the root through the wall.
       Unknown results, close blockers and all overhead hits reject. */
    if(rc==1&&limit&&normal[1]>-.18f&&normal[1]<.37f&&
       normal[0]*p->nx+normal[2]*p->nz>.5f){
        float d=(p->x-hit[0])*p->nx+(p->z-hit[2])*p->nz;
        if(d>=180.f&&d<=end+.01f&&hit[1]>=y0-1.f&&hit[1]<=y0+1.f){
            *limit=d-52.f;
            return true;
        }
    }
    TRACE("[hh] rock lip obstacle start=%d end=%d y=%d",(int)start,(int)end,(int)y0);
    return false;
}
static bool lip_path(Word a,const struct LipProbe *p,float *out,float *limit){
    float high=p->y,first=0;
    float reach=.1f*lip_z[72];
    for(unsigned i=0;i<5;i++){
        float d=i==4?reach:105.f+36.f*i;
        uint8_t ok=0;
        float pos[4] __attribute__((aligned(16)))={p->x-p->nx*d,p->y+250,p->z-p->nz*d,0};
        float top=((RockProbe)(uintptr_t)(base+0x1813bc))(p->world,a,pos,0,wall.area,&ok,0,0,0);
        if(!lip_origin(a,p))return false;
        if(!ok||!(top>=p->y+35.f&&top<=p->y+154.f)){
            TRACE("[hh] rock lip support miss=%u ok=%u y=%d",i,ok,(int)p->y);
            return false;
        }
        if(!i)first=top;
        if(top<first-25.f||top>first+25.f){
            TRACE("[hh] rock lip uneven=%u first=%d last=%d",i,(int)first,(int)top);
            return false;
        }
        if(high<top)high=top;
    }
    *limit=reach;
    if(!lip_clear(a,p,0,high+12.f,reach,high+12.f,limit)||
       !lip_clear(a,p,0,high+130.f,*limit,high+130.f,0)||
       !lip_clear(a,p,105.f,high+12.f,105.f,high+165.f,0)||
       !lip_clear(a,p,*limit,high+12.f,*limit,high+165.f,0))return false;
    *out=high;
    TRACE("[hh] rock lip start=%d top=%d first=%d limit=%d",(int)p->y,(int)high,(int)first,(int)*limit);
    return true;
}
static bool lip_query;
static bool lip_start(Word a){
    Word world=U(base,0x21270e0);
    if(!world||(world&3)||wall.miss||!clip_ready(a,clip_for[2420]))return false;
    float y=F(a,0x44);
    if(!(wall.top-y<=200.f&&wall.top-y>=30.f))return false;
    struct LipProbe p={world,U(a,0x500),wall.phase,F(a,0x40),y,F(a,0x48),wall.nx,wall.nz};
    float high,limit;
    lip_query=true;
    bool clear=lip_path(a,&p,&high,&limit);
    lip_query=false;
    if(!lip_origin(a,&p))return true;
    if(!clear)return false;
    wall.top=high;wall.lip_y=y;
    wall.lip_x=p.x;wall.lip_z=p.z;wall.lip_limit=limit;
    if(!wall_bind(a,394,0,6))rock_leave(a);
    return true;
}
static void lip_step(Word a,float dt){
    float f=F(a,0x500),prev=wall.prior;
    if(!(f>=prev&&f<=78&&f-prev<=12)){rock_leave(a);return;}
    float ground=F(a,0x10f0),y=F(a,0x44);
    bool support=ground>=wall.top-48.f&&ground<=wall.top+16.f;
    if(f>=16.f&&!support){rock_leave(a);return;}
    /* Keep the heel clear until it has passed the collision radius.
       Horizontal input cannot steer the first half of the climb. */
    float h=wall.top+8.f-wall.lip_y;
    float rise=wall_sample(lip_y,0,72,f)*h/(.1f*lip_y[5]);
    /* GU ground becomes visible after the foot passes the edge.
       Settle the remaining clearance over the F6..20 plant, without
       replaying a prior height if the actor has already landed. */
    if(f<20.f&&(!support||B(a,0x2505)==2)){
        B(a,0x2505)=2;B(a,0x2ed3)=0;
        F(a,0x1014)=-F(a,0x1024)*dt;
        float lift=wall.lip_y+rise;
        if(support&&f>6.f)lift+=(ground-lift)*((f-6.f)/14.f);
        F(a,0x44)=lift;
    }else if(support){
        if(y>ground+56.f||y<ground-8.f){rock_leave(a);return;}
        F(a,0x44)=ground;
        B(a,0x2505)=B(a,0x2ed3)=0;F(a,0x1014)=0;
    }
    float advance=wall_sample(lip_z,0,72,f)-wall_sample(lip_z,0,72,prev);
    float used=(wall.lip_x-F(a,0x40))*wall.nx+(wall.lip_z-F(a,0x48))*wall.nz;
    if(advance>wall.lip_limit-used)advance=used<wall.lip_limit?wall.lip_limit-used:0.f;
    wall.prior=f;
    F(a,0x1010)=F(a,0x1018)=0;
    F(a,0x40)-=advance*wall.nx;F(a,0x48)-=advance*wall.nz;
    if(f<30.f)return;
    bool run=H(a,0x1410)>=50&&!blocked();
    if(!run&&f<72.f)return;
    bool dash=run&&(wall_buttons()&R)&&F(a,0x13e0)>0.f;
    static const struct PaceRoute routes[]={{394,1841,2,30,0,0,10},{394,1844,1,30,0,25,10}};
    wall.actor=0;wall.rock=false;let_go=a;
    TRACE("[hh] rock lip exit=%u f100=%u floor=%d",run?routes[dash].to:1,(unsigned)(f*100),(int)ground);
    if(run){face(a,intent(a,false));finish_to(a,2,dash?2:1,routes+dash);}
    else finish(a,1,0);
}
static bool rock_tick(Word a){
    if(!running_rock(a)||!run_action(a)||!wall_local(a))return false;
    if(lip_query)return true;
    if(!wall_bound(a)){rock_leave(a);return true;}
    float dt=delta(a);
    if(!dt)return true;
    if(wall.phase->node==394){lip_step(a,dt);return true;}
    if(F(a,0x44)>wall.top+10){rock_leave(a);return true;}
    float side=wall.dx*wall.dx+wall.dz*wall.dz;
    float nx=wall.nx,nz=wall.nz;
    /* The Primal Forest root has consecutive panels 37 degrees apart.
       A lateral stride may follow up to 40 degrees, with fresh support
       on the new panel. Do not turn an ascent around a blind corner. */
    if(rock_contact(a,nx,nz,side>4.f?.76604444f:.8f)){
        wall.miss=0;
        if(nx*wall.nx+nz*wall.nz<=.8f){
            if(!rock_support(a)){rock_leave(a);return true;}
            if(!running_rock(a)||!wall_bound(a))return true;
        }
    }
    else if((wall.miss+=dt)>=3){rock_leave(a);return true;}
    face(a,wire_aim_heading(-wall.nx,-wall.nz,H(a,0xfec)));
    Word held=wall_buttons();
    if(!wall.kick&&(held&R)&&!(held&(ROLL|X|Y|A|ZL|ZR))&&F(a,0x13e0)>0.f&&
       H(a,0x1410)>=50&&inward(a,intent(a,false))<-.45f&&lip_start(a))return true;
    if(!wall_bound(a)||!running_rock(a))return true;
    // Small inward bias refreshes the collision list. GU floor_check
    // treats +2ed3 as a cliff jump and forces 64/33 after 350 cm.
    // A lateral stride on a convex bend can outrun a fixed 1.5 cm bias.
    // Follow only the previous verified normal, never bridge a missing face.
    float press=side>4.f?1.5f+.5f*wire_length(wall.dx,0,wall.dz):1.5f;
    if(wall.miss>0.f)press+=3.f*dt;
    if(wall.grade>0.f)press+=wall.grade*12.f*dt;
    if(press>7.5f)press=7.5f;
    F(a,0x40)-=press*wall.nx;F(a,0x48)-=press*wall.nz;
    F(a,0x1010)=F(a,0x1018)=0;
    B(a,0x2505)=2;B(a,0x2ed3)=0;
    F(a,0x1014)=-F(a,0x1024)*dt;
    Word out;
    return run_step(a,&out);
}
static bool wall_advance(Word a,Word b,Word c,Word d,Word *out){
    wall_handoff(a);
    if(wall.actor!=a||!wall_action(a,30))return false;
    if(!wall_local(a)||!vine_surface(a)||!wall_native()){wall.actor=0;return false;}
    if(!wall.phase){
        *out=call(0x2cbfcc,a,b,c,d);
        if(!wall_local(a)||!wall_action(a,30)||!vine_surface(a)||B(a,5)!=1||
           !wall_bind(a,wall.entry,0,6)){
            let_go=a;wall.actor=0;
        }
        return true;
    }
    if(!wall_bound(a)){wall.actor=0;let_go=a;return false;}
    call(0x2a302c,a,0x20000000,0,0);
    wall_handoff(a);
    if(!wall_bound(a))return false;
    typedef Word (__attribute__((pcs("aapcs-vfp"))) *Top)(Word,Word,Word,float,float);
    if(((Top)(uintptr_t)(base+0x2a8384))(a,0,0,180.f,60.f)==1){
        TRACE("[hh] wall crest=%u",wall.phase->node);
        if(wall_bound(a))start_crest(a);
        wall.actor=0;let_go=a;return false;
    }
    wall_handoff(a);
    if(!wall_bound(a)||!vine_surface(a)){wall.actor=0;return false;}
    return run_step(a,out);
}
