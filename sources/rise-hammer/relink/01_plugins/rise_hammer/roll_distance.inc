/* The imported roll bypasses GU's movement tail, including the
   extender. Add only the missed displacement, upstream of collision.
   W02 forward at 2cfabc, common side/back at 2e01ec and 2e0204. */
static float wire_length(float x,float y,float z);
static struct RollExtension {
    unsigned id,area;
    float previous,x,z;
} roll_extension;
/* GU +2d2224 selects the long dive vectors with these same four
   queries. Constitution changes the fixed debit, not this selector. */
static bool longer_evade(Word a){
    return skill(a,166)||skill(a,267)||skill(a,285)||skill(a,318);
}
static void begin_extension(Word a,unsigned id,bool command,float entry){
    roll_extension.id=0;
    if(!command||!sample_root||B(a,0x2505)||B(a,0x1054)==0xff||
        !(id==5||id==234||id==235||id==236||id==239||id==4269||pioneer(id)))return;
    if(!longer_evade(a))return;
    /* The automatic Redirection step has command=false. */
    roll_extension=(struct RollExtension){id,B(a,0x1054),entry,0.f,0.f};
}
static float extended_at(float f,bool back,bool side){
    if(back)return 5.f*(f<28.f?f:28.f);
    return (side?4.f:5.f)*(f<=10.f?0.f:f<40.f?f-10.f:30.f);
}
static void extend_roll(Word a){
    struct RollExtension *r=&roll_extension;
    if(!r->id||r->id!=node)return;
    if(B(a,0x2505)||B(a,0x1054)!=r->area){r->id=0;return;}
    float f=F(a,0x514),prior=r->previous;
    if(!(f>prior))return;
    r->previous=f;
    Word row=U(a,0x590);
    if(!row||B(row,0)!=3||B(row,1)!=4||!U(row,0xc)||f-prior>6.01f)return;
    bool side=node==234||node==235||node==2983||node==2985;
    bool back=node==239||node==2984;
    float add=extended_at(f,back,side)-extended_at(prior,back,side);
    if(!(add>0.f))return;
    if(r->x==0.f&&r->z==0.f){
        if(side&&pioneer(node)){
            /* Diagonal steps keep the original local trajectory. */
            struct RootCursor from={row,0.f,U(row,0xc),0},to=from;
            struct RootValue p=sample_root(&from,0.f);
            struct RootValue q=sample_root(&to,lengths[move(node)->clip]-1.f);
            float x=q.v[0]-p.v[0],z=q.v[2]-p.v[2];
            float n=wire_length(x,0.f,z);
            if(!(n>0.f))return;
            r->x=x/n;r->z=z/n;
        }else if(side)r->x=node==234?1.f:-1.f;
        else r->z=back?-1.f:1.f;
    }
    F(a,0x560)-=r->x*add;
    F(a,0x568)-=r->z*add;
}
