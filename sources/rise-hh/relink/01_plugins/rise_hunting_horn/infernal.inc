/* Horn::setMusicPowupDataRevolt uses slot 25. calcTotalAttack checks
 * this first and skips attack songs 1, 5, 6. In GU only tier 6 of the
 * ordinary attack buff selects 1.2. Lend it to the native calculation
 * for this hunter alone. GU then handles skill additions, multipliers,
 * truncation and its 1600 cap, even for a work emitted before the song.
 * Never change +2A00, +2A74 or the attack work's motion value. */
static Call normal_raw;
static bool raw_hunter(Word equipment,Word a){
    return a&&a==owner&&equipment>=8&&U(a,0)==base+VT&&
           U(a,0x13c4)==equipment-4&&!U(a,0x13c8)&&(int16_t)H(a,0x13d6)>0&&
           B(equipment,1236-4)==12&&!B(equipment,1241-4)&&!action_locked(a);
}
static Word calculate_raw(Word equipment,Word a,Word meal,Word mode){
    if(!(infernal>0.f)||!raw_hunter(equipment,a))
        return normal_raw(equipment,a,meal,mode);
    const unsigned flags=U(a,0x2858),tier=B(a,0x29dd);
    const Word area=B(a,0x1054),pool=bank,hts=U(a,0x319c);
    const Word timer=U(a,0x2a00),limit=U(a,0x2a74);
    U(a,0x2858)=flags|2u;
    B(a,0x29dd)=6;
    Word result=normal_raw(equipment,a,meal,mode);
    /* A song arriving during the call owns the entire attack slot, even
       when it refreshes tier 6. +2b17f8/+2b1808 update the two clocks.
       Other buffs sharing +2858 keep their new bits during restoration. */
    if(bank!=pool||!raw_hunter(equipment,a)||B(a,0x1054)!=area||U(a,0x319c)!=hts||
       B(a,0x29dd)!=6||!(U(a,0x2858)&2)||U(a,0x2a00)!=timer||U(a,0x2a74)!=limit)
        return result;
    B(a,0x29dd)=tier;
    if(!(flags&2))U(a,0x2858)&=~2u;
#ifdef HH_TRACE
    static unsigned last,prior;
    unsigned raw=H(equipment,0x33a),mask=(flags&2)?tier:0;
    if(last!=raw||prior!=mask){
        TRACE("[hh] enhanced raw=%u tier=%u timer=%u frame=%u",raw,mask,
            (unsigned)F(a,0x2a00),(unsigned)infernal);
        last=raw;prior=mask;
    }
#endif
    return result;
}
