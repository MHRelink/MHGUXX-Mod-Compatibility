/* ItemUse on moving landings, slides and sheathed switches. GU's
   quest command at +2eb404 and +2eb9cc selects a slot or item ID, then
   invokes vtable +5b8. Preserve its stock, status and use checks. No
   radial menu, craft, inventory deduction or replacement item action. */
struct ItemSelection {
    Word pouch,cursor,mode,prior,area,source,cell;
};
static Word field_pouch(void){
    /* Both native selectors use the same relocated holder. Never read
       through a stale inventory pointer saved before an external call. */
    if(U(base,0x183a828)!=base+0x18584b8)return 0;
    Word bag=U(base,0x18584b8);
    return bag>=0x10000&&bag<0xff000000&&!(bag&3)?bag:0;
}
static bool same_selection(Word a,const struct ItemSelection *s,Word row){
    if(!row||field_pouch()!=s->pouch||node!=s->source||active!=s->cell||
       a!=owner||blocked()||!bound(a)||drawn(a)||air.live||B(a,0x2505)||
       B(a,0x31e0)||B(a,0x1054)!=s->area||U(U(a,0),0x5b8)!=base+0x2f80f8||
       H(a,0x2520)!=s->prior||(U(a,0x2500)&0x410)!=s->mode||
       H(a,s->mode&0x400?0x329c:0x3298)!=s->cursor)return false;
    Word p=pad();
    if(!p||((U(p,0x1d0)|U(p,0x1e0))&0x100))return false;
    /* +19b670 and +19b6e4 return a four-byte record at +1a. Flag 2
       excludes slots 24..31. ID selection may resolve to any other slot. */
    unsigned offset=row-s->pouch-0x1a,index=offset>>2;
    if((offset&3)||index>=50||(index>=24&&index<32))return false;
    return (s->mode&0x400?H(row,0)==s->cursor:index==s->cursor)&&H(row,2);
}
static bool field_item(Word a,float frame){
    unsigned start=node<ARRAY_SIZE(move_index)?item_frame[move_index[node]]:0;
    if(!start||frame<start-1||!buttons.valid||buttons.spent||buttons.pair||
       !(buttons.edge&Y)||((buttons.bits|buttons.edge)&(0x100|X|A|ROLL|ZL|ZR))||
       !bound(a)||drawn(a)||air.live||B(a,0x2505)||B(a,0x31e0)||blocked())return false;
    buttons.spent=true;
    Word entry=U(U(a,0),0x5b8);
    if(entry!=base+0x2f80f8)return false;
    bool by_id=U(a,0x2500)&0x400;
    Word slot=H(a,by_id?0x329c:0x3298);
    struct ItemSelection pick={field_pouch(),slot,U(a,0x2500)&0x410,H(a,0x2520),
                               B(a,0x1054),node,active};
    if(!pick.pouch)return false;
    Word row=call(by_id?0x28802c:0x287fec,a,slot,2,0);
    if(!same_selection(a,&pick,row))return blocked()||!bound(a);
    uint16_t item=H(row,0),g=0,n=0,flags=12,detail=0xffff;
    if(!item||item==0xffff)return false;
    Word related=0,heading=U(a,0x14a0);
    typedef Word (*ResolveItem)(Word,uint16_t *,uint16_t *,uint16_t *,Word *,Word,uint16_t *,Word *);
    ResolveItem resolve=(ResolveItem)(uintptr_t)entry;
    if(resolve(a,&g,&n,&flags,&heading,item,&detail,&related)!=1||g!=1||!n||n==255||
       related||detail!=0xffff||!same_selection(a,&pick,row)||H(row,0)!=item)
        return blocked()||!bound(a);
    /* Only the native action can consume the selected item. Leave object-
       targeted actions (related/detail) to the complete GU command path. */
    Word was=H(a,0x2520),bits=U(a,0x2500),aim=U(a,0x14a0);
    H(a,0x2520)=item;U(a,0x2500)=bits|0x10;U(a,0x14a0)=heading;
    select_action(a,g,n,flags);
    if(a!=owner||node!=pick.source||active!=pick.cell||ig_locked(a)||B(a,0x1054)!=pick.area)
        return true;
    if(H(a,0x2506)==g&&H(a,0x250a)==n){
        TRACE("[ig] field item=%u src=%u f100=%u action=%u",item,node,(unsigned)(100*frame),n);
        clear(a);return true;
    }
    if(bound(a)&&H(a,0x2520)==item){
        H(a,0x2520)=was;
        if(!(bits&0x10))U(a,0x2500)&=~0x10u;
        if(U(a,0x14a0)==heading)U(a,0x14a0)=aim;
    }
    if(!bound(a)){clear(a);return true;}
    return false;
}
