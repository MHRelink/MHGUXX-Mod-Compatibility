static void hm_commands(const struct HmGauge *v,unsigned ready){
    unsigned en=!v->zh;
    hm_charge_chord=v->zr?"ZR + X":"R + X";
    hm_spin_chord=v->zr?"ZR":"R";
    guide_names[1]=v->zh?"疾替":"Swap";
    guide_ready[1]=true;
    if(v->guide==GUIDE_WEAPON){
        guide_names[0]=labels[2][v->slap][en];
        guide_names[1]=v->zh?"三音演奏":"Magnificent Trio";
        guide_names[2]=labels[0][v->echo][en];
        guide_ready[0]=guide_ready[2]=true;guide_ready[1]=v->trio;
    }else if(v->guide==GUIDE_FIELD){
        guide_names[0]=v->zh?"疾翔（上）":"Wiredash Up";
        guide_names[2]=v->zh?"疾翔（前）":"Wiredash Ahead";
        guide_ready[0]=guide_ready[2]=ready>0;
    }else{
        guide_names[0]=labels[3][v->x][en];
        guide_names[2]=labels[4][v->a][en];
        guide_ready[0]=ready>0;guide_ready[2]=ready>=2;
    }
}
static void meter_text(void *draw,void *font,const char *text,float x,float y,float sz,float maxwidth,Word col){
    if(!text)return;
    struct ScrollText m=measure_scroll_text(font,text,sz);
    if(m.width>maxwidth){sz*=maxwidth/m.width;m=measure_scroll_text(font,text,sz);}
    draw_scroll_text(draw,font,text,m,(Vec2){x,y},sz,col);
}
static Word song_ink(struct SongStatus s,Word normal){
    return s.fraction<=0.f?normal:s.ending?0xff76bbff:0xffabffe2;
}
static void horn_meter(void *draw,void *font,const Viewport *view,const struct HmGauge *v){
    if(!v->out&&!v->trio&&!v->n&&!v->gauge&&v->burst<=0&&v->boost<=0)return;
    static const Word palette[]={0xff9e9787,0xffebefff,0xffff95d0,0xff7774ff,0xffffa458,0xff82f298,0xff67eaff,0xffffeb78,0xff4eb2ff};
    static const char *const keys[]={"X","A","X+A"};
    float k=view->size.y/1080.f;
    float x=view->pos.x+596.f*k,y=view->pos.y+123.f*k;
    bool rows=v->out&&v->show_hints;
    float height=rows?157.f:60.f;
    ImDrawList_AddRectFilled(draw,(Vec2){x-155*k,y-25*k},(Vec2){x+155*k,y+(height-25)*k},0x98201a15,9*k,0);
    for(unsigned i=0;i<4;i++){
        unsigned n=v->notes[i],tone=n?v->tones[n-1]:0;
        bool used=(v->used&(1u<<i))!=0;
        Word color=palette[tone];
        float nx=x+(i*32.f-128.f)*k;
        ImDrawList_AddCircleFilled(draw,(Vec2){nx,y},11*k,0xb0000000,16);
        ImDrawList_AddCircleFilled(draw,(Vec2){nx,y},n?9*k:5*k,color,16);
        if(used)ImDrawList_AddCircleFilled(draw,(Vec2){nx,y},6*k,0xff2a231e,16);
    }
    meter_text(draw,font,v->trio?(v->zr?"ZR + X":"R + X"):(v->zh?(v->echo?"响":"奏"):(v->echo?"Echo":"Perform")),
               x+68*k,y,24*k,122*k,v->trio?0xff79faff:song_ink(v->self,0xffd5dadb));
    float pct=v->boost>0.f?v->boost/INFERNAL_DURATION:.01f*v->gauge;
    ImDrawList_AddRectFilled(draw,(Vec2){x-139*k,y+18*k},(Vec2){x+139*k,y+24*k},0xdc060606,3*k,0);
    if(pct>0.f)ImDrawList_AddRectFilled(draw,(Vec2){x-139*k,y+18*k},(Vec2){x+(278*pct-139)*k,y+24*k},
                                   v->boost>0.f?0xff73ddff:pct==1.f?0xff9d9bff:0xff7758ee,3*k,0);
    if(v->burst>0)ImDrawList_AddRectFilled(draw,(Vec2){x-139*k,y+27*k},
                         (Vec2){x+(278*v->burst/SHOCKWAVE_DURATION-139)*k,y+30*k},0xffc6f961,1*k,0);
    if(rows)for(unsigned i=0;i<3;i++){
        float line=y+(49+31*i)*k;
        Word c=palette[v->tones[i]];
        ImDrawList_AddCircleFilled(draw,(Vec2){x-132*k,line},6*k,c,14);
        meter_text(draw,font,keys[i],x-92*k,line,22*k,51*k,c);
        struct SongStatus s=v->status[i];
        Word ink=song_ink(s,0xfff3f7ff);
        meter_text(draw,font,title_by_song[v->songs[i]][!v->zh],x+41*k,line,22*k,192*k,ink);
        if(s.fraction>0.f){
            float width=192.f*s.fraction;
            if(width<4.f)width=4.f;
            ImDrawList_AddRectFilled(draw,(Vec2){x-55*k,line+12*k},(Vec2){x+137*k,line+16*k},0x9c100d08,2*k,0);
            ImDrawList_AddRectFilled(draw,(Vec2){x-55*k,line+12*k},(Vec2){x+(width-55)*k,line+16*k},ink,2*k,0);
        }
    }
}
