/* Ask the local GU hunter for the result after its collision callback
   has completed. An insect hit or an old attack cannot start MOT 404. */
static bool recoil_due(Word a){
    struct GlaiveRecoil shot=w13_recoil;
    if(!shot.actor)return false;
    w13_recoil.actor=0;
    if(!a||shot.actor!=a||a!=owner||U(a,0)!=base+VT||!bound(a)||!drawn(a)||
       node!=shot.move||!(situation(node)&4u)||blocked()||!bank||B(a,0x2505)||
       shot.area==255||B(a,0x1054)!=shot.area||(int16_t)H(a,0x13d6)<=0||U(a,0x13c8)||
       clip>=CLIP_COUNT||!clip_id(404)||U(U(a,0),0x26c)!=base+0x2a87a8)return false;
    Word h=work_at(a,0),eq=U(a,0x13c4),res=U(a,0xf18);
    if(!eq||B(eq,0x4d4)!=13||B(eq,0x4d9)||!res||U(res,0x64)!=bank||H(bank,6)!=BANK_COUNT||
       !ours(a,h,contacts)||contacts[0].id!=shot.id||contacts[0].index!=shot.row||
       !B(h,5)||B(h,6)==255||!U(h,0xac)||U(h,0xb0)!=shot.target||B(h,0xb4)!=1)
        return false;
    if(!morph_weapon_entry(0x2a87a8,0xe92d41f0,0xe1a05000))return false;
    Word result=call(0x2a87a8,a,0,0,0);
#ifdef IG_FX_TRACE
    forge_log(1,"[ig] recoil n=%u row=%u id=%u raw=%u result=%u",node,shot.row,shot.id,B(h,6),result);
#endif
    return result==0||result==1||result==5;
}
