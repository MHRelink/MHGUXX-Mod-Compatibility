/* GU's roll initializer is skipped by the 16/0 carrier. Add just the
 * inherited skill component to its root delta before stage collision.
 * W12 +2bffc4 and +2cfabc, lateral +2e01ec, back +2e0204. */
static Call native_root;
static struct Extension {
    unsigned id,area;
    float frame,x,z;
} extension;
/* The same four tests select GU's dive speeds at +2d2224.
 * Constitution belongs to +2a5ebc and only changes the debit. */
static bool has_evade_extender(Word a){
    const unsigned skills[]={166,267,285,318};
    for(unsigned i=0;i<ARRAY_SIZE(skills);i++){
        if(call(0x2864c4,a,skills[i],0,0)==1)return true;
    }
    return false;
}
static void begin_extension(Word a,unsigned id,bool command,float frame){
    extension.id=0;
    if(!command||(id!=5&&!dodge_id(id))||B(a,0x2505)||B(a,0x1054)==0xff)return;
    if(!has_evade_extender(a))return;
    float x=0,z=0;
    if(id==2929||id==2931){
        const float *axis=evade_diagonal[id==2931];
        x=axis[0];z=axis[1];
    }else if(id==233||id==234)x=id==233?1.f:-1.f;
    else z=(id==238||id==2930)?-1.f:1.f;
    extension=(struct Extension){id,B(a,0x1054),frame,x,z};
    TRACE("[hh] extender node=%u start100=%u",id,(unsigned)(frame*100));
}
static float extended_range(unsigned id,float f){
    if(id==238||id==2930)return 5.f*(f<28.f?f:28.f);
    float speed=(id==233||id==234||id==2929||id==2931)?4.f:5.f;
    return speed*(f<=10.f?0.f:f<40.f?f-10.f:30.f);
}
static void extend_roll(Word a){
    if(!extension.id||!a||a!=owner||!bound(a)||node!=extension.id||group!=16||action)return;
    if(action_locked(a)||B(a,0x2505)||B(a,0x1054)!=extension.area){
        extension.id=0;
        return;
    }
    float now=F(a,0x514),before=extension.frame;
    if(!(now>before))return;
    extension.frame=now;
    Word row=U(a,0x590);
    if(!row||B(row,0)!=3||B(row,1)!=4||!U(row,12)||now-before>6.01f)return;
    float extra=extended_range(node,now)-extended_range(node,before);
    if(!(extra>0.f))return;
    F(a,0x560)-=extension.x*extra;
    F(a,0x568)-=extension.z*extra;
}
static Word root_step(Word a,Word b,Word c,Word d){
    extend_roll(a);
    pace_root(a);
    return native_root(a,b,c,d);
}
static bool install_extension(void){
    if(U(base,0x951a24)!=0xeb000c0f||!morph_weapon_entry(0x954a68,0xe92d4ff0,0xe24dd004))
        return false;
    forge_hook_create((void*)(base+0x954a68),(void*)root_step,(void**)&native_root);
    return native_root!=0;
}
