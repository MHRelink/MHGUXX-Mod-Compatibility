/* GU owns the damage action, timer for staying down, ailments and floor.
 * Keep its group and phase throughout. The weapon can change only a known
 * pose and the associated command windows. A different clip revokes it. */
#include "reaction.h"
/* GU owns the exit. Only actual button edges held through that exit
   can reach the idle table. Stick changes never replace a button and
   a second press never extends the first one's lifetime. */
enum { HIT_KEYS=X|A|ROLL|R|ZR|Y };
struct HitKeys {
    Word edge;
    float age[6],frame;
};
static void sample_hit_keys(Word a,struct HitKeys *keys){
    Word held,edge;
    float dt=delta(a),f=F(a,0x500);
    if(!dt||B(a,0x31e0)||!snapshot(&held,&edge)||buttons.spent||(held&ZL)){
        keys->edge=0;return;
    }
    if(buttons.hit_sampled)return;
    buttons.hit_sampled=true;
    if(f+.01f<keys->frame)keys->edge=0;
    keys->frame=f;
    keys->edge&=held;
    Word fresh=held&edge&HIT_KEYS;
    static const Word mask[]={X,A,ROLL,R,ZR,Y};
    for(unsigned i=0;i<ARRAY_SIZE(mask);i++){
        Word key=mask[i];
        if(fresh&key){
            keys->age[i]=0.f;
            keys->edge|=key;
        }else if((keys->edge&key)&&(keys->age[i]+=dt)>=4.f)keys->edge&=~key;
    }
}
static struct {
    unsigned src,n,phase,physics,area,cell;
    struct HitKeys keys;
    bool armed;
} reaction;
static void resume_after_hit(Word a,unsigned from,Word edge);
/* Some reactions use a fixed time, a forced sheathe or an engine loop.
   Keep the original motion and its hit rules. Sample only the final
   held edges on a known recovery and hand them off on the actual exit.
   No frame number here selects an earlier get-up. */
static struct {
    unsigned n,phase,motion,area;
    struct HitKeys keys;
    bool drawn;
} native_end;
static void native_recovery(Word a){
    unsigned g=H(a,0x2506),n=H(a,0x250a),mot=H(a,0x4b4),phase=B(a,5);
    bool prone=g==64&&phase==3&&B(a,0x2505)==4&&
               ((n==25&&mot==285)||(n==36&&mot==287));
    if(active||blocked()||B(a,0x31e0)||(B(a,0x2505)&&!prone)||!delta(a)){
        native_end.n=0;return;
    }
    if(g!=64){
        unsigned old=native_end.n;
        native_end.n=0;
        if(old&&g==1&&!n&&H(a,0x2508)==64&&H(a,0x250c)==old&&
           native_end.area==B(a,0x1054)&&native_end.drawn==drawn(a)){
            TRACE("[db] native recovery n=%u edge=%x",old,native_end.keys.edge);
            resume_after_hit(a,0,native_end.keys.edge);
        }
        return;
    }
    if(!((n==80&&mot==268&&phase==2)||((n==21||n==22)&&mot==26&&phase==1)||
         (n==18&&mot==283&&phase==1)||prone)){native_end.n=0;return;}
    if(native_end.n!=n||native_end.motion!=mot||native_end.phase!=phase||
       native_end.area!=B(a,0x1054)||native_end.drawn!=drawn(a)||F(a,0x500)<.01f){
        native_end.n=n;native_end.motion=mot;native_end.phase=phase;
        native_end.area=B(a,0x1054);native_end.drawn=drawn(a);
        native_end.keys.edge=0;
    }
    sample_hit_keys(a,&native_end.keys);
}
static bool reacting(Word a){
    if(!reaction.src||!a||a!=owner||active||quest_ended||
       H(a,0x2506)!=64||H(a,0x250a)!=reaction.n||B(a,5)!=reaction.phase||
       B(a,0x2505)!=reaction.physics||B(a,0x1054)!=reaction.area||
       H(a,0x4b4)!=0x500+reaction.cell)return false;
    unsigned mid=reaction_pose[reaction.src].mid;
    return U(bank,8+4*reaction.cell)==U(bank,8+4*slot[clip_for[mid]-1]);
}
/* The launch itself precedes the Wirefall window. A real debit is
 * required by db_mantle_step, so a roar alone cannot trigger powder. */
static bool db_mantle_knockback(Word a){
    return reacting(a)?reaction.physics==2||reaction_pose[reaction.src].escape:original_reaction(a);
}
static bool valid_reaction(Word a){
    if(!reacting(a))return original_reaction(a);
    const struct ReactionPose *p=reaction_pose+reaction.src;
    if(!p->escape||F(a,0x500)<p->first)return false;
    if(reaction.physics==2&&touched(a))return false;
    if(p->cut&&F(a,0x500)>=p->cut)return false;
    return true;
}
static bool roar_action(unsigned n){return n==80||(n>=12&&n<=15);}
/* The native mount pass precedes react_update. GU parks both blades on
   the back during roar / launch, even with the drawn flag still set.
   Supply only the grip here, including the native short-roar recovery,
   high launches and knockdowns. Forced sheathing keeps GU's mounts. */
static unsigned native_hit_grip(Word a){
    if(!drawn(a)||quest_ended||area_paused||H(a,0x2506)!=64)return 0;
    unsigned n=H(a,0x250a),mot=H(a,0x4b4),phase=B(a,5),phys=B(a,0x2505);
    bool ears=!phys&&roar_action(n)&&((phase==1&&mot==0x10b)||(phase==2&&mot==0x10c));
    bool flight=phys==2&&phase==1&&(
        ((n==4||n==25)&&mot==0x105)||((n==5||n==36)&&mot==0x108)||
        (n==4&&mot==0x10e)||(n==5&&mot==0x114)||
        (n==6&&(mot==0x10d||mot==0x10e))||(n==7&&(mot==0x113||mot==0x114)));
    bool ground=phys==4&&phase==2&&((n==4&&mot==0x106)||(n==5&&mot==0x109)||
                                  ((n==6||n==7)&&mot==0x10f));
    return ears||flight||ground?clip_for[demon(a)?117:1]:0;
}
static unsigned match_reaction(Word a,unsigned n,unsigned mot,unsigned phase,unsigned physics,float *start){
    if(!physics&&phase==1){
        if(n==0&&(mot==0x100||mot==0x101||(drawn(a)&&mot==0x5c9)))return drawn(a)?341:340;
        if(n==1&&(mot==0x101||(drawn(a)&&mot==0x5c9)))return drawn(a)?342:347;
        if(n==2&&mot==0x102)return 585;
        if(n==3&&(mot==0x103||mot==0x104))return 590;
    }
    if(!physics&&roar_action(n)){
        if(phase==1&&mot==0x10b)return 1137;
        /* The short GU reaction exits at a fixed F76, beyond the end of
           the Rise F70 recovery. Keep its native exit and timer intact. */
        if(n!=80&&phase==2&&mot==0x10c)return drawn(a)?1140:1139;
    }
    if(!physics&&(n==16||n==17)&&phase==3&&mot==282){
        /* Preserve the GU wind onset, duration and any preceding hold.
           The two GU exits begin at F20 / F0. Both source recoveries
           enter F15 and complete at F70. Never replay the onset. */
        float offset=*start-(n==16?20.f:0.f);
        if(offset<0||offset>2.f)return 0;
        *start=15.f+offset;
        return n==16?(drawn(a)?1147:1146):(drawn(a)?1157:1155);
    }
    if((n==4||n==5)&&physics==2&&phase==1){
        if(mot==(n==4?0x105:0x108))return n==4?389:396;
        if(mot==(n==4?0x10e:0x114))return n==4?393:401;
    }
    if((n==4||n==5)&&physics==4&&phase==2&&mot==(n==4?0x106:0x109))return n==4?388:397;
    for(unsigned j=0;j<ARRAY_SIZE(wire_recovery_motions);j++){
        const struct WireRecoveryMotion *q=wire_recovery_motions+j;
        if(n!=q->action||mot!=q->motion||phase!=q->phase||physics!=q->physics)continue;
        if(q->previous&&(H(a,0x2508)!=64||H(a,0x250c)!=q->previous))continue;
        if(*start<q->first_frame||*start>=q->end_frame)continue;
        const unsigned bare[]={586,591,390,399},armed[]={589,594,391,400};
        unsigned k=n==2?0:n==3?1:n==119?2:3;
        unsigned src=drawn(a)?armed[k]:bare[k];
        if(reaction_pose[src].cut!=q->source_frames)return 0;
        *start-=q->first_frame;
        return src;
    }
    return 0;
}
static void react_update(Word a){
    if(native_end.n||H(a,0x2506)==64)native_recovery(a);
    unsigned loop=0;
    if(reacting(a)){
        /* A very late, still-held edge can be handed to free movement
           once. Never keep a command from before the hit or cut short
           a damage action, down timer, or another forced transition. */
        unsigned cut=reaction_pose[reaction.src].cut;
        if(cut&&F(a,0x500)+4.f>=cut&&reaction.armed==drawn(a))
            sample_hit_keys(a,&reaction.keys);
        else reaction.keys.edge=0;
        /* GU checks the original clip number before selecting the flight
           loop. A substituted launch can otherwise hold its last frame
           all the way down. Only advance the pose, never the flight. */
        if(F(a,0x500)<length[clip_for[reaction_pose[reaction.src].mid]-1]-1)return;
        if(!touched(a)&&(reaction.src==389||reaction.src==396))
            loop=reaction.src==389?393:401;
        else return;
    }
    if(reaction.src&&!loop){
        TRACE("[db] reaction exit src=%u to=%u/%u mode=%u clip=%u",reaction.src,H(a,0x2506),H(a,0x250a),B(a,5),H(a,0x4b4));
        unsigned old=reaction.src;
        reaction.src=0;
        if(reaction_pose[old].cut&&reaction.area==B(a,0x1054)&&reaction.armed==drawn(a)&&
           H(a,0x2506)==1&&!H(a,0x250a)&&H(a,0x2508)==64&&H(a,0x250c)==reaction.n)
            resume_after_hit(a,old,reaction.keys.edge);
    }
    if(active||H(a,0x2506)!=64||blocked())return;
    unsigned n=H(a,0x250a),mot=H(a,0x4b4),phase=B(a,5),physics=B(a,0x2505);
    float first=loop?0.f:F(a,0x500);
    unsigned src=loop?loop:match_reaction(a,n,mot,phase,physics,&first);
    bool wind=src==1146||src==1147||src==1155||src==1157;
    if(!src||first<0||first>(src==389||src==396||wind?18.f:2.f))return;
    const struct ReactionPose *p=reaction_pose+src;
    unsigned idx=clip_for[p->mid]-1;
    if(idx>=CLIP_COUNT||first>=length[idx]-1||(p->cut&&p->cut+1!=length[idx]))return;
    unsigned cell=bind_slot(slot[idx]);
    if(!cell)return;
    /* These are ordinary motion replacements. Do not call select_action:
       it would repeat the hit or re-enter the knockdown from its start. */
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+cell,0x81,loop?0.f:wind?18.f:4.f,first,1.f);
    if(H(a,0x4b4)!=0x500+cell)return;
    reaction.src=src;reaction.n=n;reaction.phase=phase;
    reaction.keys.edge=0;reaction.armed=drawn(a);
    reaction.physics=physics;reaction.area=B(a,0x1054);reaction.cell=cell;
    TRACE("[db] reaction n=%u phase=%u mode=%u old=%u src=%u mid=%u f100=%u drawn=%u recover=%u",
          n,phase,physics,mot,src,p->mid,(unsigned)(first*100),drawn(a),valid_reaction(a));
}
