/* W12 394 uses field Bank 0 MOT420. GU makes the actual 1/140
   transition via +2d0bd8 and retains both native root trajectories,
   ledge alignment, collision, and the exit to a walk or idle. */
static struct Crest {
    Word actor,area,pool,resource,common,donor,anim;
    Word clip[2],table[2];
    unsigned grace;
#ifdef HH_TRACE
    unsigned reported;
#endif
} crest;

static bool crest_own(Word a){
    return a&&crest.actor==a&&owner==a&&!active&&!action_locked(a)&&
           crest.pool==bank&&U(a,0xf18)==crest.anim&&B(a,0x1054)==crest.area&&
           !drawn(a)&&!B(a,0x31e0);
}
static void crest_tick(Word a){
    if(!crest_own(a)||H(a,0x2506)!=1){crest.actor=0;return;}
    unsigned n=H(a,0x250a);
    if(n==140)crest.grace=0;
    else if(n==30&&crest.grace)crest.grace--;
    else crest.actor=0;
}
static void start_crest(Word a){
    crest.actor=0;
    Word res=U(a,0xf04),donor=body_rows(2420);
    if(!res||(res&3u)||!donor||lengths[clip_for[2420]]!=73)return;
    Word common=U(res,0x64);
    if(!common||(common&3u)||H(common,6)!=171)return;
    for(unsigned i=0;i<2;i++){
        Word m=U(common,8+4*(i?71:73));
        if(!m||(m&3u)||U(m,4)!=PACE_ROWS||U(m,8)!=(i?91:29))return;
        Word table=U(m,0);
        if(!table||(table&3u)||U(table,0)!=0xff000404u)return;
        crest.clip[i]=m;crest.table[i]=table;
    }
    crest.area=B(a,0x1054);crest.pool=bank;crest.resource=res;crest.anim=U(a,0xf18);
    crest.common=common;crest.donor=donor;crest.grace=2;
#ifdef HH_TRACE
    crest.reported=0;
#endif
    crest.actor=a;
}
static bool crest_source(Word a,unsigned part){
    unsigned id=part?71:73;
    if(!crest_own(a)||H(a,0x4b4)!=id||
       U(a,0xf04)!=crest.resource||U(crest.resource,0x64)!=crest.common||
       H(crest.common,6)!=171||U(crest.common,8+id*4)!=crest.clip[part])return false;
    Word m=crest.clip[part];
    return U(m,4)==PACE_ROWS&&U(m,8)==(part?91:29)&&U(m,0)==crest.table[part]&&
           U(crest.table[part],0)==0xff000404u&&body_rows(2420)==crest.donor;
}
static bool crest_bound(Word a,unsigned part){
    return crest_source(a,part)&&H(a,0x2506)==1&&H(a,0x250a)==140;
}
static bool prepare_crest(Word a,unsigned part){
    Word cache=U(a,0x5e0);
    float frame=F(a,0x514);
    if(!cache||(cache&3u)||U(a,0x490)!=PACE_JOINTS||!(frame>=0.f&&frame<=(part?90.f:28.f))||
       !crest_bound(a,part))return false;
    if(part)frame+=29.f;
    if(frame>72.f)frame=72.f;
    Word table=crest.table[part];
    unsigned count=0,mask=0;
    /* The common bank has a different order and encoding. Match joint
       ID and usage independently, never substitute the native root. */
    for(unsigned j=0;j<PACE_JOINTS;j++)for(unsigned axis=0;axis<2;axis++){
        Word cursor=cache+j*PACE_CACHE_STRIDE+axis*16,row=U(cursor,0);
        if(row<=table||row-table>=PACE_STRIDE*PACE_ROWS)continue;
        if((row-table)%PACE_STRIDE||B(row,1)!=axis||count>=ARRAY_SIZE(posed.saved))return false;
        unsigned joint=B(row,3);
        if(joint==13||joint>19||(axis&&joint))return false;
        unsigned index=axis?2:!joint?1:joint<13?joint+2:joint+1;
        if(mask&(1u<<index))return false;
        Word source=crest.donor+index*PACE_STRIDE;
        struct ConstantRow *target=&posed.saved[count].row;
        if((U(source,0)>>8)!=(U(row,0)>>8)||
           !motion_value(source,72,frame,!axis,&target->value))return false;
        target->flags=(U(row,0)&~255u)|(axis?1u:2u);
        target->weight=U(row,4);
        posed.saved[count].cursor=cursor;posed.saved[count].old=row;
        mask|=1u<<index;count++;
    }
    return crest_bound(a,part)&&install_pose(a,cache,count);
}
static Word crest_pose(Call next,Word a,Word b,Word c,Word d){
    unsigned motion=H(a,0x4b4);
    if((motion!=73&&motion!=71)||blocked())return next(a,b,c,d);
    posed.held=true;
    unsigned part=motion==71;
    bool applied=prepare_crest(a,part);
#ifdef HH_TRACE
    unsigned bit=1u<<(part+(applied?0:2));
    if(!(crest.reported&bit)){
        crest.reported|=bit;
        TRACE("[hh] crest pose=%u mot=%u f100=%u",applied,motion,(unsigned)(F(a,0x514)*100.f));
    }
#endif
    Word result=next(a,b,c,d);
    if(applied)unpose(a);
    posed.held=false;
    return result;
}
