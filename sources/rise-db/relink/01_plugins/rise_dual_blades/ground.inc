/* The GU action number is a carrier. The source action and the foot
 * that is planted survive the change from an attack to a free gait.
 * Never claim a motion that was replaced by another system. */
static struct {
    unsigned state,mid,cell,area;
    float time,sound_entry;
    bool roll;
    unsigned roll_yaw;
} foot;
static struct {unsigned mid,entry,blend,carrier;} join_run;
static bool foot_bound(Word a){
    if(!foot.cell||active||B(a,0x2505)||B(a,0x1054)!=foot.area||
       H(a,0x4b4)!=0x500+foot.cell)return false;
    if(foot.cell>=6&&foot.cell<=8){
        unsigned idx=clip_for[foot.mid]-1;
        if(U(bank,8+4*foot.cell)!=U(bank,8+4*slot[idx]))return false;
    }
    return H(a,0x2506)==2||(H(a,0x2506)==1&&H(a,0x250a)<=3);
}
static unsigned field_pose_index(Word a){
    if(foot_bound(a))return clip_for[foot.mid];
    if(falling_pose(a))return clip_for[moves[drop.src].mid];
    if(reacting(a))return clip_for[reaction_pose[reaction.src].mid];
    return native_hit_grip(a);
}
static void set_footing(Word a,unsigned mid,unsigned cell){
    unsigned state=0;
    switch(mid){
    case 1:state=4382;break;
    case 116:state=4274;break;
    case 117:state=feral?4273:4383;break;
    case 170:state=4385;break;
    case 2:state=2;break;
    case 3:state=3;break;
    case 9:state=7;break;
    case 4:state=806;break;
    case 5:state=1892;break;
    case 6:state=1896;break;
    case 7:state=1895;break;
    case 8:state=1889;break;
    case 16:state=1897;break;
    case 118:state=4136;break;
    case 119:state=4135;break;
    case 120:state=4139;break;
    case 121:state=4138;break;
    case 122:state=4137;break;
    case 127:state=4140;break;
    case 303:state=4141;break;
    case 305:state=4142;break;
    case 2001:state=334;break;
    case 2005:state=1858;break;
    case 2008:state=1849;break;
    case 2011:state=1864;break;
    case 2014:state=2605;break;
    case 2016:state=1860;break;
    case 2038:case 2122:state=1867;break;
    case 2039:state=1879;break;
    case 2040:state=1880;break;
    case 2041:state=1852;break;
    case 2117:state=1870;break;
    case 2023:state=1844;break;
    case 2026:state=1845;break;
    case 2029:state=69;break;
    case 2030:state=1877;break;
    case 2031:state=1876;break;
    }
    if(mid>=2200&&mid<=2215){
        static const unsigned states[]={1858,1849,1844,1845};
        state=states[(mid-2200)/4];
    }
    foot.state=state;foot.mid=mid;foot.cell=cell;
    foot.area=B(a,0x1054);foot.time=0;foot.roll=false;foot.sound_entry=0;
    TRACE("[db] foot=%u mid=%u cell=%u carrier=%u/%u yaw=%u",state,mid,cell,
          H(a,0x2506),H(a,0x250a),H(a,0xfec));
}
/* Draw and sheath keep their GU controllers. Accept the sound track
   only once the requested private clip is really bound to that carrier. */
static void draw_sound(Word a){
    if(active)return;
    unsigned mid=foot.mid;
    if((mid!=2&&mid!=3&&mid!=9)||!foot_bound(a)||H(a,0x2506)!=1){
        if(sound.mid==2||sound.mid==3||sound.mid==9)stop_sound(a);
        return;
    }
    float f=F(a,0x500);
    if(blocked()){
        foot.sound_entry=f+1.f;
        if(sound.mid)stop_sound(a);
        return;
    }
    if(sound.mid!=mid)sound_start(a,mid,foot.sound_entry,f);
    else sound_tick(a,f);
}
static bool ground_free(Word a){
    if(active||B(a,0x2505)||blocked())return false;
    unsigned g=H(a,0x2506),n=H(a,0x250a);
    if(g==1)return !n;
    if(g!=2)return false;
    return drawn(a)?n==0:field_idle(a);
}
static bool sprint_held(Word a){
    Word p=pad();
    if(!p||!db_has_stamina(a))return false;
    unsigned held=U(p,0x1d0);
    return !(held&(ZL|0x100))&&(held&(split_keys?R:weapon_key()));
}
static unsigned ground_table(Word a){
    /* The input lists live on the ancestors of the individual gaits. */
    return (demon(a)?4034:234)+(H(a,0x2506)==2);
}
static void on_foot(Word a,unsigned mid,unsigned entry,unsigned blend){
    bool armed=drawn(a);
    unsigned carrier=armed?0:sprint_held(a)?2:1;
    if(!armed&&mid>=2000){
        if(carrier==2)mid=2038;
        else if(H(a,0x1410)<110){mid=2029;entry=entry*71/51;}
        else mid=2011;
    }
    join_run.mid=mid;join_run.entry=entry;join_run.blend=blend;join_run.carrier=carrier;
    TRACE("[db] to gait from=%u carry=%u mid=%u entry=%u",node,carrier,mid,entry);
    finish_walk(a,carrier);
    if(H(a,0x2506)!=2||H(a,0x250a)!=carrier){
        join_run.mid=0;
        if(H(a,0x2506)==16)finish(a,1,0);
    }
}
static bool walk_exit(unsigned id){
    return id==234||id==4034||id==2958||id==2967||id==4199||id==4275;
}
/* Enter through the vanilla equip handler so Quick Sheath, the held
   items and the draw flag all remain synchronized. Its outgoing branch
   uses the weapon's actual playback frame, not a wall-clock timeout. */
static bool equipment_exit(Word a){
    if(!foot_bound(a)||H(a,0x2506)!=1||!H(a,0x250a)||blocked())return false;
    bool move=H(a,0x1410)>=50;
    unsigned n=H(a,0x250a);
    float f=F(a,0x500)+delta(a)*F(a,0x50c);
    if(foot.state==7&&!drawn(a)&&(n==2||n==3)){
        Word held,edge;
        if(!snapshot(&held,&edge)){foot.roll=false;return false;}
        if(f>=40.f&&f<=51.f&&(edge&ROLL)&&!(held&ZL)&&db_can_spend(a,150.f)){
            foot.roll=true;foot.roll_yaw=intent(a,false);
            TRACE("[db] stow roll buffered frame100=%u",(unsigned)(f*100));
        }
        if(f>=50.f){
            if(foot.roll&&start_roll(a,foot.roll_yaw))return true;
            if(move){on_foot(a,2011,sprint_held(a)?26:25,8);return true;}
        }
    }
    if(move&&f>=length[clip_for[foot.mid]-1]-1){
        if(foot.state==2&&n==1&&drawn(a)){on_foot(a,0,0,10);return true;}
        if(foot.state==3&&n==2&&!drawn(a)){on_foot(a,0,0,10);return true;}
    }
    return false;
}
static unsigned rest_mid(Word a){
    if(!drawn(a))return 2001;
    if(!demon(a))return 1;
    return 117;
}
static void idle_pose(Word a,unsigned mid,unsigned blend){
    unsigned cell=bind_slot(slot[clip_for[mid]-1]);
    if(!cell)return;
    PlayMotion native=(PlayMotion)(uintptr_t)(base+0x2a1d8c);
    native(a,0,5000+cell,0x81,blend,0.f,1.f);
    if(H(a,0x4b4)==0x500+cell)set_footing(a,mid,cell);
}
