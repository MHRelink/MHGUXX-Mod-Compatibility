/* Drawn movement stays in GU 2:0, preserving white extract's native
   +11d3078 push, ledge detection, item interrupts and hit reactions.
   The W13 clips have their horizontal root samples but the actor supplies
   the yaw removed from the hips on the two sided starts and the turn. */
static struct DrawGait {
    Word actor,pool,gear,ptr,result;
    unsigned area,mid,idx;
    uint16_t yaw;
    float root;
} gait;
static bool gait_ground(Word a){
    return a&&a==owner&&!active&&bank&&drawn(a)&&!air.live&&!B(a,0x2505)&&!B(a,0x31e0)&&
           H(a,0x250a)==0&&(H(a,0x2506)==1||H(a,0x2506)==2)&&!ig_locked(a);
}
static unsigned gait_mid(Word a){
    if(a!=gait.actor||!gait_ground(a)||bank!=gait.pool||B(a,0x1054)!=gait.area||
       U(a,0x13c4)!=gait.gear||gait.idx>=CLIP_COUNT)return 0;
    unsigned cell=slot[gait.idx];
    return H(a,0x4b4)==0x500+cell&&gait.ptr&&pace_ptr(cell)==gait.ptr&&
           U(gait.ptr,8)==length[gait.idx]?gait.mid:0;
}
static bool gait_turn(unsigned m){return m==6||m==7||m==16;}
static bool gait_early(unsigned m,float frame){
    return (m>=5&&m<=7&&frame<20.f)||(m==16&&frame<24.f);
}
static int gait_angle(unsigned idx,float f){
    unsigned last=length[idx]-1;
    if(!(f>=0.f&&f<=last+6.f))return 0;
    unsigned i=(unsigned)clampf(f,0.f,last),pos=yawBase[idx]+i;
    float v=rootYaw[pos];
    if(i<last)v+=(rootYaw[pos+1]-v)*(f-i);
    return (int)v;
}
static bool gait_play(Word a,unsigned m,uint16_t yaw,float entry,unsigned blend,Word flags,Word *out){
    if(!gait_ground(a)||blocked())return false;
    unsigned idx=clip_id(m)-1;
    if(idx>=CLIP_COUNT||slot[idx]>=256||!(entry>=0.f&&entry<length[idx]-1))return false;
    Word ptr=clip_row(idx);
    if(!ptr)return false;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    Word result=native(a,0,5000+slot[idx],(flags&~0x81u)|(blend?0x81:0),
                       blend>2?blend-2.f:0.f,entry,1.f);
    if(out)*out=result;
    gait.actor=0;
    if(!gait_ground(a)||H(a,0x4b4)!=0x500+slot[idx]||pace_ptr(slot[idx])!=ptr)return true;
    if(m!=1){
        gait.actor=a;gait.pool=bank;gait.idx=idx;gait.ptr=ptr;gait.area=B(a,0x1054);
        gait.mid=m;gait.gear=U(a,0x13c4);gait.yaw=yaw;gait.root=entry;
        gait.result=result;
    }
    if(gait_turn(m))face(a,yaw+gait_angle(idx,entry));
    TRACE("[ig] drawn mid=%u entry=%u heading=%u white=%u",m,(unsigned)entry,yaw,!!(extracts(a)&4));
    return true;
}
static bool gait_bind(Word a,unsigned g,unsigned mot,Word flags,Word *out){
    if(!gait_ground(a)||blocked())return false;
    unsigned old=gait_mid(a);
    uint16_t yaw=H(a,0xfec);
    if((g==1||g==2)&&mot==5001){
        /* On stick release GU requests idle first from 2/0, then from
           1/0 during the same update. Only the first call can identify
           the outgoing run. Do not restart the brake on its first tick. */
        if(old&&H(a,0x1410)<50&&F(a,0x500)>=0.f&&F(a,0x500)<=length[gait.idx]+6.f){
            float f=F(a,0x500);
            if((g==2&&gait_early(old,f))||(old==8&&f<2.f)){
                *out=gait.result;
                TRACE("[ig] drawn retain=%u group=%u frame=%u",old,g,(unsigned)f);
                return true;
            }
            if(old!=8)return gait_play(a,8,yaw,0,10,flags,out);
        }
        gait.actor=0;
        return false;
    }
    if(g!=2||mot!=5004)return false;
    /* Explicit landing and marking exits lead straight into the loop. */
    if(drawn_resume.actor==a&&bank==drawn_resume.pool&&B(a,0x1054)==drawn_resume.area&&
       H(a,0x4b4)==drawn_resume.cell){
        bool played=gait_play(a,drawn_resume.mid,yaw,drawn_resume.entry,drawn_resume.blend,flags,out);
        if(played)drawn_resume.actor=0;
        return played;
    }
    if(old&&old!=8)return gait_play(a,old,gait.yaw,F(a,0x500),0,flags,out);
    unsigned mid=H(a,0x1410)>=50?drawn_start_id(a):4;
    return gait_play(a,mid,yaw,0,10,flags,out);
}
static void gait_tick(Word a,float dt){
    if(!gait.actor)return;
    unsigned m=gait_mid(a);
    if(!m){gait.actor=0;return;}
    if(blocked()||!(dt>0.f))return;
    float f=F(a,0x500);
    if(!(f>=0.f&&f<=length[gait.idx]+6.f)){gait.actor=0;return;}
    bool moving=H(a,0x1410)>=50;
    uint16_t yaw=H(a,0xfec);
    if(m==8){
        if(f+dt>=length[gait.idx]-1&&!moving)gait_play(a,1,yaw,0,10,0,0);
        return;
    }
    if(H(a,0x2506)!=2)return;
    if(m==4){
        if(moving){
            int d=(int16_t)(intent(a,false)-yaw);
            if(d>=24576||d<=-24576)gait_play(a,16,yaw,0,10,0,0);
        }
        return;
    }
    if(gait_turn(m)&&f<=(m==16?30:20))
        face(a,gait.yaw+gait_angle(gait.idx,f));
    if(f+dt>=length[gait.idx]-1&&moving)
        gait_play(a,4,H(a,0xfec),0,m==5?10:0,0,0);
}
static void turn_root(Word a,unsigned mid,unsigned idx,uint16_t yaw,float *cursor){
    if(B(a,0x2ed4)||(U(a,0x4bc)&1u))return;
    unsigned end=length[idx]-1;
    float prev=F(a,0x500),now=F(a,0x514);
    if(!(prev>=0.f&&now>prev&&now<=end&&now>*cursor&&now-prev<=delta(a)*2.f))return;
    Word row=U(a,0x590);
    if(!row||row!=body_rows(mid))return;
    /* Rotate the local delta back once, not the whole absolute root
       sample. Otherwise active yaw would bend an authored turn twice. */
    Word keys=U(row,12);
    float dx=step_axis(keys,prev,now,end,false),dz=step_axis(keys+8,prev,now,end,false);
    if(!(dx*dx+dz*dz<900.f*(now-prev)*(now-prev)))return;
    int rot=gait_angle(idx,now);
    float s=hm_hud_sine(rot),c=hm_hud_sine(rot+16384);
    F(a,0x560)-=dx*c-dz*s-dx;
    F(a,0x568)-=dz*c+dx*s-dz;
    if(now<=((mid==16||mid==15||mid==462)?30.f:20.f))face(a,yaw+rot);
    *cursor=now;
}
static void gait_root(Word a){
    if((node==303||rim_backup(node))&&active&&a&&a==owner&&bound(a)&&!B(a,0x31e0)&&!B(a,0x2505)&&
       defense_area==B(a,0x1054)&&!blocked()){
        turn_root(a,node==303?15:462,clip,roll_start,&roll_cursor);
        return;
    }
    if(!gait.actor||!gait_turn(gait.mid)||a!=gait.actor||!gait_mid(a)||blocked()||
       H(a,0x2506)!=2)return;
    turn_root(a,gait.mid,gait.idx,gait.yaw,&gait.root);
}
