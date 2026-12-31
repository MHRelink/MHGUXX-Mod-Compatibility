/* W13 audio. Call start only after bind succeeds and advance with
 * the motion clock. Never change input, hit-stop, wire cost or game time. */
#include "../rise_common/request_sound.h"
#include "ig_se.h"

static struct {
    struct RiseSeBank bank;
    unsigned mid,index,frame,area;
    bool loop,retry,confirm,committed;
    float delayed;
    uint8_t variants[IG_SE_COUNT];
} ig_se;
/* A loop is owned by the exact native output that accepted it. A new
   request list can live at the same ARC or a new path under one actor. */
static struct IgLoopTarget {
    Word actor,equip,manager,store,arc,requests,row,channel;
} ig_loop;

#ifdef IG_SE_TRACE
#define IG_SOUND_LOG(...) forge_log(1,__VA_ARGS__)
#else
#define IG_SOUND_LOG(...) ((void)0)
#endif

static bool ig_sound_bank(void){
    bool before=ig_se.bank.requests!=0;
    bool ok=rise_se_ready(&ig_se.bank,"arc/forge/rise_ig_se",
                         "sound/se/forge/rise_ig/snd_ig",IG_SE_PARTS,IG_SE_COUNT);
    if(ok&&!before)IG_SOUND_LOG("[ig] audio members=%u requests=%u",IG_SE_PARTS,IG_SE_COUNT);
    return ok;
}
static bool ig_sound_same_output(Word a){
    if(!ig_se.loop)return false;
    if(a&&a==ig_loop.actor&&U(a,0)==base+VT&&!U(a,0x13c8)&&
       U(a,0x13c4)==ig_loop.equip&&ig_loop.equip&&B(ig_loop.equip,1236)==13&&!B(ig_loop.equip,1241)&&
       ig_loop.manager==U(base,0x1896f5c)&&ig_loop.store==U(base,0x2126a64)&&
       ig_loop.channel==(B(a,0x111a)?13u:12u)&&ig_loop.arc&&ig_loop.arc==ig_se.bank.arc&&
       ig_loop.store==ig_se.bank.store){
        bool ready=ig_sound_bank();
        if(ig_loop.arc==ig_se.bank.arc&&ig_loop.store==ig_se.bank.store){
            if(!ready&&ig_se.bank.pending)return false;
            if(ready&&ig_loop.requests==ig_se.bank.requests&&ig_loop.row==ig_se.bank.row)
                return true;
        }
    }
    /* The destination disappeared. Forget our claim without sending a
       stop to a different voice or reading a stale request object. */
    ig_se.loop=ig_se.retry=false;
    return false;
}
static bool ig_sound_play(Word a,unsigned num,unsigned count){
    if(!count||num>=IG_SE_COUNT||count>IG_SE_COUNT-num||!a||a!=owner||U(a,0)!=base+VT)
        return false;
    if(num==IG_SE_STOP||blocked()||B(a,0x1054)==0xff||(int16_t)H(a,0x13d6)<=0)return false;
    if(!ig_sound_bank())return false;
    if(num==IG_SE_LOOP&&ig_sound_same_output(a)){
        /* A second hang can reuse its own still-audible queued loop. */
        ig_se.retry=false;
        return false;
    }
    unsigned first=num;
    if(count>1){
        unsigned pick=(ig_se.variants[first]+1+(H(a,0x31e8)^H(a,0xfec))%(count-1))%count;
        num+=pick;
    }
    if(!rise_se_submit(&ig_se.bank,a,num))return false;
    ig_se.variants[first]=num-first;
    if(num==IG_SE_LOOP){
        ig_loop=(struct IgLoopTarget){a,U(a,0x13c4),U(base,0x1896f5c),ig_se.bank.store,
               ig_se.bank.arc,ig_se.bank.requests,ig_se.bank.row,B(a,0x111a)?13u:12u};
        ig_se.loop=true;ig_se.retry=false;
    }
    IG_SOUND_LOG("[ig] sound=%u mot=%u frame=%u",num,ig_se.mid,ig_se.frame);
    return true;
}
static void ig_sound_stop(Word a,bool tail){
    if(!ig_sound_same_output(a)){
        /* Only a temporarily unavailable bank keeps the same live voice.
           A pending load during an ongoing hang does not itself end it. */
        ig_se.retry=ig_se.loop;
        return;
    }
    if(!rise_se_submit(&ig_se.bank,a,IG_SE_STOP)){ig_se.retry=true;return;}
    ig_se.loop=ig_se.retry=false;
    IG_SOUND_LOG("[ig] sound=%u mot=%u frame=%u",IG_SE_STOP,ig_se.mid,ig_se.frame);
    if(tail)ig_sound_play(a,IG_SE_TAIL,1);
}
static void ig_sound_end(Word a){
    ig_sound_stop(a,false);
    ig_se.mid=0;
    ig_se.confirm=false;
    if(!ig_se.committed)ig_se.delayed=0;
}
static void ig_sound_reset(void){
    ig_se.mid=0;
    /* Resetting a motion or LMT is not proof of a submitted stop. */
    ig_se.retry=ig_se.loop;
    ig_se.confirm=ig_se.committed=false;
    ig_se.delayed=0;
}
static void ig_sound_cues(Word a,float frame){
    if(!ig_se.mid||!(frame>=0.f))return;
    ig_se.frame=(unsigned)frame;
    if(ig_se.confirm&&node==2947&&frame>=1.f){
        ig_se.confirm=false;
        ig_sound_play(a,IG_SE_CONFIRM,1);
    }
    while(ig_se.index<ARRAY_SIZE(ig_audio_keys)){
        const struct RiseSeKey *k=ig_audio_keys+ig_se.index;
        if(k->mid!=ig_se.mid||k->frame>frame)break;
        ig_se.index++;
        ig_sound_play(a,k->first,k->count);
    }
}
static void ig_sound_start(Word a,unsigned mid,unsigned entry,float first,bool swap){
    bool hold=mid==1062||mid==1063;
    if(!hold)ig_sound_stop(a,true);
    if(!ig_se.committed)ig_se.delayed=0;
    ig_se.mid=mid;
    ig_se.index=rise_se_seek(ig_audio_keys,ARRAY_SIZE(ig_audio_keys),mid,entry);
    ig_se.frame=(unsigned)first;
    ig_se.confirm=false;
    if(swap){
        ig_se.area=B(a,0x1054);
        ig_se.delayed=39.f;
        ig_se.committed=false;
        ig_sound_play(a,IG_SE_SWAP,1);
    }
    ig_sound_cues(a,first);
}
static void ig_sound_counter(Word a){
    ig_se.delayed=0;
    ig_se.committed=false;
    if(ig_sound_play(a,IG_SE_AIKI,1)){
        ig_sound_play(a,IG_SE_REFUND,IG_SE_REFUNDS);
        ig_se.confirm=true;
    }
}
static void ig_sound_tick(Word a,float dt){
    if(ig_se.bank.store!=U(base,0x2126a64)){
        ig_se.loop=ig_se.retry=false;
        ig_sound_bank();
    }else if(!ig_se.bank.requests&&!ig_se.bank.failed)ig_sound_bank();
    if(ig_se.retry||(ig_se.loop&&(!active||!(node==677||node==678))))ig_sound_stop(a,false);
    else if(ig_se.loop)ig_sound_same_output(a);
    if(ig_se.delayed>0.f){
        if(ig_se.area!=B(a,0x1054)||area_paused||quest_ended)ig_se.delayed=0;
        else if((ig_se.delayed-=dt)<=0.f&&ig_se.committed)ig_sound_play(a,IG_SE_RETURN,1);
    }
}
#undef IG_SOUND_LOG
