/* The render thread only consumes the immutable HUD snapshot. */
enum DbPrompt {TIP_X=1,TIP_A=2,TIP_BOTH=4,TIP_R=8,TIP_TURN=16,TIP_FOLLOW=32,
    TIP_ZX=64,TIP_ZA=128,TIP_SWAP=256,TIP_STUN=512,TIP_RECOVER=1024,TIP_WIRE=2048,
    TIP_HANG=4096,TIP_PAGE=8192,TIP_DANCE=16384,TIP_SPIN=32768,TIP_A_TURN=65536,
    TIP_UP=131072,TIP_SECOND=262144,TIP_DIR_ONLY=524288,TIP_PLAIN_X=1048576,TIP_A_UP=2097152};
static unsigned guide_flags(Word a,unsigned *buffered);
/* A separate indicator per attached kunai. Rendering never follows an
   enemy pointer, even when an area change happens during the draw. */
static void pin_meter(void *draw,void *font,const Viewport *view,const struct HmGauge *v){
    float scale=view->size.y/1080.f;
    float right=view->pos.x+view->size.x*.5f-126.f*scale;
    float y=view->pos.y+(wire_anchor_y+28.f)*scale;
    float size=scale*21.f>12.f?scale*21.f:12.f;
    for(unsigned i=0;i<BIND_LIMIT;i++){
        const struct BindView p=v->pins[i];
        if(!(p.portion>0.f))continue;
        const char *caption=p.far?(v->zh?"斩丝将断":"Bind at risk"):(v->zh?"铁虫斩丝":"Piercing Bind");
        struct ScrollText label=measure_scroll_text(font,caption,size);
        unsigned count=p.count>99?99:p.count;
        char text[4]={'x',(char)('0'+count/10),(char)('0'+count%10),0};
        if(count<10){text[1]=text[2];text[2]=0;}
        struct ScrollText value=measure_scroll_text(font,text,size);
        float width=label.width+54.f*scale,x=right-width;
        Word color=p.far?0xff667aff:0xffccf19b;
        draw_hint_back(draw,(Vec2){x+width*.5f,y},width,size+10.f*scale,scale);
        draw_scroll_text(draw,font,caption,label,(Vec2){x+label.width*.5f,y-5.f*scale},size,p.far?color:0xffffffff);
        draw_scroll_text(draw,font,text,value,(Vec2){right-value.width*.5f,y-5.f*scale},size,color);
        float bar=y+size*.5f;
        ImDrawList_AddRectFilled(draw,(Vec2){x,bar},(Vec2){right,bar+5.f*scale},0xc8202020,0.f,0);
        ImDrawList_AddRectFilled(draw,(Vec2){x,bar},(Vec2){x+width*p.portion,bar+5.f*scale},color,0.f,0);
        /* The second row above the gauges belongs to the R/ZR prompt. */
        right=x-28.f*scale;
    }
}
static void hm_commands(const struct HmGauge *v,unsigned ready){
    static const char *const attacks[3][2]={{"Piercing Bind","铁虫斩丝"},{"Tower Vault","虫云纵"},{"Spiral Slash","螺旋斩"}};
    bool zh=v->zh,ki=(v->mode&1)!=0,enhanced=v->mode!=0;
    unsigned n=v->state,m=v->allowed;
    const char *r=v->zr?"ZR":"R";
    const char *toggle=ki?(zh?"解除鬼人化":"Exit Demon Mode"):
        v->brave?(zh?"鬼人化【兽】":"Feral Demon Mode"):(zh?"鬼人化":"Demon Mode");
    const char *turn=v->spin?(zh?"滑步斩连段":"Slide Slash"):(zh?"回旋斩连段":"Roundslash");
    for(unsigned i=0;i<3;i++)guide_ready[i]=true;
    guide_buffered[0]=v->buffered&TIP_A;
    guide_buffered[1]=v->buffered&TIP_R;
    guide_buffered[2]=v->buffered&TIP_X;
    hm_main_chord="A";hm_charge_chord=r;hm_spin_chord="X";
    if(v->guide==GUIDE_WEAPON){
        if(m&TIP_STUN){
            hm_main_chord="ZL + B";guide_names[0]=zh?"翔虫受身":"Wirefall";
            guide_ready[0]=ready&&(m&TIP_RECOVER);
            guide_names[1]=guide_names[2]=0;
            return;
        }
        if(m&TIP_PAGE){
            guide_buffered[0]=v->buffered&TIP_FOLLOW;
            hm_main_chord="B";guide_names[0]=zh?"先驱":"Swap Evade";guide_ready[0]=m&TIP_FOLLOW;
            guide_names[1]=guide_names[2]=0;
            return;
        }
        if(m&TIP_WIRE){
            guide_buffered[1]=v->buffered&TIP_FOLLOW;
            hm_main_chord="A";hm_charge_chord=zh?"方向 + B":"Stick + B";hm_spin_chord="X";
            guide_names[0]=(m&TIP_HANG)?(zh?"解除悬停":"Release"):(zh?"悬停":"Hang");
            guide_names[1]=zh?"空中回避":"Midair Evade";
            guide_names[2]=zh?"跳跃二连斩":"Jumping Slash";
            guide_ready[0]=m&TIP_A;guide_ready[1]=m&TIP_FOLLOW;guide_ready[2]=m&TIP_X;
            return;
        }
        if(!v->ground){
            guide_names[0]=enhanced?(zh?"空中回旋乱舞":"Midair Spinning Blade Dance"):(zh?"跳跃二连斩":"Jumping Slash");
            if(m&TIP_SPIN)guide_names[0]=zh?"回旋乱舞终结":"Spinning Finisher";
            guide_names[1]=toggle;
            guide_names[2]=ki?(zh?"鬼人空中连斩":"Midair Demon Slash"):(zh?"跳跃二连斩":"Jumping Slash");
            if(m&TIP_SPIN)guide_names[2]=guide_names[0];
            guide_ready[0]=m&TIP_A;guide_ready[1]=m&TIP_R;guide_ready[2]=m&TIP_X;
            return;
        }
        guide_names[0]=(m&TIP_A_TURN)?turn:!enhanced?(zh?"突进斩":"Lunging Strike"):
            v->side?(zh?"鬼人突进连斩":"Demon Flurry Rush"):(zh?"鬼人空舞":"Demon Flight");
        if(m&TIP_SECOND)guide_names[0]=zh?"二回旋斩":"Double Roundslash";
        guide_names[1]=toggle;
        guide_names[2]=ki?(zh?"鬼人逆手斩":"Demon Fangs"):(zh?"二连斩":"Double Slash");
        if(n==4009)guide_names[2]=zh?"二连反斩":"Double Slash Return";
        if(n==4012)guide_names[2]=zh?"车轮斩":"Circle Slash";
        if(n==4174)guide_names[2]=zh?"鬼人二连斩":"Twofold Demon Slash";
        if(n==4177)guide_names[2]=zh?"鬼人六连斩":"Sixfold Demon Slash";
        if(m&TIP_UP)guide_names[2]=ki?(zh?"鬼人上捞斩":"Demon Rising Slash"):(zh?"上捞斩":"Rising Slash");
        if(m&TIP_A_UP)guide_names[0]=guide_names[2];
        guide_ready[0]=m&TIP_A;guide_ready[1]=m&TIP_R;guide_ready[2]=m&TIP_X;
        if(m&TIP_SPIN){
            guide_names[0]=guide_names[2]=zh?"回旋乱舞终结":"Spinning Finisher";
        }else if((m&TIP_TURN)||((m&TIP_DIR_ONLY)&&!(m&(TIP_PLAIN_X|TIP_DANCE)))){
            hm_spin_chord=zh?"方向 + X":"Stick + X";guide_names[2]=turn;guide_ready[2]=m&TIP_X;
        }else if(enhanced&&(m&TIP_DANCE)&&!(m&TIP_UP)&&!(n==4009||n==4012||n==4174||n==4177)){
            hm_spin_chord="X + A";
            guide_names[2]=ki?(zh?"乱舞":"Blade Dance"):(zh?"鬼人连斩":"Demon Flurry");
            if(n==4024)guide_names[2]=zh?"鬼人连斩 II":"Demon Flurry II";
            if(n==4261)guide_names[2]=zh?"鬼人连斩 III":"Demon Flurry III";
            guide_ready[2]=m&TIP_BOTH;
            guide_buffered[2]=v->buffered&TIP_BOTH;
        }
        return;
    }
    guide_names[1]=zh?"疾替":"Switch Skill Swap";
    guide_buffered[0]=v->buffered&TIP_ZX;
    guide_buffered[1]=v->buffered&TIP_SWAP;
    guide_buffered[2]=v->buffered&TIP_ZA;
    guide_ready[1]=v->ground&&(m&TIP_SWAP);
    if(v->guide==GUIDE_SILKBIND){
        guide_names[0]=attacks[v->x<3?v->x:0][zh];
        guide_names[2]=v->a?(zh?"铁虫砥丝":"Ironshine Silk"):(zh?"胧翔":"Shrouded Vault");
        guide_ready[0]=ready&&(m&TIP_ZX);guide_ready[2]=ready&&(m&TIP_ZA);
    }else{
        guide_names[0]=v->ground?(zh?"疾翔（上方）":"Wiredash (Up)"):(zh?"疾翔（前方）":"Wiredash (Forward)");
        guide_names[2]=v->ground?(zh?"疾翔（前方）":"Wiredash (Forward)"):(zh?"疾翔（下方）":"Wiredash (Down)");
        guide_ready[0]=ready&&(m&TIP_ZX);guide_ready[2]=ready&&(m&TIP_ZA);
    }
}
