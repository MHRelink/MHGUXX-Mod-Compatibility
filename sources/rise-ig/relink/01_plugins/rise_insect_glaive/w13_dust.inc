/* A powder is left by a confirmed Kinsect strike, never by projection of a
   mark. 001 and 050 have different hurt radii and lifetimes. The damage
   work, including its status buildup, is owned by GU for one collision
   pass at a time (w13_pulses.inc). */
enum { DUST_COUNT=7, DUST_MEND=4 };
struct DustCloud {
    unsigned req,power;
    float pos[3],age,glow;
};
struct DustMend {
    float pos[3],life;
    unsigned req;
};
static struct DustState {
    Word actor,gear,kin,mark;
    unsigned species,area,part,odd,last,stock,mixed,good,strength;
    int stamina,refund;
    float clock,delay,swirl,stored;
    bool auto_run,circling,hit,gather;
    float center[3];
    struct DustCloud cloud[DUST_COUNT];
    struct DustMend heal[DUST_COUNT+1];
    struct {float from[3];unsigned req;} trails[DUST_COUNT];
    unsigned trails_used;
    struct KinRegistration flight;
    float follow;
    Word descriptor;
} dust;
static void dust_fx(Word a,const float *pos,unsigned req,unsigned kind);
static bool dust_local(Word a,Word k){
    return a&&a==dust.actor&&k&&k==dust.kin&&B(a,0x1054)==dust.area&&
        hit_actor(a,dust.gear)&&ig_species(a)==dust.species&&kin_owner_is(a,k,dust.descriptor);
}
static bool dust_near(const float *p,const float *q,float r){
    float x=p[0]-q[0],y=p[1]-q[1],z=p[2]-q[2];
    return x*x+y*y+z*z<=r*r;
}
static void dust_clear(void){
    dust.actor=dust.kin=dust.mark=0;
    dust.odd=dust.stock=dust.mixed=dust.good=dust.strength=0;
    dust.clock=dust.swirl=dust.stored=dust.delay=0.f;
    dust.auto_run=dust.circling=dust.hit=dust.gather=false;
    dust.refund=0;
    for(unsigned i=0;i<ARRAY_SIZE(dust.cloud);i++)dust.cloud[i].req=0;
    for(unsigned i=0;i<ARRAY_SIZE(dust.heal);i++)dust.heal[i].req=0;
}
static void dust_end_auto(Word k,bool unmark){
    dust.auto_run=dust.circling=false;
    dust.delay=0.f;
    if(unmark&&k&&dust.kin==k&&U(k,0x1610)&&
       morph_weapon_entry(0x47f2f8,0xe92d4830,0xe1a04000)){
        /* Native release also disposes of GU's own mark graphic. */
        call(0x47f2f8,k,0,0,0);
        dust.mark=0;dust.clock=0.f;
    }
}
static void dust_cancel(void){
    if(!dust.gather)return;
    dust.gather=false;
    TRACE("[ig] dust cancel stored=%u damage=%u heal=%u",dust.stock,dust.mixed,dust.good);
}
static void dust_order(Word a,Word k,unsigned request){
    if(!dust_local(a,k))return;
    dust_cancel();
    dust_end_auto(k,request==0||node==4146);
}
static bool dust_ready(Word a,Word k){
    return !dust.gather&&dust_local(a,k)&&kin_bonus[dust.species]==KB_VORTEX;
}
static bool dust_launching(Word k){
    if(!dust.auto_run||!dust_ready(owner,k)||!kin_mark(owner,k)||U(k,0x1610)!=dust.mark||
       B(k,0x1634)!=dust.part)return false;
    if(H(k,0x15be)==0)return dust.circling;
    /* A floor collision leaves this particular marked attack inactive
       in GU's rebound. An unrelated wall collision is not a hit. */
    Word h=k+0x13a8;
    return H(k,0x15be)==2&&dust.hit&&!dust.circling&&
           H(h,0x34)==dust.last&&throw_work(k,h)&&same_kin_row(h,dust.flight);
}
static bool dust_hold(Word k){
    return k&&dust.gather&&k==dust.kin&&dust_local(owner,k)&&!U(k,0x15bc)&&
        B(k,5)==1&&!B(k,0x13ad)&&!B(owner,0x31e0)&&H(owner,0x2506)!=64;
}
static void dust_begin(Word a,Word k){
    if(!dust_ready(a,k)||!quick_can_hover(k))return;
    float pos[]={F(k,0x40),F(k,0x44),F(k,0x48)};
    if(!pulse_position(a,pos))return;
    TRACE("[ig] dust request state=%u/%u phase=%u circling=%u mark=%x part=%u",
          H(k,0x15bc),H(k,0x15be),B(k,5),dust.circling,U(k,0x1610),B(k,0x1634));
    if(U(k,0x15bc)!=0)call(0x480af4,k,0,0,0);
    if(!dust_local(a,k)||U(k,0x15bc)||B(k,0x13ad))return;
    dust_end_auto(k,true);
    if(!dust_local(a,k)||U(k,0x15bc)||B(k,0x13ad)||U(k,0x1610))return;
    dust.gather=true;dust.swirl=0.f;dust.trails_used=0;
    for(unsigned j=0;j<3;j++)dust.center[j]=pos[j];
    call(0x11d2698,a,-KIN_ABSORB_DRAIN,0,0);
    dust_fx(a,dust.center,7,1);
    TRACE("[ig] dust start i=%u stock=%u point=%d,%d,%d stamina=%d",dust.species,dust.stock,
          (int)pos[0],(int)pos[1],(int)pos[2],(int16_t)H(a,0x3340));
}
static bool dust_source(Word a,Word k,bool casting){
    if(!dust_local(a,k)||recall.waiting||glide.insect||dust.gather||blocked()||
       H(k,0x15bc)!=1||H(k,0x15be)>1||B(k,5)!=2||!throw_work(k,k+0x13a8))return false;
    if(casting)return awake.insect==k&&awake.tuned&&!awake.seen;
    return !awake.thrown&&dust.auto_run&&dust.circling&&kin_mark(a,k)&&dust.mark==U(k,0x1610);
}
static void dust_contact(Word a,Word k,bool casting){
    Word h=k+0x13a8;
    if(!dust_source(a,k,casting)||!U(h,0xac)||!U(h,0xb0)||B(h,0xb4)!=1)return;
    unsigned id=H(h,0x34),power=casting?awake.mv:H(h,0x38);
    if((dust.hit&&id==dust.last)||!power||power>=4096)return;
    float at[]={F(h,0x20),F(h,0x24),F(h,0x28)};
    if(!pulse_position(a,at))return;
    static const uint8_t kinds[][2]={{0,0},{2,2},{1,1},{3,3},{4,4},{1,2},{4,1},{3,4},{4,2}};
    unsigned type=kin_dust[dust.species];
    if(!type||type>=ARRAY_SIZE(kinds))return;
    struct DustCloud *c=dust.cloud;
    for(unsigned i=0;i<ARRAY_SIZE(dust.cloud);i++){
        struct DustCloud *v=dust.cloud+i;
        if(!v->req){c=v;break;}
        if(v->age>c->age)c=v;
    }
    dust.last=id;dust.hit=true;
    c->req=kinds[type][dust.odd];dust.odd^=1;
    c->power=power;
    c->age=c->glow=0.f;
    for(unsigned j=0;j<3;j++)c->pos[j]=at[j];
    if(!casting){
        dust.circling=false;
        dust.flight=kin_row(h);dust.follow=0.f;
        dust.delay=kin_bonus[dust.species]==KB_AUTO?CLOUD_MARK_DELAY*2/3:CLOUD_MARK_DELAY;
    }
    TRACE("[ig] dust cloud req=%u from=%u power=%u throw=%u point=%d,%d,%d",c->req,id,power,casting,
          (int)at[0],(int)at[1],(int)at[2]);
}

static void dust_mend(Word a,const float *at,unsigned req){
    struct DustMend *h=dust.heal;
    for(unsigned i=0;i<ARRAY_SIZE(dust.heal);i++){
        struct DustMend *p=dust.heal+i;
        if(!p->req){h=p;break;}
        if(p->life<h->life)h=p;
    }
    for(unsigned j=0;j<3;j++)h->pos[j]=at[j];
    h->req=req;h->life=kin_shells[req].end;
    dust_fx(a,at,req,2);
}
static void dust_restore(Word a,float dt){
    float p[]={F(a,0x40),F(a,0x44)+90.f,F(a,0x48)};
    for(unsigned i=0;i<ARRAY_SIZE(dust.heal);i++){
        struct DustMend *h=dust.heal+i;
        if(!h->req)continue;
        /* 60-frame healing volume. A hunter entering late gets a single
           application. No effect is copied onto a new actor or area. */
        if(dust_near(p,h->pos,kin_shells[h->req].radius)&&
           dust_local(a,dust.kin)&&H(a,0x2506)<512){
            call(0x2a451c,a,kin_heal[h->req],0,0);
            TRACE("[ig] dust heal req=%u amount=%u hp=%u",h->req,kin_heal[h->req],H(a,0x13d6));
            h->req=0;
        }else if((h->life-=dt)<=0.f)h->req=0;
    }
}
static bool dust_pulse(Word a,unsigned req,unsigned power,unsigned count,float *pos){
    if(!power||!count||count>DUST_COUNT||!((req>=1&&req<=3)||(req>=12&&req<=14)))return false;
    const struct KinShell *s=kin_shells+req;
    /* +2acfb8: poison, paralysis, blast. Do not mix GU melee's random
       status roll, weapon element, sharpness, or an extract into a cloud. */
    unsigned mask=s->status==8?2:s->status==7?4:s->status==10?0x20000:0;
    if(!mask||!s->mv||!s->end)return false;
    struct KinPulse *p=pulse_alloc(a,dust.kin,req,pos);
    if(!p)return false;
    pulse_base(p,0);
    Word h=(Word)p->work;
    /* For several powders 'power' already sums all gathered clouds.
       50 * 1.6 = 80 per cloud, including healing clouds in the mix. */
    unsigned factor=count>1?8:5;
    unsigned damage=(power*s->mv*factor+GU_KIN_BASE*5/2)/(GU_KIN_BASE*5);
    H(h,0x38)=damage<1?1:damage>32767?32767:damage;
    U(h,0x30)=0x08000400;U(h,0x48)=mask;H(h,0x50)=s->points;
    F(h,0x94)=1.f;p->end=s->end;
    dust_fx(a,pos,req,2);
    TRACE("[ig] dust explode req=%u n=%u dmg=%u mask=%x points=%u pos=%d,%d,%d",
          req,count,H(h,0x38),mask,s->points,(int)pos[0],(int)pos[1],(int)pos[2]);
    return true;
}
static void dust_explode(Word a,struct DustCloud *c){
    if(!c->req)return;
    if(c->req==DUST_MEND)dust_mend(a,c->pos,c->req);
    else if(!dust_pulse(a,c->req,c->power,1,c->pos))return;
    c->req=0;
}
static void dust_empty(void){
    dust.stock=dust.mixed=dust.good=dust.strength=0;
    dust.stored=0.f;
}
static void dust_vortex(Word a,Word k,float dt){
    if(!dust.gather){
        if(dust.stock&&(dust.stored-=dt)<=0.f)dust_empty();
        return;
    }
    if(U(k,0x15bc)||B(k,0x13ad)||B(a,0x31e0)||H(a,0x2506)==64||!drawn(a)){
        dust_cancel();return;
    }
    float last=dust.swirl;
    dust.swirl+=dt;
    if(last==0.f){
        for(unsigned i=0;i<ARRAY_SIZE(dust.cloud)&&dust.stock<DUST_COUNT;i++){
            struct DustCloud *c=dust.cloud+i;
            if(!c->req||!dust_near(c->pos,dust.center,kin_shells[7].radius))continue;
            dust.stock++;dust.strength+=c->power;
            if(c->req==DUST_MEND)dust.good++;
            else dust.mixed=c->req;
            dust.stored=CLOUD_MERGED;
            unsigned n=dust.trails_used++;
            dust.trails[n].req=c->req;
            for(unsigned j=0;j<3;j++)dust.trails[n].from[j]=c->pos[j];
            dust_fx(a,c->pos,c->req,1);
            c->req=0;
        }
        TRACE("[ig] dust absorb stock=%u heal=%u kind=%u power=%u",dust.stock,dust.good,dust.mixed,dust.strength);
    }
    if(!dust.stock){
        if(dust.swirl>=CLOUD_ABSORB)dust_cancel();
        return;
    }
    if(dust.swirl<CLOUD_GATHER){
        if((unsigned)(dust.swirl/15)!=(unsigned)(last/15))dust_fx(a,dust.center,7,1);
        /* Separate nearby clouds even when all contacts share one point.
           Bound the spawn rate for a full seven-cloud gather. */
        float interval=dust.trails_used<=3?4.f:7.f;
        if((unsigned)(dust.swirl/interval)!=(unsigned)(last/interval)){
            float t=dust.swirl/CLOUD_GATHER,v=t*(2.f-t);
            for(unsigned i=0;i<dust.trails_used;i++){
                float p[3];
                for(unsigned j=0;j<3;j++)
                    p[j]=(1.f-v)*dust.trails[i].from[j]+v*dust.center[j];
                float radius=4.f*t*(1.f-t)*(121.f+14.f*(i%3));
                unsigned angle=i*25033+(unsigned)((t+t*t*.6f)*65536.f);
                p[0]+=radius*hm_hud_sine(angle);
                p[1]+=radius*(.32f+.66f*hm_hud_sine(angle+16384));
                p[2]+=radius*hm_hud_sine(angle+16384);
                dust_fx(a,p,dust.trails[i].req,1);
            }
        }
        return;
    }
    if(dust.swirl<CLOUD_GATHER+CLOUD_EXPLODE)return;
    if(dust.mixed&&!dust_pulse(a,11+dust.mixed,dust.strength,dust.stock,dust.center)){
        if(dust.swirl>=CLOUD_GATHER+CLOUD_EXPLODE+6)dust_cancel();
        return;
    }
    if(dust.good)dust_mend(a,dust.center,15);
    TRACE("[ig] dust vortex count=%u heal=%u type=%u",dust.stock,dust.good,dust.mixed);
    dust_empty();dust.gather=false;
}

static void dust_stamina(Word a,Word k){
    int now=(int16_t)H(a,0x3340);
    if(now<0)return;
    unsigned bonus=kin_bonus[dust.species];
    if(bonus==KB_RECOVER&&H(k,0x15bc)==0&&H(k,0x15be)==3&&now>dust.stamina){
        /* GU decides the tick and capacity. Only duplicate a real
           positive recovery on the wrist, never a scripted refill. */
        int got=now-dust.stamina;
        if(got<=CLOUD_RECOVER&&!recall.waiting)call(0x11d2698,a,got,0,0);
    }else if(bonus==KB_ECONOMY&&now<dust.stamina){
        /* Retain fractions. In particular native one-point flight
           drain still consumes nine points over ten ordinary ticks. */
        dust.refund+=dust.stamina-now;
        if(dust.refund>=10){
            call(0x11d2698,a,dust.refund/10,0,0);
            dust.refund%=10;
        }
    }
    dust.stamina=(int16_t)H(a,0x3340);
}
static void dust_auto(Word a,Word k,float dt){
    if(!drawn(a)){
        if(dust.auto_run||dust.mark)dust_end_auto(k,true);
        return;
    }
    if(!kin_mark(a,k)){
        dust_end_auto(k,false);dust.mark=0;dust.clock=0.f;return;
    }
    Word target=U(k,0x1610);
    unsigned part=B(k,0x1634);
    float timer=F(k,0x1630);
    bool retarget=target!=dust.mark||part!=dust.part;
    bool fresh=retarget||timer>dust.clock;
    /* A new target has not authorized a stop of the old outbound
       flight. Wait for its own confirmed launch from detached idle. */
    if(retarget)dust.hit=dust.circling=false;
    dust.mark=target;dust.part=part;dust.clock=timer;
    if(dust.gather||recall.waiting||glide.insect||awake.thrown)return;
    if(fresh){
        dust.auto_run=true;dust.delay=0.f;
        TRACE("[ig] dust mark target=%x part=%u state=%u/%u",target,part,H(k,0x15bc),H(k,0x15be));
    }
    if(!dust.auto_run)return;
    unsigned group=H(k,0x15bc),step=H(k,0x15be);
    /* A successful GU strike can rebound through 1/2 for 100 frames
       before becoming detached idle (0/0). Keep the mark, never issue
       an order during the rebound. A manual recall clears it earlier. */
    if((!group&&step==2)||(group==1&&(step==12||(step==2&&!dust.hit)))){
        dust_end_auto(k,false);return;
    }
    if(dust.delay>0.f)dust.delay-=dt;
    /* GU's regular piercing order continues on its last bearing. From
       below the mark that can carry the insect well beyond the cloud.
       Let GU complete the impact and color pickup, then request its
       detached hover. Never stop an unrelated flight or a new order. */
    if(group==1&&step<=1&&dust.hit&&!dust.circling&&B(k,5)==2){
        Word h=k+0x13a8;
        if(!throw_work(k,h)||!same_kin_row(h,dust.flight)||H(h,0x34)!=dust.last){
            dust_end_auto(k,false);return;
        }
        if(dust.follow<10.f&&(dust.follow+=dt)>=10.f&&B(h,5)){
            call(0x480af4,k,0,0,0);
            TRACE("[ig] dust hover id=%u state=%u/%u stock=%u",dust.last,H(k,0x15bc),H(k,0x15be),B(a,0x3350));
        }
        return;
    }
    /* Only request a new native flight from GU's detached idle/roam or
       docked state. Never restart a sweep, a return or a live contact. */
    if(group||(step>1&&step!=3)||B(k,0x13ad)||B(a,0x31e0)||H(a,0x2506)==64)return;
    if(dust.circling){
        dust.circling=false;
        if(!fresh)dust.delay=CLOUD_MARK_DELAY;
    }
    if(dust.delay>0.f||(int16_t)H(a,0x3340)<CLOUD_START)return;
    float aim[]={F(k,0x15d0),F(k,0x15d4),F(k,0x15d8)};
    if(!pulse_position(a,aim))return;
    call(0x4824dc,k,1,0,0);
    if(!dust_local(a,k)||!((H(k,0x15bc)==0&&H(k,0x15be)==4)||
         (H(k,0x15bc)==1&&H(k,0x15be)<=1)))return;
    call(0x11d2698,a,-CLOUD_STAMINA,0,0);
    dust.circling=true;dust.hit=false;
    TRACE("[ig] dust launch species=%u part=%u stamina=%d state=%u/%u",dust.species,part,
          (int16_t)H(a,0x3340),H(k,0x15bc),H(k,0x15be));
}
static void dust_tick(Word a,float dt){
    Word k=U(a,0x3338);
    if(!dust_local(a,k)){
        unsigned species=ig_species(a);
        if(!dust.actor&&!kin_dust[species])return;
        dust_clear();
        if(!kin_dust[species]||!hit_actor(a,U(a,0x13c4))||!throw_owner(a,k))return;
        dust.actor=a;dust.kin=k;dust.species=species;dust.area=B(a,0x1054);
        dust.descriptor=U(k,0x136c);
        dust.gear=U(a,0x13c4);dust.stamina=(int16_t)H(a,0x3340);
    }
    if(!(dt>0.f&&dt<=6.f))return;
    dust_stamina(a,k);
    dust_vortex(a,k,dt);
    dust_auto(a,k,dt);
    dust_restore(a,dt);
    for(unsigned i=0;i<ARRAY_SIZE(dust.cloud);i++){
        struct DustCloud *c=dust.cloud+i;
        if(!c->req)continue;
        c->glow-=dt;c->age+=dt;
        if(c->age>=CLOUD_DUST){c->req=0;continue;}
        if(c->glow<=0.f){dust_fx(a,c->pos,c->req,0);c->glow+=14.f;}
    }
}
