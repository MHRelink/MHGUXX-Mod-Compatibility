/* The GUI/quest update and the GU walk action can ask for the
   same edge. Keep both the rejection and the buffered edge attached
   to this particular W02 motion. Never delay a native emergency dive. */
static struct {
    Word actor,pool,ptr,key;
    unsigned area,mid,gate;
    uint16_t heading;
    bool queued;
} pace_press;
static bool pace_waiting(Word a){
    return a&&pace_press.key&&pace_press.actor==a&&pace_press.pool==bank&&
           pace_press.area==B(a,0x1054)&&pace_press.ptr==pace.bound_ptr&&
           pace_press.mid==pace_current(a)&&!pace_blocked();
}
static unsigned pace_window(unsigned mid,Word key){
    if(key==X){
        /* 68 -> 1897 is the positive 40..180 degree branch.
           Both 1887 and 1897 use virtual 50/1, with different X gates. */
        if(pace_family(mid)==0)return pace.start_angle>=7282?4:0;
        if(pace_family(mid)==1)return 0;
        if(mid==2016||mid==2041||pace_roll_exit(mid))return 1;
    }else if(key==ROLL){
        if(mid==2016)return 2;
        if(mid==2041||pace_roll_exit(mid))return 3;
    }
    return ARRAY_SIZE(pace_edges);
}
static bool pace_wait_key(Word a,Word held,Word pressed){
    if(held&(ZL|0x100)||field_charge_press(held,pressed,charge_key())||
       (pressed&(Y|A|ZR))||H(a,0x250a)==13||pace_blocked()){
        pace_press.key=0;
        return false;
    }
    Word key=pressed&ROLL?ROLL:pressed&X?X:0;
    unsigned mid=pace_current(a);
    if(!mid){pace_press.key=0;return false;}
    if(!key)return pace_waiting(a);
    /* A second query can see the same edge before the body advances.
       Re-evaluating it at F2 after rejecting F1 would open a false queue. */
    if(key==pace_press.key&&pace_waiting(a))return true;
    pace_press.key=0;
    unsigned i=pace_window(mid,key);
    if(i>=ARRAY_SIZE(pace_edges)||H(a,0x1410)<50)return false;
    float left=pace_edges[i].begin-F(a,0x500);
    if(!(left>0.f)||(key==X&&!draw_available(a,4034)))return false;
    pace_press.actor=a;pace_press.pool=bank;pace_press.ptr=pace.bound_ptr;
    pace_press.key=key;pace_press.mid=mid;pace_press.area=B(a,0x1054);pace_press.gate=i;
    pace_press.queued=left<=pace_edges[i].pre;
    pace_press.heading=intent(a,key==ROLL);
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] pace key=%u mid=%u f100=%u gate=%u queued=%u",key,mid,
              (unsigned)(F(a,0x500)*100),pace_edges[i].begin,pace_press.queued);
#endif
    return true;
}
static bool pace_defers(Word a,Word g,Word n){
    if(!((g==16&&(n==1||n==6))||(g==1&&(n==6||n==1))))return false;
    if(!pace_current(a))return false;
    Word p=pad();
    if(!p){pace_press.key=0;return false;}
    Word key=g==1&&n==6?ROLL:X;
    return pace_wait_key(a,U(p,0x1d0),U(p,0x1e0))&&pace_press.key==key;
}
static __attribute__((noinline)) bool pace_command(Word a,Word held,Word pressed){
    if(!pace_wait_key(a,held,pressed))return false;
    if(!pace_press.queued){
        if(!(pressed&pace_press.key))pace_press.key=0;
        return false;
    }
    if(F(a,0x500)<pace_edges[pace_press.gate].begin)return true;
    Word key=pace_press.key;
    pace_press.key=0;
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] pace fire=%u mid=%u f100=%u",key,pace.mid,(unsigned)(F(a,0x500)*100));
#endif
    if(key==ROLL){
        if(F(a,0x13e0)>=150.f){
            face(a,pace_press.heading);
            finish(a,1,6);
        }
    }else if(H(a,0x1410)<50){
        finish(a,1,1);
    }else{
        if(!draw_available(a,4034))return false;
        uint16_t heading=pace_press.heading;
        play(a,4034,0,pace_edges[pace_press.gate].mix);
        if(!draw_bound(a,4034))return false;
        face(a,heading);
        begin_draw(a);
    }
    return true;
}
