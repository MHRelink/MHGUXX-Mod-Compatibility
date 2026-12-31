/* World-space Courage follow-up, and Water Strike's incoming contact.
   Reuse the collision manager of GU. No effects or synthetic HP changes. */
enum { EXTRA=0xb8, SHELL_SPHERE=14 };
static Call native_damage;
#include "armor.inc"
static Word (*native_collision)(Word);
#ifdef HM_TRACE_CLOCKS
/* A motion frame can repeat during hitstop. Number the actual GU pass
   to distinguish simultaneous contacts from consecutive callbacks. */
static unsigned collision_seq,collision_pass;
#endif
static bool countered;
/* Shell000 is created once by the action after a Courage hit. Shell010
   is created per qualifying target. Both have independent world clocks. */
struct QueuedShell {
    unsigned index,primary,area;
    float pos[3],delay;
    Word sizes;
};
enum { BURST_QUEUE=32 };
static struct QueuedShell impact[BURST_QUEUE];
static unsigned impact_count;
static struct {
    bool spent,pending,live,placed,reported,advanced;
    unsigned index,id,last_primary,area;
    float pos[3];
    struct QueuedShell courage;
    Word sizes;
} extra;
static bool same_shell(Word a){
    Word w=a+0x3020+EXTRA;
    return a&&a==owner&&extra.live&&H(w,0x34)==extra.id&&U(w,0x88)==SHELL_SPHERE&&
           bound_work(a,w,extra.area,extra.sizes);
}

/* A Hunter has exactly two embedded work records. If a second shell
   matures while the previous one is still live, preserve that previous
   work and its GU hit ID. The HTS pointer is borrowed, never retained
   or freed. These records are only linked during one collision pass. */
struct Outstanding {
    _Alignas(16) Word work[EXTRA/4];
    unsigned index;
    float pos[3];
    bool placed,reported;
    uint16_t id;
    Word linked_to;
};
enum { SPHERES=32, CAPACITY=64 };
static struct Outstanding overlaps[SPHERES];
static unsigned overlap_mask,held_spheres;
/* A manager may disappear while +16b15c is still walking the borrowed
   list. Its links must stay intact even across end-of-quest cleanup.
   Remember the identity only. Never follow a saved manager address. */
static void hold_spheres(Word manager,unsigned mask){
    for(unsigned i=0;i<SPHERES;i++)if(mask&(1u<<i))overlaps[i].linked_to=manager;
    held_spheres|=mask;
}
static bool unlink_spheres(Word manager,unsigned mask,unsigned *claimed){
    Word p=manager+0x2020;
    for(unsigned j=0;mask||claimed;j++){
        if(j>=4096)return false;
        Word h=U(p,0);
        if(!h)return true;
        if(h<0x10000||h>=0xff000000||(h&3))return false;
        unsigned i=(h-(Word)(uintptr_t)overlaps)/sizeof *overlaps;
        if(i<SPHERES&&(mask&(1u<<i))&&h==(Word)(uintptr_t)overlaps[i].work){
            U(p,0)=U(h,0x2c);
            U(h,0x2c)=0;
            mask&=~(1u<<i);
        }else{
            /* The shape can be shared even if all eight words still
               match ours. Check surviving works past the last shell. */
            if(claimed){
                unsigned n=U(h,0x1c);
                if(n<CAPACITY)claimed[n>>5]|=1u<<(n&31);
            }
            p=h+0x2c;
        }
    }
    return true;
}
static bool recover_spheres(Word manager){
    unsigned mask=0;
    for(unsigned i=0;i<SPHERES;i++)if((held_spheres&(1u<<i))&&overlaps[i].linked_to==manager)
        mask|=1u<<i;
    if(!mask)return true;
    if(!unlink_spheres(manager,mask,0))return false;
    held_spheres&=~mask;
    return true;
}
static bool preserve_sphere(Word a){
    Word h=a+0x3020+EXTRA;
    if(!(F(h,0x60)>0.f))return false;
    for(unsigned i=0;i<SPHERES;i++){
        if((overlap_mask|held_spheres)&(1u<<i))continue;
        struct Outstanding *s=overlaps+i;
        for(unsigned k=0;k<EXTRA/4;k++)s->work[k]=U(h,k*4);
        s->work[0x2c/4]=0;
        s->index=extra.index;
        s->id=extra.id;
        s->placed=extra.placed;
        s->reported=extra.reported;
        for(unsigned k=0;k<3;k++)s->pos[k]=extra.pos[k];
        overlap_mask|=1u<<i;
        return true;
    }
    return false;
}
static void retire_shell(Word a){
    if(same_shell(a))B(a,0x3025+EXTRA)=0;
    extra.live=false;
}
static void end_extra(void){
    /* 61d884c clears the action's hit flag. The sphere already created
       at 64b1788 stays with HammerShellManager (299c70..299c8c). */
    extra.spent=false;
    extra.last_primary=0;
}
/* A quest result, faint, transfer or owner unload ends both kinds. */
static void discard_impacts(Word a){
    retire_shell(a);
    extra.spent=extra.pending=extra.advanced=false;
    extra.last_primary=impact_count=overlap_mask=0;
}
static void capture_shell(Word a,struct QueuedShell *q,unsigned index,float frame){
    q->index=index;
    q->area=B(a,0x1054);
    q->sizes=U(a,0x319c);
    q->primary=contact;
    for(unsigned j=0;j<3;j++)q->pos[j]=F(a,0x3040+4*j);
    q->delay=shells[index].start;
    forge_log(1,"[hammer] shell queue=%u node=%u primary=%u f100=%u wait=%u",index,node,contact,
              (unsigned)(frame*100+.5f),(unsigned)q->delay);
}
/* GU 16c938..16c960 calls the attack owner's +94 once for each
   real monster contact. The work's target and point are overwritten
   by the next monster, even if the attack ID does not change.
   Rise callbackAttackPlayer (54c91bc, 54c93d4) likewise copies a
   fresh point and requests Shell010 from that individual callback. */
enum { TARGETS=10 };
static struct {
    unsigned count,index;
    Word target[TARGETS];
    bool test_recoil;
    unsigned char area;
    bool rejected;
    Word sizes,notified,point;
    float accepted_pos[3];
} sweep;
static void begin_sweep(Word a){
    sweep.count=0;
    sweep.test_recoil=false;
    sweep.rejected=false;
    sweep.area=B(a,0x1054);
    sweep.sizes=U(a,0x319c);
    sweep.notified=sweep.point=0;
    sweep.index=(wire_air(node)||node==4420||node==4419)?wire_level+3:burst_index[index_of[node]];
}
static bool same_primary(Word a){
    return a&&a==owner&&own_hit&&H(a,0x3054)==contact&&
           bound_work(a,a+0x3020,sweep.area,sweep.sizes);
}
static bool notified_primary(Word a){
    return sweep.notified&&U(a,0x30d0)==sweep.notified&&U(a,0x30cc)==sweep.point;
}
static bool connected_primary(Word a){
    /* 1692e8 clears +5 but leaves the contact tuple written at 169d44.
       The next motion tick may still consume a genuine final-frame hit. */
    if(quest_ended||!same_primary(a))return false;
    /* GU overwrites this single tuple on every target. A rejected
       notification neither creates a hit nor cancels a prior valid
       contact on the same owned sweep. */
    if(sweep.rejected)return sweep.notified!=0;
    return B(a,0x30d4)==1&&U(a,0x30cc)&&U(a,0x30d0)&&
           (B(a,0x3025)||notified_primary(a));
}
static Word struck(Word a,Word work,Word target,Word type){
    bool reported=a&&a==owner&&own_hit&&type==1&&target&&work==a+0x3020;
    bool primary=reported&&!quest_ended&&same_primary(a)&&
       B(work,5)&&drawn(a)&&bound(a)&&B(work,0xb4)==1&&
       U(work,0xac)&&U(work,0xb0)==target;
#ifdef HM_TRACE_CLOCKS
    if(a&&a==owner&&work==a+0x3020&&type==1&&target)
        forge_log(1,"[hammer] contact work=%u node=%u live=%u owner=%u kind=%u area=%u/%u/%u hts=%u/%u target=%x source=%u sourceKind=%u accepted=%u pass=%u xyz=%x,%x,%x",
            H(work,0x34),node,B(work,5),U(work,0xc)==a,B(work,0x10),B(work,7),B(a,0x1054),
            sweep.area,U(work,0x84)==sweep.sizes,U(a,0x319c)==sweep.sizes,target,
            U(work,0x70)==a,B(work,0x6e),primary,collision_pass,
            primary?U(work,0x20):0,primary?U(work,0x24):0,primary?U(work,0x28):0);
#endif
    /* The work may still be live when a missing actor or table returns.
       Its unchanged +5 cannot validate a contact we already rejected.
       A real +94 or a new sweep restores the ordinary live-work path. */
    if(reported)sweep.rejected=!primary;
    if(primary){
        sweep.notified=target;
        sweep.point=U(work,0xac);
        for(unsigned j=0;j<3;j++)sweep.accepted_pos[j]=F(work,0x20+4*j);
    }
    /* GU +26c reads the current work, including its overwritten +6 code.
       A second +94 can reuse the same target and point. Only the most
       recent accepted primary may request selection on that work. */
    if(reported)sweep.test_recoil=primary&&!(move(node)->flags&HM_IGNORE_KAN);
    if(primary&&next&&!pad_delivered)pad_feedback(a,next);
    if(primary)contact_view(a);
    if(primary&&sweep.index&&burst_left>0.f&&sweep.count<TARGETS&&impact_count<BURST_QUEUE){
        unsigned i=0;
        while(i<sweep.count&&sweep.target[i]!=target)i++;
        if(i==sweep.count){
            sweep.target[sweep.count++]=target;
            capture_shell(a,&impact[impact_count++],sweep.index,F(a,0x500));
        }
    }
    return call(0x1176570,a,work,target,type);
}
/* Do not re-enter the motion handler inside the collision walk. GU's
   contact selector reads both embedded works, armour skills and buffs.
   Gate it by the actual primary notification, never an old shell alone. */
static bool recoil_contact(Word a){
    if(!sweep.test_recoil)return false;
    sweep.test_recoil=false;
    if(!same_primary(a)||U(a,0)!=base+VT||!bound(a)||!drawn(a)||quest_ended||
       (move(node)->flags&HM_IGNORE_KAN)||!B(a,0x3025)||B(a,0x3026)==0xff||
       B(a,0x30d4)!=1||!notified_primary(a))return false;
    Call select=(Call)(uintptr_t)U(U(a,0),0x26c);
    if(!select)return false;
    Word result=select(a,0,0,0);
    if(result!=0&&result!=1&&result!=5)return false;
    forge_log(1,"[hammer] recoil node=%u work=%u raw=%u result=%u",node,contact,B(a,0x3026),result);
    return true;
}
static void queue_extra(Word a,float frame){
    if(!native_collision||!own_hit||extra.last_primary==contact+1)return;
    /* Consume the actual primary notification only once. Expiry or a
       subsequent activation cannot retroactively change this contact. */
    extra.last_primary=contact+1;
    unsigned brave_id=0;
    if((node==4166||node==4169)&&next==1)brave_id=1;
    else if((node==4172||node==4175)&&next==1)brave_id=2;
    else if(node==4180&&next==2&&frame>=SHELL_ARM_FINISH)brave_id=3;
    if(brave_id&&!extra.spent){
        capture_shell(a,&extra.courage,brave_id-1,frame);
        if(sweep.rejected)
            for(unsigned j=0;j<3;j++)extra.courage.pos[j]=sweep.accepted_pos[j];
        extra.spent=extra.pending=true;
    }
}
static void report_extra(Word a){
    if(!extra.live)return;
    Word r=a+EXTRA;
    if(!same_shell(a)){extra.live=false;return;}
    if(!extra.reported&&B(r,0x30d4)==1&&U(r,0x30cc)&&U(r,0x30d0)){
        forge_log(1,"[hammer] shell contact=%u id=%u mv=%u ko=%u exhaust=%u",
                  extra.index,extra.id,H(r,0x3058),B(r,0x3076),B(r,0x3079));
        extra.reported=true;
    }
    if(!B(r,0x3025))extra.live=false;
}
static bool launch_shell(Word a,const struct QueuedShell *q,float step){
    const struct ShellData *s=shells+q->index;
    float remaining=s->length+q->delay;
    if(remaining<=0.f||q->area!=B(a,0x1054)||q->area==0xff||
       !q->sizes||q->sizes!=U(a,0x319c))return true;
    Word r=a+EXTRA;
    if(B(r,0x3025)){
        if(!same_shell(a))return false;
        /* A placed sphere can still hit another target. If every
           scratch record is in use, retry within the new hit's window. */
        if(!preserve_sphere(a)&&(!extra.placed||F(r,0x3080)>0.f))return false;
    }
    retire_shell(a);
    extra.index=q->index;
    extra.area=q->area;
    extra.sizes=q->sizes;
    for(unsigned j=0;j<3;j++)extra.pos[j]=q->pos[j];
    if(!register_strike(a,1,6,0))return true;
    extra.id=H(r,0x3054);
    H(r,0x3058)=s->power;
    B(r,0x3076)=s->ko;
    B(r,0x3079)=s->exhaust;
    F(r,0x30b4)*=.01f*(U(r,0x3068)&0x2f0u?s->element:s->status);
    /* GU 177688 clamps scaled ailment values to at least one.
       Impact Burst requests no status. Only suppress the ailment
       dispatch of this work, retaining element, part and KO data. */
    if(!s->status){
        U(r,0x3068)&=~0x3000fu;
        U(r,0x306c)&=~8u;
    }
    F(r,0x30b8)*=.01f*s->part;
    B(r,0x308c)=0;
    /* Shell lifetime uses simulation time, independent of the
       current weapon motion's 0x50c multiplier (GU 169220). */
    U(r,0x3050)&=~(8u|0x200u);
    /* HammerShell010 requests neither edge cost nor EnableCritical.
       GU 17885c checks the work flag before affinity and Weakness
       Exploit. Keep the native roll and HammerShell000 unchanged. */
    if(q->index>=3)U(r,0x3050)=(U(r,0x3050)&~0x20000u)|0x08000000u;
    F(r,0x307c)=0.f;
    F(r,0x3080)=remaining+step;
    U(r,0x30a8)=SHELL_SPHERE;
    B(r,0x3025)=1;
    extra.live=true;
    fx_at(a,q->index<3?11:17,extra.pos);
    fx_at(a,q->index<3?23:26,extra.pos);
    extra.placed=extra.reported=false;
    forge_log(1,"[hammer] shell=%u mv=%u ko=%u exhaust=%u id=%u len=%u radius=%u primary=%u",
              extra.index,s->power,s->ko,s->exhaust,extra.id,s->length,s->radius,q->primary);
    return true;
}
static void advance_courage(Word a,float step){
    if(!extra.pending)return;
    if(extra.courage.area!=B(a,0x1054)||extra.courage.sizes!=U(a,0x319c)){
        extra.pending=false;
        return;
    }
    if(!(step>0.f&&step<=30.f))return;
    extra.courage.delay-=step;
    if(extra.courage.delay<=0.f&&launch_shell(a,&extra.courage,step))extra.pending=false;
}
static void tick_extra(Word a,float step){
    report_extra(a);
    if(!extra.pending)return;
    advance_courage(a,step);
    extra.advanced=true;
}
/* 16.0.1 637ce70 loads BurstWaitTime. 637d0d4..637d238 counts it
   down independently, then registers hitIDList[0]+level at 637d198.
   A flying hit and both landing hits can all be waiting at once. */
static __attribute__((noinline)) void impact_step(Word a,float dt){
    report_extra(a);
    /* Keep normal registration before collision. During damage or a
       move change the attack tick can be absent. Use OnUpdate then,
       without spending a second step on the frame of the interruption. */
    /* A table or area may change between the action and this callback.
       Validate even when the timer already advanced on the action. */
    advance_courage(a,extra.advanced?0.f:dt);
    extra.advanced=false;
    if(!(dt>0.f&&dt<=30.f))return;
    unsigned out=0;
    for(unsigned j=0;j<impact_count;j++){
        struct QueuedShell *q=impact+j;
        if(q->area!=B(a,0x1054)||q->sizes!=U(a,0x319c))continue;
        q->delay-=dt;
        if(q->delay<=0.f&&launch_shell(a,q,dt))continue;
        if(out!=j){
            impact[out].index=q->index;impact[out].primary=q->primary;
            impact[out].area=q->area;impact[out].delay=q->delay;
            impact[out].sizes=q->sizes;
            for(unsigned k=0;k<3;k++)impact[out].pos[k]=q->pos[k];
        }
        out++;
    }
    impact_count=out;
}
static bool set_sphere(Word mgr,Word h,unsigned index,const float pos[3],bool *placed){
    unsigned first=U(h,0x1c);
    if(first>=CAPACITY||first>=U(mgr,0x2830))return false;
    Word shape=mgr+0x2030+first*32;
    if(B(shape,0)!=1)return false;
    F(shape,4)=shells[index].radius;
    for(unsigned j=0;j<3;j++)F(shape,8+4*j)=pos[j];
    if(!*placed){
        *placed=true;
        forge_log(1,"[hammer] sphere=%u id=%u radius=%u cm=(%d,%d,%d)",
                  index,H(h,0x34),(unsigned)F(shape,4),(int)pos[0],(int)pos[1],(int)pos[2]);
    }
    return true;
}
static void position_embedded(Word manager,Word a){
    if(!same_shell(a))return;
    Word hit=a+0x3020+EXTRA;
    if(!B(hit,5))return;
    Word item=U(manager,0x2020);
    for(unsigned n=0;item&&item!=hit&&n<4096;n++)item=U(item,0x2c);
    if(item!=hit||!(B(hit,8)&1)||B(hit,7)!=B(a,0x1054))return;
    set_sphere(manager,hit,extra.index,extra.pos,&extra.placed);
}
/* GU 16b15c is the monster/player collision pass. The update before
   it has already built attack shapes at +2030. Use 16919c / 1696fc /
   16b8bc for the same timer, shape and list handling as embedded work.
   Never reserve a slot past the 64-entry attack shape bank. */
#ifdef HM_TRACE_CLOCKS
/* Local diagnostic build only. Observe the timer at collision dispatch,
   after the action update. No extra writes to player state. */
static void trace_collision(Word a){
    trace_draw_model(a,1);
    unsigned id=bound(a)?node:0;
    forge_log(1,"[hammer] clocks=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
        id,H(a,0x2506),H(a,0x250a),H(a,0x4b4),(unsigned)(F(a,0x500)*1000+.5f),
        (unsigned)(F(a,0x1c)*10000+.5f),(unsigned)(F(a,0x2b40)*1000+.5f),
        (unsigned)(burst_left*100+.5f),(unsigned)(bug_left[0]*100+.5f),
        (unsigned)(bug_left[1]*100+.5f),(unsigned)(bug_left[2]*100+.5f),
        H(a,0x13d6),B(a,0x2505),!!(U(a,0x2514)&0x400),
        (unsigned)(F(a,0x50c)*10000+.5f),(unsigned)(F(a,0x14b0)*10000+.5f),fall_mask);
    if(id||F(a,0x13e0)<F(a,0x13e4)||(B(a,0x2749)&2))
        forge_log(1,"[hammer] energy=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
            id,H(a,0x2506),H(a,0x250a),H(a,0x4b4),(unsigned)(F(a,0x500)*1000+.5f),
            (unsigned)(F(a,0x1c)*10000+.5f),B(a,0x2749),(unsigned)(F(a,0x276c)*1000+.5f),
            (unsigned)(F(a,0x13e0)*1000+.5f),(unsigned)(F(a,0x13e4)*1000+.5f),
            (unsigned)(F(a,0x2904)*1000+.5f));
}
#endif
#include "redirection.inc"
static Word collide_overlaps(Word manager,Word a);
static Word dispatch_spheres(Word manager){
    Word a=0;
    bool pending=wirefall_start||hm_redirect.align||own_hit||extra.live||overlap_mask||hm_redirect.armed;
#ifdef HM_TRACE_CLOCKS
    /* The observer uses the same validated local slot as the pass,
       including on idle frames with no outstanding attack. */
    Word local=roster_player();
#else
    Word local=pending?roster_player():0;
#endif
    bool valid=local==owner&&local_hammer(local);
    if(pending&&valid){
        if(local_action_locked(local)){
            /* The native pass at 16b1b4 tests work +5 before the
               next OnUpdate. Retire only our identified records,
               even if the outgoing area byte has not changed yet. */
            if(same_primary(local))B(local,0x3025)=0;
            discard_impacts(local);
        }else a=local;
    }
    /* Wirefall starts in forge_onUpdate, after GU's collision pass.
       Its native timer has already aged by the time F1 is checked.
       Align once on the first collision, retaining any longer protection.
       Normal rolls, Sway and Swap Evade start inside GU's action handler. */
    if(wirefall_start||hm_redirect.align){
        bool auto_start=hm_redirect.align;
        hm_redirect.align=false;
        wirefall_start=false;
        if(a&&bound(a)&&
           (auto_start?hm_redirect.automatic&&node==2984&&B(a,0x1054)==hm_redirect.area:
                       node==1118||node==1125)&&
           F(a,0x500)<=1.001f&&F(a,0x2b40)<move(node)->inv)
            F(a,0x2b40)=move(node)->inv;
    }
#ifdef HM_TRACE_CLOCKS
    if(valid)trace_collision(local);
#endif
    if(!a||(!extra.live&&!overlap_mask&&!hm_redirect.armed))return native_collision(manager);
    position_embedded(manager,a);
    if(!overlap_mask)return hammer_contact_pass(manager,a);
    return collide_overlaps(manager,a);
}
/* The downstream call may visit this hook again while our work is
   still linked. A second insertion would make a cycle and age it twice. */
static Word resolve_spheres(Word manager){
    static bool dispatching;
    if(dispatching||(!owner&&!held_spheres)||!manager||manager!=U(base,0x1857830))return native_collision(manager);
    /* A parked list can return after the hunter has gone away. Unlink
       our old records before any native walk, even without a live owner. */
    if(held_spheres&&!recover_spheres(manager))return native_collision(manager);
    if(!owner)return native_collision(manager);
    dispatching=true;
#ifdef HM_TRACE_CLOCKS
    collision_pass=++collision_seq;
#endif
    Word result=dispatch_spheres(manager);
#ifdef HM_TRACE_CLOCKS
    collision_pass=0;
#endif
    dispatching=false;
    return result;
}
/* Reserve stack space only for passes which actually overlap shells. */
struct ShellCell { Word work; uint16_t id,slot; Word shape[8]; };
/* Check only our private copy after the downstream pass. Its actor or
   equipment may already have been unloaded. */
static bool sphere_identity(Word h,Word a,unsigned id,unsigned area,Word sizes){
    return H(h,0x34)==id&&U(h,0x88)==SHELL_SPHERE&&U(h,0xc)==a&&U(h,0x70)==a&&
           !B(h,0x10)&&B(h,7)==area&&U(h,0x84)==sizes;
}
static __attribute__((noinline)) Word collide_overlaps(Word manager,Word a){
    struct ShellCell cells[SPHERES];
    unsigned area=B(a,0x1054),claimed[2]={0,0};
    Word sizes=U(a,0x319c);
    unsigned added=0,count=0;
    for(unsigned i=0;i<SPHERES;i++){
        unsigned bit=1u<<i;
        if(!(overlap_mask&bit)||(held_spheres&bit))continue;
        struct Outstanding *s=overlaps+i;
        Word h=(Word)(uintptr_t)s->work;
        if(!sizes||area==0xff||!sphere_identity(h,a,s->id,area,sizes)){
            overlap_mask&=~bit;
            continue;
        }
        call(0x16919c,h,0,0,0);
        if(U(base,0x1857830)!=manager)break;
        if(!B(h,5)){overlap_mask&=~bit;continue;}
        unsigned n=U(manager,0x2830);
        if(n>=CAPACITY)continue;
        call(0x1696fc,h,0,0,0);
        if(U(base,0x1857830)!=manager)break;
        if(U(manager,0x2830)!=n+1||U(h,0x1c)!=n||
           !set_sphere(manager,h,s->index,s->pos,&s->placed))continue;
        struct ShellCell *cell=cells+count++;
        cell->slot=n;cell->work=h;cell->id=s->id;
        for(unsigned k=0;k<8;k++)cell->shape[k]=U(manager,0x2030+32*n+4*k);
        call(0x16b8bc,manager,h,0,0);
        /* The old list may already contain h. Reserve the record even
           when we can no longer read its head to confirm insertion. */
        added|=bit;
        if(U(base,0x1857830)!=manager)break;
    }
    if(U(base,0x1857830)!=manager){
        hold_spheres(manager,added);
        return native_collision(manager);
    }
    Word result=hammer_contact_pass(manager,a);
    if(U(base,0x1857830)!=manager||!unlink_spheres(manager,added,count?claimed:0)){
        hold_spheres(manager,added);
        return result;
    }
    /* A peer can reuse an index in place, append a shape, or trim the
       bank. Never truncate its tail or clear a replacement in the middle. */
    unsigned end=U(manager,0x2830);
    while(count&&end<=CAPACITY){
        const struct ShellCell *cell=cells+--count;
        unsigned n=cell->slot;
        if(n>=end||(claimed[n>>5]&(1u<<(n&31)))||U(cell->work,0x1c)!=n||
           !sphere_identity(cell->work,a,cell->id,area,sizes))continue;
        Word shape=manager+0x2030+32*n;
        unsigned k=0;
        while(k<8&&U(shape,4*k)==cell->shape[k])k++;
        if(k!=8)continue;
        B(shape,0)=0;
        if(n+1==end)U(manager,0x2830)=--end;
    }
    for(unsigned i=0;i<SPHERES;i++){
        if(!(added&(1u<<i)))continue;
        struct Outstanding *s=overlaps+i;
        Word h=(Word)(uintptr_t)s->work;
        U(h,0x2c)=0;
        if(!sphere_identity(h,a,s->id,area,sizes))continue;
        if(!s->reported&&B(h,0xb4)==1&&U(h,0xac)&&U(h,0xb0)){
            s->reported=true;
            forge_log(1,"[hammer] shell contact=%u id=%u mv=%u ko=%u exhaust=%u",
                      s->index,H(h,0x34),H(h,0x38),B(h,0x56),B(h,0x59));
        }
    }
    return result;
}
static Word water_damage(Word a,Word b,Word c,Word d){
    if(defense.actor){
        bool was=defense.paused;
        defense.paused=true;
        Word result=native_damage(a,b,c,d);
        defense.paused=was;
        return result;
    }
    /* CounterAttack.update refreshes the active flag every legal frame.
       stockDamage checks this flag, not the success flag that the F28
       HammerCanCounterAttack branch reads. Keep accepting eligible hits
       until 173 exits, even if an earlier hit already armed the branch.
       GU retains per-attack de-duplication. Never add a global timer. */
    if(water&&node==4225&&defense_bound(a)&&B(a,0x31e0)&&(int16_t)H(a,0x321c)>=0){
        unsigned kind=B(a,0x3216);
        float f=F(a,0x500);
        bool eligible=evasive_damage(kind);
        bool accept=eligible&&f>=COUNTER_START&&f<COUNTER_END+1;
        if(accept){
            countered=true;
            B(a,0x31e0)=0;
        }
        forge_log(1,"[hammer] water result=%u f100=%u type=%u damage=%u hp=%u",
                  accept,(unsigned)(f*100+.5f),kind,H(a,0x321c),H(a,0x13d6));
    }
    return damage_dispatch(a,b,c,d);
}
static bool hookable(Word site,Word second){
    return (U(site,0)==0xe92d4ff0&&U(site,4)==second)||
           (U(site,0)==0xe51ff004&&U(site,4)&&!(U(site,4)&3));
}
static bool install_mechanics(void){
    Word damage=base+0x2ee508,collision=base+0x16b15c;
    if(!hookable(damage,0xe28db01c)||!hookable(collision,0xe24dd00c))return false;
    /* Confirm the stock builder's explicit-clock selector, mode 0 and
       call into GU damage initialization before using this layout. */
    if(!hookable(base+0x2b72d4,0xe24dd014)||U(base,0x2b7478)!=0xe3180901||
       U(base,0x2b74f8)!=0xeb000073||U(base,0x162891c)!=7u)return false;
    forge_hook_create((void*)damage,(void*)water_damage,(void**)&native_damage);
    if(!native_damage)return false;
    forge_hook_create((void*)collision,(void*)resolve_spheres,(void**)&native_collision);
    return native_collision&&install_silk_hooks();
}
