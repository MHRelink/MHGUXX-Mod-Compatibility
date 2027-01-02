/* World-space GU group-2 requests. Their existence never controls hit
 * registration or melody effects. No callback is shared with stock W12. */
#include "lights.h"
static struct {
    Word archive,manager,bank,line,store,table;
    Word rows,table_row,line_row;
    Word tables,handles,counts;
    unsigned retry;
    float seed[2];
} fx;
/* GU +3268D8 increments refs[handle->slot] even when its search
   finds an existing PEL. The ARC service can change without the
   effect pool changing. Never acquire a second reference for that. */
static struct {
    Word manager,tables,handles,counts,bank,table;
} pel_ref;
static void remember_pel(Word mgr,Word table,Word bank){
    pel_ref.manager=mgr;pel_ref.table=table;pel_ref.bank=bank;
    pel_ref.tables=U(mgr,0x60);pel_ref.handles=U(mgr,0x64);
    pel_ref.counts=U(mgr,0x68);
}
static bool registered_pel(Word mgr,Word table){
    if(!mgr||!table||mgr!=pel_ref.manager||table!=pel_ref.table||
       mgr!=U(base,0x18509e8)||mgr!=U(base,0x188a0d4)||U(mgr,0)!=base+0x1731534)return false;
    Word tables=U(mgr,0x60),handles=U(mgr,0x64),counts=U(mgr,0x68);
    if(!tables||!handles||!counts||tables!=pel_ref.tables||handles!=pel_ref.handles||
       counts!=pel_ref.counts||pel_ref.bank<handles||(pel_ref.bank-handles)%8)return false;
    Word i=(pel_ref.bank-handles)/8;
    return i<U(mgr,0x5c)&&U(tables,i*4)==table&&U(pel_ref.bank,4)==i&&U(counts,i*4);
}
/* +326924 prefers the first identical table, even if there is a hole
   earlier. +3269f4 credits the row stored in handle+4, not the row
   found by that search. For a new table +326964 always takes the first
   hole. Never offer GU a half-cleared slot or its full-pool sentinel. */
static Word pel_candidate(Word table,Word tables,Word handles,Word counts,unsigned capacity){
    unsigned first=capacity;
    for(unsigned i=0;i<capacity;i++){
        Word p=U(tables,4*i);
        if(p==table){
            Word handle=handles+8*i;
            if(U(handle,4)!=i||U(counts,4*i)==UINT32_MAX)return 0;
            return handle;
        }
        if(!p&&first==capacity)first=i;
    }
    if(first==capacity||U(counts,4*first))return 0;
    return handles+8*first;
}
static bool fx_match(Word obj,const char *name){
    for(unsigned i=0;i<64;i++){
        unsigned c=B(obj,8+i);
        if((c==92?47:c)!=(unsigned)name[i])return false;
        if(!c)return true;
    }
    return false;
}
/* GU's +1c format methods on these three resource vtables return
   arc (+b3abac), pel (+324834) and efl (+b5d130). Read the live rows
   before dereferencing either cached member. The pool handle alone
   says nothing about the resource behind an existing wire instance. */
static bool fx_ready(Word p){return p&&(B(p,0x50)&0x51)==1;}
static bool fx_arc(Word p){
    return fx_ready(p)&&U(p,0)==base+0x1792808&&U(p,0x68)==FX_PARTS&&
           fx_match(p,"arc/forge/rise_hh_fx");
}
static bool fx_table(Word p){
    return fx_ready(p)&&U(p,0)==base+0x175261c&&fx_match(p,"effect/pel/rise_hh/voice");
}
static bool fx_line(Word p){
    return fx_ready(p)&&U(p,0)==base+0x1793aa4&&fx_match(p,"effect/rise_hh/line");
}
static __attribute__((noinline)) bool current_bank(void){
    if(!fx.store||fx.store!=U(base,0x2126a64)||!fx.bank||fx.bank!=pel_ref.bank||
       !registered_pel(fx.manager,fx.table)||!fx.rows||!fx_arc(fx.archive)||
       U(fx.archive,0x64)!=fx.rows||fx.table_row>=4*FX_PARTS||fx.line_row>=4*FX_PARTS||
       ((fx.table_row|fx.line_row)&3)||fx.table_row==fx.line_row)return false;
    Word table=U(fx.rows,fx.table_row),line=U(fx.rows,fx.line_row);
    return table==fx.table&&line==fx.line&&fx_table(table)&&fx_line(line);
}
static void load_lights(void){
    if(current_bank())return;
    Word mgr=U(base,0x18509e8),store=U(base,0x2126a64);
    fx.bank=fx.line=fx.table=fx.rows=0;
    fx.seed[0]=fx.seed[1]=0.f;
    if(!mgr||mgr!=U(base,0x188a0d4)||U(mgr,0)!=base+0x1731534||!store)return;
    Word tables=U(mgr,0x60),handles=U(mgr,0x64),counts=U(mgr,0x68),capacity=U(mgr,0x5c);
    if(!capacity||!tables||!handles||!counts)return;
    if(store!=fx.store||mgr!=fx.manager||fx.tables!=tables||
       fx.handles!=handles||fx.counts!=counts){
        fx.archive=0;fx.retry=0;
        fx.store=store;fx.manager=mgr;
        fx.tables=tables;fx.handles=handles;fx.counts=counts;
    }
    if(pel_ref.bank&&!registered_pel(mgr,pel_ref.table)){
        /* A temporarily incomplete handle is not a new PEL. Registering
           its still occupied slot again would increment the GU count. */
        if(pel_ref.manager==mgr&&pel_ref.tables==tables&&pel_ref.handles==handles&&
           pel_ref.counts==counts&&pel_ref.bank>=handles&&!((pel_ref.bank-handles)%8)){
            Word slot=(pel_ref.bank-handles)/8;
            if(slot>=capacity||(U(tables,4*slot)==pel_ref.table&&U(counts,4*slot)))return;
        }
        pel_ref.bank=fx.archive=0;fx.retry=0;
    }
    if(!fx.archive){
        if(fx.retry){fx.retry--;return;}
        typedef Word (*Get)(Word,Word,const char*,Word);
        Word vt=U(store,0);
        if(!vt||!U(vt,0x30))return;
        Get get=(Get)(uintptr_t)U(vt,0x30);
        fx.archive=get(store,base+0x2124df0,"arc/forge/rise_hh_fx",1);
        if(!fx.archive){fx.retry=59;return;}
    }
    Word arc=fx.archive;
#ifdef HH_TRACE
    static Word seen;
    if(seen!=arc&&fx_ready(arc)){
        seen=arc;
        TRACE("[hh] lights ARC vt=%x named=%u members=%u",U(arc,0)-base,
              fx_match(arc,"arc/forge/rise_hh_fx"),U(arc,0x68));
    }
#endif
    if(!fx_arc(arc))return;
    Word rows=U(arc,0x64),table=0,line=0;
    if(!rows)return;
    for(unsigned i=0;i<4*FX_PARTS;i+=4){
        Word p=U(rows,i);
        if(!fx_ready(p))return;
        if(fx_table(p)){
            if(table)return;
            table=p;fx.table_row=i;
        }else if(fx_line(p)){
            if(line)return;
            line=p;fx.line_row=i;
        }
    }
    if(!table||!line)return;
    if(registered_pel(mgr,table))fx.bank=pel_ref.bank;
    else{
        Word expected=pel_candidate(table,tables,handles,counts,capacity);
        if(!expected)return;
        Word handle=call(0x3268d8,mgr,table,0,0);
        if(handle!=expected)return;
        fx.bank=handle;
        remember_pel(mgr,table,fx.bank);
    }
    fx.rows=rows;fx.table=table;fx.line=line;
    if(!current_bank()){
        fx.bank=fx.line=fx.table=fx.rows=0;return;
    }
    TRACE("[hh] lights loaded members=%u requests=%u table=%x/%u line=%x/%u",
          FX_PARTS,FX_TOTAL,U(table,0)-base,fx.table_row,U(line,0)-base,fx.line_row);
}
static Word light(Word a,unsigned id,const float pos[3]){
    if(!a||owner!=a||!current_bank()||id>=FX_TOTAL||action_locked(a)||
       B(a,0x1054)==0xff||U(a,0)!=base+VT||!H(a,0x13d6))return 0;
    for(unsigned i=0;i<3;i++)if(!(pos[i]>-200000.f&&pos[i]<200000.f))return 0;
    uint8_t storage[0x110] __attribute__((aligned(16)));
    Word q=(Word)(uintptr_t)storage;
    call(0x40b10,q,0,0,0);
    U(q,8)=2;U(q,20)|=1;U(q,44)=0;
    for(unsigned k=0;k<3;k++)F(q,32+4*k)=pos[k];
    typedef Word (*Spawn)(Word,Word,Word,Word,Word,Word);
    Spawn spawn=(Spawn)(uintptr_t)U(U(a,0),0x138);
    Word p=spawn(a,fx.bank,2,FX_UID+id,q,U(a,0x3310));
    call(0x40b50,q,0,0,0);
#ifdef HH_TRACE
    static uint64_t reported;
    if(!p||!(reported&(1ull<<id))){
        TRACE("[hh] light=%u node=%u alive=%u pos=%d,%d,%d",id,node,!!p,(int)pos[0],(int)pos[1],(int)pos[2]);
        reported|=1ull<<id;
    }
#endif
    return p;
}
static void chest_light(Word a,unsigned id){
    if(!fx.bank)return;
    float p[]={F(a,0x40),F(a,0x44)+94.f,F(a,0x48)};
    light(a,id,p);
}
static void wave_light(Word a,unsigned row,const float pos[3]){
    if(!fx.bank)return;
    if(row>=13&&row<=16){light(a,FX_BLAST0+row-13,pos);light(a,FX_FLASH,pos);}
    else if(row==emitters[10].index){light(a,FX_QUAKE,pos);light(a,FX_QUAKE_WAVE,pos);}
    else if(row==emitters[8].index)light(a,FX_RAGE,pos);
    else if(row==12||row==10)light(a,FX_REPEAT,pos);
    else if(row==9)light(a,FX_TRIO,pos);
    else if(row==0)light(a,FX_IMPACT,pos);
    else {light(a,FX_SOUND,pos);light(a,FX_NOTE,pos);}
}

// Common EPV 100/4500. Follow the current swap only, including skipped frames.
static unsigned book_stage;
static void book_layers(Word a,float f){
    if(!book_stage||swap_area!=B(a,0x1054))return;
    if(book_stage==1&&f>=40){
        chest_light(a,page?FX_SIGN_BLUE:FX_SIGN_RED);
        book_stage=2;
    }
    if(book_stage==2&&f>=48){chest_light(a,FX_BOOK_LINE);book_stage=3;}
    if(book_stage==3&&f>=50){chest_light(a,FX_BOOK_CORE);book_stage=0;}
}
static void side_glints(Word a,unsigned id){
    unsigned yaw=H(a,0xfec);
    float spread=id==FX_SHARD?92.f:48.f;
    for(int i=-1;i<=1;i+=2){
        float pos[]={F(a,0x40)+i*spread*hm_hud_sine(yaw+16384),
                     F(a,0x44)+94+i*23,F(a,0x48)-i*spread*hm_hud_sine(yaw)};
        light(a,id,pos);
    }
}
