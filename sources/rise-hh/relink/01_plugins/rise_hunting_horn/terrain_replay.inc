/* Linked only into the offline ARM test image. */
static unsigned pose_dispatch,pose_nested;
static Word inspect_nested(Word a,Word b,Word c,Word d){
    pose_nested++;
    return b==0x523&&c==0x712&&d==0x386&&posed.held?0xa001:0;
}
static Word inspect_pose(Word a,Word b,Word out,Word d){
    pose_dispatch++;
    if(a!=owner||d!=0x86389)return 0;
    unsigned count=0;
    Word cache=U(a,0x5e0);
    if(posed.held&&posed.actor==a){
        for(unsigned j=0;j<PACE_JOINTS;j++)for(unsigned k=0;k<2;k++){
            Word row=U(cache+PACE_CACHE_STRIDE*j,16*k);
            if(!row||B(row,0)!=(k?1u:2u))continue;
            for(unsigned i=0;i<4;i++)U(out+count*16,i*4)=U(row,16+i*4);
            count++;
        }
        if(b&1){
            native_pose[1]=inspect_nested;
            if(pose_second(a,0x523,0x712,0x386)!=0xa001||pose_nested!=1)return 0;
        }
        if(b&2)U(cache,0)=0x76543210;
        if(b&4)H(a,0x4b4)=1;
        if(b&8)leave_terrain(a);
        if(b&16)U(a,0x5e0)=out+0x800;
        if(b&32)B(U(a,0x13c4),0x4d4)=11;
        if(b&64)return 0xdead;
    }
    return 0xd000|count;
}
static Word simulate_pose(Word a,unsigned mode,Word ptr){
    pose_dispatch=pose_nested=0;
    native_pose[0]=native_pose[1]=inspect_pose;
    Word result=(mode&128?pose_second:pose_first)(a,mode,ptr,0x86389);
    if(posed.held||posed.actor||pose_dispatch!=1)return 0;
    return result;
}
typedef struct TrackValue (__attribute__((pcs("aapcs-vfp")))*GuSample)(Word,float);
static Word actual_sample(Word row,Word out,float frame){
    Word cursor[4]={row,0,U(row,12),0};
    struct TrackValue expected=((GuSample)(uintptr_t)0xafe6d4)((Word)(uintptr_t)cursor,frame);
    struct TrackValue local;
    unsigned length=U(row,8)/(B(row,1)?16:8);
    if(!length||frame<0||frame>length-1||!motion_value(row,length-1,frame,!B(row,1),&local))return 0;
    for(unsigned i=0;i<4;i++){
        F(out,i*4)=expected.v[i];
        F(out,i*4+16)=local.v[i];
    }
    return 1;
}
