/* Bank 50 locomotion. GU still owns group 2, the emergency dive
   decision, regeneration, collision and stamina modifiers. */
#include "pace_rules.h"
#ifdef HH_TRACE
/* The isolated trial driver sends full-scale axes. Its "tilt"
   command limits only their magnitude on this local test actor. */
static volatile Word pace_tilt;
static void trace_axis(Word a){
    if(a&&a==owner&&!active&&!action_locked(a)&&!B(a,0x2505)&&
       !drawn(a)&&pace_tilt&&pace_tilt<128&&H(a,0x1410)>pace_tilt)
        H(a,0x1410)=pace_tilt;
}
#else
#define trace_axis(a) ((void)0)
#endif
static struct Pace {
    Word actor,bank;
    unsigned area,mid,cell,paid;
    float dash,prior;
    unsigned start_angle;
    struct MotionStamp motion;
    float rate;
    Word anim;
} pace;
static struct {
    Word bank,ptr[ARRAY_SIZE(field_aliases)];
    unsigned next;
} pace_map;
static Call native_fee,native_push;
static struct WalkOrigin {Word actor;uint16_t yaw;} walk_origin;
/* Active only while dispatching the receiving GU action. The carrier
   has to accept that exact request before its first bind can consume it. */
static struct PaceJoin {
    Word actor,pool;
    unsigned area,n,cell;
    const struct PaceRoute *route;
} pace_join;
static bool pace_owner(Word a){
    if(!a||a!=owner||!bank||active||action_locked(a)||drawn(a)||
       B(a,0x2505)||B(a,0x1054)==0xff||!H(a,0x13d6)||U(a,0)!=base+VT||
       H(a,0x2506)!=2||U(a,0x13c8)||B(a,0x31e0))return false;
    Word eq=U(a,0x13c4),res=U(a,0xf18);
    return eq&&B(eq,0x4d4)==12&&!B(eq,0x4d9)&&res&&U(res,0x64)==bank&&H(bank,6)==BANK_COUNT;
}
static Word pace_ptr(unsigned cell){return U(bank,8+cell*4);}
static unsigned pace_current(Word a){
    if(!pace.mid||pace.actor!=a||pace.bank!=bank||!pace_owner(a)||pace.anim!=U(a,0xf18)||
       pace.area!=B(a,0x1054)||H(a,0x4b4)!=0x500+pace.cell)return 0;
    unsigned clip=clip_for[pace.mid];
    if(!clip_ready(a,clip))return 0;
    Word ptr=pace_ptr(pace.cell);
    return ptr&&!(ptr&3u)&&ptr==pace_ptr(slots[clip])&&U(ptr,8)==lengths[clip]?pace.mid:0;
}
/* Only three explicitly empty cells in our own W12 bank. Preserve
   the outgoing and blending tracks. A foreign pointer is never ours. */
static unsigned pace_cell(Word a,unsigned mid){
    unsigned clip=clip_for[mid],slot=slots[clip];
    if(!clip_ready(a,clip))return 0;
    Word ptr=pace_ptr(slot);
    if(!ptr||(ptr&3u)||U(ptr,8)!=lengths[clip])return 0;
    if(slot<256)return slot;
    if(pace_map.bank!=bank){
        pace_map.bank=bank;pace_map.next=0;
        for(unsigned i=0;i<ARRAY_SIZE(field_aliases);i++)pace_map.ptr[i]=0;
    }
    for(unsigned i=0;i<ARRAY_SIZE(field_aliases);i++){
        unsigned j=pace_map.next;
        pace_map.next=(j+1)%ARRAY_SIZE(field_aliases);
        unsigned cell=field_aliases[j];
        Word cur=pace_ptr(cell);
        if(H(a,0x4b4)==0x500+cell||(cur&&cur!=pace_map.ptr[j]))continue;
        pace_map.ptr[j]=ptr;
        U(bank,8+4*cell)=ptr;
        return cell;
    }
    return 0;
}
static void leave_terrain(Word a);
static void pace_leave(Word live){
    leave_terrain(live);
    if(!active&&pace.actor==live&&pace.mid&&pace.bank==bank&&local_body(live)&&
       (!U(live,0x13c4)||U(live,0x13c4)==verified.equipment)&&!drawn(live)&&
       pace.anim==U(live,0xf18)&&same_motion(live,pace.motion)){
        if(F(live,0x50c)==pace.rate)F(live,0x50c)=1.f;
        if(F(live,0x14b0)==pace.rate)F(live,0x14b0)=1.f;
        if(F(live,0x14b4)==pace.rate)F(live,0x14b4)=1.f;
    }
    /* A resource may already have been destroyed. Never dereference
       yesterday's pool. Reuse the ledger on a same-bank re-entry. */
    if(live&&live==owner&&bank&&pace_map.bank==bank&&U(live,0xf18)&&
       U(U(live,0xf18),0x64)==bank&&H(bank,6)==BANK_COUNT){
        for(unsigned j=0;j<ARRAY_SIZE(field_aliases);j++){
            unsigned cell=field_aliases[j];
            if(0x500+cell==H(live,0x4b4)||!pace_map.ptr[j])continue;
            if(pace_ptr(cell)==pace_map.ptr[j])U(bank,8+4*cell)=0;
            pace_map.ptr[j]=0;
        }
    }
    pace.actor=pace.mid=pace.paid=pace.start_angle=0;pace.dash=0;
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
#include "terrain.inc"
static void leave_terrain(Word a){
    unpose(a);
    terrain.actor=0;terrain.angle=terrain.side=0;
}
static unsigned pace_stride(unsigned n){
    return n==13?2122:pace_sprint(n)?2038:(n==9||!n)?2029:2011;
}
static bool light_axis(Word a){
    unsigned mag=H(a,0x1410);
    return mag>=50&&mag<110;
}
static bool pace_select(Word a,unsigned n,unsigned mot,unsigned *mid,float *first,unsigned *mix,unsigned *turn){
    unsigned old=pace_current(a),family=pace_family(old);
    float f=F(a,0x500);
    bool light=(!n&&mot==3002)||(n==9&&mot==49)||(n==1&&mot==3&&light_axis(a));
    bool stride=(n==1||n==2||n==12||n==15||n==5)&&(mot==3||mot==4);
    if(!stride&&!light&&!(n==4&&mot==42)&&!(n==13&&mot==38)&&
       !(n==11&&mot==39)&&!(n==3&&mot==30&&old))return false;
    *first=0;*mix=10;*turn=0;
    if(pace_join.route&&pace_join.actor==a&&pace_join.pool==bank&&pace_join.n==n&&
       pace_join.area==B(a,0x1054)&&pace_join.cell==H(a,0x4b4)&&(stride||light)){
        const struct PaceRoute *edge=pace_join.route;
        pace_join.route=0;
        *first=edge->entry;*mix=edge->mix;
        if(edge->to==1827||edge->to==1828)*mid=edge->to==1827?2022:2020;
        else if(edge->to==67||edge->to==68)*mid=pace_start((int16_t)(intent(a,false)-H(a,0xfec)),edge->to==67,turn);
        else *mid=edge->to==1844?2038:2011;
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
        uint16_t from=n==4&&walk_origin.actor==a?walk_origin.yaw:H(a,0xfec);
        int angle=(int16_t)(intent(a,false)-from);
        if(n==4&&!reverse_gait(angle))angle=-32768;
        *mid=pace_start(angle,light,turn);
        *mix=8;
    }
    return true;
}
static bool pace_bind(Word a,unsigned mid,float first,unsigned mix,Word flags,Word *result,unsigned turn){
    Word anim=U(a,0xf18);
    unsigned cell=pace_cell(a,mid);
    if(!cell)return false;
    unsigned n=H(a,0x250a),old=pace_current(a);
    unsigned length=lengths[clip_for[mid]]-1;
    if(!(first>=0.f&&first<length))first=0;
    float rate=ground_rate(a,mid);
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    Word rc=native(a,0,5000+cell,(flags&~0x81u)|(mix?0x81u:0u),mix>2?mix-2.f:0.f,first,rate);
    if(anim!=U(a,0xf18)||H(a,0x4b4)!=0x500+cell)return false;
    if(result)*result=rc;
    if(!pace_dash(mid)||!pace_dash(old))pace.dash=0;
    pace.actor=a;pace.bank=bank;pace.anim=anim;pace.area=B(a,0x1054);
    pace.mid=mid;pace.cell=cell;pace.prior=first;
    pace.motion=motion_stamp(a);pace.rate=rate;
    pace.start_angle=turn;
    prevent_recovery(a,sprint_locks(n,mid));
    if((pace_family(mid)<4||mid==2016||mid==2041)&&H(a,0x1410)>=50)face(a,intent(a,false));
    if((n==1||n==2||n==12||n==15)&&pace_loop(mid)&&B(a,5)==1)B(a,5)=2;
    F(a,0x14b0)=F(a,0x14b4)=F(a,0x50c)=rate;
    TRACE("[hh] pace=%u old=%u n=%u cell=%u first100=%d mix=%u turn=%u",mid,old,n,cell,(int)(first*100),mix,turn);
    return true;
}
static bool pace_play(Word a,unsigned mid,float first,unsigned mix,Word flags,Word *result){
    return pace_bind(a,mid,first,mix,flags,result,0);
}
static void pace_after(Word a,unsigned before,uint16_t heading){
    unsigned mid=pace_current(a);
    if(!mid||blocked())return;
    unsigned n=H(a,0x250a);
    if(pace_loop(mid)&&mid!=2029&&mid==before&&H(a,0x1410)>=50&&
       (n==1||n==2||n==15)&&reverse_gait((int16_t)(intent(a,false)-heading))){
        if(pace_play(a,pace_run(mid)?2016:2041,0,10,0,0))return;
    }
    float rate=ground_rate(a,mid);
    /* GU sets +14B0 after the two-layer escape motion. Keep the
       base rate here and let GU apply its other status multipliers. */
    if(F(a,0x14b0)!=rate||F(a,0x14b4)!=rate){
        F(a,0x14b0)=F(a,0x14b4)=rate;
        F(a,0x50c)=rate;
        pace.rate=rate;pace.motion=motion_stamp(a);
    }
}
static void pace_step(Word a,float dt){
    unsigned mid=pace_current(a);
    if(!mid){pace.actor=pace.mid=pace.start_angle=0;pace.dash=0;terrain.actor=0;return;}
    if(blocked())return;
    terrain_tick(a,mid,dt);
    unsigned n=H(a,0x250a),family=pace_family(mid);
    float frame=F(a,0x500),prior=pace.prior;
    float f=frame+F(a,0x50c)*dt;
    pace.prior=frame;
    /* GU may keep its run action through a change in stick magnitude.
       W12 leaves the run on the next planted foot (1841 -> 1842/3).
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
        if(f<lengths[clip_for[mid]]-1)return;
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
        if(f<lengths[clip_for[mid]]-1)return;
        bool brake=mid==2082||mid==2083;
        pace_play(a,brake?2029:pace_stride(n),mid==2083?36.f:0.f,brake?10:0,0,0);
    }
}
/* The converted W12 motion stores dense keys at 60 Hz. Each key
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
    if(!mid||blocked())return;
    bool dash=pace_dash(mid)&&pace_sprint(H(a,0x250a));
    struct MotionPair mix;
    bool mixed=terrain_pair(a,mid,&mix);
    if(!dash&&!mixed)return;
    unsigned end=mixed?mix.end:51;
    float dt=delta(a);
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
            if(end!=51){
                float dx=step_axis(keys,last,now,end,false);
                float sx=step_axis(other,last,now,end,false);
                if(!(dx>-20.f*step&&dx<20.f*step&&sx>-20.f*step&&sx<20.f*step))return;
                F(a,0x560)-=(sx-dx)*weight;
#ifdef HH_TRACE
                terrain.steps++;
#endif
            }else terrain.roots++;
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
    if(mid&&!blocked()){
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
    unsigned n=pace_current(a)&&!blocked()?H(a,0x250a):0;
    return native_push(a,n,0,0);
}
/* GU 2/13 restores LR before tail-branching to +28015c. The host
   matches this one return site, including when the DLL is relocated. */
__attribute__((noinline,noclone,naked))
static Word dispatch_walk(Word a,Word b,Word c,Word d,Word target){
    __asm__("push {r4,lr}\nldr r4,[sp,#8]\nblx r4\n.local hh_walk_back\nhh_walk_back:\npop {r4,pc}");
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
