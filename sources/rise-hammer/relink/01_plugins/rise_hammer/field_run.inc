#include "pace.inc"
static void run_join(Word a,const struct FieldRoute *e){
    unsigned n=e->to==1890||e->to==1906?2:1;
    face(a,intent(a,false));
#ifdef HM_TRACE_CLOCKS
    forge_log(1,"[hammer] field join=%u from=%u first=%u blend=%u",e->to,node,e->entry,e->blend);
#endif
    field.requests=0;
    clear(a);
    struct PaceJoin prior=landing_run;
    landing_run=(struct PaceJoin){a,bank,B(a,0x1054),n,H(a,0x4b4),e};
    call(0x11765e0,a,2,n,0);
    if(!B(a,5)&&H(a,0x2506)==2&&H(a,0x250a)==n)run_walk(a,0,0,0);
    if(!landing_run.route&&pace_current(a)&&!pace_roll_exit(pace.mid)){
        if(H(a,0x250a)!=13&&B(a,5)==1)B(a,5)=2;
        if(F(a,0x2798)>0.f&&F(a,0x2798)<=20.f)F(a,0x2798)=0.f;
    }
    landing_run=prior;
}
static unsigned field_turn(unsigned src,float prior,float f,int yaw,bool fast){
    if(src==1945&&prior<30.f&&f>=30.f){
        if(yaw>=-7281&&yaw<=7281)return 1964;
        return yaw>0||yaw==-32768?1960:1959;
    }
    if(src==1966&&f>=30.f&&f<=34.f&&(yaw>=16384||yaw<=-16384))return 1965;
    if(src==5&&f>=39.f&&f<=46.f&&back(yaw))return fast?34:33;
    return 0;
}
static const struct FieldRoute *field_route(unsigned src,float f,float last,unsigned mag,bool fast){
    for(unsigned j=0;j<sizeof field_routes/sizeof *field_routes;j++){
        const struct FieldRoute *r=&field_routes[j];
        if(r->from!=src)continue;
        if(!r->key){
            if(f<(r->cut?r->cut:last))continue;
        }else if(f<r->first||(r->key==1&&!fast)||(r->key==2&&mag<110))continue;
        return r;
    }
    return 0;
}
static void field_follow(Word a,float f,float last,Word held,bool blocked){
    unsigned mag=H(a,0x1410);
    if(!blocked&&!field.requests&&mag>=50){
        bool fast=(held&R)&&F(a,0x13e0)>0.f;
        uint16_t yaw=intent(a,false);
        int angle=(int16_t)(yaw-H(a,0xfec));
        unsigned id=field_turn(node,F(a,0x500),f,angle,fast);
        if(id){
            unsigned blend=id==1965?0:id==1959||id==1960?4:10;
#ifdef HM_TRACE_CLOCKS
            forge_log(1,"[hammer] field turn=%u from=%u f100=%d angle=%d",id,node,(int)(f*100.f),angle);
#endif
            if(field_stage(a,id,0,blend,true))face(a,yaw);
            return;
        }
        const struct FieldRoute *r=field_route(node,f,last,mag,fast);
        if(r){run_join(a,r);return;}
    }
    if(f>=last)finish(a,1,0);
}
