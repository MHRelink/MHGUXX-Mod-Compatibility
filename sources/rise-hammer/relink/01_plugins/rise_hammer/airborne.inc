/* GU 177450 and 177db8 use the same marker for Airborne and mounting.
   Only single jumping attacks get the W02 jump type. A spinning or
   rising multi-hit keeps its original element, status and mounting. */
static bool native_jump(Word h){
    unsigned tag=B(h,0x3a);
    return (tag>=34&&tag<=36)||tag==73||(U(h,0x40)&0x80000000u);
}
static unsigned jump_type(unsigned n){
    /* 1171ea8 uses HDP 17, 11721c4 and 1172330 index HDP 18..20.
       A charged Courage hit follows its swing, not the stored timer. */
    switch(n){
    case 4053:case 4055:return 36;
    case 4102:case 4109:case 4181:case 4208:case 4347:case 4348:return 35;
    case 4111:case 4119:case 4122:case 4129:
    case 4186:case 4203:case 4191:case 4197:return 36;
    default:return 0;
    }
}
static bool multi_air;
static void classify_jump(Word a){
    multi_air=air.flying&&(wire_air(node)||crater_air(node)||node==4420||node==4419);
    unsigned tag=jump_type(node);
    if(tag&&!native_jump(a+0x3020))B(a,0x305a)=tag;
}
typedef float (__attribute__((pcs("aapcs-vfp"))) *RawScale)(Word);
static RawScale original_raw;
static float __attribute__((pcs("aapcs-vfp"))) hammer_raw(Word hit){
    float raw=original_raw(hit);
    Word a=owner;
    if(hit!=a+0x3020||!multi_air||!same_primary(a)||!B(hit,5)||
       !bound(a)||action_locked(a)||native_jump(hit)||!skill(a,199))return raw;
    float result=raw*F(base,0x1776d4);
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] airborne node=%u id=%u raw1000=%u result1000=%u",
        node,contact,(unsigned)(raw*1000.f+.5f),(unsigned)(result*1000.f+.5f));
#endif
    return result;
}
static bool install_airborne(void){
    Word p=base+0x169548;
    if(!original_raw&&U(p,8)==0xeeb70a00&&U(p,12)==0xe5d40010&&
       ((U(p,0)==0xe92d4830&&U(p,4)==0xe1a04000)||
        (U(p,0)==0xe51ff004&&U(p,4)&&!(U(p,4)&3))))
        forge_hook_create((void*)p,(void*)hammer_raw,(void**)&original_raw);
    return original_raw!=0;
}
