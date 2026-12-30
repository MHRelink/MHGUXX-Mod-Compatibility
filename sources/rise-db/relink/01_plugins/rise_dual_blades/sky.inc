static struct Flight {
    bool live,steered;
    unsigned jump;
    float original,used,age;
} air;
/* A passive jump is still a GU jump. Only its pose and the exit from
   a verified landing are ours. Never write a second velocity here. */
static struct {
    unsigned src,cell,area,kind;
    float age;
    bool armed,ki,evade;
} drop;
static bool falling_pose(Word a){
    if(!drop.src||active||H(a,0x2506)!=4||H(a,0x250a)!=drop.kind||
       B(a,0x2505)!=2||B(a,0x1054)!=drop.area||H(a,0x4b4)!=0x500+drop.cell)return false;
    unsigned idx=clip_for[moves[drop.src].mid]-1;
    return idx<CLIP_COUNT&&U(bank,8+4*drop.cell)==U(bank,8+4*slot[idx]);
}
static bool touched(Word a){
    return F(a,0x44)<=F(a,0x10f0)+1.f&&F(a,0x1014)<=0;
}
static bool landing_due(Word a,float age){
    return air.live&&age>1.f&&(!B(a,0x2505)||touched(a));
}
static void impulse(Word a,unsigned heading,float up,float ahead,float gravity){
    if(!air.live){
        air.jump=B(a,0x2505)?0:B(a,0x2ed3);
        air.original=F(a,0x1024);
    }
    air.live=true;air.steered=false;air.age=0.f;
    B(a,0x2505)=2;B(a,0x2ed3)=1;
    F(a,0x1010)=hm_hud_sine(heading)*ahead;F(a,0x1014)=up;
    F(a,0x1018)=hm_hud_sine(heading+16384)*ahead;
    F(a,0x1024)=air.used=gravity;
    TRACE("[db] launch node=%u frame=%u up100=%d forward100=%d gravity1000=%d height=%d",node,
        (unsigned)F(a,0x500),(int)(up*100),(int)(ahead*100),(int)(gravity*1000),(int)F(a,0x44));
}
static void stop_air(Word a,bool land){
    if(!air.live)return;
    air.live=false;
    if(F(a,0x1024)==air.used)F(a,0x1024)=air.original;
    if(land||B(a,0x2505)==2){
        B(a,0x2ed3)=air.jump;
        if(land){
            B(a,0x2505)=0;
            F(a,0x1010)=F(a,0x1014)=F(a,0x1018)=0.f;
        }
    }
}
static struct {Word actor;bool requested,dropped,kept;} floor_query;
static Word floor_check(Word a,Word b,Word c,Word d){
    if(!a||a!=owner||!bound(a))return call(0x2e846c,a,b,c,d);
    bool jump=air.live&&B(a,0x2505)==2;
    uint8_t old=B(a,0x2ed3);
    if(jump)B(a,0x2ed3)=0;
    floor_query.actor=a;floor_query.requested=U(a,0x2500)&1;floor_query.dropped=U(a,0x2510)&0x08000000u;
    floor_query.kept=false;
    Word result=call(0x2e846c,a,b,c,d);
    floor_query.actor=0;
    if(floor_query.kept&&!floor_query.dropped)U(a,0x2510)&=~0x08000000u;
    if(jump&&bound(a)&&B(a,0x2505)==2)B(a,0x2ed3)=old;
    return result;
}
static bool keep_floor(Word a,Word g,Word n,Word p){
    if(g!=4||n!=1||p||!a||a!=owner||floor_query.actor!=a||!bound(a)||
       air.live||B(a,0x2505)!=2||escape_id(node)||pioneer(node))return false;
    float height=F(a,0x44)-F(a,0x10f0);
    if(!(height>30.f&&height<=120.f))return false;
    F(a,0x44)=F(a,0x10f0);F(a,0x1014)=0.f;B(a,0x2505)=0;
    floor_query.kept=true;
    if(!floor_query.requested)U(a,0x2500)&=~1u;
    TRACE("[db] small drop=%d node=%u",(int)height,node);
    return true;
}
static void air_start(Word a,unsigned id){
    const struct Special *s=special+id;
    if(moves[id].mid!=219&&(s->up||s->gravity||s->ahead))impulse(a,H(a,0xfec),s->up,s->ahead,s->gravity);
    if(id==4287)impulse(a,H(a,0xfec),15,5,-.8f);
    if(id==4200||id==4205)toggle(a,true);
    if(id==4220||id==4222)toggle(a,false);
}
static void flight_steer(Word a,float f,float dt){
    bool rising=node==4265||node==4270;
    bool vault=node==4245||node==4254||node==4249||node==4252;
    bool takeoff=node==4244||node==4253||node==4248||node==4251;
    bool decide=node==4171||node==4201||node==4223;
    bool aiming=(node==4405||node==4440)&&f<=25.f;
    if(blocked()||(!takeoff&&(!air.live||(!rising&&!decide&&!aiming&&!vault))))return;
    if(H(a,0x1410)<50){
        /* A tap can face the follow-up without keeping the full lateral
           speed until landing. Neutral, untouched jumps retain assistance. */
        if(air.steered&&(rising||node==4171)){
            float speed=special[node].ahead,alpha=dt*.32f;
            if(alpha>1)alpha=1;
            unsigned yaw=H(a,0xfec);
            F(a,0x1010)+=(speed*hm_hud_sine(yaw)-F(a,0x1010))*alpha;
            F(a,0x1018)+=(speed*hm_hud_sine(yaw+16384)-F(a,0x1018))*alpha;
        }
        return;
    }
    unsigned dst=intent(a,false);
    /* Retain the jump's own impulse and gravity. Extend the Vault
       startup turn and the fast aerial follow-up turn into free flight. */
    steer(a,dst,turn_step(takeoff||aiming?.4f:.8f,dt));
    if(!rising&&!vault&&!aiming&&node!=4171)return;
    air.steered=true;
    float speed=vault?special[node].ahead:aiming?-7.5f:node==4171?3.f:5.5f;
    unsigned yaw=H(a,0xfec);
    float alpha=dt*(aiming?.32f:.52f);
    if(alpha>1)alpha=1;
    F(a,0x1010)+=(speed*hm_hud_sine(yaw)-F(a,0x1010))*alpha;
    F(a,0x1018)+=(speed*hm_hud_sine(yaw+16384)-F(a,0x1018))*alpha;
}
static unsigned landing(Word a){
    unsigned id=special[node].land;
    switch(id){
    case 4232:case 4231:return H(a,0x1410)>=50?4224:4230;
    case 4206:return H(a,0x1410)>=50?4207:4202;
    case 4279:return 4280;
    case 4157:return air.age>=60.f?(H(a,0x1410)>=50?4159:4160):(H(a,0x1410)>=50?4152:4156);
    }
    if(id<ARRAY_SIZE(moves)&&moves[id].mid)return id;
    return demon(a)?4202:4230;
}
static bool continue_run(Word a,float f);
static bool sky_step(Word a,float f,float dt){
    if(!air.live)return false;
    air.age+=dt;
    if(node==4287&&f>=20.f&&air.used==-.8f)impulse(a,H(a,0xfec),-8,30,-.578f);
    if(landing_due(a,air.age)){
        unsigned id=landing(a);
        bool jumping=node==4028&&id==4030;
        TRACE("[db] land from=%u to=%u frame100=%u y=%d floor=%d",node,id,(unsigned)(f*100),(int)F(a,0x44),(int)F(a,0x10f0));
        stop_air(a,true);
        transition(a,id,0,6,false);
        if(jumping&&node==id&&bound(a))jump_landing(a,f);
        if(bound(a)&&id==node&&!read_command(a,id,0.f))continue_run(a,0.f);
        return true;
    }
    if(demon(a)&&!db_has_stamina(a)&&
       (node==4151||node==4153||node==4154||node==4201||node==4203)){
        play(a,4220,0,10);
        return true;
    }
    return false;
}
static bool weapon_edge(Word held,Word edge);
static bool start_cast(Word a,unsigned kind);
static unsigned ready_bugs(void);
/* Native jumps can originate outside bank 100. Keep the GU trajectory
 * until a real command selects a DB move or a sheathed Wiredash. */
static Word ledge(Word a,Word b,Word c,Word d){
    if(a&&a==owner&&!active&&!blocked()&&B(a,0x2505)==2&&!touched(a)){
        Word held=0,edge=0;
        snapshot(&held,&edge);
        unsigned n=H(a,0x250a);
        if(n<=8&&!(held&0x100)&&(edge&(X|A|ZL|ZR|weapon_key()))){
            unsigned id=0,kind=3;
            if(held&ZL){
                if(!drawn(a)){
                    if(ready_bugs())kind=held&ZR?2:held&A?1:held&X?0:3;
                }else if((held|edge)&X){
                    if(silk_x==1)id=demon(a)?4251:4248;
                    if(silk_x==2)id=demon(a)?4440:4405;
                    if(ready_bugs()<special[id].cost)id=0;
                }
            }else if(drawn(a)?(edge&weapon_key())!=0:weapon_edge(held,edge)){
                if(demon(a))id=4220;
                else if(db_has_stamina(a))id=feral?4205:4200;
            }else if(edge&(X|A)){
                id=demon(a)?(edge&A?4168:4214):arch(a)&&(edge&A)?4278:4028;
            }
            if(id||kind<3){
                float vx=F(a,0x1010),vy=F(a,0x1014),vz=F(a,0x1018),g=F(a,0x1024);
                if(kind<3){
                    if(!start_cast(a,kind))return call(0x2c8110,a,b,c,d);
                }else{
                    if((id==4405||id==4440)&&H(a,0x1410)>=50)face(a,intent(a,false));
                    play(a,id,0,8);
                }
                if(bound(a)&&!air.live){
                    impulse(a,H(a,0xfec),vy,0,g<0?g:-1.5f);
                    F(a,0x1010)=vx;F(a,0x1018)=vz;
                }
                TRACE("[db] ledge 4/%u -> %u key=%x",n,node,edge);
                return 0;
            }
        }
    }
    return call(0x2c8110,a,b,c,d);
}
