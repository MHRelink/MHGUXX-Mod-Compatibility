/* Native W12 handles the instrument via its private MSS keys. This path
 * owns wire, swap, Redirection and wall contacts in rise_hh_se.arc. */
struct AudioKey { uint16_t mot,frame; uint8_t request; };
#include "hh_se.h"
static struct {
    Word store,archive,requests,row;
    Word loop_actor,loop_equip,loop_manager,loop_bank,loop_channel;
    Word stop_hts;
    struct MotionStamp stop_motion;
    unsigned mid,index,area,last_refund,retry;
    float frame,return_in;
    bool loop,confirm,committed;
    Word loop_arc,loop_row;
} se;
static Word audio_rows(Word arc){
    if(!fx_ready(arc)||U(arc,0)!=base+0x1792808||U(arc,0x68)!=HH_SE_PARTS||
       !fx_match(arc,"arc/forge/rise_hh_se"))return 0;
    return U(arc,0x64);
}
static bool audio_requests(Word p){
    return fx_ready(p)&&U(p,0)==base+0x1794210&&U(p,0x68)==HH_SE_COUNT&&
           fx_match(p,"sound/se/forge/rise_hh/snd_hh");
}
static bool load_audio(void){
    Word store=U(base,0x2126a64);
    if(se.store!=store){
        se.store=store;
        se.archive=se.requests=0;
        se.retry=0;se.loop=false;
    }
    if(!store)return false;
    if(!se.archive){
        if(se.retry)return false;
        typedef Word (*Load)(Word,Word,const char*,Word);
        Word vt=U(store,0);
        if(!vt||!U(vt,0x30))return false;
        Load load=(Load)(uintptr_t)U(vt,0x30);
        se.archive=load(store,base+0x2124df0,"arc/forge/rise_hh_se",1);
        if(!se.archive){se.retry=60;return false;}
    }
    Word arc=se.archive;
    /* A live ARC can be between rows for one frame. Suppress this
       request only. Reuse the same typed ARC when it becomes ready. */
    unsigned total=HH_SE_PARTS;
    Word rows=audio_rows(arc);
    if(!rows)return false;
    if(se.requests&&se.row<total&&U(rows,4*se.row)==se.requests&&
       audio_requests(se.requests))return true;
    se.requests=0;
    for(unsigned i=0;i<total;i++){
        Word p=U(rows,4*i);
        if(!fx_ready(p))return false;
        if(U(p,0)!=base+0x1794210||!fx_match(p,"sound/se/forge/rise_hh/snd_hh"))continue;
        if(U(p,0x68)!=HH_SE_COUNT)return false;
        se.requests=p;se.row=i;
        TRACE("[hh] audio ready members=%u requests=%u",total,HH_SE_COUNT);
        return true;
    }
    return false;
}
static bool push_sound(Word a,unsigned request,Word manager,unsigned channel){
    /* +4ee980 enqueues a 36-byte record and retains the request bank.
       A full queue must not turn a missed stop into a permanent loop. */
    unsigned i=0;
    Word first=manager+0xec;
    while(i<64&&B(first,36*i))i++;
    if(i==64)return false;
    typedef void (*Issue)(Word,Word,Word,Word,Word,Word,Word);
    ((Issue)(uintptr_t)(base+0x4ee980))(manager,channel,se.requests,request,a,a+0x40,a);
    Word p=first+36*i;
    if(!B(p,0)||U(p,0x20)!=se.requests||U(p,0x10)!=request||U(p,0x14)!=a)return false;
    if(request==HH_SE_LOOP){
        se.loop_actor=a;se.loop_equip=U(a,0x13c4);se.loop_manager=manager;
        se.loop_bank=se.requests;se.loop_channel=channel;
        se.loop_arc=se.archive;se.loop_row=se.row;
        se.loop=true;se.stop_hts=0;
    }else if(request==HH_SE_STOP){se.loop=false;se.stop_hts=0;}
    TRACE("[hh] sound=%u mid=%u frame=%u queue=%u",request,se.mid,(unsigned)se.frame,i);
    return true;
}
static bool sound(Word a,unsigned request){
    Word manager=U(base,0x1896f5c);
    if(!manager||!a||a!=owner||U(a,0)!=base+VT||request>=HH_SE_COUNT)return false;
    if(request!=HH_SE_STOP&&(action_locked(a)||!H(a,0x13d6)))return false;
    if(!load_audio())return false;
    unsigned channel=B(a,0x111a)?13:12;
    if(se.loop&&(se.loop_actor!=a||se.loop_equip!=U(a,0x13c4)||se.loop_manager!=manager||
                 se.loop_bank!=se.requests||se.loop_channel!=channel))se.loop=false;
    if((request==HH_SE_LOOP&&se.loop)||(request==HH_SE_STOP&&!se.loop))return false;
    return push_sound(a,request,manager,channel);
}
/* The last frame of a hang can also detach the equipment. Keep only
   the right to enqueue STOP on this exact motion while the queue is
   full. Never dereference a cached hunter or a detached record. */
static void pending_stop(Word a){
    if(!se.stop_hts)return;
    Word eq=a?U(a,0x13c4):0;
    if(!a||a!=se.loop_actor||U(a,0)!=base+VT||U(a,0x13c8)||
       (eq&&(eq!=se.loop_equip||B(eq,0x4d4)!=12||B(eq,0x4d9)))||
       U(a,0x319c)!=se.stop_hts||
       !same_motion(a,se.stop_motion)||se.loop_channel!=(B(a,0x111a)?13u:12u)||
       se.loop_manager!=U(base,0x1896f5c)||se.store!=U(base,0x2126a64)||
       !se.archive||se.archive!=se.loop_arc||(se.requests&&se.requests!=se.loop_bank)){
        se.stop_hts=0;
        return;
    }
    /* Loading may coincide with the last frame of the hang. Defer
       without following a stale row. A different ARC, member, or
       channel permanently revokes this stop. */
    if(!fx_ready(se.archive))return;
    Word rows=audio_rows(se.archive);
    if(!rows||se.loop_row>=HH_SE_PARTS||U(rows,4*se.loop_row)!=se.loop_bank){
        se.stop_hts=0;
        return;
    }
    if(!fx_ready(se.loop_bank))return;
    if(!audio_requests(se.loop_bank)){se.stop_hts=0;return;}
    se.row=se.loop_row;se.requests=se.loop_bank;
    push_sound(a,HH_SE_STOP,se.loop_manager,se.loop_channel);
}
static void retire_hang(Word a){
    if(!se.loop||!local_body(a)||a!=se.loop_actor||verified.equipment!=se.loop_equip||
       (U(a,0x13c4)&&U(a,0x13c4)!=se.loop_equip)||
       (node!=653&&node!=654)||!owns_pose(a)||action_area!=B(a,0x1054))return;
    se.stop_hts=verified.hts;se.stop_motion=motion_stamp(a);
    /* With the record present clear() already tries one normal stop. */
    if(!U(a,0x13c4))pending_stop(a);
}
static void close_hold(Word a,bool tail){
    if(se.loop&&sound(a,HH_SE_STOP)&&tail)sound(a,HH_SE_TAIL);
}
static void end_audio(Word a){
    close_hold(a,false);
    se.mid=0;se.confirm=false;
    if(!se.committed)se.return_in=0.f;
}
static void audio_frame(Word a,float frame){
    se.frame=frame;
    if(se.confirm&&node==2930&&frame>=1.f){
        se.confirm=false;
        sound(a,HH_SE_CONFIRM);
    }
    while(se.index<ARRAY_SIZE(audio_keys)){
        const struct AudioKey *key=&audio_keys[se.index];
        if(key->mot!=se.mid||key->frame>frame)break;
        ++se.index;
        sound(a,key->request);
    }
}
static void start_audio(Word a,unsigned mid,float start,float first,bool new_swap){
    bool hold=mid==1062||mid==1063;
    if(!hold)close_hold(a,true);
    se.mid=mid;se.index=0;se.frame=first;se.confirm=false;
    if(new_swap){
        se.area=B(a,0x1054);
        se.return_in=39.f;se.committed=false;
        sound(a,HH_SE_SWAP);
    }
    while(se.index<ARRAY_SIZE(audio_keys)){
        const struct AudioKey *key=&audio_keys[se.index];
        if(key->mot>mid||(key->mot==mid&&key->frame+.01f>=start))break;
        ++se.index;
    }
    audio_frame(a,first);
}
static void redirect_audio(Word a){
    se.return_in=0.f;se.committed=false;
    if(!sound(a,HH_SE_AIKI))return;
    unsigned variant=(se.last_refund+1+((H(a,0x31e8)^H(a,0xfec))&1))%HH_SE_REFUNDS;
    se.last_refund=variant;
    sound(a,HH_SE_REFUND+variant);
    se.confirm=true;
}
static void audio_step(Word a,float dt){
    if(se.retry)se.retry--;
    if(!se.requests||se.store!=U(base,0x2126a64))load_audio();
    if(se.loop&&(!active||(node!=653&&node!=654)))close_hold(a,false);
    if(se.return_in>0.f){
        if(se.area!=B(a,0x1054))se.return_in=0.f;
        else if((se.return_in-=dt)<=0.f&&se.committed)sound(a,HH_SE_RETURN);
    }
}
static void forget_audio(bool keep_stop){
    /* GU can have all 64 slots busy during a transfer. Keep only
       the right to stop our existing loop on this same player. */
    if(!keep_stop)se.loop=false;
    se.mid=0;se.confirm=se.committed=false;
    se.return_in=0.f;
}
