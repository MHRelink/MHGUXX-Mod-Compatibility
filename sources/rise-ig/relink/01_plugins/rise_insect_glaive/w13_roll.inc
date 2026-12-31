/* W13 uses GU's common evasion paths at +2cfa54 (forward) and
   +2e014c (side and back). Our custom carrier does not run those tails.
   Apply only their missing displacement, before GU tests the floor. */
static struct W13Roll {
    Word actor,pool;
    unsigned id,area;
    float cursor,x,z,offset;
} extension;
static void begin_roll(Word a,unsigned id,bool command,float entry){
    /* The exit clip can start before the final F40 extension. Carry
       only the unpaid part of that same native forward roll. */
    if((id==302||id==303)&&extension.actor==a&&extension.pool==bank&&extension.id==235&&
       extension.area==B(a,0x1054)&&extension.cursor>=22.f&&extension.cursor<40.f){
        extension.offset=extension.cursor;extension.cursor=0;
        extension.id=id;
        return;
    }
    extension.id=0;
    if(command&&roll_id(id)&&!automatic&&!B(a,0x2505)&&B(a,0x1054)!=255&&long_evade(a))
        extension=(struct W13Roll){a,bank,id,B(a,0x1054),entry,0,0,0};
}
static float roll_at(float f,bool back,bool side){
    if(back)return 5.f*clampf(f,0,28);
    return (side?4.f:5.f)*clampf(f-10.f,0,30);
}
static void extend_roll(Word a){
    struct W13Roll *r=&extension;
    if(!r->id||!a||a!=r->actor)return;
    if(r->id!=node||r->pool!=bank||!bound(a)||B(a,0x2505)||
       B(a,0x1054)!=r->area||B(a,0x31e0)||U(a,0)!=base+VT||
       !U(a,0xf18)||U(U(a,0xf18),0x64)!=bank||H(bank,6)!=BANK_COUNT||
       !U(a,0x13c4)||B(U(a,0x13c4),0x4d4)!=13){
        r->id=0;return;
    }
    if(blocked()||!delta(a))return;
    float f=F(a,0x514),prior=r->cursor;
    if(!(f>prior&&f<length[clip]))return;
    r->cursor=f;
    /* Never repay skipped frames or add motion twice on the same sample. */
    if(f-prior>6.01f||B(a,0x2ed4)||(U(a,0x4bc)&1u))return;
    bool side=node==233||node==234||node==2946||node==2948;
    bool back=node==238||node==2947;
    float add=roll_at(f+r->offset,back,side)-roll_at(prior+r->offset,back,side);
    if(!(add>0.f))return;
    Word row=U(a,0x590);
    if(!row||row!=body_rows(motion[clip]))return;
    if(r->id==303){
        /* MOT15 is already turning away. Finish the original forward
           roll in world space without steering the paid extension. */
        uint16_t correction=roll_start-H(a,0xfec);
        F(a,0x560)-=hm_hud_sine(correction)*add;
        F(a,0x568)-=hm_hud_sine(correction+16384)*add;
        return;
    }
    if(!r->x&&!r->z){
        if(side&&node>=2945){
            /* The two scroll dodges are diagonal in W13's own bank. */
            Word first=U(row,12),last=first+(length[clip]-1)*16;
            float x=F(last,0)-F(first,0),z=F(last,8)-F(first,8);
            float size=wire_length(x,0,z);
            if(!(size>0.f))return;
            r->x=x/size;r->z=z/size;
        }else if(side)r->x=node==233?1.f:-1.f;
        else r->z=back?-1.f:1.f;
    }
    F(a,0x560)-=r->x*add;
    F(a,0x568)-=r->z*add;
}
