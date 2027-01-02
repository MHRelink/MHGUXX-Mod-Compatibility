/* Fixed departure ranks and signed armor resistances. Live counters are
 * scoped to the actor, independent of the planner's persistent data. */
static Word db_dragon,db_resists;
static struct DbDragon {
    Word actor;
    unsigned blue,hits;
    float anger,free,held,gap;
} db_d;
static void db_dragon_reset(void){db_d=(struct DbDragon){0};}
static int db_dragon_resist(Word a,unsigned i){
    unsigned conversion=db_dragon&3,fury=(db_dragon>>2)&3,heart=(db_dragon>>4)&7;
    int base_res=(int8_t)(i==4?db_dragon>>8:db_resists>>(8*i));
    unsigned hp=H(a,0x13d6),cap=H(a,0x13d8);
    if(heart&&heart<=5&&hp&&hp<=cap&&hp*100<=cap*(unsigned[]){0,50,50,70,70,80}[heart])
        return heart==1?30:50;
    int v=base_res+(int[]){0,3,5,10}[conversion];
    if(!page)v+=(int[]){0,5,10,20}[fury];
    if(conversion&&db_d.hits==40)v+=conversion==1?10:15;
    return v>50?50:v;
}
static unsigned db_dragon_element(Word a){
    unsigned conversion=db_dragon&3;
    if(!conversion||page||a!=db_d.actor||!db_external()||db_skills_inactive())return 0;
    unsigned sum=0;
    for(unsigned i=0;i<5;i++){
        int v=db_dragon_resist(a,i);
        if(v>0)sum+=v;
    }
    return sum*(conversion==3?25:15)/100;
}
static void db_dragon_step(Word a,bool near,unsigned hits,float dt){
    unsigned fury=(db_dragon>>2)&3;
    if(db_d.actor!=a)db_d=(struct DbDragon){.actor=a,.blue=page};
    if(db_d.blue!=page){
        if(page){
            db_d.hits=0;
            if(fury&&db_d.anger>=6000.f){
                db_d.free=fury*1800.f;db_d.anger=0;
                TRACE("[db] furious start ticks=%u",(unsigned)db_d.free);
            }
        }else{
            if(db_d.hits<40)db_d.hits=0;
            db_d.free=db_d.held=0;
        }
        db_d.blue=page;
    }
    if(!page&&fury&&near&&db_d.anger<6000.f){
        db_d.anger+=dt;
        if(db_d.anger>=6000.f)TRACE("[db] furious ready");
    }
    /* An incomplete blue chain expires after ten seconds. The completed
       bonus lasts through red until the next entry into blue. */
    if(db_d.hits&&db_d.hits<40&&(db_d.gap+=dt)>=600.f)db_d.hits=0;
    if(page&&hits&&(db_dragon&3)&&db_d.hits<40){
        db_d.gap=0;
        db_d.hits+=hits;
        if(db_d.hits>=40){
            db_d.hits=40;
            TRACE("[db] dragon charged hits=40");
        }
    }
    if(page&&db_d.free>0){
        float now=F(a,0x13e0),cap=F(a,0x13e4);
        if(now>=0&&cap>0&&db_d.held<=cap&&db_d.held>now)F(a,0x13e0)=db_d.held;
        db_d.held=F(a,0x13e0);
        db_d.free-=dt;
    }
}
