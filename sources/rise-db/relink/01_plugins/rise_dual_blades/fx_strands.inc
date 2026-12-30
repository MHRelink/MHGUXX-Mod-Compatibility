/* Strain ribbons use the same clipped 25-point path as the private GU
 * emitters. All endpoints are world-space hand or monster samples. */
static void fx_follow(unsigned joint,float duration,float width,ReVec rgb,float fade,const ReTile *tile){
    enum {N=10};
    if(fx_room()<(N-1)*6||fade<=.01f)return;
    ReVec p[N];float alpha[N],taper[N];
    for(unsigned i=0;i<N;i++){
        float u=(float)i/(N-1);
        p[i]=fx_previous(dbfx.clock-duration*u,joint);
        alpha[i]=fade*(1-u)*fx_near(p[i]);
        taper[i]=1-.76f*u;
    }
    re_strip(&dbfx.add,p,alpha,N,width,taper,rgb,tile,0,1);
}
/* Both 00_9110 and 00_9150 interpolate to cyan and 40% of the head
 * width halfway down the ribbon. Split the two colours by their
 * additive weights, keeping the same position and UV at the seam. */
enum { FX_BUG_SEGMENTS=12, FX_BUG_VERTICES=9*FX_BUG_SEGMENTS };
static void fx_bug_trace(unsigned joint,float history,float size,float fade,const ReTile *tile){
    enum { N=FX_BUG_SEGMENTS+1, H=FX_BUG_SEGMENTS/2+1 };
    if(history<=.01f||fade<=.005f||fx_room()<FX_BUG_VERTICES)return;
    ReVec path[N];float body[N],head[H],width[N];
    for(unsigned i=0;i<N;i++){
        float u=(float)i/FX_BUG_SEGMENTS,q=re_unit(u*2);
        path[i]=fx_previous(dbfx.clock-history*u,joint);
        float a=fade*(1-u)*fx_near(path[i]);
        body[i]=a*q;
        if(i<H)head[i]=a*(1-q);
        width[i]=re_lerp(fx_recall_taper[0],fx_recall_taper[1],q);
    }
    re_strip(&dbfx.add,path,body,N,size,width,re_rgb(fx_recall_colors[1]),tile,0,1);
    re_strip(&dbfx.add,path,head,H,size,width,re_rgb(fx_recall_colors[0]),tile,0,.5f);
}
/* 00_9020 follows the wirebug child, which GU's hunter lacks. Move it
   out from the drawing hand and back onto the crossing blades. Sample
   the real past wrists at the same 60 Hz offsets as the emitter head. */
static void fx_polish(const struct DbFxPacket *p,const struct FxLayer *l,float t,float fade){
    enum { N=13,H=7 };
    if(fx_room()<FX_BUG_VERTICES+12||!l->frames||p->hands!=3||fade<.01f)return;
    ReVec path[N];float tip[H],tail[N],width[N];
    ReVec head=re_rgb(fx_polish_colors[0]),body=re_rgb(fx_polish_colors[1]);
    float sn=sinf(p->facing),cs=cosf(p->facing);
    for(unsigned i=0;i<N;i++){
        float u=(float)i/(N-1),back=u*fminf(10.f,t),f=t-back;
        float turn=f*.205f;
        float opening=re_smoothstep(f/16.f)*(1.f-re_smoothstep((f-48.f)/24.f));
        ReVec arm=fx_previous(p->clock-back,2);
        ReVec hub=fx_previous(p->clock-back,0);
        ReVec delta=re_vec(88.f*cosf(turn),29.f+35.f*sinf(turn*.66f),76.f*sinf(turn));
        path[i]=re_mix(arm,re_mad(hub,fx_yaw(delta,sn,cs),1),opening);
        path[i].y+=100.f*l->pos.y;
        float a=fade*fx_near(path[i])*(1.f-u),q=re_unit(u*2.f);
        if(i<H)tip[i]=a*(1-q);
        tail[i]=a*q;width[i]=re_lerp(fx_polish_taper[0],fx_polish_taper[1],q);
    }
    const ReTile *tile=fx_tiles+l->tile;
    re_strip(&dbfx.add,path,tail,N,24,width,body,tile,0,1);
    re_strip(&dbfx.add,path,tip,H,24,width,head,tile,0,.5f);
    re_sprite(&dbfx.add,path[0],29,29,0,TILE_04_0001,re_color(body,.75f*tip[0]));
    re_sprite(&dbfx.add,path[0],9,9,0,TILE_04_0004,re_color(head,tip[0]));
}
static float fx_profile(const float keys[][2],unsigned count,float age){
    for(unsigned i=1;i<count;i++)if(age<keys[i][0]){
        const float *a=keys[i-1],*b=keys[i];
        return re_lerp(a[1],b[1],re_unit((age-a[0])/(b[0]-a[0])));
    }
    return 0;
}
/* The 00_9100 and 9101 anchors use the same path as the hand. The
   latter's offsets are local emitter units, not additional targets. */
static void fx_anchor_light(const struct DbFxLine *l,const ReVec *pos,const float *power){
    bool fork=l->kind==THREAD_SPIRAL;
    const struct FxGroup *g=fx_groups+(fork?FX_FORK:FX_ANCHOR);
    for(unsigned i=0;i<g->n&&fx_room()>=(FX_POINTS-1)*6;i++){
        const struct FxLayer *a=fx_layers+g->first+i;
        float age=l->age-a->delay,span=a->hold+a->fade;
        if(age<0||!a->frames||!a->loops)continue;
        float last=a->gap*fminf(a->loops-1,floorf(age/fmaxf(1,a->gap)));
        float fade=re_unit((span-(age-last))/fmaxf(1,a->fade));
        if(fade<.01f)continue;
        ReVec path[FX_POINTS];float light[FX_POINTS];
        for(unsigned j=0;j<FX_POINTS;j++){
            float u=(float)j/(FX_POINTS-1),curve=sinf(u*3.141593f);
            float wave=age*.46f-u*7.5f;
            float r=fork?5.f*a->pos.x:8.f;
            ReVec bias=re_mad(dbfx.add.view.x,dbfx.add.view.y,.65f*sinf(wave));
            path[j]=re_mad(pos[j],bias,r*curve*(.84f+.43f*cosf(wave))*fade);
            light[j]=power[j]*curve*fade*(.52f+.22f*cosf(wave));
        }
        re_tape(&dbfx.add,path,light,FX_POINTS,6.f,re_sdr(re_rgb(a->color),.26f),fx_tiles+a->tile,0,1);
    }
}
#include "fx_spiral.inc"
/* A travelling highlight on each pressure fold. Do not restart the
   wave at 213 -> 214 -> 217, or when the hit loop turns over. */
static void fx_drill_stream(const struct DbFxPacket *p,const struct DbFxLine *line,
                            const ReVec *path,const float *power,const float *pressure){
    bool contact=p->mid>=217&&p->mid<=219;
    if(fx_room()<6*(FX_POINTS-1)+12)return;
    float fade=re_unit(line->age/6.f);
    if(p->mid==219)fade*=re_unit((37.f-p->frame)/15.f);
    if(fade<=.01f)return;
    float phase=p->turn+line->hand*3.141593f;
    ReVec q[FX_POINTS];float gain[FX_POINTS],width[FX_POINTS];
    float high=0;unsigned peak=0;
    for(unsigned i=0;i<FX_POINTS;i++){
        float u=(float)i/(FX_POINTS-1);
        float crest=.5f+.5f*cosf(phase-6.283185f*u);
        float w=sinf(3.141593f*u);
        float reach=1.f+w*(.14f+.16f*crest);
        q[i]=re_mix(dbfx.pose.cog,path[i],reach);
        gain[i]=power[i]*fade*w*crest*crest*(contact?.96f:.57f);
        width[i]=(1.f+.7f*crest)*w;
        if(gain[i]>high){high=gain[i];peak=i;}
        gain[i]*=1.f-pressure[i]*.87f;
    }
    fx_coil_bands(q,width,gain,re_vec(.34f,.86f,1.f),13.f,NULL,re_vec(0,0,0));
    if(contact&&high>.06f){
        /* Preserve the original phase and lifetime of the tiny white tip. */
        float flare=.66f*high*(1.f-pressure[peak]);
        re_sprite(&dbfx.add,q[peak],32,32,0,TILE_04_0001,re_color(re_vec(.19f,.75f,1.f),flare));
        re_sprite(&dbfx.add,q[peak],7,7,0,TILE_04_0004,re_color(re_vec(.93f,1.f,1.f),high));
    }
}
/* Sample 00_9150's scale keys against the real cooldown. The original
 * emitter is wrist-local. Use a fixed heading for each approach so a
 * rapid turn does not swing its remote end through the camera. */
static void fx_recall_pose(FxPose *pose,const struct DbFxPacket *p){
    for(unsigned j=0;j<3;j++){
        float left=p->inbound[j];
        if(!(left>0&&left<=FX_RECALL_FRAMES)){
            dbfx.recall[j].remaining=0;
            pose->returning[j]=pose->arm[1];
            continue;
        }
        if(!dbfx.recall[j].remaining||left>dbfx.recall[j].remaining){
            dbfx.recall[j].started=p->clock;
            dbfx.recall[j].angle=p->facing+(j==1?-1.41f:j==2?.28f:1.68f);
        }
        dbfx.recall[j].remaining=left;
        float age=FX_RECALL_FRAMES-left;
        unsigned k=age>=FX_RECALL_BEND;
        float a=k?(age-FX_RECALL_BEND)/(FX_RECALL_FRAMES-FX_RECALL_BEND):age/FX_RECALL_BEND;
        ReVec s=re_mix(fx_recall_scale[k],fx_recall_scale[k+1],re_smoothstep(a));
        float t=age/FX_RECALL_FRAMES;
        float angle=dbfx.recall[j].angle+(j==1?-1:1)*t*1.32f;
        ReVec offset=re_vec(172.f*s.x*sinf(angle),191.f*s.y+30.f*sinf(t*6.283185f),172.f*s.z*cosf(angle));
        ReVec to=re_mix(pose->cog,pose->arm[1],re_smoothstep((t-.52f)/.48f));
        pose->returning[j]=re_mad(to,offset,1);
    }
}
static void fx_draw_recall(const struct DbFxPacket *p){
    const struct FxLayer *r=fx_layers+fx_groups[FX_RETURN].first;
    if(r->geom!=G_FOLLOW||!r->frames)return;
    ReVec head=re_rgb(fx_recall_colors[0]),body=re_rgb(fx_recall_colors[1]);
    for(unsigned j=0;j<3;j++){
        float left=dbfx.recall[j].remaining;
        if(!left||fx_room()<FX_BUG_VERTICES+12)continue;
        float age=FX_RECALL_FRAMES-left;
        float fade=re_smoothstep(age/fmaxf(1.f,r->rise));
        float history=fminf(11.f,dbfx.clock-dbfx.recall[j].started);
        ReVec tip=dbfx.pose.returning[j];
        float opacity=fade*fx_near(tip);
        if(opacity<.005f)continue;
        unsigned before=dbfx.add.n;
        fx_bug_trace(4+j,history,19.f,fade,fx_tiles+r->tile);
        float w=24.f+4.f*sinf(age*.44f);
        re_sprite(&dbfx.add,tip,w,w,0,TILE_04_0001,re_color(body,.74f*opacity));
        re_sprite(&dbfx.add,tip,8,8,0,TILE_04_0004,re_color(head,opacity));
        if(!(p->serial%10))FX_LOG("[db] inbound slot=%u tick=%u left100=%u vertices=%u",
            j,(unsigned)p->clock,(unsigned)(100*left),dbfx.add.n-before);
        (void)before;
    }
}
static unsigned fx_draw_lines(const struct DbFxPacket *p){
    ReDraw *d=&dbfx.add;
    unsigned mask=0;
    float cross[2][FX_POINTS];
    bool pair=fx_coil_pair(p,cross);
    for(unsigned i=0;i<FX_LINES;i++)if(p->lines&(1u<<i)){
        const struct DbFxLine *l=&p->line[i];
        bool winding=l->variant==2,grind=winding&&(l->kind==THREAD_HONE||l->kind==THREAD_FLASH);
        bool attached=i>=2;
        if(fx_room()<2*(FX_POINTS-1)*6+12)break;
        ReVec pos[FX_POINTS];
        float power[FX_POINTS],glow[FX_POINTS],taper[FX_POINTS];
        float phase=p->clock*.32f+i*3.14159f;
        float attach=attached?fx_profile(fx_knot_keys,DB_LEN(fx_knot_keys),l->age):0;
        float surge=attached&&l->echo>0?fx_profile(fx_echo_keys,DB_LEN(fx_echo_keys),12.f-l->echo):0;
        float gain=grind?.47f:winding?.62f:attached?.64f+.16f*attach+.31f*surge:l->kind==THREAD_SPIRAL?.84f:1.f;
        for(unsigned j=0;j<FX_POINTS;j++){
            float u=(float)j/(FX_POINTS-1);
            pos[j]=fx_vec(l->xyz[j]);
            if(grind&&i<2&&(p->hands&(1u<<i))){
                /* Follow the dancer's wrists. Constrict the two loose
                   turns against the blades just before the sparks. */
                float tight=l->kind==THREAD_FLASH?.38f:.24f+.34f*re_smoothstep((p->frame-31.f)/24.f);
                pos[j]=re_mix(pos[j],dbfx.pose.arm[i],tight*(1-.55f*u));
            }
            float pulse=.5f+.5f*cosf(phase-u*(winding?8:14));
            if(surge>0)pulse+=surge*1.65f*re_unit(1.f-5.f*fabsf(u-l->echo/12.f));
            float tail=winding?re_smoothstep((1-u)*2.7f):1;
            taper[j]=tail*(.82f+.28f*pulse);
            float visible=attached?fx_depth(fx_layers+fx_groups[FX_WIRE].first,pos[j]):fx_near(pos[j]);
            power[j]=gain*visible*(.72f+.28f*pulse)*tail;
            glow[j]=power[j]*(winding?.54f:.43f);
        }
        ReVec white=grind?re_vec(.83f,.92f,1):re_vec(.71f,1,.95f);
        ReVec edge=grind?re_vec(.23f,.54f,1):re_vec(.035f,.86f,.63f);
        const ReTile *tex=attached?fx_tiles+fx_layers[fx_groups[FX_WIRE].first].tile:TILE_10_2002;
        if(winding&&l->kind==THREAD_SPIRAL&&i<2){
            float core[FX_POINTS],pressure[FX_POINTS];
            for(unsigned j=0;j<FX_POINTS;j++){
                float broad=fx_coverage(fx_extent(27.f*taper[j],fx_z(pos[j])),.055f,.145f);
                float hot=fx_coverage(power[j],.26f,.61f);
                float shared=pair?cross[i][j]:0;
                /* The thin core and wide cyan fringe add into the same
                   pixels. Retain the fringe and its weak trailing end. */
                pressure[j]=hot*(.095f+.19f*broad+.23f*shared);
                core[j]=power[j]*(1.f-pressure[j]);
                glow[j]*=1.f-pressure[j]*1.27f;
            }
            fx_coil_bands(pos,taper,glow,edge,27.f,core,white);
            fx_drill_stream(p,l,pos,power,pressure);
        }else{
            re_strip(d,pos,glow,FX_POINTS,grind?15:winding?27:21,taper,edge,tex,0,1);
            re_strip(d,pos,power,FX_POINTS,grind?5:winding?10:8,taper,white,tex,0,1);
        }
        if(!winding){
            ReVec end=pos[FX_POINTS-1];
            float size=attached?26.f+12.f*attach+18.f*surge:35.f+3.f*sinf(phase*.48f);
            float light=power[FX_POINTS-1];
            re_sprite(d,end,size,size,phase*.32f,TILE_04_0051,re_color(edge,.53f*light));
            re_sprite(d,end,size*.42f,size*.42f,0,TILE_04_0001,re_color(white,.88f*light));
            if(attached&&fx_room()>=12){
                /* The bevel of a horn can cover the surface itself.
                   Carry a small bead along the last length of silk. */
                ReVec axis=re_mad(pos[FX_POINTS-4],end,-1.f);
                if(re_normalize(&axis)){
                    ReVec chord=re_mad(pos[0],end,-1.f);
                    ReVec bead=re_mad(end,axis,fminf(10.f+5.f*surge,.4f*sqrtf(re_dot(chord,chord))));
                    re_sprite(d,bead,size*.85f,size*.85f,0,TILE_04_0001,re_color(edge,.64f*light));
                    re_sprite(d,bead,6,6,0,TILE_04_0004,re_color(white,light));
                }
            }
            if(attached&&attach>0){
                float facing=atan2f(end.x-pos[0].x,end.z-pos[0].z);
                FxInstance knot={FX_PIN,909+i,0,p->clock-l->age,60,facing,end,{.33f,.33f,.33f},{0},0};
                fx_group(&knot,p);
            }
            if(!attached&&(l->kind==THREAD_TOWER||l->kind==THREAD_VAULT||l->kind==THREAD_SPIRAL))fx_anchor_light(l,pos,power);
            if(!attached&&fx_room()>=6*12){
                for(unsigned j=0;j<12;j++){
                    float age=fx_fraction(l->age*.038f+fx_rand(827+j));
                    ReVec q=re_mad(end,fx_noise(833+j*13),age*35.f);
                    q.y+=age*17.f;
                    float w=1.8f+2.2f*(1-age);
                    re_sprite(d,q,w,w,0,TILE_04_0004,re_color(edge,.82f*(1-age)*light));
                }
            }
            /* Moving beads follow the same curve, including when the
               anchor is on a rotating monster. No screen-space offset. */
            for(unsigned j=0;j<8&&fx_room()>=6;j++){
                float t=fx_fraction(.14f*j+l->age*.027f);
                unsigned a=(unsigned)(t*24);
                if(a>=24)continue;
                ReVec q=re_mix(pos[a],pos[a+1],t*24-a);
                float sz=3.f+4.f*fabsf(fx_rand(j));
                q.y+=sinf(phase+j)*5.f;
                re_sprite(d,q,sz,sz,0,TILE_04_0004,re_color(white,power[a]*.8f));
            }
        }
        mask|=1u<<i;
    }
    for(unsigned i=0;i<2;i++)if(p->hands&(1u<<i)){
        /* 150:110 is a mesh material event, not two red wrist flares. */
        if(p->mid==211&&p->frame>=60&&p->frame<=76)
            fx_follow(i+1,7,11,re_vec(1,.45f,.14f),.42f*re_unit((76-p->frame)/7),TILE_10_2002);
    }
    for(unsigned i=0;i<2;i++)if((p->lines&(1u<<i))&&!p->line[i].variant&&p->line[i].age<26)
        fx_follow(p->line[i].hand+1,fminf(7.f,p->line[i].age),18,re_vec(.17f,.87f,1),.55f,TILE_10_2002);
    if(p->mid==186&&p->frame>=17&&p->frame<48)
        fx_follow(1,6,17,re_vec(.19f,.93f,.85f),.62f*re_unit((48-p->frame)/10.f),TILE_10_2002);
    /* Normal and Demon Shrouded Vault use different counter clips,
       but both start DrawWireBushidoJustEscapeEffect on transition. */
    if((p->mid==185||p->mid==192)&&p->frame<31){
        float gain=re_unit(p->frame/4.f)*re_unit((31.f-p->frame)/11.f);
        for(unsigned i=0;i<2;i++)if(p->hands&(1u<<i))
            fx_follow(i+1,fminf(8.f,p->frame),20,re_vec(.36f,1,.82f),.84f*gain,TILE_10_2002);
    }
    if(p->mid>=1000&&(p->mode&64))
        fx_follow(0,9,13,re_vec(.2f,.85f,.86f),.45f,TILE_10_2002);
    return mask;
}
static void fx_draw_buff(const struct DbFxPacket *p){
    /* Four strands: one long and one short from each arm. The endpoints
       move independently during sharpening, idle and aerial transitions. */
    const struct FxGroup *g=fx_groups+FX_BUFF;
    float t=dbfx.clock-dbfx.charged;
    float fade=re_unit(t/8.f);
    for(unsigned k=0;k<g->n;k++){
        const struct FxLayer *l=fx_layers+g->first+k;
        unsigned hand=k>>1;
        if(!(p->hands&(1u<<hand))||fx_room()<72)continue;
        ReVec wrist=dbfx.pose.arm[hand],arm=re_mad(wrist,dbfx.pose.cog,-1);
        if(!re_normalize(&arm))continue;
        ReVec axis=re_cross(arm,re_vec(0,1,0));
        if(!re_normalize(&axis))axis=re_vec(1,0,0);
        ReVec up=re_cross(axis,arm),q[13];float alpha[13];
        for(unsigned i=0;i<13;i++){
            float u=(float)i/12.f;
            float turn=t*.094f+(hand?1:-1)*(u*6.9f+(k&1)*3.14159f);
            float radius=(6.4f+3.3f*sinf(3.14159f*u));
            ReVec end=re_mad(wrist,arm,-12+u*((k&1)?32.f:52.f));
            q[i]=re_mad(re_mad(end,up,radius*sinf(turn)),axis,radius*cosf(turn));
            alpha[i]=fade*fx_near(end)*(.46f+.18f*cosf(turn))*re_unit(5*u)*re_unit(6*(1-u));
        }
        re_tape(&dbfx.add,q,alpha,13,7,re_vec(.48f,.8f,1),fx_tiles+l->tile,0,1);
    }
}
