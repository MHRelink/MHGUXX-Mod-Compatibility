/* Each new cut reserves its own GU hit id. Keeping these two work
 * records independent is essential for attacks using both hands. */
static struct Contact {
    unsigned id,index,count;
    Word seen[12];
    bool live,beast,aerial;
    float element_mode;
} contacts[3];
enum { WORK_BYTES=0xb8, NO_SHARP_COST=0x08000000u };
/* A third independent work exists on F21 of the spiral finisher.
 * The previous left strike refresh and the large left strike both
 * start here. Preserve the former until its own hit window ends. */
static _Alignas(16) Word overlap_work[WORK_BYTES/4];
static Word overlap(void){return (Word)(uintptr_t)overlap_work;}
static struct Contact *resolve_contact(Word a,Word work){
    if(work==a+0x3020)return contacts;
    if(work==a+0x30d8)return contacts+1;
    if(work==overlap())return contacts+2;
    return 0;
}
#include "db_gear.inc"
#include "db_offense.inc"
/* GU 177450 and 177db8 share the same test. Marking every drill or
   spin as a stock jump would also add mounting buildup on every hit,
   even with +A4=0. Only the ordinary jump has a matching w11 pair. */
static bool db_native_air(Word hit){
    unsigned type=B(hit,0x3a);
    return (type>=34&&type<=36)||type==73||(U(hit,0x40)&0x80000000u);
}
static bool db_aerial_blade(unsigned mid){
    switch(mid){
    case 148:case 150:                 /* aerial flurry and follow-up */
    case 172:case 178:                 /* Demon Flight rise, air Feral */
    case 199:case 200:case 201:        /* spine entry, loops and exit */
    case 213:case 214:case 217:case 218:case 219: /* Spiral Slash */
        return true;
    default:return false;
    }
}
/* 177688 clamps a zero-scaled status with a nonzero base to one.
   Suppress only this private work's ailment requests at source, not
   the weapon, element, part, hitstop or original equipment data. */
static void db_no_ailment(Word hit){
    TRACE("[db] no ailment id=%u attr=%x high=%x base=%u",H(hit,0x34),U(hit,0x48),U(hit,0x4c),H(hit,0x50));
    U(hit,0x48)&=~0x3000fu;
    U(hit,0x4c)&=~8u;
}
typedef float (__attribute__((pcs("aapcs-vfp"))) *Physical)(Word);
static Physical physical_original;
static float __attribute__((pcs("aapcs-vfp"))) db_physical(Word hit){
    float rate=db_gear_physical(hit,physical_original(hit));
    Word a=owner;
    if(!a)return rate;
    const struct Contact *c=resolve_contact(a,hit);
    if(!c)return rate;
    if(!c->live||H(hit,0x34)!=c->id||U(hit,0xc)!=a||!bound(a))return rate;
    if(c->beast){
        /* GU returns attack / 100 with flat bonuses already included.
           Only the multiplicative weapon term receives Feral's bonus. */
        float basis=db_base[0]&&db_external()&&!db_skills_inactive()?
            (float)db_base[0]*.0001f:rate;
        float adjusted=rate+basis*(DB_KijinJyuAttackRate-1.f);
        TRACE("[db] beast raw id=%u in1000=%u out1000=%u",c->id,(unsigned)(rate*1000.f+.5f),
            (unsigned)(adjusted*1000.f+.5f));
        rate=adjusted;
    }
    if(db_effective_bits()||(db_external()&&!db_skills_inactive()&&
       (db_base[0]||(db_policy&((3u<<22)|(15u<<26)))||((db_vitals>>9)&15u)||(db_mantles>>18)||db_dragon)))
        rate=db_offense_physical(a,hit,rate);
    if(c->aerial&&!db_native_air(hit)&&call(0x2864c4,a,199,0,0)==1){
        TRACE("[db] airborne node=%u id=%u channel=%u raw1000=%u->%u",node,c->id,
              (unsigned)(c-contacts),(unsigned)(rate*1000.f+.5f),(unsigned)(rate*1100.f+.5f));
        rate*=1.1f;
    }
    return rate;
}
static unsigned next_strike;
static float gain_remainder;
/* Sunbreak's dual-blade draw is (rng % 100) > 65. Use the same share
   evenly over backspin strikes, before GU applies its own
   zone/skill rules. Never refund points or change a hunter's equipment. */
static unsigned spin_edge;
static bool spin_cut(unsigned n){
    return n==4317||n==4316||n==4313||n==4315;
}
static bool connected;
static float rate(void){return moves[node].speed;}
/* GU multiplies the HDP value on better hit zones. The drill and
   backspin already have a paced attack track and a separate finisher.
   Restrict this to the newly allocated work, never the actor's timers. */
static bool rapid_chain(unsigned id){
    return id==4168||id==4170||id==4313||id==4316||id==4317||
        thrust(id)||drilling(id)||moves[id].mid==219;
}
static void retire_blade(Word a,unsigned channel){
    struct Contact *c=contacts+channel;
    Word work=a+0x3020+channel*0xb8;
    if(c->live&&H(work,0x34)==c->id&&U(work,0xc)==a){
        B(work,5)=0;
        U(work,0x30)&=~0x100u;
        F(work,0x60)=0;
    }
    c->live=false;
}
static void stop_blades(Word a,bool release_all){
    for(unsigned i=0;i<2;i++){
        struct Contact *c=contacts+i;
        if(c->live&&(release_all||!strikes[c->index].carry))retire_blade(a,i);
    }
    contacts[2].live=false;
    connected=false;next_strike=0;
}
static void register_strike(Word a,unsigned index,float left){
    const struct Strike *s=strikes+index;
    unsigned channel=s->shape==13||s->shape==15||s->shape==18||s->shape==20||s->shape==22?0:1;
    Word r=a+0xb8*channel;
    struct Contact *c=contacts+channel;
    if(c->live&&B(r,0x3025)&&H(r,0x3054)==c->id&&c->index>=moves[node].hit&&
       c->index<index&&strikes[c->index].start==s->start&&strikes[c->index].work!=s->work){
        for(unsigned i=0;i<ARRAY_SIZE(overlap_work);i++)overlap_work[i]=U(r,0x3020+i*4);
        U(overlap(),0x2c)=0;
        contacts[2]=*c;
        TRACE("[db] overlap node=%u first=%u second=%u id=%u",node,strikes[c->index].id,s->id,c->id);
    }
    call(0x2b7240,a,channel,channel+1,0);
    c->live=true;c->count=0;c->index=index;
    c->id=H(r,0x3054);
    /* Record the phase on creation, including the overlapping hit.
       Landing-only requests never inherit the preceding jump's phase. */
    Word hit=r+0x3020;
    c->aerial=B(a,0x2505)==2&&db_aerial_blade(moves[node].mid);
    if(node==4028&&B(a,0x2505)==2&&(s->id==70||s->id==71)&&!db_native_air(hit))
        B(hit,0x3a)=s->id==70?73:35; /* GU w11 rows 61 / 62 */
    U(r,0x30a8)=s->shape;
    bool beast=demon(a)&&feral;
    c->beast=beast;
    float elem=demon(a)?(beast?1.f:DB_KijinElementAttackRate):arch(a)?DB_KijinKyoukaElementAttackRate:1.f;
    c->element_mode=elem;
    H(r,0x3058)=s->mv;
    bool cost=s->sharp;
    if(cost&&spin_cut(node)){
        spin_edge+=34;
        cost=spin_edge>=100;
        if(cost)spin_edge-=100;
    }
    if(!cost)U(r,0x3050)|=NO_SHARP_COST;
    else U(r,0x3050)&=~NO_SHARP_COST;
    B(r,0x3076)=B(r,0x3077)=B(r,0x3079)=0;
    /* Both element and status scale in normal Demon and Archdemon Mode.
       Choose the per-hit factor from the actual hand's active GU type. */
    Word attr=U(r,0x3068);
    Word info=U(a,0x13c4);
    if(db_offense.trigger>0.f&&info&&db_external()&&!db_skills_inactive()&&s->abnormal){
        /* GU channel 0 is the second attribute when both hands differ. */
        unsigned hand=!channel&&H(info,0x344)?1:0;
        unsigned type=H(info,0x342+2*hand),value=H(info,0x346+2*hand);
        TRACE("[db] status id=%u hand=%u type=%u base=%u mask=%x",c->id,hand,type,value,attr);
        if(type>=6&&type<=9&&value&&
           !(attr&0x200302ffu)&&!(U(hit,0x4c)&8u)&&!H(hit,0x50)){
            attr|=(unsigned[]){2,4,1,0x20000}[type-6];
            U(r,0x3068)=attr;
            H(hit,0x50)=value;
            TRACE("[db] forced id=%u mask=%x value=%u",c->id,attr,value);
        }
    }
    F(r,0x30b4)*=.01f*(attr&0x2f0u?s->element:s->abnormal)*(attr&(0x2f0u|0x2000fu)?elem:1.f);
    if(!s->abnormal)db_no_ailment(hit);
    F(r,0x30b8)*=.01f*s->part;
    if(rapid_chain(node)){
        B(r,0x308c)=0;
        U(r,0x3050)&=~8u;
    }else B(r,0x308c)=s->stop>1?s->stop:0;
    F(r,0x307c)=0;
    float step=delta(a);
    if(U(r,0x3050)&0x200)step*=rate();
    else left/=rate();
    F(r,0x3080)=left+step;
    B(r,0x3025)=1;
    TRACE("[db] cut node=%u req=%u channel=%u id=%u mv=%u elem=%u shape=%u f100=%u attr=%x",node,s->id,channel,c->id,
          H(r,0x3058),(unsigned)(F(r,0x30b4)*100+.5f),s->shape,(unsigned)(F(a,0x500)*100+.5f),attr);
}
static void cuts(Word a,float f){
    const struct Move *m=moves+node;
    /* These child exits delete by animation frame. GU's work clock can
       lag the motion by a tick at the floor or after a hit stop. */
    if(contacts[0].live&&(node==4028||node==4030)){
        const struct Strike *s=strikes+contacts[0].index;
        if(node==4030?f>=strikes[moves[4301].hit].len:s->carry&&f>=s->start+s->len)
            retire_blade(a,0);
    }
    while(next_strike<m->count){
        unsigned i=m->hit+next_strike;
        const struct Strike *s=strikes+i;
        if(f<s->start)break;
        next_strike++;
        float left=s->start+s->len-f;
        if(left>0.f)register_strike(a,i,left);
    }
}
/* 4030 branches at the second blade's start. A short jump gets the
   landing-only request. A blade already swinging keeps its GU hit ID
   and seen list. GU also checks the motion associated with the work
   in 16919c before collision, so update the single 1696c4 binding. */
static void jump_landing(Word a,float frame){
    const struct Strike *cut=strikes+moves[4028].hit+1;
    unsigned index=moves[4301].hit;
    float duration=strikes[index].len;
    if(frame<=JUMP_LAND_LIMIT){
        register_strike(a,index,duration);
        return;
    }
    struct Contact *c=contacts;
    Word h=a+0x3020;
    if(frame>=cut->start+cut->len||!c->live||strikes+c->index!=cut||
       U(h,0xc)!=a||H(h,0x34)!=c->id||U(h,0x88)!=(unsigned)cut->shape)return;
    if(U(h,0x30)&0x100u)U(h,0x74)=call(0x53a058,a,0,0,0);
    F(h,0x60)=duration+delta(a);
    B(h,5)=1;
    TRACE("[db] jump carry req=%u id=%u air100=%u left=%u",cut->id,c->id,(unsigned)(frame*100),(unsigned)duration);
}
static Word struck(Word a,Word work,Word target,Word type){
    if(a&&a==owner&&type==1&&target&&work&&bound(a)&&
       B(work,0xb4)==1&&U(work,0xac)&&U(work,0xb0)==target){
        struct Contact *c=resolve_contact(a,work);
        if(c&&c->live&&H(work,0x34)==c->id&&c->count<ARRAY_SIZE(c->seen)){
            unsigned i=0;
            while(i<c->count&&c->seen[i]!=target)i++;
            if(i==c->count){
                c->seen[c->count++]=target;
                db_offense_contact(a,work);
                db_wind_hit(a);
                const struct Strike *s=strikes+c->index;
                if(c->count==1&&spin_cut(node)&&s->sharp){
                    TRACE("[db] spin cost id=%u allow=%u edge=%u",c->id,
                        !(U(work,0x30)&NO_SHARP_COST),U(a,0x2774));
                }
                connected=true;
                if(demon(a)&&s->gain){
                    gain_remainder+=s->gain*(feral?DB_KijinKyoukaGaugeRateJyuu:DB_KijinKyoukaGaugeRateNormal);
                    unsigned amount=(unsigned)gain_remainder;
                    gain_remainder-=amount;
                    gauge(a,amount);
                    if(U(a,0x2780)==100)gain_remainder=0.f;
                }
                TRACE("[db] contact node=%u req=%u id=%u target=%x part=%x gauge=%u flags=%u at=%d,%d,%d",node,s->id,c->id,
                   target,U(work,0xac),U(a,0x2780),B(a,0x3370)&3,(int)F(work,0x20),(int)F(work,0x24),(int)F(work,0x28));
                /* Only confirmed, deduplicated blade contacts. The
                   private kunai work and missed swings stay separate. */
                if(s->mv>0){
                    float point[3]={F(work,0x20),F(work,0x24),F(work,0x28)};
                    bool heavy=s->mv>=18;
                    if(moves[node].mid==219&&(s->id==153||s->id==154||s->id==159||s->id==160))
                        silk_note(a,SND_part);
                    fx_at(a,heavy?FX_STRIKE:FX_CUT,point,heavy?.50f:rapid_chain(node)?.28f:.36f);
                }
                attack_event(a,target,work,c->index);
                contact_feedback(a,s);
            }
        }
    }
    return call(0x11ba9c8,a,work,target,type);
}
