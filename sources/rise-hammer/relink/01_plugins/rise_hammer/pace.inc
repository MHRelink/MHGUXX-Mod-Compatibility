/* Bank 50 locomotion. GU still owns group 2, the emergency dive
   decision, regeneration, collision and stamina modifiers. */
#include "pace_rules.h"
static bool pace_blocked(void){
    return quest_ended||forge_graphics_isMenuOpen()||menu_open();
}
static unsigned pace_clip(unsigned mid){
    return mid>=2000&&mid-2000<ARRAY_SIZE(pace_clips)?pace_clips[mid-2000]:0;
}
static float pace_delta(Word a){
    float dt=F(a,0x1c);
    return dt>0.f&&dt<=6.f?dt:0.f;
}
static struct Pace {
    Word actor,bank;
    unsigned area,mid,cell,paid;
    float dash,prior;
    unsigned start_angle;
    Word bound_ptr;
    unsigned bound_action;
    struct FloorSite site;
} pace;
static Call native_fee,native_push;
static struct WalkOrigin {Word actor;uint16_t yaw;unsigned area;struct FloorSite site;} walk_origin;
/* Active only while dispatching the receiving GU action. The carrier
   has to accept that exact request before its first bind can consume it. */
static struct PaceJoin {
    Word actor,pool;
    unsigned area,n,cell;
    const struct FieldRoute *route;
} landing_run;
static bool pace_stance(Word a){
    return !active&&!(B(a,0x2749)&1)&&!B(a,0x2505)&&
           H(a,0x2506)==2&&!B(a,0x31e0);
}
static bool pace_owner(Word a){
    return !active&&!action_locked(a)&&pace_stance(a);
}
static Word pace_ptr(unsigned cell){return U(bank,8+cell*4);}
/* The previous pose can supply foot and frame continuity while GU
   binds another action. It cannot own inputs, fees or movement for it. */
static unsigned pace_pose(Word a){
    if(!pace.mid||pace.actor!=a||pace.bank!=bank||!floor_owner(a,pace.area,&pace.site)||
       !pace_stance(a)||H(a,0x4b4)!=0x500+pace.cell)return 0;
    unsigned clip=pace_clip(pace.mid);
    return clip&&same_motion(a,clip,pace.cell,pace.bound_ptr)?pace.mid:0;
}
static __attribute__((noinline)) unsigned pace_current(Word a){
    unsigned mid=pace_pose(a);
    return mid&&H(a,0x250a)==pace.bound_action?mid:0;
}
/* All W02 clips share one alias ledger, including Hammer actions,
   wire moves, dives and posture blends. Never recycle a live slot. */
static unsigned pace_cell(Word a,unsigned mid){
    unsigned clip=pace_clip(mid);
    if(!clip||motid[clip]!=mid)return 0;
    return bind_slot(slots[clip],motion_source(a,clip));
}
static bool pace_owns_hold;
static void sprint_recovery(Word a,bool stop,unsigned old){
    if(stop){
        if(!(B(a,0x2749)&2)){
            call(0x2a25a8,a,1,0,0);
            pace_owns_hold=true;
        }
    }else{
        if(old&&pace_owns_hold&&(B(a,0x2749)&2))call(0x2a25f0,a,1,0,0);
        pace_owns_hold=false;
    }
}
static void release_pace_hold(Word a){
    bool mine=pace_owns_hold&&pace.actor==a&&pace.bank==bank&&pace.mid&&
        H(a,0x2506)==2&&H(a,0x250a)==pace.bound_action&&
        recovery_carrier(a,pace.cell,pace.bound_ptr);
    sprint_recovery(a,false,mine);
}
static bool pace_run(unsigned mid){return mid>=2011&&mid<=2013;}
static bool pace_dash(unsigned mid){return mid==2038||mid==2122;}
static bool pace_loop(unsigned mid){return pace_run(mid)||pace_dash(mid)||mid==2029;}
static bool pace_roll_exit(unsigned mid){return mid==2022||mid==2020;}
static unsigned pace_family(unsigned mid){
    if(mid>=2005&&mid<=2010)return (mid-2005)/3;
    if(mid>=2023&&mid<=2028)return 2+(mid-2023)/3;
    return 4;
}
static unsigned pace_start(int angle,bool walk,unsigned *magnitude){
    uint16_t turn=(uint16_t)angle;
    bool right=walk?(!turn||turn>=32768):(turn>32768&&turn<=57344);
    unsigned size=angle<0?-angle:angle;
    if(!right&&turn>32768)size=0;
    *magnitude=size;
    return (walk?2023u:2005u)+(right?3u:0u)+(size>=24576?2u:size>=8192?1u:0u);
}
static float pace_rate(unsigned mid){
    if(mid==2038||mid==2041)return 1.25f;
    if(mid==2122)return 1.35f;
    return 1.f;
}
static bool pace_sprint(unsigned n){return n==2||n==15||n==13;}
static bool sprint_locks(unsigned n,unsigned mid){
    return (pace_sprint(n)&&pace_dash(mid))||(n==11&&mid==2117);
}
#include "pace_ground.inc"
static void retire_run(Word a){
    if(pace_owns_hold&&pace.actor==a&&floor_owner(a,pace.area,&pace.site)&&pace_stance(a))
        release_pace_hold(a);
    pace_owns_hold=false;
    pace.actor=pace.mid=pace.start_angle=0;
    pace.dash=0.f;terrain.actor=0;
}
static unsigned pace_stride(unsigned n){
    return n==13?2122:pace_sprint(n)?2038:(n==9||!n)?2029:2011;
}
static bool light_axis(Word a){
    unsigned mag=H(a,0x1410);
    return mag>=50&&mag<110;
}
static bool pace_select(Word a,unsigned n,unsigned mot,unsigned *mid,float *first,unsigned *mix,unsigned *turn){
    unsigned old=pace_pose(a),family=pace_family(old);
    float f=F(a,0x500);
    bool light=(!n&&mot==3002)||(n==9&&mot==49)||(n==1&&mot==3&&light_axis(a));
    bool stride=(n==1||n==2||n==12||n==15||n==5)&&(mot==3||mot==4);
    if(!stride&&!light&&!(n==4&&mot==42)&&!(n==13&&mot==38)&&
       !(n==11&&mot==39)&&!(n==3&&mot==30&&old))return false;
    *first=0;*mix=10;*turn=0;
    if(landing_run.route&&landing_run.actor==a&&landing_run.pool==bank&&landing_run.n==n&&
       landing_run.area==B(a,0x1054)&&landing_run.cell==H(a,0x4b4)&&(stride||light)){
        const struct FieldRoute *edge=landing_run.route;
        landing_run.route=0;
        *first=edge->entry;*mix=edge->blend;
        if(edge->to==1889||edge->to==1890)*mid=edge->to==1889?2022:2020;
        else *mid=edge->to==1906?2038:2011;
        return true;
    }
    if(n==3){
        if(pace_dash(old))*mid=f>=26?2039:2040;
        else if(old==2029||old==2082||old==2083||family==2||family==3)
            *mid=old==2082||(old!=2083&&f>=36)?2031:2030;
        else *mid=2014;
    }else if(n==11){
        *mid=2117;
        if(pace_dash(old))*first=f*2;
    }else if(n==13){
        *mid=2122;
        if(pace_run(old)||pace_dash(old))*first=f;
    }else if(light&&(pace_run(old)||pace_dash(old))){
        *mid=f>=26?2082:2083;*mix=20;
    }else if(n!=4&&(pace_roll_exit(old)||old==2016||old==2041)){
        *mid=old;*first=f;*mix=0;
    }else if(n!=4&&pace_loop(old)){
        *mid=pace_stride(n);
        *first=old==2029&&*mid!=2029?f*(51.f/71.f):f;
    }else if(mot==4){
        *mid=pace_stride(n);
        if(family<4){*first=field_starts[family].entry;*mix=field_starts[family].blend;}
        else if(old==2117)*first=f*.5f;
    }else if(family<4){
        *mid=old;*first=f;*mix=0;
        *turn=pace.start_angle;
    }else{
        /* +2E67E4 has already snapped GU's yaw to its requested
           direction when the backward start asks for motion 42. */
        uint16_t from=n==4&&walk_origin.actor==a&&same_floor_site(a,walk_origin.area,&walk_origin.site)?
            walk_origin.yaw:H(a,0xfec);
        int angle=(int16_t)(intent(a,false)-from);
        if(n==4&&!back(angle))angle=-32768;
        *mid=pace_start(angle,light,turn);
        *mix=8;
    }
    return true;
}
static bool pace_bind(Word a,unsigned mid,float first,unsigned mix,Word flags,Word *result,unsigned turn){
    unsigned cell=pace_cell(a,mid);
    if(!cell)return false;
    unsigned n=H(a,0x250a),old=pace_pose(a);
    unsigned clip=pace_clip(mid),length=lengths[clip]-1,area=B(a,0x1054);
    struct FloorSite site=floor_site(a,U(base,0x21270e0));
    Word ptr=pace_ptr(cell);
    if(!(first>=0.f&&first<length))first=0;
    float rate=ground_rate(a,mid);
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    Word rc=native(a,0,5000+cell,(flags&~0x81u)|(mix?0x81u:0u),mix>2?mix-2.f:0.f,first,rate);
    if(result)*result=rc;
    if(!floor_owner(a,area,&site)||!pace_stance(a)||H(a,0x250a)!=n||H(a,0x4b4)!=0x500+cell||
       !same_motion(a,clip,cell,ptr)){
        retire_run(a);
        return true;
    }
    if(!pace_dash(mid)||!pace_dash(old))pace.dash=0;
    pace.actor=a;pace.bank=bank;pace.area=area;pace.site=site;
    pace.mid=mid;pace.cell=cell;pace.prior=first;pace.bound_ptr=ptr;
    pace.bound_action=n;
    pace.start_angle=turn;
    sprint_recovery(a,sprint_locks(n,mid),old);
    if((pace_family(mid)<4||mid==2016||mid==2041)&&H(a,0x1410)>=50)face(a,intent(a,false));
    if((n==1||n==2||n==12||n==15)&&pace_loop(mid)&&B(a,5)==1)B(a,5)=2;
    F(a,0x14b0)=F(a,0x14b4)=F(a,0x50c)=rate;
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] pace=%u old=%u n=%u cell=%u first100=%d mix=%u turn=%u",mid,old,n,cell,(int)(first*100),mix,turn);
#endif
    return true;
}
static bool pace_play(Word a,unsigned mid,float first,unsigned mix,Word flags,Word *result){
    return pace_bind(a,mid,first,mix,flags,result,0);
}
static void pace_after(Word a,unsigned before,const struct WalkOrigin *origin){
    unsigned mid=pace_current(a);
    if(!mid||!same_floor_site(a,origin->area,&origin->site)||pace_blocked())return;
    unsigned n=H(a,0x250a);
    if(pace_loop(mid)&&mid!=2029&&mid==before&&H(a,0x1410)>=50&&
       (n==1||n==2||n==15)&&back((int16_t)(intent(a,false)-origin->yaw))){
        if(pace_play(a,pace_run(mid)?2016:2041,0,10,0,0))return;
    }
    float rate=ground_rate(a,mid);
    /* GU sets +14B0 after the two-layer escape motion. Keep the
       base rate here and let GU apply its other status multipliers. */
    if(F(a,0x14b0)!=rate||F(a,0x14b4)!=rate){
        F(a,0x14b0)=F(a,0x14b4)=rate;
        F(a,0x50c)=rate;
    }
}
static void pace_step(Word a,float dt){
    unsigned mid=pace_current(a);
    if(!mid){retire_run(a);return;}
    if(pace_blocked())return;
    terrain_tick(a,mid,dt);
    unsigned n=H(a,0x250a),family=pace_family(mid);
    float frame=F(a,0x500),prior=pace.prior;
    float f=frame+F(a,0x50c)*dt;
    pace.prior=frame;
    /* GU may keep its run action through a change in stick magnitude.
       W02 leaves the run on the next planted foot (1903 -> 1904/5).
       Keep the carrier and only replace our owned motion. */
    if(n==1&&light_axis(a)&&pace_run(mid)){
        if(frame<prior||frame==0.f)pace_play(a,2083,0,20,0,0);
        else if(prior<26.f&&frame>=26.f)pace_play(a,2082,0,20,0,0);
        return;
    }
    if(n==1&&H(a,0x1410)>=110&&(mid==2029||mid==2082||mid==2083)){
        pace_play(a,2011,0,10,0,0);
        return;
    }
    if(pace_roll_exit(mid)){
        if(f<lengths[pace_clip(mid)]-1)return;
        unsigned gate=mid==2022?5:6;
        pace_play(a,pace_stride(n),field_starts[gate].entry,field_starts[gate].blend,0,0);
    }else if(family<4){
        /* GU 2/4 observes MOT42 ending at +2E6808 before dispatching
           2/5. Switching to a loop a tick early adds an extra stride. */
        if(n==4)return;
        if(family>=2&&pace_sprint(n)){
            if(f>=30)pace_play(a,pace_stride(n),26,20,0,0);
            return;
        }
        if(f<field_starts[family].end)return;
        if(n==1&&family>=2&&light_axis(a)){
            pace_play(a,2029,field_starts[family].entry,field_starts[family].blend,0,0);
            return;
        }
        pace_play(a,pace_stride(n),field_starts[family].entry,field_starts[family].blend,0,0);
    }else if(mid==2016||mid==2041||mid==2082||mid==2083){
        unsigned i=mid==2016?4:mid==2041?7:(mid-2082)+8+(pace_sprint(n)?2:0);
        if(f<(field_starts[i].end?field_starts[i].end:lengths[pace_clip(mid)]-1))return;
        pace_play(a,i>=8?2029:pace_stride(n),field_starts[i].entry,field_starts[i].blend,0,0);
    }
}
/* The converted W02 motion stores dense keys at 60 Hz. Each key
   is xyz followed by a 1-frame duration (zero for the last one). */
static float pace_axis(Word keys,float frame,unsigned end){
    unsigned k=(unsigned)frame;
    float v=F(keys,k*16);
    return k==end?v:v+(F(keys,k*16+16)-v)*(frame-k);
}
static float step_axis(Word keys,float last,float now,unsigned end,bool wrap){
    float delta=pace_axis(keys,now,end)-pace_axis(keys,last,end);
    return wrap?delta+pace_axis(keys,end,end)-pace_axis(keys,0.f,end):delta;
}
static void pace_root(Word a){
    if(!a||a!=owner||(pace.mid!=2011&&!pace_dash(pace.mid)&&!pace.start_angle))return;
    unsigned mid=pace_current(a);
    if(!mid||pace_blocked())return;
    bool dash=pace_dash(mid)&&pace_sprint(H(a,0x250a));
    struct MotionPair mix;
    bool mixed=terrain_pair(a,mid,&mix);
    if(!dash&&!mixed)return;
    unsigned end=mixed?mix.end:51;
    float dt=pace_delta(a);
    if(!dt)return;
    float frames=pace.dash;
    if(dash&&frames<344.f)pace.dash+=dt;
    if(B(a,0x2ed4))return;
    Word row=U(a,0x590),motion=pace_ptr(pace.cell);
    if(!row||U(motion,0)!=row||U(motion,8)!=end+1||B(row,0)!=3||B(row,1)!=4||
       U(row,8)!=(end+1)*16||!U(row,12))return;
    Word keys=U(row,12);
    float last=F(a,0x500),now=F(a,0x514);
    if(!(last>=0.f&&last<=end&&now>=0.f&&now<=end))return;
    bool wrap=end==51&&now<last&&(H(a,0x4b6)&4);
    float step=now-last+(wrap?end:0.f);
    if(!(step>0.f&&step<=dt*2.5f))return;
    float dz=step_axis(keys+8,last,now,end,wrap);
    if(!(dz>-20.f*step&&dz<20.f*step))return;
    float advance=dz;
    if(mixed&&row==mix.base){
        bool lower=row==mix.first;
        Word other=U(lower?mix.second:mix.first,12);
        float weight=lower?mix.weight:1.f-mix.weight;
        float second=step_axis(other+8,last,now,end,wrap);
        if(second>-20.f*step&&second<20.f*step){
            advance+=(second-dz)*weight;
            /* Grade leaves differ laterally too. Evaluate the same
               wrapped time range as Z, including the last planting foot. */
            float dx=step_axis(keys,last,now,end,wrap);
            float sx=step_axis(other,last,now,end,wrap);
            if(!(dx>-20.f*step&&dx<20.f*step&&sx>-20.f*step&&sx<20.f*step))return;
            F(a,0x560)-=(sx-dx)*weight;
#ifdef HM_TRACE_CLOCKS
            if(end!=51)terrain.steps++;
            else terrain.roots++;
#endif
        }
    }
    float gain=0;
    if(dash){
        gain=frames<30.f?.30f*frames/30.f:.30f;
        if(frames>300.f)gain+=.22f*(frames<344.f?(frames-300.f)/44.f:1.f);
    }
    /* +568 is the previous absolute root sample. Offset only this
       step. Scaling the sample itself would accumulate across a loop. */
    F(a,0x568)-=advance*(1.f+gain)-dz;
}
static Word pace_charge(Word a,Word b,Word c,Word d){
    unsigned mid=pace_current(a),n=0,fee=0;
    if(mid&&!pace_blocked()){
        n=H(a,0x250a);
        if(n==13)fee=12;
        else if(n==11&&mid==2117)fee=2;
        else if((n==2||n==15)&&pace_dash(mid)){
            Word enemies=U(base,0x1851fe0);
            fee=enemies&&call(0x66f5c,enemies,a,0,0)==1?8:2;
        }else if(!pace_sprint(n))n=0;
        fee=pace_debit(&pace.paid,fee);
    }
    return native_fee(a,n,fee,0);
}
static Word pace_advance(Word a,Word b,Word c,Word d){
    unsigned n=pace_current(a)&&!pace_blocked()?H(a,0x250a):0;
    return native_push(a,n,0,0);
}
/* GU 2/13 restores LR before tail-branching to +28015c. The host
   matches this one return site, including when the DLL is relocated. */
__attribute__((noinline,noclone,naked))
static Word dispatch_walk(Word a,Word b,Word c,Word d,Word target){
    __asm__("push {r4,lr}\nldr r4,[sp,#8]\nblx r4\n.local hm_walk_back\nhm_walk_back:\npop {r4,pc}");
}
static bool install_pace(void){
    if(!morph_weapon_entry(0x2a5ce4,0xe92d4830,0xed2d8b06)||
       !morph_weapon_entry(0x28015c,0xe92d4010,0xed2d8b10)||
       !morph_weapon_entry(0x66f5c,0xe92d4ff0,0xe24dd004)||
       U(base,0x2e7358)!=0xebfefa61||U(base,0x2e77bc)!=0xebfef948||
       U(base,0x2e6958)!=0xebfefce1||U(base,0x2e7364)!=0xebfe637c||
       U(base,0x2e7820)!=0xebfe624d||U(base,0x2e7864)!=0xebfe623c||
       U(base,0x2e693c)!=0xebfefe54||U(base,0x2e6b20)!=0xebfefddb||
       U(base,0x2a62e4)!=0xeafffe7e||U(base,0x2e6b94)!=0xeafe6570)return false;
    forge_hook_create((void*)(base+0x2a5ce4),(void*)pace_charge,(void**)&native_fee);
    forge_hook_create((void*)(base+0x28015c),(void*)pace_advance,(void**)&native_push);
    return native_fee&&native_push;
}
static bool run_bind(Word a,Word motion,Word flags,Word *result){
    if(!pace_owner(a)||pace_blocked())return false;
    unsigned mid,mix,angle;
    float first;
    if(!pace_select(a,H(a,0x250a),motion,&mid,&first,&mix,&angle))return false;
    return pace_bind(a,mid,first,mix,flags,result,angle);
}
static Word run_walk(Word a,Word b,Word c,Word d){
    unsigned old=pace_current(a);
    uint16_t heading=H(a,0xfec);
    struct WalkOrigin saved=walk_origin;
    struct WalkOrigin origin={a,heading,B(a,0x1054),floor_site(a,U(base,0x21270e0))};
    walk_origin=origin;
    Word result=dispatch_walk(a,b,c,d,base+0x2e5810);
    walk_origin=saved;
    if(a==owner)pace_after(a,old,&origin);
    return result;
}
static __attribute__((noinline)) void resume_run(Word a){
    pace.paid=0;
    if(pace.actor)pace_step(a,pace_delta(a));
}
