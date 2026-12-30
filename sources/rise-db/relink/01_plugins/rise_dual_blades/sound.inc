/* Each layer belongs to one quest actor. Only scoped request IDs are
 * stopped. No global GU audio setting or channel is changed. */
struct SoundKey {uint16_t mid,frame,first,count,x_first_plus_one;};
struct AirSound {uint16_t mid,start,end,play;};
#include "db_sound.h"
static struct {
    Word archive,requests,x_requests;
    unsigned mid,index,area,seed,count;
    const struct AirSound *window;
    unsigned wind;
    bool sharpening,hanging,hang_window,missing,mode,swap;
    bool polish,spiral,bore,part;
    float pluck_gap,snap_gap;
} sound;
static unsigned private_audio(Word p){
    const char path[]="sound/se/rise_db/snd_db";
    for(unsigned i=0;i<sizeof path-1;i++){
        char ch=B(p,i+8);
        if((ch=='\\'?'/':ch)!=path[i])return false;
    }
    unsigned suffix=8+sizeof path-1;
    if(!B(p,suffix))return 1;
    return B(p,suffix)=='_'&&B(p,suffix+1)=='x'&&!B(p,suffix+2)?2:0;
}
static bool load_sound(void){
    if(sound.requests)return true;
    if(sound.missing)return false;
    if(!sound.archive){
        Word assets=U(base,0x2126a64);
        if(!assets)return false;
        typedef Word (*Load)(Word,Word,const char*,Word);
        sound.archive=((Load)(uintptr_t)U(U(assets,0),0x30))(assets,base+0x2124df0,"arc/rise_db/actions",1);
        if(!sound.archive){sound.missing=true;return false;}
    }
    if((B(sound.archive,0x50)&0x51)!=1)return false;
    Word objects=U(sound.archive,0x64);
    unsigned count=U(sound.archive,0x68);
    for(unsigned j=0;objects&&j<count&&j<256;j++){
        Word p=U(objects,j*4);
        if(!p||U(p,0)!=base+0x1794210||(B(p,0x50)&0x51)!=1)continue;
        unsigned kind=private_audio(p),n=U(p,0x68);
        if(kind==1&&(n==DB_AUDIO_COUNT||n==60))sound.requests=p;
        if(kind==2&&n==DB_X_COUNT)sound.x_requests=p;
    }
    if(!sound.requests)return false;
    sound.count=U(sound.requests,0x68);
    if(sound.count!=DB_AUDIO_COUNT)sound.x_requests=0;
    TRACE("[db] audio ready count=%u ordinary=%u",sound.count,sound.x_requests?DB_X_COUNT:0);
    return true;
}
static void send_note(Word a,Word driver,Word table,unsigned request){
    typedef void (*Play)(Word,unsigned,Word,unsigned,Word,const float*,Word);
    ((Play)(uintptr_t)(base+0x4ee980))(driver,B(a,0x111a)?13:12,table,request,a,(const float*)(uintptr_t)(a+0x40),a);
}
static void audible(Word a,unsigned request){
    if(!a||a!=owner||request>=sound.count||!sound.requests)return;
    Word driver=U(base,0x1896f5c);
    if(!driver)return;
    if(request==SND_ef4||request==SND_ef0){
        if(sound.sharpening==(request==SND_ef4))return;
        sound.sharpening=request==SND_ef4;
    }
    if(request==SND_bug31||request==SND_bugstop){
        if(sound.hanging==(request==SND_bug31))return;
        sound.hanging=request==SND_bug31;
    }
    if(request==SND_bug30){
        if(!sound.hanging)return;
        audible(a,SND_bugstop);
    }
    if(request==SND_prop91||request==SND_prop110)sound.wind=request;
    if(request==SND_dashstop||request==SND_fallstop)sound.wind=0;
    if(request==SND_ef8)sound.polish=true;
    if(request==SND_ef9)sound.spiral=true;
    if(request==SND_bore)sound.bore=true;
    send_note(a,driver,sound.requests,request);
    TRACE("[db] note=%u mid=%u node=%u f=%u",request,sound.mid,node,(unsigned)F(a,0x500));
}
/* These local edits belong to successful transitions, never to a
   request for a skill. Two pins keep individual visuals and damage but
   simultaneous transients must not sum twice in the centre channel. */
static void silk_note(Word a,unsigned cue){
    if(!a||a!=owner||!hud_visible||blocked()||cue>=sound.count)return;
    if(cue==SND_pluck){
        if(sound.pluck_gap>0||sound.snap_gap>0)return;
        sound.pluck_gap=5.f;
    }
    if(cue==SND_snap){
        if(sound.snap_gap>0)return;
        sound.snap_gap=6.f;
    }
    if(cue==SND_part){
        if(sound.part)return;
        sound.part=true;
    }
    audible(a,cue);
}
static void close_silk_sound(Word a,unsigned next){
    if(sound.polish&&next!=211){
        audible(a,SND_polishstop);
        sound.polish=false;
    }
    /* 212/221 launch into 213. Carry the same layer through the
       airborne chain and release it only on landing or interruption. */
    if(next<213||next>=220){
        if(sound.bore)audible(a,SND_borestop);
        if(sound.spiral)audible(a,SND_spiralstop);
        sound.bore=sound.spiral=false;
    }
}
/* Flight start -> flight loop is one sound even when entering the
 * second clip at F0. Never play a tail for a window we skipped. */
static void wind_sound(Word a,unsigned want,bool tail){
    if(sound.wind==want)return;
    if(sound.wind==SND_prop91){
        audible(a,SND_dashstop);
        if(tail)audible(a,SND_prop2);
    }else if(sound.wind)audible(a,SND_fallstop);
    if(want)audible(a,want);
}
static void end_phrase(Word a){
    if(sound.sharpening)audible(a,SND_ef0);
    if(sound.hanging)audible(a,blocked()?SND_bugstop:SND_bug30);
    sound.mid=0;
    sound.hang_window=false;
    sound.swap=false;
}
static void stop_sound(Word a){
    close_silk_sound(a,0);
    end_phrase(a);
    sound.window=0;
    wind_sound(a,0,false);
}
static unsigned voice_choice(unsigned count){
    sound.seed=sound.seed*1664525+1013904223;
    return (unsigned)(((uint64_t)sound.seed*count)>>32);
}
static void sound_tick(Word a,float frame){
    if(!sound.mid)return;
    const struct AirSound *w=sound.window;
    bool visible=!blocked();
    /* The last frame may be followed by another loop clip in the same
       tick. In this case let the next clip (or clear) own the stop. */
    bool at_cut=w&&w->end+1u==length[clip_for[w->mid]-1]&&sound.wind==w->play;
    unsigned want=visible&&w&&frame>=w->start&&(frame<w->end||at_cut)?w->play:0;
    wind_sound(a,want,visible);
    if(sound.swap&&frame>=39.f){sound.swap=false;if(visible)audible(a,SND_bug24);}
    while(sound.index<ARRAY_SIZE(sound_keys)){
        const struct SoundKey *key=sound_keys+sound.index;
        if(key->mid!=sound.mid||key->frame>frame)break;
        sound.index++;
        if(key->first==SND_bug31){sound.hang_window=true;continue;}
        if(!visible)continue;
        /* 1062 F404 -> 1063 F0 is a continuous hang. On real exits
           end_phrase stops the loop and releases the tail just once. */
        if(key->first==SND_bug30&&(sound.mid==1062||sound.mid==1063))continue;
        /* One draw, one dispatch. An old archive has only the original
           table. The alternate rows share its exact DSP and SBKR voices. */
        unsigned choice=voice_choice(key->count);
        if(key->x_first_plus_one&&sound.x_requests&&sound.requests&&
           (node==4009||node==4012||node==4015)&&a&&a==owner){
            unsigned req=key->x_first_plus_one-1+choice;
            Word driver=U(base,0x1896f5c);
            if(driver&&req<DB_X_COUNT){
                send_note(a,driver,sound.x_requests,req);
                TRACE("[db] normal X table=%u original=%u mid=%u node=%u f=%u",
                      req,key->first+choice,key->mid,node,(unsigned)F(a,0x500));
            }
        }else audible(a,key->first+choice);
    }
    /* A menu mutes the live loop but does not rewind its start cue. */
    if(visible&&sound.hang_window&&!sound.hanging)audible(a,SND_bug31);
}
static void sound_start(Word a,unsigned mid,float entry,float frame){
    /* The running swap crosses the release cue between 251 F32 and
       250 F41. Keep only this unplayed cue across the internal cut. */
    bool follow=sound.swap&&sound.mid==1251&&mid==1250;
    /* Only the start of a new finisher can rearm the contact cue.
       Closing a menu between its two blade hits cannot do that. */
    if(mid==219)sound.part=false;
    close_silk_sound(a,mid);
    if(mid!=1063||!sound.hanging)end_phrase(a);
    if(follow)sound.swap=true;
    sound.mid=mid;
    sound.hang_window=false;
    sound.window=0;
    for(unsigned i=0;i<ARRAY_SIZE(air_sounds);i++){
        if(air_sounds[i].mid==mid){sound.window=air_sounds+i;break;}
    }
    sound.index=0;
    while(sound.index<ARRAY_SIZE(sound_keys)){
        const struct SoundKey *key=sound_keys+sound.index;
        if(key->mid>mid||(key->mid==mid&&key->frame>=entry))break;
        if(key->mid==mid&&key->first==SND_bug31)sound.hang_window=true;
        sound.index++;
    }
    sound_tick(a,frame);
}
static void sound_update(Word a){
    if(!sound.requests)load_sound();
    if(sound.pluck_gap>0)sound.pluck_gap-=delta(a);
    if(sound.snap_gap>0)sound.snap_gap-=delta(a);
    if(blocked()){
        close_silk_sound(a,0);
        if(sound.wind)wind_sound(a,0,false);
        if(sound.hanging)audible(a,SND_bugstop);
        if(sound.sharpening)audible(a,SND_ef0);
    }
    if(sound.area!=B(a,0x1054)){
        stop_sound(a);sound.area=B(a,0x1054);sound.mode=demon(a);
    }
    if(demon(a)!=sound.mode){
        sound.mode=demon(a);
        audible(a,sound.mode?(feral?SND_ef10:SND_ef3):SND_ef2);
    }
}
static void swap_input(Word a){
    sound.swap=true;
    audible(a,SND_ui29);
}
