/* HunterHitV1 exposes #[repr(C)] Rust data. The source packs use a four-byte
 * discriminant. armv7a-none-eabi on the Relink GU adapter uses one byte.
 * Do the conversion on our side alone. No writes to the published service.
 * Both variants pass scalar floats in the base AAPCS registers. */
typedef uint8_t Byte;
typedef struct {
    U priority;
    struct { U set; Byte cut, blunt, pad[2]; } weights;
    struct { U set; Byte value, pad[3]; } stop, stun, reaction;
    U impact;
    uint16_t tag;
    Byte group, targeted;
} SourcePolicy;
typedef struct {
    U priority;
    Byte weights, cut, blunt, stop, stop_value, stun, stun_value, reaction, reaction_value;
    Byte pad[3];
    U impact;
    uint16_t tag;
    Byte group, targeted;
} NativePolicy;
_Static_assert(sizeof(SourcePolicy)==44 && offsetof(SourcePolicy,impact)==36,"source HitPolicy");
_Static_assert(sizeof(NativePolicy)==24 && offsetof(NativePolicy,impact)==16,"GU HitPolicy");

static void translate(NativePolicy *dst,const SourcePolicy *src){
    /* Inherit has no initialized payload. Do not copy padding into any field. */
    dst->priority=src->priority;
    dst->weights=src->weights.set;
    dst->cut=dst->weights?src->weights.cut:0;
    dst->blunt=dst->weights?src->weights.blunt:0;
    dst->stop=src->stop.set;
    dst->stop_value=dst->stop?src->stop.value:0;
    dst->stun=src->stun.set;
    dst->stun_value=dst->stun?src->stun.value:0;
    dst->reaction=src->reaction.set;
    dst->reaction_value=dst->reaction?src->reaction.value:0;
    dst->impact=src->impact;
    dst->tag=src->tag;
    dst->group=src->group;
    dst->targeted=src->targeted;
}
#ifndef POLICY_TEST
typedef struct { U slots[21]; } HitHooks;
typedef struct {
    U (*bind)(U,const HitHooks *);
    U (*submit)(U,U,const NativePolicy *);
    U (*strike)(U,U,U,const NativePolicy *);
    U (*record)(U,U,const NativePolicy *,U);
    U renew,direct,take;
} HitService;
_Static_assert(sizeof(HitService)==28 && sizeof(HitHooks)==84,"HunterHitV1");
static const HitService *provider;
U gu_hit[7];

static U hit_submit(U hunter,U attack,const SourcePolicy *policy){
    NativePolicy p;translate(&p,policy);
    return provider->submit(hunter,attack,&p);
}
static U hit_strike(U hunter,U strike,U shape,const SourcePolicy *policy){
    NativePolicy p;translate(&p,policy);
    return provider->strike(hunter,strike,shape,&p);
}
static U hit_record(U hunter,U contact,const SourcePolicy *policy,U power){
    NativePolicy p;translate(&p,policy);
    return provider->record(hunter,contact,&p,power);
}

/* Incoming StrikeSource and outgoing TargetContact also contain C
 * discriminants. Keep the controller and its original callbacks paired. */
typedef U (*Weights)(U,U,U);
typedef void (*Target)(U *,U,U);
static Weights weight[8];
static Target target[8];
#define STYLES(M) M(10,0) M(11,1) M(12,2) M(13,3) M(14,4) M(15,5) M(16,6) M(17,7)
#define ENTRY(ID,I) \
static U weights_##I(U source,U damage){ \
    return weight[I](source&255,(source>>8)&255,damage); \
} \
static U target_##I(U actor,U spawn){ \
    U result[2]={0,0}; \
    target[I](result,actor,spawn); \
    return (result[0]&255)|((result[1]&255)<<8); \
}
STYLES(ENTRY)
#undef ENTRY
static U hit_bind(U id,const HitHooks *hooks){
    HitHooks copy;
    for(U i=0;i<21;++i)copy.slots[i]=hooks->slots[i];
#define ENTRY(ID,I) \
    case ID: \
        if(copy.slots[7]){target[I]=(Target)copy.slots[7];copy.slots[7]=(U)target_##I;} \
        if(copy.slots[9]){weight[I]=(Weights)copy.slots[9];copy.slots[9]=(U)weights_##I;} \
        break;
    switch(id){STYLES(ENTRY) default:return 0;}
#undef ENTRY
#undef STYLES
    return provider->bind(id,&copy);
}

static U prepare_hits(void){
    U ptr=registry("mhgu::HunterHitV1",0x31544948);
    if(!ptr || ptr==UINT32_MAX || (ptr&3))return 14;
    provider=(const HitService *)ptr;
    for(U i=0;i<7;++i){
        gu_hit[i]=((const U *)ptr)[i];
        if(!gu_hit[i] || (gu_hit[i]&3))return 15;
    }
    /* The submit_template service first tests !policy.targeted (r2).
     * Inspect just that entry, never guess based on platform or version. */
    const U *code=(const U *)gu_hit[1];
    for(U i=0;i<8;++i){
        U load=code[i]&0xffff0fffu;
        if(load==0xe5d2002bu)return 0;
        if(load==0xe5d20017u){
            gu_hit[0]=(U)hit_bind;gu_hit[1]=(U)hit_submit;
            gu_hit[2]=(U)hit_strike;gu_hit[3]=(U)hit_record;
            return 0;
        }
    }
    return 16;
}
#endif
