/* GU owns the stamina and extract lights. The charge bar and the
   airborne damage tier share one anchor and read a published snapshot. */
enum IGHintLayout {
    IG_STANDARD,IG_WALL,IG_RUN,IG_HANG,IG_ESCAPE,IG_CLIFF,IG_SWITCH,IG_SHEATH_SWITCH,IG_FLIGHT,IG_AIR_WIRE,
    IG_SLIDE
};
static const char *ground_name(unsigned dst,bool zh){
    switch(dst){
    case 4014:case 4017:case 4034:case 4151:return zh?"连续上捞":"Rising Slash";
    case 4016:case 4019:case 4043:case 4149:return zh?"强化连续上捞":"Strong Rising Slash";
    case 4020:return zh?"突刺":"Thrust";
    case 4022:return zh?"强化突刺":"Strong Thrust";
    case 4023:return zh?"袈裟斩":"Reaping Slash";
    case 4025:return zh?"强化袈裟斩":"Strong Reaping Slash";
    case 4026:return zh?"二连斩":"Double Slash";
    case 4028:return zh?"强化二连斩":"Strong Double Slash";
    case 4033:case 4036:return zh?"横扫斩":"Wide Sweep";
    case 4047:return zh?"飞身跃入斩":"Leaping Slash";
    case 4027:case 4035:case 4048:return zh?"叩击":"Overhead Smash";
    case 4148:return zh?"突进回旋斩":"Roundslash";
    case 4030:case 4041:case 4152:return zh?"飞圆斩":"Tornado Slash";
    case 4045:case 4154:return zh?"四连印斩":"Tetraseal Slash";
    case 4170:case 4171:return zh?"回避斩":"Dodge Slash";
    default:return 0;
    }
}
static void ig_command_names(const struct HmGauge *v,unsigned ready){
    bool zh=v->zh;
    hm_main_chord="X";hm_charge_chord="A";hm_spin_chord=v->zr?"ZR + B":"R + B";
    guide_ready[0]=guide_ready[1]=guide_ready[2]=true;
    guide_names[0]=guide_names[1]=guide_names[2]=0;
    if(v->guide==GUIDE_HIDDEN)return;
    switch(v->layout){
    case IG_SLIDE:
        hm_charge_chord="B";hm_spin_chord="ZL + X + A";
        if(v->follow[0])guide_names[0]=zh?"拔刀":"Draw";
        if(v->follow[1]==486)guide_names[1]=zh?"滑行跳跃":"Slide Jump";
        if(v->follow[1]==5)guide_names[1]=zh?"翻滚":"Roll";
        if(v->lit&4)guide_names[2]=zh?"疾替":"Skill Swap";
        return;
    case IG_AIR_WIRE:
        hm_main_chord="ZL + X";hm_charge_chord="ZL + ZR";hm_spin_chord="ZL + A";
        guide_names[0]=zh?"疾翔（前方）":"Wiredash Ahead";
        guide_names[1]=zh?"瞄准疾翔":"Aimed Wiredash";
        guide_names[2]=zh?"疾翔（下方）":"Wiredash Down";
        return;
    case IG_WALL:
        hm_main_chord="X / A";hm_charge_chord="B";hm_spin_chord="R";
        guide_names[0]=zh?"跳离墙面":"Wall Jump";
        guide_names[1]=v->follow[1]==4157?(zh?"蹬墙跳":"Wall Kick"):(zh?"放手":"Let Go");
        guide_names[2]=zh?"壁面奔跑":"Wall Run";
        return;
    case IG_RUN:
        hm_main_chord=zh?"方向 + R":"Stick + R";hm_charge_chord="B";hm_spin_chord=zh?"松开 R":"Release R";
        guide_names[0]=zh?"壁面奔跑":"Wall Run";
        guide_names[1]=zh?"蹬墙跳":"Wall Kick";
        guide_names[2]=zh?"放手":"Let Go";
        return;
    case IG_HANG:
        hm_charge_chord=zh?"方向 + B":"Stick + B";hm_spin_chord="B";
        guide_names[0]=zh?"跳跃斩":"Jumping Slash";
        guide_names[1]=zh?"空中回避":"Midair Evade";
        guide_names[2]=zh?"放手":"Let Go";
        return;
    case IG_FLIGHT:
        hm_spin_chord=zh?"方向 + B":"Stick + B";
        if(v->follow[0])guide_names[0]=zh?"跳跃斩":"Jumping Slash";
        if(v->follow[1])guide_names[1]=zh?"悬停":"Hang";
        if(v->lit&4)guide_names[2]=zh?"空中回避":"Midair Evade";
        return;
    case IG_ESCAPE:
        hm_charge_chord="ZL + B";
        guide_names[1]=zh?"翔虫受身":"Wirefall";
        return;
    case IG_SHEATH_SWITCH:
        hm_charge_chord=zh?"方向 + B":"Stick + B";hm_spin_chord="ZL + A";
        guide_names[0]=zh?"拔刀":"Draw";
        guide_names[1]=zh?"先驱":"Swap Evade";
        guide_names[2]=zh?"疾翔（前方）":"Wiredash Forward";
        return;
    }
    if(v->guide==GUIDE_WEAPON){
        if(v->aim&&v->ground){
            hm_main_chord=v->zr?"ZR + X":"R + X";
            hm_charge_chord=v->zr?"ZR + A":"R + A";
            hm_spin_chord=v->zr?"ZR + R":"R + ZR";
            guide_names[0]=zh?"放出猎虫":"Harvest Extract";
            guide_names[1]=zh?"召回猎虫":"Recall Kinsect";
            guide_names[2]=zh?"印弹":"Mark Target";
            guide_ready[0]=v->send;guide_ready[1]=v->recall;guide_ready[2]=v->mark;
            if(v->skill){
                hm_spin_chord=v->zr?"ZR + X + A":"R + X + A";
                guide_names[2]=v->skill==10?(zh?"操虫蓄力":"Kinsect Charge"):(zh?"粉尘集约":"Powder Vortex");
                guide_ready[2]=true;
            }
            if(v->burst>=1.f){
                guide_names[0]=zh?"蓄力放出":"Charged Harvest";
                if(v->recall)guide_names[1]=zh?"蓄力召回":"Charged Recall";
            }
            return;
        }
        if(!v->ground){
            bool spiker=v->follow[0]==4064;
            guide_names[0]=spiker?(zh?"强化操虫穿刺":"Insect Spiker"):(zh?"跳跃斩":"Jumping Slash");
            if(v->aim&&v->spin)hm_charge_chord=v->zr?"ZR + A":"R + A";
            guide_names[1]=v->spin?(zh?"操虫斩":"Kinsect Slash"):(zh?"跳跃突进斩":"Advancing Slash");
            guide_names[2]=zh?"空中回避":"Midair Evade";
            guide_ready[1]=v->uses<AERIAL_LIMIT;
            guide_ready[2]=!v->evaded;
            hm_spin_chord="B";
        }else{
            guide_names[0]=ground_name(v->follow[0],zh);
            guide_names[1]=ground_name(v->follow[1],zh);
            if(v->layout==IG_SWITCH){
                hm_spin_chord=zh?"方向 + B":"Stick + B";
                guide_names[2]=zh?"先驱":"Swap Evade";
            }else guide_names[2]=zh?"撑杆跳":"Vault";
        }
        return;
    }
    guide_names[1]=v->ground?(zh?"疾替":"Skill Swap"):0;
    if(v->guide==GUIDE_SILKBIND){
        guide_names[0]=v->x?(zh?"猎虫滑翔":"Kinsect Glide"):(zh?"铁虫丝跳跃":"Silkbind Vault");
        guide_names[2]=v->a==2?(zh?"觉虫击":"Awakened Kinsect"):v->a?(zh?"降龙":"Diving Wyvern"):(zh?"猎虫回归":"Recall Kinsect");
        if(!v->ground&&v->a!=1)guide_names[2]=0;
        if(v->layout==IG_CLIFF){
            hm_main_chord="ZL + X";hm_charge_chord="ZL + B";hm_spin_chord="ZL + A";
            guide_names[1]=zh?"翔虫受身":"Wirefall";
        }
    }else{
        guide_names[0]=zh?"疾翔（上方）":"Wiredash Up";
        guide_names[2]=zh?"疾翔（前方）":"Wiredash Forward";
    }
    guide_ready[0]=guide_ready[2]=ready>=1;
    if(v->guide==GUIDE_SILKBIND&&!v->glide)guide_ready[0]=false;
}
static __attribute__((noinline)) void hm_commands(const struct HmGauge *v,unsigned ready){
    ig_command_names(v,ready);
    for(unsigned i=0;i<3;i++)
        guide_ready[i]=guide_names[i]&&guide_ready[i]&&(v->lit&(1u<<i));
}
static void ig_draw_stages(void *draw,const Viewport *view,const struct HmGauge *v){
    float s=view->size.y/1080.f;
    bool sight=v->aim&&(v->ground||v->spin||v->guide==GUIDE_SILKBIND);
    if((sight||v->guide==GUIDE_FIELD)&&v->show_hints){
        Word tint=sight&&!v->send&&v->ground?0xff8c98ab:0xffccf9ff;
        Vec2 center={view->pos.x+view->size.x*.5f,view->pos.y+view->size.y*.5f};
        ImDrawList_AddCircleFilled(draw,center,4.0f*s,0xc8202020,12);
        ImDrawList_AddCircleFilled(draw,center,2.1f*s,tint,12);
        for(int i=0;i<4;i++){
            unsigned theta=i*16384;
            float dx=hm_hud_sine(theta)*s,dy=hm_hud_sine(theta+16384)*s;
            Vec2 tip={center.x+12.f*dx,center.y+12.f*dy};
            Vec2 p={center.x+23.f*dx+4.f*dy,center.y+23.f*dy-4.f*dx};
            Vec2 q={center.x+23.f*dx-4.f*dy,center.y+23.f*dy+4.f*dx};
            ImDrawList_AddTriangleFilled(draw,tip,p,q,tint);
        }
    }
    if(!v->show_icon)return;
    float x=view->pos.x+view->size.x*.5f,y=view->pos.y+(wire_anchor_y-46.f)*s;
    if(v->ground||!v->stage){
        float q=v->burst;
        if(!(q>0.f&&q<=1.f))return;
        ImDrawList_AddRectFilled(draw,(Vec2){x-44*s,y-4*s},(Vec2){x+44*s,y+4*s},0xbc241c16,4*s,0);
        ImDrawList_AddRectFilled(draw,(Vec2){x-42*s,y-2*s},(Vec2){x+(84*q-42)*s,y+2*s},
                                q>=1.f?0xfffff4bb:0xeaffb968,2*s,0);
        if(q>=1.f)ImDrawList_AddCircleFilled(draw,(Vec2){x+41*s,y},4*s,0xfffff8d7,12);
        return;
    }
    for(int i=-1;i<=1;i++){
        Vec2 p={x+i*17.f*s,y};
        ImDrawList_AddCircleFilled(draw,p,6.5f*s,0xb8281812,12);
        ImDrawList_AddCircleFilled(draw,p,4.7f*s,(unsigned)(i+1)<v->stage?0xff96faff:0x90554840,12);
    }
}
