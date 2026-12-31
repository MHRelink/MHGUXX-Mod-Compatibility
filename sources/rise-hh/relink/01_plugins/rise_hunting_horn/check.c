#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#include "score.h"
struct Api {int (*patch_remove)(const struct Api *,int);};
static int patches[128],requests[128],reject;
static unsigned npatch;
static int remove_test(const struct Api *api,int handle){
    assert(handle>0&&handle<128);
    requests[handle]++;
    return reject==handle?-1:0;
}
static const struct Api mock={remove_test},*host=&mock;
#include "check_defs.h"
#include "gates.h"
#include "field_rules.h"
#include "songs.h"
#include "cocoon.h"
static void bloom_test(void){
    struct Cocoon q={.area=5,.remaining=BLOOM_START+BLOOM_TIME};
    assert(hears_bead(&q,5,1999,2499,0,false));
    assert(!hears_bead(&q,5,0,-2500,0,true)&&!hears_bead(&q,5,0,2500,0,false));
    assert(!hears_bead(&q,5,1200,0,1600,false)&&hears_bead(&q,5,1200,0,1600,true));
    assert(hears_bead(&q,5,0,0,-4999,true)&&!hears_bead(&q,5,0,0,-5000,true));
    assert(!hears_bead(&q,6,0,0,0,true));
    q.remaining=0;assert(!hears_bead(&q,5,0,0,0,false));q.remaining=BLOOM_START+BLOOM_TIME;
    assert(expansion(0,false,false)==35&&expansion(0,true,false)==35);
    assert(expansion(1,true,false)==55&&expansion(5,true,false)==75);
    assert(expansion(7,true,false)==95&&expansion(7,true,true)==100);
    assert(!bloom_tick(&q,5,179,2001.f*2001)&&!bloom_add(&q,5,100));
    assert(!bloom_tick(&q,5,1,0)&&!bloom_add(&q,6,100));
    assert(bloom_add(&q,5,75)&&q.energy==75&&egg_rank(q.energy)==2);
    assert(!bloom_tick(&q,5,1,1999.f*1999));
    assert(bloom_add(&q,5,35)&&q.energy==100&&!bloom_add(&q,5,1));
    assert(bloom_tick(&q,5,1,0)&&bloom_radius[egg_rank(q.energy)]==750);
    q.energy=0;
    assert(bloom_tick(&q,5,1,2000.f*2000)&&bloom_radius[egg_rank(0)]==500);
    assert(egg_rank(29)==0&&egg_rank(30)==1&&egg_rank(69)==1&&egg_rank(70)==2);
    assert(bloom_tick(&q,5,q.remaining,0)&&!bloom_tick(&q,5,1,0));
    q.remaining=99;
    assert(!bloom_tick(&q,4,1,0)&&!q.remaining);
    puts("Bloom: init exclusion, empty + different notes, thresholds, instant full, wire range, expiry and area change OK");
}
static void rollback_test(void){
    /* Half-installed vtable, guest rolls back in forward order. The
       host retries only the one handle the API declined to remove. */
    for(int i=1;i<=4;i++)patches[npatch++]=i;
    reject=2;
    assert(release_patch(1)==0&&npatch==3);
    assert(release_patch(1)<0&&npatch==3&&requests[1]==1);
    assert(release_patch(8)<0&&npatch==3&&!requests[8]);
    assert(release_patch(2)<0&&npatch==3);
    assert(release_patch(3)==0&&release_patch(4)==0);
    assert(npatch==1&&patches[0]==2);
    reject=0;
    while(npatch)assert(!host->patch_remove(host,patches[--npatch]));
    assert(requests[1]==1&&requests[2]==2&&requests[3]==1&&requests[4]==1);
    puts("patch: middle failure, no duplicate release, unknown ownership and retry OK");
}
static void performance_test(void){
    struct Score s={0};
    const unsigned first[3]={9,21,2},purple[3]={10,6,22};
    assert(bead_attack(1,first,3)==2&&!bead_attack(1,first,7));
    assert(bead_attack(2,purple,5)==74&&!bead_attack(2,purple,2));
    assert(!bead_attack(1,purple,7)&&bead_attack(2,first,7)==74);
    for(unsigned n=0;n<sizeof tone_table/sizeof *tone_table;n++)
        for(unsigned j=3;j<6;j++)assert(title_by_song[tone_table[n][j]][0]);
    assert(!record_note(&s,1,false)&&record_note(&s,1,false)==1);
    assert(!record_note(&s,1,false)&&record_note(&s,1,false)==1&&s.used==15);
    assert(!record_note(&s,2,false)&&s.used==7&&s.count==4&&!s.trio);
    assert(!record_note(&s,3,false)&&s.trio);
    for(int i=0;i<4;i++)assert(!record_note(&s,1,true));
    assert(s.trio&&note_set(&s)==1);
    assert(perform(&s,true,false)==1&&s.count==0&&s.trio);
    assert(!perform(&s,true,false)&&s.trio);
    assert(perform(&s,false,true)==7&&!s.trio&&!perform(&s,true,true));
    for(unsigned n=1;n<=3;n++)assert(!record_note(&s,n,true));
    assert(perform(&s,true,false)==7&&s.trio&&!s.used&&!s.count);
    charge(&s,10,true);assert(!s.gauge);
    charge(&s,22,false);charge(&s,85,false);
    assert(s.gauge==100&&s.trio);
    puts("staff: paired notes, overflow, Echo dedup, retained trio and gauge cap OK");
}
static struct Choice opts={.ready=3};
static unsigned selected(unsigned src,float frame,unsigned key,int side,bool push){
    struct Input input={key,{0,side,push}};
    const struct Command *c=find_edge(move(src),frame,input,opts);
    return c?resolve(src,c->to,side,opts):0;
}
#define KEY(src,frame,k) selected(src,frame,k,0,false)
static void command_test(void){
    assert(turn_heading(65000,200,2,30)==200&&turn_heading(200,65000,4,45)==65000);
    assert(turn_heading(0,32768,4,45)==57344&&turn_heading(0,24576,4,45)==8192);
    assert(turn_heading(2048,20800,2,30)==7509&&turn_heading(2048,20800,2,90)==18432);
    assert(turn_heading(1,12000,3,45)==12000&&turn_heading(7,34000,1,0)==34000);
    assert(turn_heading(0,27000,18,80)==14563&&turn_heading(0,38536,18,80)==50973);
    assert(!swing_split(236)&&swing_split(3988)&&swing_split(4015));
    assert(roll_side(8192)==-1&&roll_side(-8192)==1&&roll_side(8191)==0);
    assert(roll_side(-24576)==1&&roll_side(24577)==2);
    assert(!gait_side(7281)&&!gait_side(-7281)&&gait_side(7282)==-1&&gait_side(-7282)==1);
    assert(gait_side(-32768)==-1&&gait_side(32767)==-1);
    assert(!reverse_gait(24575)&&!reverse_gait(-24575)&&reverse_gait(-24576)&&reverse_gait(24576));
    assert(run_start[2].last==49&&run_start[3].entry==25);
    assert(run_start[4].last==42&&run_start[5].entry==24);
    assert(swing_side(3988,-100,true)==1&&swing_side(3988,25000,true)==-1);
    assert(swing_side(3994,-31500,true)==1&&swing_side(4015,0,false)==0);
    assert(swing_side(4015,-32768,true)==-1&&swing_side(3988,0,true)==1);
    assert(!run_gate(235,39.99f)&&run_gate(235,40)->target==279);
    assert(run_gate(235,46)->target==279&&!run_gate(235,46.1f));
    assert(!run_gate(235,59.9f)&&run_gate(235,60)->target==247);
    for(unsigned id=233;id<=234;id++)
        assert(!run_gate(id,41.99f)&&run_gate(id,42)->entry==10&&run_gate(id,42)->target==247);
    assert(!run_gate(238,71.9f)&&run_gate(238,72)->entry==10);
    for(unsigned id=2928;id<=2931;id++)
        assert(!run_gate(id,65.9f)&&run_gate(id,66)->target==1882);
    assert(!run_gate(2937,75.9f)&&run_gate(2938,76)->target==1882);
    assert(!run_gate(4005,59.9f)&&run_gate(4005,60)->target==782);
    assert(!run_gate(4030,271.9f)&&run_gate(4030,272)->target==247);
    assert(!run_gate(3982,229.9f)&&run_gate(3982,230)->target==1870);
    assert(run_start[0].entry==12&&run_start[1].entry==18);
    assert(move(233)->escape==1&&move(233)->wash==16&&move(234)->wash==16);
    assert(move(235)->wash==22&&move(238)->wash==24&&move(235)->inv==7.9f);
    assert(move(2928)->cost==750&&move(2931)->inv==28.f&&!move(2930)->wash);
    assert(move(443)->escape==4&&move(443)->cost==750&&!move(443)->wash);
    assert(move(1057)->inv==24.f&&move(1057)->cost==750&&!move(1057)->escape);
    assert(!move(4028)->escape&&!move(4028)->cost&&move(4028)->inv==20.f);
    assert(weapon_hits[25].wear==1&&wave_hits[0].wear==1&&!wave_hits[10].wear);
    assert(wave_hits[1].sharp==4&&!wave_hits[1].wear&&wave_hits[12].element==150);
    assert(emitters[9].life==20&&emitters[10].life==30&&emitters[11].life==3600);
    assert(PULLS_WAIT==60&&PULLS_ACTIVE==60&&SHOCKWAVE_DURATION==2700);
    assert(KEY(231,0,KEY_X)==3973&&KEY(231,0,KEY_A)==3977&&KEY(231,0,KEY_BOTH)==3999);
    assert(!KEY(449,29,KEY_A)&&KEY(449,30,KEY_A)==3978&&KEY(449,40,KEY_A)==3978);
    assert(KEY(449,30,KEY_BOTH)==3981&&KEY(449,40,KEY_X)==3973);
    assert(!KEY(449,39,KEY_DODGE)&&KEY(449,40,KEY_DODGE)==235&&KEY(449,60,KEY_DODGE)==235);
    assert(!run_gate(449,89)&&run_gate(449,90)->target==247);
    assert(move(3978)->target==3977&&move(3978)->entry==10&&move(3978)->note==2);
    assert(!move(4005)->hits[0]&&!move(4005)->note&&move(4005)->target==1866);
    assert(!selected(4005,18,KEY_X,0,true)&&selected(4005,19,KEY_X,0,true)==3991);
    assert(move(3991)->target==3990&&move(3991)->entry==36&&move(3991)->note==1);
    assert(KEY(4005,24,KEY_X)==3973&&KEY(4005,24,KEY_A)==3977&&KEY(4005,24,KEY_BOTH)==3999);
    assert(selected(4005,24,KEY_A,0,true)==3998&&selected(4005,24,KEY_BOTH,0,true)==3981);
    assert(KEY(4005,24,KEY_PERFORM)==4028&&KEY(4005,37,KEY_DODGE)==0&&KEY(4005,38,KEY_DODGE)==235);
    assert(opening_attack(0,4005,true,false,false)&&opening_attack(4005,3991,true,true,true));
    assert(opening_attack(3991,3990,false,true,true)&&!opening_attack(3991,3990,false,true,false));
    assert(!opening_attack(4005,4058,true,true,true)&&!opening_attack(4005,235,true,true,true));
    assert(!opening_attack(0,3990,true,true,true)&&opening_attack(4032,4034,true,true,true));
    assert(opening_attack(4031,4033,false,true,true)&&!opening_attack(4034,4033,false,true,false));
    assert(selected(231,0,KEY_X,1,true)==3990&&selected(231,0,KEY_A,0,true)==3998);
    assert(selected(231,0,KEY_BOTH,-1,true)==3981);
    opts.slap=true;assert(selected(231,0,KEY_BOTH,1,true)==3982);
    assert(KEY(3973,69,KEY_X)==0&&KEY(3973,70,KEY_X)==4001);
    assert(KEY(3973,70,KEY_A)==3977&&KEY(3973,70,KEY_PERFORM)==4028);
    opts.combo=opts.echo=true;
    assert(KEY(3973,90,KEY_X)==4104&&selected(3973,90,KEY_X,1,true)==4105);
    for(unsigned i=4104;i<=4108;i++)if(i!=4106){
        assert(!KEY(i,129,KEY_A)&&KEY(i,130,KEY_A)==3977&&KEY(i,150,KEY_A)==3977);
        assert(selected(i,150,KEY_A,0,true)==3998);
    }
    assert(KEY(3973,90,KEY_PERFORM)==4029);
    assert(KEY(231,0,KEY_TRIO)==0);
    opts.trio=true;
    assert(KEY(231,0,KEY_TRIO)==4030);
    assert(!KEY(4030,134,0)&&!KEY(4030,190,0));
    opts.full=true;
    assert(!KEY(4030,113,0)&&KEY(4030,114,0)==4075&&KEY(4030,136,0)==4075);
    assert(!KEY(4030,137,0)&&KEY(4030,140,0)==4074&&KEY(4030,180,0)==4074);
    assert(KEY(4024,234,0)==4076&&KEY(4111,45,0)==4074);
    assert(KEY(231,0,KEY_WIRE_A)==4058&&KEY(231,0,KEY_WIRE_X)==4024);
    opts.silk_a=opts.silk_x=1;
    assert(KEY(231,0,KEY_WIRE_A)==4027&&KEY(231,0,KEY_WIRE_X)==4110);
    opts.silk_a=2;
    assert(KEY(231,0,KEY_WIRE_A)==4113);
    opts.ready=1;assert(!KEY(231,0,KEY_WIRE_A)&&KEY(231,0,KEY_WIRE_X)==4110);
    opts.ready=0;assert(!KEY(231,0,KEY_WIRE_X)&&KEY(231,0,KEY_SWAP)==2937);
    assert(selected(2937,54,KEY_DODGE,2,true)==2930);
    for(unsigned id=2928;id<=2931;id++){
        assert(!selected(id,45,KEY_DODGE,-1,true));
        assert(selected(id,46,KEY_DODGE,-1,true)==233);
        assert(selected(id,56,KEY_DODGE,1,true)==234);
        assert(KEY(id,66,KEY_DODGE)==235);
        assert(selected(id,90,KEY_DODGE,2,true)==238);
    }
    puts("branches: directional openers, chain replacements, early / late Infernal, swap and cost OK");
}
static void field_test(void){
    for(unsigned i=0;i<2;i++){
        unsigned first=i?537:512,loop=i?539:511;
        assert(drawn_fall(first)&&drawn_fall(loop)&&!drawn_fall(4070));
        assert(cliff_landing(first,false,59.99f)==(i?545:523));
        assert(cliff_landing(first,true,59.99f)==(i?543:525));
        assert(cliff_landing(loop,false,60)==(i?550:514));
        assert(cliff_landing(loop,true,60)==(i?548:520));
        for(unsigned j=0;j<3;j++){
            unsigned cmd=(unsigned[]){KEY_X,KEY_A,KEY_BOTH}[j];
            struct Input input={cmd,{0,0,false}};
            const struct Command *c=find_edge(move(first),0,input,opts);
            assert(c&&c->begin==(i?18:8)&&cliff_note(c->to)==j+1);
            assert(selected(first,0,cmd,0,false)==4070&&selected(loop,0,cmd,0,false)==4070);
        }
    }
    assert(!cliff_note(0)&&!cliff_note(542+1));
    for(unsigned i=451;i<=457;i++)if(i!=454){
        assert(field_gate(i,FIELD_DRAW,6,false)&&field_gate(i,FIELD_HANG,0,false));
        assert(land_node(i,false,false,0,false,61.99f,0)==1883);
        assert(land_node(i,true,false,0,false,62.f,0)==1888);
        assert(land_node(i,true,false,0,false,100.f,0)==1912);
    }
    assert(!field_turn(5,37.9f,38.9f,-32768,true)&&field_turn(5,38.f,39.f,24576,true)==34);
    assert(field_turn(5,45,46,-24576,false)==33&&!field_turn(5,46,46.1f,-32768,true));
    assert(field_turn(1891,29.9f,31.1f,-7282,false)==1905&&field_turn(1891,29.f,30.f,7282,false)==1906);
    assert(field_turn(1891,29.f,30.f,7281,false)==1910&&!field_turn(1891,30.f,31.f,8192,true));
    assert(field_turn(1912,29,30,-16384,false)==1911&&field_turn(1912,33,34,16384,true)==1911);
    assert(!field_turn(1912,29,30,-16383,true)&&!field_turn(1912,34,34.01f,-16385,false));
    for(unsigned high=0;high<2;high++)for(unsigned dir=0;dir<3;dir++){
        unsigned id=cast_node(dir,high,false);
        assert(casting(id)&&casting(cast_node(dir,high,true)));
        assert(move(id)->bugs==1&&move(id)->cool==(dir==2?480:350));
        unsigned first=pull_node(dir,high,false),last=pull_node(dir,high,true);
        assert(field_gate(first,FIELD_DRAW,0,true)&&!field_gate(first,FIELD_UP,0,true));
        assert(field_gate(last,FIELD_UP,0,true)&&field_gate(last,FIELD_AIM,0,true));
        assert(field_gate(first,FIELD_HANG,0,true)&&field_gate(last,FIELD_ROLL,0,true));
    }
    assert(!field_gate(2926,FIELD_ROLL,49,false)&&field_gate(2926,FIELD_ROLL,50,false)->begin==70);
    assert(!field_gate(1888,FIELD_UP,4,false)&&field_gate(1888,FIELD_UP,5,false)->begin==10);
    assert(!field_gate(443,FIELD_DRAW,19,false)&&field_gate(443,FIELD_DRAW,20,false)->begin==40);
    assert(!field_gate(653,FIELD_DRAW,19,false)&&field_gate(653,FIELD_DRAW,20,false)->begin==30);
    assert(field_gate(653,FIELD_ROLL,0,false)->begin==10);
    assert(recovering(1057)&&recovering(1064)&&!recovering(1054)&&move(1064)->cool==960);
    assert(sheathed_roll(5)&&move(5)->cost==750&&move(5)->wash==22);
    assert(sheathed_step(222)&&sheathed_step(470)&&sheathed_step(751)&&sheathed_step(752));
    assert(!sheathed_step(508)&&!sheathed_step(756)&&!sheathed_step(893));
    for(unsigned i=0;i<3;i++){
        unsigned n=(unsigned[]){222,470,752}[i],open=i?42:22;
        for(unsigned k=FIELD_DRAW;k<=FIELD_PLAY;k++){
            assert(!field_gate(n,k,open-19,false));
            const struct Command *c=field_gate(n,k,open-18,false);
            assert(c&&c->begin==open&&c->turn==18&&c->limit==80);
        }
    }
    assert(impulses[lookup[443]].up>14.999f&&impulses[lookup[443]].up<15.001f);
    assert(impulses[lookup[443]].forward>19.999f&&impulses[lookup[443]].forward<20.001f);
    assert(field_landing(land_node(1058,false,false,0,true,79,0)));
    assert(land_node(1058,true,false,0,true,80,0)==1912);
    assert(land_node(1151,false,true,1,false,36,39)==1891);
    assert(land_node(1151,false,true,1,false,40,40)==1914);
    assert(land_node(1106,true,true,2,false,24,24)==1888);
    puts("field: six casting directions, pre-inputs, release gates, hang, recovery, land types");
}
int main(void){
    rollback_test();performance_test();bloom_test();command_test();field_test();
    return 0;
}
