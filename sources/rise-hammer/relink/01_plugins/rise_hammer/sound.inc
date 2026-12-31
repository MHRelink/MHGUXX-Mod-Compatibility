/* MOT frames are local to the selected source clip, including nonzero
   entries. A request is consumed once, even during a long hit-stop. */
struct SoundKey {uint16_t mid,frame,first,count;};
#include "sound.h"
#ifndef HM_SOUND_MEMBERS
/* For existing W02 asset workspaces predating this generated constant. */
#define HM_SOUND_MEMBERS 43u
#endif
static struct {
    Word archive,requests;
    unsigned mid,index;
    float frame;
    bool loop,hang,stop_loop,stop_hang;
    unsigned swap_area;
    float swap_wait;
    Word store;
    unsigned row;
    /* Both loops are private to this local player's W02 bank. */
    Word actor,equip,manager,loop_arc,loop_rows,loop_bank;
    unsigned channel,area;
} snd;
static bool audio_path(Word p){
    const char path[]="sound/se/forge/rise_hammer/snd_hm";
    for(unsigned i=0;i<sizeof path;i++){
        char c=B(p,8+i);
        if((c=='\\'?'/':c)!=path[i])return false;
    }
    return true;
}
static bool audio_table(Word p){
    return p&&U(p,0)==base+0x1794210&&(B(p,0x50)&0x51)==1&&
        U(p,0x68)==HM_HANG_STOP+1&&audio_path(p);
}
static void forget_loops(void){
    snd.loop=snd.hang=snd.stop_loop=snd.stop_hang=false;
}
static void forget_audio_table(void){
    snd.requests=0;
    forget_loops();
}
static bool audio_ready(void){
    static const char archive_name[]="arc/forge/rise_hammer_audio";
    Word m=U(base,0x2126a64);
    if(snd.store!=m){
        snd.store=m;
        snd.archive=0;
        forget_audio_table();
    }
    if(!m)return false;
    if(!snd.archive){
        typedef Word (*Load)(Word,Word,const char*,Word);
        Word table=U(m,0);
        Load load=table?(Load)(uintptr_t)U(table,0x30):0;
        if(!load)return false;
        snd.archive=load(m,base+0x2124df0,archive_name,1);
    }
    Word arc=snd.archive;
    if(!HM_ARCHIVE(arc,archive_name)){
        snd.archive=0;
        forget_audio_table();
        return false;
    }
    Word objects=(B(arc,0x50)&0x51)==1?U(arc,0x64):0;
    if(!objects||U(arc,0x68)!=HM_SOUND_MEMBERS){forget_audio_table();return false;}
    /* A remounted ARC can retain its address and replace the old
       request object. Look at the current row before following it. */
    if(snd.requests&&snd.row<HM_SOUND_MEMBERS&&
       U(objects,4*snd.row)==snd.requests&&audio_table(snd.requests))return true;
    forget_audio_table();
    for(unsigned i=0;i<HM_SOUND_MEMBERS;i++){
        Word p=U(objects,4*i);
        if(audio_table(p)){
            snd.requests=p;snd.row=i;
            forge_log(1,"[hammer] audio ready count=%u",HM_HANG_STOP+1);
            return true;
        }
    }
    return false;
}
static bool queue_sound(Word a,Word manager,unsigned channel,unsigned number){
    /* GU +4ee980 silently returns when all 64 records are occupied.
       An accepted record owns both actor fields and retains its request bank. */
    Word slot=manager+0xec;
    unsigned i=0;
    while(i<64&&B(slot,0)){slot+=36;i++;}
    if(i==64)return false;
    typedef void (*Play)(Word,unsigned,Word,unsigned,Word,const float*,Word);
    const float *pos=(const float*)(uintptr_t)(a+0x40);
    ((Play)(uintptr_t)(base+0x4ee980))(manager,channel,snd.requests,number,a,pos,a);
    if(B(slot,0)!=1||B(slot,1)||B(slot,2)!=channel||B(slot,3)!=1||
       U(slot,0x10)!=number||U(slot,0x14)!=a||U(slot,0x1c)!=a||U(slot,0x20)!=snd.requests)return false;
    forge_log(1,"[hammer] sound=%u mot=%u f=%u",number,snd.mid,(unsigned)snd.frame);
    return true;
}
static bool same_speaker(Word a,Word manager){
    return a&&a==snd.actor&&manager&&manager==snd.manager&&
           U(a,EQUIP_RECORD)==snd.equip&&snd.equip&&B(snd.equip,WEAPON_KIND)==2&&
           !B(snd.equip,NATIVE_STYLE)&&!U(a,0x13c8)&&
           (B(a,0x111a)?13u:12u)==snd.channel&&U(base,0x2126a64)==snd.store;
}
static bool emit(Word a,unsigned number){
    if(!a||number>HM_HANG_STOP)return false;
    Word manager=U(base,0x1896f5c);
    bool tail=number==HM_HANG_TAIL;
    if(tail)number=HM_HANG_STOP;
    bool stop=number==HM_STOP||number==HM_HANG_STOP;
    bool start=number==HM_LOOP||number==HM_HANG;
    bool hang=number==HM_HANG||number==HM_HANG_STOP;
    bool *playing=hang?&snd.hang:&snd.loop,*pending=hang?&snd.stop_hang:&snd.stop_loop;
    if((snd.loop||snd.hang)&&!same_speaker(a,manager))forget_loops();
    if((snd.loop||snd.hang)&&snd.area!=B(a,0x1054)){
        snd.area=B(a,0x1054);
        snd.archive=0;
        snd.stop_loop=snd.loop;snd.stop_hang=snd.hang;
    }
    if(!manager||(!stop&&a!=owner)||(stop&&!*playing)||!audio_ready())return false;
    if((snd.loop||snd.hang)&&(snd.archive!=snd.loop_arc||snd.requests!=snd.loop_bank||
       U(snd.archive,0x64)!=snd.loop_rows))forget_loops();
    unsigned channel=B(a,0x111a)?13:12;
    if(stop&&!*playing)return false;
    if(start){
        Word equip=U(a,EQUIP_RECORD);
        if(!equip||B(equip,WEAPON_KIND)!=2||B(equip,NATIVE_STYLE)||U(a,0x13c8))return false;
    }
    if(start&&*playing){
        /* The previous stop never left the producer. Keep that same voice. */
        *pending=false;
        snd.area=B(a,0x1054);
        return false;
    }
    if(!queue_sound(a,manager,channel,number)){
        if(stop)*pending=true;
        return false;
    }
    if(start){
        snd.actor=a;snd.equip=U(a,EQUIP_RECORD);snd.manager=manager;snd.channel=channel;
        snd.loop_arc=snd.archive;snd.loop_bank=snd.requests;snd.loop_rows=U(snd.archive,0x64);
        snd.area=B(a,0x1054);
        *playing=true;*pending=false;
    }else if(stop){
        /* begin_sound may beat the next retry. A delayed stop still owns
           only the stop itself, even when submitted by another clip. */
        bool release=tail&&!*pending&&!action_locked(a);
        *playing=*pending=false;
        if(release)queue_sound(a,manager,channel,HM_HANG_TAIL);
    }
    return true;
}
static void stop_sound(Word a){
    if(snd.loop)emit(a,HM_STOP);
    if(snd.hang)emit(a,HM_HANG_TAIL);
    snd.mid=0;
}
static void reset_sound(Word local){
    snd.mid=0;snd.swap_wait=0.f;
    snd.archive=0;
    if((snd.loop||snd.hang)&&same_speaker(local,U(base,0x1896f5c))){
        /* Reload the ARC before touching any of its old members. */
        snd.stop_loop=snd.loop;snd.stop_hang=snd.hang;
        return;
    }
    snd.store=0;
    forget_audio_table();
}
static void retry_sound(Word local){
    if(!snd.loop&&!snd.hang)return;
    if(!same_speaker(local,U(base,0x1896f5c))){forget_loops();return;}
    if(action_locked(local)||B(local,0x1054)!=snd.area){
        snd.stop_loop=snd.loop;snd.stop_hang=snd.hang;
    }
    if(snd.stop_loop)emit(local,HM_STOP);
    if(snd.stop_hang)emit(local,HM_HANG_STOP);
}
static unsigned variant(unsigned n){
    static Word seed=0x2b5aee8d;
    if(n==1)return 0;
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    return (unsigned)(((uint64_t)seed*n)>>32);
}
#define KEY_COUNT (sizeof sound_keys/sizeof *sound_keys)
static void motion_sound(Word a,unsigned mid,float f){
    if(mid!=snd.mid)return;
    if(f+.25f<snd.frame)snd.index=0;
    bool counter=mid==174&&snd.frame<2.f&&f>=2.f;
    bool burst=mid==193&&snd.frame<66.f&&f>=66.f;
    snd.frame=f;
    if(burst)emit(a,HM_BURST);
    if(counter)emit(a,HM_WATER);
    while(snd.index<KEY_COUNT){
        const struct SoundKey *q=&sound_keys[snd.index];
        if(q->mid>mid||(q->mid==mid&&q->frame>f))break;
        snd.index++;
        if(q->mid==mid)emit(a,q->first+variant(q->count));
    }
}
static void begin_sound(Word a,unsigned mid,float start){
    stop_sound(a);
    snd.mid=mid;snd.index=0;snd.frame=start;
    while(snd.index<KEY_COUNT){
        const struct SoundKey *q=&sound_keys[snd.index];
        if(q->mid>mid||(q->mid==mid&&q->frame>=start))break;
        snd.index++;
    }
    motion_sound(a,mid,start);
}
static void update_sound(Word a,unsigned rest){
    if(!snd.requests)audio_ready();
    if(snd.swap_wait>0.f){
        float dt=F(a,0x1c);
        if(B(a,0x1054)!=snd.swap_area)snd.swap_wait=0.f;
        else if(dt>0.f&&dt<=6.f){
            snd.swap_wait-=dt;
            if(snd.swap_wait<=0.f)emit(a,HM_RETURN);
        }
    }
    if(active)return;
    if(!rest){if(snd.mid)stop_sound(a);return;}
    unsigned m=motid[rest-1];
    if(snd.mid!=m)begin_sound(a,m,0);
    motion_sound(a,m,F(a,0x500));
}
static void stage_sound(Word a,bool blue,unsigned lv,bool release){
    if(lv>2)return;
    unsigned id=epv[(release?2:0)+(blue?1:0)][lv];
    if(emit(a,id))forge_log(1,"[hammer] cue=%u blue=%u release=%u stage=%u mot=%u",id,blue,release,lv+1,snd.mid);
}
static void charge_sound(Word a,unsigned lv){stage_sound(a,strength,lv,false);}
static void on_entry_sound(Word a,unsigned prev,unsigned id){
    /* Courage starts on 147/148 immediately. A retained charge during
       the special evasion has already played its start cue. */
    if(prev==4485||((id==4334||id==4338)&&continued_charge))return;
    if(prev==4447||prev==4448||prev==4449||prev==4478)return;
    if(id==4307||id==4304||id==4299||id==4481||id==4478||id==4309||id==4310||
       /* 305 and 313 are recovery starts too. An existing hold, including a
          carried charge from 196, must not play a second start on movement. */
       ((move(id)->flags&1)&&!(move(prev)->flags&3)&&prev!=4481))charge_sound(a,level);
}
