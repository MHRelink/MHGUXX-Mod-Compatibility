/* GU W02 uses a separate draw-attack bit. Merely unsheathing sets
   0x01, while a running draw leaves 0x08 on the GU carrier through
   subsequent custom actions. A draw opens one release. Its individual
   RCOL rows still have to opt in with PlayerAttackAttr.Batto. */
static Word draw_actor;
static unsigned draw_strike;
static void begin_draw(Word a){
    if(a!=owner||!bound(a))return;
    draw_actor=a;
    draw_strike=move(node)->hits[0].power?node:0;
}
static void advance_draw(Word a,unsigned id){
    if(!draw_actor)return;
    if(draw_actor==a&&!draw_strike){
        /* A charge can run, turn, descend a slope or take off before
           release. A stance change, evade, scroll or Silkbind ends it. */
        switch(id){
        case 4131:case 4286:case 4290:case 4291:case 4293:case 4294:
        case 4319:case 4320:case 4322:case 4324:case 4341:case 4342:
        case 4311:case 4313:case 4316:case 4317:case 4329:case 4330:case 4331:
        case 4409:case 4410:case 4411:case 4412:case 4413:case 4414:case 4415:case 4416:
        case 4079:case 4418:return;
        case 4060:case 4063:case 4070:case 4073:case 4078:case 4080:case 4084:
        case 4133:case 4136:case 4166:case 4169:
        case 4139:case 4142:case 4146:case 4151:case 4154:case 4157:
        case 4102:case 4109:case 4111:case 4119:case 4122:case 4129:
        case 4181:case 4208:case 4347:case 4348:
        case 4420:case 4475:
            draw_strike=id;
            return;
        }
    }
    draw_actor=0;
}
/* GU 168978/168980 set both fields from the source. 2b738c then
   writes the third builder argument to +70. Both are a for W02.
   Compare only, since a cached address can outlive its area. */
static bool bound_work(Word a,Word w,unsigned area,Word sizes){
    return U(w,0xc)==a&&U(w,0x70)==a&&!B(w,0x10)&&area!=0xff&&B(w,7)==area&&B(a,0x1054)==area&&
           sizes&&U(w,0x84)==sizes&&U(a,0x319c)==sizes;
}
static bool register_strike(Word a,unsigned work,unsigned row,unsigned attr){
    bool before=(B(a,0x2749)&8)!=0;
    bool eligible=work==0&&(attr&16)&&a==draw_actor&&node==draw_strike;
    if(before!=eligible)call(0x2a264c,a,eligible,0,0);
#ifdef HM_TRACE_CLOCKS
    unsigned grade=U(a,0x13f0),draw=B(a,0x2749);
#endif
    /* 2b7240 delegates to this GU builder with the actor's work and
       mode-zero flags. Its normal late check compares the stock row
       against the *current* motion clock. W02 row 6 has F20+10, so
       e.g. the F52 overhead would skip 2b76cc, including element and
       affinity. The source scheduler already owns hit time. Use GU's
       explicit-clock bit, leaving both actor clocks untouched. */
    typedef void (*BuildWork)(Word,Word,Word,Word,Word,Word,Word,Word);
    Word packet=a+0x3020+work*0xb8;
    Word flags=7u|((B(a,0x2749)&8u)<<1);
    Word sizes=U(a,0x319c),manager=U(base,0x1857830);
    unsigned area=B(a,0x1054),old=H(packet,0x34);
    unsigned serial=manager?H(manager,0x202c):0;
    ((BuildWork)(uintptr_t)(base+0x2b72d4))(a,a,a,0,packet,1,row,flags|0x4000u);
    /* 2b7508 can return without touching the record. In the rare case
       where GU assigned the same ID, confirm 16b920 advanced the counter
       (including 59999 -> 0) rather than reviving a previous strike. */
    bool fresh=H(packet,0x34)!=old||
        (manager&&manager==U(base,0x1857830)&&H(manager,0x202c)!=serial);
    bool valid=fresh&&B(packet,5)&&bound_work(a,packet,area,sizes)&&
        !B(packet,0xb4)&&!U(packet,0xac)&&!U(packet,0xb0);
    typedef void (*PostWork)(Word,Word,Word,Word,Word);
    Word post=U(U(a,0),0x7c8);
    if(valid&&post){
        ((PostWork)(uintptr_t)post)(a,packet,1,row,flags);
        valid=B(packet,5)&&bound_work(a,packet,area,sizes);
    }
#ifdef HM_TRACE_CLOCKS
    Word w=a+0x3020+work*0xb8;
    if(!valid)forge_log(1,"[hammer] register skipped node=%u lane=%u id=%u fresh=%u live=%u bound=%u",
        node,work,H(packet,0x34),fresh,B(packet,5),bound_work(a,packet,area,sizes));
    else forge_log(1,"[hammer] register node=%u lane=%u id=%u row=%u attr=%u draw=%u grade=%u after=%u affinity=%d roll=%u bits=%u",
        node,work,H(w,0x34),row,attr,draw,grade,U(a,0x13f0),(int)(int16_t)H(w,0x90),H(w,0x92),U(w,0x30));
#endif
    if(before!=eligible&&((B(a,0x2749)&8)!=0)==eligible)call(0x2a264c,a,before,0,0);
    return valid;
}
