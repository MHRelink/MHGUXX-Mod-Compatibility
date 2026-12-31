/* W13, Bank 50. GU selects the ground action and decides when the actor
   is escaping. Only substitute an owned Bank 0 clip on group 2. */
#include "../rise_hunting_horn/pace_rules.h"
static struct {
    Word actor,source,clip;
    unsigned area,cell,mid,paid,start_angle;
    float dash,prior;
} stride;
static Call stride_cost_next,stride_push_next,stride_root_next;
static struct {
    Word actor;
    unsigned mid,key,deny,area,heading,gate;
    float left;
} stride_edge;
static bool stride_owner(Word a){
    if(!a||a!=owner||!bank||active||ig_locked(a)||drawn(a)||
       H(a,0x2506)!=2||B(a,0x2505)||B(a,0x1054)==0xff||(int16_t)H(a,0x13d6)<=0||
       U(a,0)!=base+VT||U(a,0x13c8)||B(a,0x31e0))return false;
    Word eq=U(a,0x13c4),res=U(a,0xf18);
    return eq&&B(eq,0x4d4)==13&&!B(eq,0x4d9)&&res&&U(res,0x64)==bank&&H(bank,6)==BANK_COUNT;
}
static unsigned stride_mid(Word a){
    if(!stride.mid||a!=stride.actor||!stride_owner(a)||stride.source!=bank||
       B(a,0x1054)!=stride.area||H(a,0x4b4)!=0x500+stride.cell)return 0;
    unsigned idx=clip_id(stride.mid)-1;
    if(idx>=CLIP_COUNT||!stride.clip||U(bank,8+4*stride.cell)!=stride.clip||
       U(bank,8+4*slot[idx])!=stride.clip||U(stride.clip,8)!=length[idx])return 0;
    return stride.mid;
}
static void stride_unpose(Word a);
static void stride_reset(Word current){
    stride_unpose(current);
    if(current&&current==owner&&U(current,0)==base+VT&&bank&&
       U(current,0xf18)&&U(U(current,0xf18),0x64)==bank&&H(bank,6)==BANK_COUNT){
        for(unsigned i=0;i<3;i++){
            unsigned cell=i+6;
            if(!proxy[i]||H(current,0x4b4)==0x500+cell)continue;
            if(U(bank,8+cell*4)==proxy[i])U(bank,8+cell*4)=0;
            proxy[i]=0;
        }
    }
    stride.mid=stride.actor=stride.paid=stride.start_angle=0;stride.dash=0;
    stride_edge.key=stride_edge.deny=0;
}
static bool striding(unsigned m){return m>=2011&&m<=2013;}
static bool rushing(unsigned m){return m==2038||m==2122;}
static bool stride_loop(unsigned m){return striding(m)||rushing(m)||m==2029;}
static bool stride_fast(unsigned n){return n==2||n==15||n==13;}
static float stride_rate(unsigned m){return m==2122?1.35f:(m==2038||m==2041)?1.25f:1.f;}
static unsigned stride_group(unsigned m){
    if(m>=2005&&m<=2010)return (m-2005)/3;
    if(m>=2023&&m<=2028)return 2+(m-2023)/3;
    return 4;
}
#include "w13_terrain.inc"
static void stride_unpose(Word a){
    unpose(a);terrain.actor=0;terrain.angle=terrain.side=0;
}
static bool stride_light(Word a){
    unsigned v=H(a,0x1410);
    return v>=50&&v<110;
}
static bool stride_recover(unsigned m){return m==2022||m==2020;}
static unsigned stride_default(unsigned n){
    return n==13?2122:stride_fast(n)?2038:(n==9||n==0)?2029:2011;
}
static unsigned stride_turn(int angle,bool walk,unsigned *out){
    uint16_t turn=(uint16_t)angle;
    bool right=walk?(!turn||turn>=32768):(turn>32768&&turn<=57344);
    unsigned mag=angle<0?-angle:angle;
    if(!right&&turn>32768)mag=0;
    *out=mag;
    return (walk?2023u:2005u)+(right?3u:0u)+(mag>=24576?2u:mag>=8192);
}
static unsigned stride_entry(unsigned g){return g==0?26:g==2?36:0;}
/* Do not reinterpret a long-running R sprint as a fresh weapon chord.
   Keep the actual controller bits for GU's emergency-dive decision. */
static Word stride_keys(Word a,Word bits,bool moving){
    if(!moving||!(bits&R)||weapon_key()!=R||(bits&(ZL|ZR|0x100))||
       (bits&(X|A))==(X|A)||buttons.hold<=14.f||!stride_mid(a))return bits;
    unsigned n=H(a,0x250a);
    if(n==13||n==14)return bits;
    return bits&~R;
}
static bool stride_facing(Word a,unsigned m,float first,unsigned blend,Word flags,Word *out,unsigned angle){
    unsigned idx=clip_id(m)-1;
    if(idx>=CLIP_COUNT||!stride_owner(a))return false;
    Word ptr=clip_row(idx);
    if(!ptr)return false;
    unsigned old=stride_mid(a),cell=bind_slot(slot[idx]);
    if(!cell)return false;
    if(!(first>=0.f&&first<length[idx]-1))first=0;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    float rate=ground_rate(a,m);
    Word rc=native(a,0,5000+cell,(flags&~0x81u)|(blend?0x81u:0u),
                   blend>2?blend-2.f:0.f,first,rate);
    if(out)*out=rc;
    /* Once dispatched, never make a second native call on the same pass. */
    if(!stride_owner(a)||H(a,0x4b4)!=0x500+cell||U(bank,8+4*cell)!=ptr){
        stride.mid=0;stride.dash=0;return true;
    }
    if(!rushing(m)||!rushing(old))stride.dash=0;
    stride.actor=a;stride.source=bank;stride.area=B(a,0x1054);stride.mid=m;stride.cell=cell;stride.clip=ptr;
    stride.prior=first;stride.start_angle=angle;
    if((stride_group(m)<4||m==2016||m==2041)&&H(a,0x1410)>=50)face(a,intent(a,false));
    unsigned n=H(a,0x250a);
    if((n==1||n==2||n==12||n==15)&&stride_loop(m)&&B(a,5)==1)B(a,5)=2;
    F(a,0x14b0)=F(a,0x14b4)=F(a,0x50c)=rate;
#ifdef IG_FX_TRACE
    forge_log(1,"[ig] stride m=%u prev=%u n=%u cell=%u entry=%d mix=%u turn=%u",m,old,n,cell,(int)first,blend,angle);
#endif
    return true;
}
static bool stride_play(Word a,unsigned m,float first,unsigned blend,Word flags,Word *out){
    return stride_facing(a,m,first,blend,flags,out,0);
}
/* GU finishes a moving landing as 2/23 MOT16 -> 2/22 MOT4 -> 2/2.
   The middle action starts the loop once. No new motion is requested
   when it turns into the regular dash on the following tick. */
static bool stride_landed(Word a,Word flags,Word *out){
    if(!stride_owner(a)||blocked()||H(a,0x250a)!=22||H(a,0x1410)<50)return false;
    Word p=pad();
    if(!p||(U(p,0x1d0)&0x100))return false;
    bool fast=(U(p,0x1d0)&R)&&F(a,0x13e0)>0.f;
    return stride_play(a,fast?2038:2011,26.f,fast?20:0,flags,out);
}
#include "w13_joins.inc"
static struct StrideJoin {
    Word actor,pool,area,cell,n;
    const struct StrideRoute *route;
} resume;
static bool stride_join(Word a,float f,float end){
    if(!active||!bound(a)||drawn(a)||blocked()||air.live||B(a,0x2505)||
       B(a,0x31e0)||a!=owner||!bank||ig_locked(a))return false;
    unsigned mag=H(a,0x1410);
    if(mag<50||!buttons.valid||((buttons.bits|buttons.edge)&0x100))return false;
    bool fast=(buttons.bits&R)&&F(a,0x13e0)>0.f;
    for(unsigned i=0;i<ARRAY_SIZE(joins);i++){
        const struct StrideRoute *e=joins+i;
        if(e->from!=node)continue;
        if(e->key){
            if(f<e->begin||(e->key==1&&!fast)||(e->key==2&&mag<110)||
               ((e->key==3||e->key==6)&&mag>=110))continue;
        }else if(f<(e->cut?e->cut:end))continue;
        unsigned n=e->to==67?9:e->to==1850||e->to==1866?2:1;
        if(e->to!=67&&e->to!=68)face(a,intent(a,false));
#ifdef IG_FX_TRACE
        forge_log(1,"[ig] join src=%u to=%u f100=%u entry=%u mix=%u",node,e->to,(unsigned)(100*f),e->first,e->mix);
#endif
        /* A synchronous GU transition is the only consumer. A denied
           action or a switch of actor/bank must not prime the next bind. */
        struct StrideJoin prior=resume;
        resume=(struct StrideJoin){a,bank,B(a,0x1054),H(a,0x4b4),n,e};
        finish(a,2,n);
        resume=prior;
        return true;
    }
    return false;
}
static bool stride_bind(Word a,unsigned n,unsigned mot,Word flags,Word *rc){
    if(!stride_owner(a)||blocked())return false;
    unsigned old=stride_mid(a),g=stride_group(old),m=0,blend=10,angle=0;
    float f=F(a,0x500),first=0;
    bool light=(!n&&mot==3002)||(n==9&&mot==49)||(n==1&&mot==3&&stride_light(a));
    bool step=(n==1||n==2||n==12||n==15||n==5)&&(mot==3||mot==4);
    if((step||light)&&resume.route&&resume.actor==a&&resume.pool==bank&&resume.n==n&&
       resume.area==B(a,0x1054)&&resume.cell==H(a,0x4b4)){
        const struct StrideRoute *e=resume.route;
        resume.route=0;
        if(e->to==67||e->to==68)m=stride_turn((int16_t)(intent(a,false)-H(a,0xfec)),e->to==67,&angle);
        else m=e->to==1849?2022:e->to==1850?2020:e->to==1866?2038:2011;
        return stride_facing(a,m,e->first,e->mix,flags,rc,angle);
    }
    if(n==22&&mot==4&&H(a,0x4b4)==16)return stride_landed(a,flags,rc);
    if(n==3&&mot==30&&old){
        if(rushing(old))m=f>=26?2039:2040;
        else if(old==2029||old==2082||old==2083||g==2||g==3)
            m=(old==2082||(old!=2083&&f>=36))?2031:2030;
        else m=2014;
    }else if(n==11&&mot==39){
        m=2117;if(rushing(old))first=2*f;
    }else if(n!=4&&(step||light||(n==13&&mot==38))&&
             (old==2016||old==2041||stride_recover(old))&&f>=0.f&&f<length[clip_id(old)-1]-1){
        m=old;first=f;blend=0;
    }else if(n==13&&mot==38){
        m=2122;if(rushing(old)||striding(old))first=f;
    }else if(light&&(rushing(old)||striding(old))){
        m=f>=26?2082:2083;blend=20;
    }else if(step||light||(n==4&&mot==42)){
        if(n!=4&&stride_loop(old)){
            m=stride_default(n);first=(old==2029&&m!=2029)?f*51.f/71.f:f;
        }else if(mot==4){
            m=stride_default(n);
            if(g<4){first=stride_entry(g);blend=20;}
            else if(old==2117)first=f*.5f;
        }else if(g<4){
            m=old;first=f;blend=0;angle=stride.start_angle;
        }else{
            int turn=(int16_t)(intent(a,false)-H(a,0xfec));
            if(n==4&&turn>-24576&&turn<24576)turn=-32768;
            m=stride_turn(turn,light,&angle);blend=8;
        }
    }
    return m&&stride_facing(a,m,first,blend,flags,rc,angle);
}
static bool stride_waiting(Word a,unsigned m){
    if(!m||!stride_edge.key||a!=stride_edge.actor||stride_edge.area!=B(a,0x1054)||
       blocked()||buttons.pair||air.live)return false;
    return m==stride_edge.mid||(stride_edge.gate==20&&
           (m==2014||stride_group(m)<2||striding(m)||rushing(m)));
}
/* Return -1 to let GU keep walking, while allow() rejects just the
   early attack/roll. Never stall body movement to reserve a button. */
static int stride_input(Word a,Word bits,bool moving){
    unsigned m=stride_mid(a);
    if(!m||(bits&(ZL|ZR|0x100|weapon_key()))||buttons.pair||
       (buttons.edge&(A|Y))||blocked()){
        stride_edge.key=0;return 0;
    }
    unsigned key=buttons.edge&ROLL?ROLL:buttons.edge&X?X:0;
    if(key)stride_edge.key=0;
    if(stride_edge.key){
        if(!stride_waiting(a,m)){stride_edge.key=0;return 0;}
        if(m==stride_edge.mid?F(a,0x500)<stride_edge.gate:stride_edge.left>0)return -1;
        key=stride_edge.key;stride_edge.key=0;
        buttons.spent=true;
        if(key==X&&m==2014&&!moving){finish(a,1,1);return 1;}
        if(key==ROLL)return play_facing(a,5,stride_edge.heading,4)?1:-1;
        return play_facing(a,roundslash?4148:4050,stride_edge.heading,10)?1:-1;
    }
    if(!key||!moving)return 0;
    unsigned gate=0,pre=0;
    if(key==X&&stride_group(m)<2){gate=20;pre=18;}
    if(m==2016||m==2041||stride_recover(m)){
        if(key==X){gate=4;pre=4;}
        else {gate=m==2016?12:16;pre=m==2016?8:16;}
    }
    float f=F(a,0x500);
    if(!gate||!(f>=0.f&&f<gate))return 0;
    stride_edge.deny=key;
    buttons.spent=true;
    if(f>=gate-pre){
        stride_edge.actor=a;stride_edge.mid=m;stride_edge.key=key;
        stride_edge.heading=intent(a,false);stride_edge.area=B(a,0x1054);
        stride_edge.gate=gate;stride_edge.left=gate-f;
    }
    return -1;
}
static bool stride_reserved(Word a,unsigned g,unsigned n){
    if(!a||a!=owner||drawn(a)||active||blocked())return false;
    unsigned key=stride_edge.deny|stride_edge.key;
    return ((key&X)&&(g==16||g==32||(g==1&&n==1)))||
           ((key&ROLL)&&g==1&&n==6);
}
static void stride_tick(Word a,float dt){
    unsigned m=stride_mid(a);
    stride_edge.deny=0;
    if(stride_edge.key){
        if(!stride_waiting(a,m))stride_edge.key=0;
        else if(dt>0.f)stride_edge.left-=dt;
    }
    if(!m){terrain.actor=stride.mid=stride.start_angle=0;stride.dash=0;return;}
    if(blocked()||!(dt>0))return;
    terrain_tick(a,m,dt);
#ifdef IG_FX_TRACE
    static unsigned report;
    unsigned samples=terrain.evaluated[0]+terrain.evaluated[1]+terrain.start[0]+terrain.start[1]+terrain.refused;
    if(samples&&(!report||samples-report>=12)){
        report=samples;
        forge_log(1,"[ig] terrain m=%u angle=%d slope=%d pose=%u,%u turn=%u,%u roots=%u,%u refused=%u mask=%x joints=%u",
            m,(int)(1000*terrain.angle),(int)(1000*terrain.side),terrain.evaluated[0],terrain.evaluated[1],
            terrain.start[0],terrain.start[1],terrain.roots,terrain.steps,terrain.refused,terrain.mask,terrain.joints);
    }
#endif
    unsigned g=stride_group(m),n=H(a,0x250a);
    float frame=F(a,0x500),prior=stride.prior,f=frame+F(a,0x50c)*dt;
    stride.prior=frame;
    if(n==1&&stride_light(a)&&striding(m)){
        if(frame<prior||!frame)stride_play(a,2083,0,20,0,0);
        else if(prior<26.f&&frame>=26.f)stride_play(a,2082,0,20,0,0);
        return;
    }
    if(n==1&&H(a,0x1410)>=110&&(m==2029||m==2082||m==2083)){
        stride_play(a,2011,0,10,0,0);
        return;
    }
    if(stride_recover(m)){
        if(f>=length[clip_id(m)-1]-1)stride_play(a,stride_default(n),m==2020?26:0,m==2020?0:10,0,0);
        return;
    }
    if(g<4&&n!=4){
        if(g>=2&&stride_fast(n)){
            if(f>=30)stride_play(a,stride_default(n),26,20,0,0);
        }else if(f>=(g<2?30:40)){
            stride_play(a,n==1&&g>=2&&stride_light(a)?2029:stride_default(n),stride_entry(g),20,0,0);
        }
        return;
    }
    if((m==2016||m==2041||m==2082||m==2083)&&f>=length[clip_id(m)-1]-1){
        bool brake=m==2082||m==2083;
        stride_play(a,brake?2029:stride_default(n),m==2083?36.f:0.f,brake?10:0,0,0);
    }
}
static void stride_after(Word a,unsigned before,uint16_t yaw){
    unsigned m=stride_mid(a);
    if(!m||blocked())return;
    unsigned n=H(a,0x250a);
    if((striding(m)||rushing(m))&&m==before&&H(a,0x1410)>=50&&(n==1||n==2||n==15)){
        int turn=(int16_t)(intent(a,false)-yaw);
        if((turn>=24576||turn<=-24576)&&stride_play(a,rushing(m)?2041:2016,0,10,0,0))return;
    }
    float rate=ground_rate(a,m);
    if(F(a,0x14b0)!=rate||F(a,0x14b4)!=rate)F(a,0x14b0)=F(a,0x14b4)=F(a,0x50c)=rate;
}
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
    if(!a||a!=owner||(stride.mid!=2011&&!rushing(stride.mid)&&!stride.start_angle))return;
    unsigned mid=stride_mid(a);
    if(!mid||blocked())return;
    bool dash=rushing(mid)&&stride_fast(H(a,0x250a));
    struct MotionPair mix;
    bool mixed=terrain_pair(a,mid,&mix);
    if(!dash&&!mixed)return;
    unsigned end=mixed?mix.end:51;
    float dt=delta(a);
    if(!(dt>0.f&&dt<=6.f))return;
    float frames=stride.dash;
    if(dash&&frames<344.f)stride.dash+=dt;
    if(B(a,0x2ed4)||(U(a,0x4bc)&1u))return;
    Word row=U(a,0x590),motion=pace_ptr(stride.cell);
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
#ifdef IG_FX_TRACE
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
#include "w13_drawn.inc"
#include "w13_roll.inc"
static Word stride_root(Word a,Word b,Word c,Word d){
    gait_root(a);
    extend_roll(a);
    pace_root(a);
    return stride_root_next(a,b,c,d);
}
static Word stride_charge(Word a,Word b,Word c,Word d){
    unsigned m=stride_mid(a),n=0,cost=0;
    if(m&&!blocked()){
        n=H(a,0x250a);
        if(n==13)cost=12;
        else if(n==11&&m==2117)cost=2;
        else if((n==2||n==15)&&rushing(m)){
            Word enemies=U(base,0x1851fe0);
            cost=enemies&&call(0x66f5c,enemies,a,0,0)==1?8:2;
        }else if(!stride_fast(n))n=0;
        cost=pace_debit(&stride.paid,cost);
    }
    return stride_cost_next(a,n,cost,0);
}
static Word stride_push(Word a,Word b,Word c,Word d){
    return stride_push_next(a,stride_mid(a)&&!blocked()?H(a,0x250a):0,0,0);
}
__attribute__((noinline,noclone,naked))
static Word stride_dispatch(Word a,Word b,Word c,Word d,Word target){
    __asm__("push {r4,lr}\nldr r4,[sp,#8]\nblx r4\n.local w13_walk_back\nw13_walk_back:\npop {r4,pc}");
}
static bool stride_install(void){
    if(!morph_weapon_entry(0x2a5ce4,0xe92d4830,0xed2d8b06)||
       !morph_weapon_entry(0x28015c,0xe92d4010,0xed2d8b10)||
       !morph_weapon_entry(0x66f5c,0xe92d4ff0,0xe24dd004)||
       !morph_weapon_entry(0x954a68,0xe92d4ff0,0xe24dd004)||U(base,0x951a24)!=0xeb000c0f||
       U(base,0x2e7358)!=0xebfefa61||U(base,0x2e77bc)!=0xebfef948||
       U(base,0x2e6958)!=0xebfefce1||U(base,0x2e7364)!=0xebfe637c||
       U(base,0x2e7820)!=0xebfe624d||U(base,0x2e7864)!=0xebfe623c||
       U(base,0x2e693c)!=0xebfefe54||U(base,0x2e6b20)!=0xebfefddb||
       U(base,0x2a62e4)!=0xeafffe7e||U(base,0x2e6b94)!=0xeafe6570)return false;
    forge_hook_create((void*)(base+0x954a68),(void*)stride_root,(void**)&stride_root_next);
    forge_hook_create((void*)(base+0x2a5ce4),(void*)stride_charge,(void**)&stride_cost_next);
    forge_hook_create((void*)(base+0x28015c),(void*)stride_push,(void**)&stride_push_next);
    return stride_root_next&&stride_cost_next&&stride_push_next&&install_terrain();
}
