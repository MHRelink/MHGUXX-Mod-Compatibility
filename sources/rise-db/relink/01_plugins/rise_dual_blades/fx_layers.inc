/* Runtime sampling of the selected Switch EFX. Quantities in the source
 * transform/shape records are metres, Speed is per-second. */
static ReVec fx_rotate(ReVec v,ReVec sn,ReVec cs){
    v=fx_yaw(v,sn.y,cs.y);
    v=re_vec(v.x,v.y*cs.x-v.z*sn.x,v.z*cs.x+v.y*sn.x);
    return re_vec(v.x*cs.z-v.y*sn.z,v.y*cs.z+v.x*sn.z,v.z);
}
static float fx_fraction(float f){return f-floorf(f);}
static void fx_mesh(const FxInstance *s,const struct FxLayer *l,ReVec at,float scale,float time,
                    float opacity,unsigned seed){
    const struct FxMesh *m=fx_meshes+l->mesh;
    if(opacity<.009f)return;
    bool wire=m->id>=1300&&m->id<1400;
    bool snap=m->id==1114||m->id==2012;
    bool fire=m->id==3;
    bool bore=s->kind==FX_HIT||s->kind==FX_DRILL;
    bool rush=s->kind==FX_DASH||s->kind==FX_START;
    bool blast=s->kind==FX_BLAST;
    /* These wind surfaces are sets of complete equal-length strips.
       Keep the arc smooth even when a drill and two pins overlap. */
    unsigned num=m->num;
    if(m->id==1114){
        if(dbfx.stacked)num/=4;
        else if(dbfx.pair||s->kind==FX_PIERCE)num/=2;
    }else if(dbfx.stacked&&(m->id==1104||m->id==1105||m->id==1111))num/=2;
    ReDraw *d=&dbfx.add;
    ReVec tint=re_rgb(l->color);
    ReVec size=fx_times(l->size,s->scale);
    ReVec rot=re_mad(l->rot,l->spin,time+s->phase);
    rot.y+=fx_rand(seed+51)*l->variation;
    if(fire){
        d=&dbfx.alpha;
        tint=re_sdr(tint,0.f);
        opacity*=.64f*re_unit((20.f-time)*.09f);
        scale*=.58f;
    }else if(snap){
        /* 2012 is the pressure dome, 1114 is the broken wire outside
           it. Both keep the layer's spin, including the three F4 bursts. */
        tint=m->id==1114?re_sdr(tint,.12f):re_vec(.56f,.91f,1.f);
        opacity*=m->id==1114?(dbfx.stacked?.63f:s->kind==FX_PIERCE?.48f:.31f):.19f;
    }else if(wire){
        /* 1302 and the 1114 impact ring share the EPV's cyan-blue
           mesh colour. Keep their individual life/opacity envelopes. */
        tint=re_sdr(tint,.12f);
        opacity*=s->kind==FX_KNOT?.49f:s->kind==FX_PIN?.68f:.73f;
        rot.y+=time*.047f;
    }else{
        /* The original material is mostly refracted air. The distortion
           has its own GU pass. Only the thin lit folds belong here. */
        /* The 01_0006 pressure layers are neutral 128/179/204, with
           distinct alpha. The launched-wire blast is a different EFX. */
        if(blast)tint=fx_times(re_sdr(tint,.15f),re_vec(.54f,.79f,1));
        opacity*=blast?(m->id==1205?.21f:.45f):m->id==1205?.064f:bore?.34f:rush?.165f:.132f;
        if(blast)tint=re_mix(tint,re_vec(.28f,1.f,.9f),.58f);
    }
    float sn=sinf(s->angle),cs=cosf(s->angle);
    ReVec sr=re_vec(sinf(rot.x),sinf(rot.y),sinf(rot.z)),cr=re_vec(cosf(rot.x),cosf(rot.y),cosf(rot.z));
    RmSceneVertexV1 points[512];
    uint8_t outside[512];
    unsigned any=0;
    /* In the GU camera a vertical takeoff can be seen almost end-on.
       Tilt the pressure shell with the same vector as the two ribbons,
       keeping the authored local wind spin independent of their phase. */
    float lift=bore||s->kind==FX_DASH?dbfx.pitch:0;
    float flat=sqrtf(fmaxf(0.f,1.f-lift*lift));
    const ReTile *tile=fx_tiles+l->tile;
    for(unsigned j=0;j<m->count;j++){
        const struct FxVertex *v=m->v+j;
        ReVec p=fx_rotate(fx_times(v->pos,size),sr,cr);
        if(lift)p=re_vec(p.x,flat*p.y+lift*p.z,flat*p.z-lift*p.y);
        p=re_mad(at,fx_yaw(p,sn,cs),scale*100.f);
        float u=v->uv[0],t=v->uv[1];
        float alpha=opacity*(v->alpha/255.f);
        if(wire){
            u+=.5f;t+=.5f;
            alpha*=.7f+.3f*cosf(t*13.f-time*.48f);
        }else if(m->id==1114){
            /* Wire10 is centred on UV (0,0), unlike the pressure dome. */
            u+=.5f;t+=.5f;
        }else if(snap){
            u=re_unit(u);t=re_unit(t);
        }else if(fire)t=fx_fraction(t-time*.024f);
        else{
            /* Preserve the original cross sections. Offset the flow
               monotonically, using a mirrored repeat inside the tile. */
            u=fabsf(1.f-2.f*fx_fraction(.5f*u+time*.012f));
            t=fabsf(1.f-2.f*fx_fraction(.5f*t-time*.023f));
            alpha*=.58f+.42f*(v->light/255.f);
            if(bore)alpha*=.89f+.25f*cosf(6.283185f*v->uv[0]-dbfx.turn);
        }
        points[j]=re_vertex(&d->view,p,tile,u,t,re_color(tint,alpha));
        outside[j]=(uint8_t)fx_outside(points+j);
        any|=outside[j];
    }
    unsigned room=fx_room(),begin=d->n;
    if(!any){
        if(num>room){dbfx.clipped++;return;}
        for(unsigned j=0;j<num;j++)d->vertices[d->n++]=points[m->tri[j]];
        fx_wind_range(s,m,points,outside,begin,d->n);
        return;
    }
    /* Commit only a complete visible mesh, even at the shared cap. */
    for(unsigned j=0;j+2<num;j+=3){
        unsigned a=m->tri[j],b=m->tri[j+1],c=m->tri[j+2];
        if(outside[a]&outside[b]&outside[c])continue;
        if(room<3){d->n=begin;dbfx.clipped++;return;}
        d->vertices[d->n++]=points[a];
        d->vertices[d->n++]=points[b];
        d->vertices[d->n++]=points[c];
        room-=3;
    }
    fx_wind_range(s,m,points,outside,begin,d->n);
}
static void fx_cloud(const FxInstance *s,const struct FxLayer *l,ReVec at,float t,float duration,
                     float fade,unsigned seed,bool dust){
    ReDraw *d=dust?&dbfx.alpha:&dbfx.add;
    float sn=sinf(s->angle),cs=cosf(s->angle);
    ReVec rgb=dust?re_mix(re_rgb(l->color),re_vec(.47f,.33f,.19f),.32f):
                    re_mix(re_sdr(re_rgb(l->color),.4f),re_vec(.42f,1,.86f),.6f);
    bool pin=s->kind==FX_PIERCE||s->kind==FX_DETONATE;
    bool counter=s->kind==FX_BLAST;
    if(pin)rgb=re_sdr(re_rgb(l->color),.12f);
    if(counter)rgb=re_mix(re_sdr(re_rgb(l->color),.36f),re_vec(.36f,1.f,.87f),.57f);
    float strength=dust?.97f:pin||counter?1.f:.84f;
    for(unsigned i=0;i<l->count;i+=pin&&dbfx.stacked?2:1){
        unsigned h=seed+i*263;
        float age=re_unit(t/duration*(1+.22f*fx_rand(h)));
        float step=age*3.f;
        unsigned k=step>=3.f?2:(unsigned)step;
        ReVec point=re_mix(l->cloud[k],l->cloud[k+1],step-k);
        ReVec area=re_mix(l->cloud[k+4],l->cloud[k+5],step-k);
        ReVec random=fx_noise(h+40);
        point=re_mad(point,fx_times(area,random),(.12f+age*.56f));
        if(dust)point.y=fmaxf(0,point.y+.28f*(1.f+random.y)*sinf(age*3.14159265f));
        point=fx_times(point,s->scale);
        ReVec pos=re_mad(at,fx_yaw(point,sn,cs),100.f);
        float w=fmaxf(.75f,(l->scale[0]+l->scale[1]*fx_rand(h+10)+l->grow*t)*100.f*s->scale.x);
        float alpha=fade*strength*re_unit((1-age)*4.f);
        if(pin)w=fmaxf(2.1f,w*2.5f);
        if(counter)w*=1.53f;
        if(alpha<=.02f)continue;
        if(fx_room()<6){dbfx.clipped++;break;}
        const ReTile *tile=fx_tiles+l->tile+(h%l->frames);
        float angle=fx_rand(h+5)*3.14159265f+t*l->spin.x;
        if((pin||(counter&&!(i%4)))&&fx_room()>=12){
            ReVec dir=re_mad(pos,at,-1.f);
            if(re_normalize(&dir)){
                float reach=pin?(8.f+age*19.f):12.f+age*27.f;
                ReVec streak[2]={pos,re_mad(pos,dir,-reach*s->scale.x)};
                float power[2]={alpha,0};
                re_tape(d,streak,power,2,pin?3.5f:4.8f,rgb,TILE_10_2002,0,1);
            }
        }
        re_sprite(d,pos,w,w,angle,tile,re_color(rgb,alpha));
    }
}
static void fx_card(const FxInstance *s,const struct FxLayer *l,ReVec at,float scale,float time,
                    float opacity,unsigned seed,bool dust){
    if(fx_room()<6||!l->frames||opacity<.004f)return;
    unsigned k=s->kind,idx=l->index;
    bool electric=(k==FX_ON||k==FX_OFF||k==FX_FERAL||k==FX_AURA||k==FX_ELECTRIC);
    bool smog=(k==FX_LAND||k==FX_FINISH);
    ReDraw *d=dust||smog?&dbfx.alpha:&dbfx.add;
    float clock=fmaxf(0,time-l->at);
    float w=(l->size.x+l->growXY[0]*fx_sum(clock,l->decayXY[0]))*scale*s->scale.x*100.f;
    float h=(l->size.y+l->growXY[1]*fx_sum(clock,l->decayXY[1]))*scale*s->scale.y*100.f;
    if(!(w>0&&h>0))return;
    ReVec rgb=re_rgb(l->color);
    float roll=l->roll+fx_rand(seed+17)*l->variation+l->spin.z*time;
    if(electric){
        if((k==FX_ON&&idx==1)||(k==FX_OFF&&idx==2)||(k==FX_FERAL&&idx==2)){
            /* The black feral billboard uses its flame texture. The
               regular entrance and exit use their own warm EFX tint. */
            rgb=k==FX_FERAL?re_vec(.85f,.075f,.01f):rgb;
            opacity*=k==FX_FERAL?.18f:.31f;
        }else if(k==FX_AURA&&idx==4){
            rgb=re_sdr(rgb,0.f);
            w=h=fmaxf(3.4f,w*2.f);
        }else{
            /* A fully additive bolt turns yellow on GU's sunlit sand.
               Keep a red base under a softer illuminated core. */
            d=&dbfx.alpha;
            rgb=re_sdr(rgb,0.f);
            opacity*=k==FX_AURA?.75f:k==FX_ELECTRIC?.78f:.9f;
            if(k==FX_FERAL){w*=.73f;h*=.73f;}
        }
    }else if(dust||smog){
        rgb=smog?re_vec(.85f,.81f,.72f):re_mix(rgb,re_vec(.82f,.67f,.46f),.58f);
        opacity*=smog?.26f:k==FX_SKID?.21f:.42f;
        /* GU's exact contact height is also the depth-tested floor.
           Lift the centre of the smoke, leave the debris at contact. */
        at.y+=fminf(h*.20f,47.f);
    }else{
        rgb=re_sdr(rgb,.15f);
        opacity*=re_clip(.36f+.12f*log2f(fmaxf(l->power,1)),.2f,1.f);
        if(k==FX_PIERCE||k==FX_DETONATE){
            rgb=re_sdr(re_rgb(l->color),.14f);
            opacity*=k==FX_PIERCE?.73f:.94f;
        }else if(k==FX_CUT||k==FX_STRIKE){
            /* The GU hit reaction and blood remain. Only layer in the
               softer alternate Slash flash and the authored sparks. */
            if(idx==6){
                w=fminf(w,168.f);h=fminf(h,5.f);
                roll=atan2f(re_dot(s->axis,d->view.y),re_dot(s->axis,d->view.x));
                rgb=re_vec(.43f,.47f,1);
            }else rgb=re_vec(1,.52f,.25f);
            opacity*=idx==5?.48f:idx==6?.67f:.52f;
        }else if(k==FX_RETURN){
            rgb=re_vec(.08f,.94f,.83f);
            opacity*=idx==2?.38f:idx>=7?.85f:.64f;
        }else if(k==FX_SEND){
            rgb=re_mix(rgb,re_vec(.14f,.69f,.99f),.68f);
            opacity*=idx==7?.17f:idx==1?.41f:.55f;
            if(idx==1)w*=.66f;
        }else if(k==FX_AIKI){
            /* Six-frame 0502 Cutouts. Preserve the blue centre on
               bright GU backgrounds without a full-screen flash. */
            opacity*=idx==1?.53f:.74f;
        }else if(k==FX_GLINT){
            /* The two cyan cutout particles already include the source
               brightness in power. Apply the SDR map just once above. */
            if(idx>2)opacity*=.68f;
        }
        if(k==FX_SHARP){
            if(idx<=4){
                rgb=re_vec(1,.39f,.09f);
                opacity*=idx<=1||idx==4?.45f:.31f;
                w*=.89f;h*=.89f;
            }else if(idx==8||idx==11){
                opacity*=.18f;
                w*=.58f;h*=.58f;
            }else{
                rgb=re_mix(rgb,re_vec(.37f,.64f,1.f),.47f);
                opacity*=idx==7?.56f:.36f;
                w*=.82f;h*=.82f;
            }
        }else if(k==FX_LEFT||k==FX_RIGHT){
            rgb=re_mix(rgb,re_vec(.31f,.61f,1.f),.62f);
            opacity*=idx==5?.14f:idx==1?.26f:idx==3?.84f:.33f;
            w*=.85f;h*=.85f;
        }
    }
    unsigned offset=(unsigned)(time*l->rate);
    if((l->flags&8)||k==FX_SHARP)offset%=l->frames;
    else if(offset>=l->frames)offset=l->frames-1;
    if(electric||k==FX_CUT||k==FX_STRIKE){
        uint32_t core=0;
        float extent=fx_extent(fmaxf(w,h),fx_z(at));
        if(electric&&d==&dbfx.alpha){
            /* Keep the red base, hue and hold. Reserve headroom in the
               additive core when the two 150:120 wrist arcs coincide. */
            float cross=k==FX_ELECTRIC?dbfx.wrist_share:0;
            float broad=fx_coverage(extent,.17f,.65f);
            float gain=.36f*(1.f-.48f*broad)/(1.f+.72f*cross);
            core=re_color(re_mix(rgb,re_vec(1,1,1),.6f),opacity*gain);
        }else if(electric&&(k==FX_ON||k==FX_OFF||k==FX_FERAL)){
            /* The three overlapping flame cards share the entrance. */
            opacity*=1.f-.29f*fx_coverage(extent,.27f,.64f);
        }else if((k==FX_CUT||k==FX_STRIKE)&&idx==5){
            opacity*=1.f-.24f*fx_coverage(extent,.27f,.56f);
        }
        fx_light_card(d,at,w,h,roll,l->tile+offset,l->flags&16,re_color(rgb,opacity),core);
        return;
    }
    ReTile tile=fx_tiles[l->tile+offset];
    if(l->flags&16){tile.u+=tile.w;tile.w=-tile.w;}
    re_sprite(d,at,w,h,roll,&tile,re_color(rgb,opacity));
}

static void fx_spray(const FxInstance *s,const struct FxLayer *l,float age,float fade,unsigned seed){
    /* CM 9130, kan0. Six swept grains peel away from the release.
       Sample each trajectory backwards instead of dragging the origin. */
    for(unsigned i=0;i<l->count&&fx_room()>=18;i++){
        unsigned h=seed+i*73;
        ReVec axis=fx_noise(h);
        if(!re_normalize(&axis))continue;
        ReVec q[4];float a[4];
        float speed=l->speed[0]+l->speed[1]*fx_rand(h+11);
        for(unsigned j=0;j<4;j++){
            float t=fmaxf(0,age-j*.76f);
            q[j]=re_mad(s->p,fx_times(s->scale,axis),100*speed*fx_sum(t,l->drag)/60);
            q[j].y-=.055f*t*t*s->scale.y;
            a[j]=fade*fx_depth(l,q[j])*(1-j/3.f)*re_unit((19.f-t)/10.f)*.44f;
        }
        if(a[0]>.01f)re_tape(&dbfx.add,q,a,4,1.5f,re_rgb(l->color),fx_tiles+l->tile,0,1);
    }
}
static void fx_cut(const FxInstance *s,const struct FxLayer *l,float age,float duration,float fade,unsigned seed){
    ReDraw *d=&dbfx.add;
    float scale=s->scale.x,life=re_unit(age/duration);
    const ReTile *tile=fx_tiles+l->tile;
    ReVec amber=re_vec(1,.52f,.23f);
    if(l->geom==G_LENGTH){
        if(fx_room()<12)return;
        float half=(l->size.x+l->growXY[0]*age)*scale*23.f;
        ReVec p[]={re_mad(s->p,s->axis,-half),s->p,re_mad(s->p,s->axis,half)};
        float a[]={0,.59f*fade*fx_depth(l,s->p)*(1-life),0};
        re_tape(d,p,a,3,(l->size.y+age)*scale*5.f,amber,tile,0,1);
        return;
    }
    bool trail=l->geom==G_FOLLOW;
    float birth=1.f;
    if(!trail){
        /* The 48/64 spark fan starts almost at one point. Share only
           the compact birth flash, then let all grains spread normally. */
        float packed=re_unit(1.f-age/4.5f);
        float density=l->count*(l->index>=12?.216f:.086f);
        birth=1.f/(1.f+density*packed*packed*packed);
    }
    for(unsigned i=0;i<l->count&&fx_room()>=6;i+=dbfx.stacked&&l->count>=12?2:1){
        unsigned h=seed+i*127;
        float t=re_unit(life*(1.f+.21f*fx_rand(h)));
        ReVec scatter=fx_noise(h+2);
        ReVec v;
        if(trail){
            v=re_mad(s->axis,scatter,.39f);
            if(!re_normalize(&v))continue;
            v=re_mul(v,fx_sum(age,l->drag)*(l->speed[0]+l->speed[1]*fx_rand(h+9))/60.f);
        }else{
            float z=t*3.f;
            unsigned ix=z>=3?2:(unsigned)z;
            ReVec pos=re_mix(l->cloud[ix],l->cloud[ix+1],z-ix);
            ReVec area=re_mix(l->cloud[ix+4],l->cloud[ix+5],z-ix);
            v=re_mad(re_vec(pos.x,pos.y,0),s->axis,pos.z);
            v=re_mad(v,fx_times(area,scatter),.23f+.34f*t);
        }
        ReVec p=re_mad(s->p,v,scale*100.f);
        if(!re_normalize(&v))continue;
        float width=trail?1.85f:fmaxf(.94f,l->scale[0]*scale*136.f);
        float span=trail?scale*64.f:l->size.y>1?scale*19.f:width*1.4f;
        float a=fade*fx_depth(l,p)*re_unit((1-t)*4)*(trail?.84f:.68f);
        if(a>.018f){
            unsigned before=d->n;
            re_spark(d,tile+h%l->frames,p,v,width,span,amber,a*birth,false);
            fx_cull_spark(d,before);
        }
    }
}
#include "fx_kijin.inc"
#include "db_aiki.h"
/* The eight 0502 trails start at Cog, then peel away using the local
   source's angular, radial and vertical velocities. Limit the visible
   tail to the same 15 ticks as the other weapons. */
static void fx_aiki(const FxInstance *s,const struct FxLayer *l,float time){
    enum { N=7 };
    if(!l->frames||time<=0.f||time>=15.f)return;
    float visible=fx_depth(l,dbfx.pose.cog)*re_unit((15.f-time)/AIKI_RIBBON_FADE);
    for(unsigned i=0;i<l->count&&fx_room()>=6*(N-1);i++){
        unsigned seed=s->seed*233u+i*73u;
        float hold=AIKI_RIBBON_MIN+(AIKI_RIBBON_MAX-AIKI_RIBBON_MIN)*(.5f+.5f*fx_rand(seed));
        float fade=visible*re_unit((hold+AIKI_RIBBON_FADE-time)/AIKI_RIBBON_FADE);
        if(fade<.004f)continue;
        float out=aiki_ribbon_outward+aiki_ribbon_outward_jitter*fx_rand(seed+1);
        float rise=aiki_ribbon_rise+aiki_ribbon_rise_jitter*fx_rand(seed+2);
        float yaw=s->angle+6.2831853f*i/l->count;
        ReVec path[N];float alpha[N],width[N];
        for(unsigned j=0;j<N;j++){
            float u=j/(float)(N-1),t=time-fminf(time,6.f)*u;
            /* Model 44 on LS/SA/CB follows Cog, rotating by .27 rad/tick.
               Anchor each sample to its own past pose, never a future wrist. */
            float n=15.f-t,theta=yaw+n*.27f+aiki_ribbon_spin*.0000958738f*fx_sum(t,aiki_ribbon_spin_coef);
            float r=(.62f+n*.045f)*(aiki_ribbon_radius+out*fx_sum(t,aiki_ribbon_outward_coef));
            ReVec origin=fx_previous(s->start+t,0);
            path[j]=re_mad(origin,re_vec(r*sinf(theta),rise*fx_sum(t,aiki_ribbon_rise_coef),r*cosf(theta)),1.f);
            alpha[j]=fade*(1-u);width[j]=1.f-.8f*u;
        }
        re_strip(&dbfx.add,path,alpha,N,8.f,width,re_sdr(re_rgb(l->color),.17f),fx_tiles+l->tile,0,1);
    }
}
static bool fx_group(const FxInstance *s,const struct DbFxPacket *p){
    unsigned k=s->kind;
    const struct FxGroup *group=fx_groups+k;
    float elapsed=dbfx.clock-s->start;
    if(elapsed<0)return true;
    bool dust=k>=FX_KICK&&k<=FX_TOUCH;
    bool hand=k==FX_RIGHT||k==FX_LEFT;
    bool cut=k==FX_CUT||k==FX_STRIKE;
    bool anchored=k==FX_SEND||k==FX_BLAST||k==FX_KNOT||k==FX_COIL||
                  k==FX_PIERCE||k==FX_DETONATE||k==FX_PIN;
    bool floor=dust||k==FX_LAND||k==FX_FINISH;
    /* End the continuous part with its owner. Detached, already emitted
       smoke and sparks may die out at their original world position. */
    if((hand||k==FX_SHARP)&&p->mid!=211&&!(p->mode&8))return false;
    if(hand&&p->mid!=211&&elapsed<20)return false;
    if((k==FX_DRILL||k==FX_HIT)&&!(p->mid>=217&&p->mid<=219))return false;
    if((k==FX_DRILL||k==FX_HIT)&&p->mid==219&&p->frame>35)return false;
    if(k==FX_KNOT&&(s->line>=2||!(p->lines&(1u<<s->line))||p->line[s->line].variant))return false;
    if(k==FX_POLISH&&p->mid!=211)return false;
    if(k==FX_SHARP&&p->mid!=211&&elapsed<31)return false;
    bool alive=false;
    float others=cut&&elapsed<10.f?fx_neighbours(s):0;
    for(unsigned i=0;i<group->n;i++){
        const struct FxLayer *l=fx_layers+group->first+i;
        if(k==FX_AIKI&&l->geom==G_FOLLOW){
            if(elapsed<15.f){
                unsigned before=dbfx.add.n;
                fx_aiki(s,l,elapsed);
                if(elapsed<2.f||elapsed>=14.f)FX_LOG("[db] aiki ribbon age=%u vertices=%u",
                    (unsigned)elapsed,dbfx.add.n-before);
                (void)before;
                alive=true;
            }
            continue;
        }
        if(l->geom==G_WARP||(l->geom==G_FOLLOW&&!cut&&k!=FX_TRAIL&&k!=FX_POLISH&&k!=FX_AURA)||
           l->geom==G_STRAIN||l->geom==G_CHAIN)continue;
        float age=elapsed-l->delay;
        if(age<0){alive=true;continue;}
        float life=l->rise+l->hold+l->fade;
        if(!(life>0))continue;
        float span=s->duration;
        if(k==FX_HIT&&p->mid==217)span=fmaxf(span,elapsed+1);
        if(k==FX_DRILL&&p->mid==218)span=fmaxf(span,elapsed+1);
        unsigned period=l->gap?l->gap:1;
        unsigned n=l->loops?l->loops:l->gap?(unsigned)ceilf(fmaxf(0,span-l->delay)/period):1;
        if(!n||age>=life+(n-1)*period)continue;
        alive=true;
        unsigned last=(unsigned)(age/period);
        if(last>=n)last=n-1;
        unsigned first=age>=life?1+(unsigned)((age-life)/period):0;
        if(l->cap&&last>=l->cap&&first<1+last-l->cap)first=1+last-l->cap;
        /* Each register already has four independently staggered knot
           layers. Keep the newest turn per layer while both are visible. */
        if(k==FX_PIN||k==FX_KNOT)first=last;
        unsigned copies=l->geom==G_CARD?l->count:1;
        if(l->cap&&copies>l->cap)copies=l->cap;
        for(unsigned j=first;j<=last;j++)for(unsigned c=0;c<copies;c++){
            float t=age-period*j;
            float fade=(l->rise>0?re_unit((t+.6f)/l->rise):1.f)*(l->fade>0?re_unit((life-t)/l->fade):1.f);
            if(fade<=.001f)continue;
            if(others>0.f){
                /* Keep each blade and its own direction. Neither the
                   detached tail nor a spatially separate hit is dimmed. */
                float weight=l->geom==G_CARD?(l->index==6?.24f:.72f):.53f;
                fade/=1.f+others*weight*re_unit((10.f-elapsed)*.2f);
            }
            unsigned seed=(s->seed*181u+l->index)*173u+j*71u+c*439u;
            if(k==FX_POLISH&&l->geom==G_FOLLOW){
                fx_polish(p,l,t,fade);
                continue;
            }
            if(k==FX_TRAIL&&l->geom==G_FOLLOW){
                /* 00_9110 bag is the bug's body trail, independent of
                   the two meshes. Never sample before this evade. */
                if(!((p->mid>=615&&p->mid<=618)||(p->mid>=625&&p->mid<=628)))continue;
                if(t>0&&l->frames){
                    unsigned before=dbfx.add.n;
                    fx_bug_trace(2,fminf(t,9.f),44.f*s->scale.x,.93f*fade,fx_tiles+l->tile);
                    if(!(p->serial%8))FX_LOG("[db] pioneer ribbon mid=%u age=%u vertices=%u",
                        p->mid,(unsigned)t,dbfx.add.n-before);
                    (void)before;
                }
                continue;
            }
            if(l->geom==G_RIBBON){fx_spray(s,l,t,fade,seed);continue;}
            if(cut&&l->geom!=G_CARD){
                fx_cut(s,l,t,life,fade,seed);continue;
            }
            float sn=sinf(s->angle),cs=cosf(s->angle);
            unsigned joint=hand?(k==FX_RIGHT?2:1):k==FX_RETURN?2:0;
            if(joint&&!(p->hands&(1u<<(joint-1))))continue;
            ReVec center;
            if(k==FX_KNOT)center=fx_vec(p->line[s->line].xyz[FX_POINTS-1]);
            else if(floor||anchored||cut)center=s->p;
            else if(k==FX_RETURN)center=fx_pos(&dbfx.pose,2);
            else if(k==FX_GLINT)center=s->scale.x>.7f?dbfx.pose.cog:s->p;
            else if(l->local||hand||k==FX_FERAL)center=fx_pos(&dbfx.pose,joint);
            else center=fx_previous(dbfx.clock-t,joint);
            if(k==FX_TRAIL)center=fx_previous(dbfx.clock-(l->index==3?t:0),0);
            if(k==FX_AURA&&l->index==5){
                fx_aura_trail(l,center,seed,t,fade);
                continue;
            }
            ReVec local=re_mad(l->pos,fx_times(l->box,fx_noise(seed+7)),1);
            ReVec v=re_mad(l->velocity,fx_times(l->cone,fx_noise(seed+10)),1);
            float travel=(l->speed[0]+l->speed[1]*fx_rand(seed+4))*fx_sum(t,l->drag)/60.f;
            local=re_mad(local,v,travel);
            if(l->geom==G_POINTS)local=re_mad(local,fx_noise(seed+329),.45f+t*.024f);
            ReVec at=k==FX_AURA&&l->index==4?fx_orbit(l,center,seed,t):
                re_mad(center,fx_yaw(fx_times(local,s->scale),sn,cs),100);
            fade*=fx_depth(l,at);
            if(fade<=.005f)continue;
            float sz=l->scale[0]+l->scale[1]*fx_rand(seed+3)+l->grow*fx_sum(fmaxf(0,t-l->at),l->coef);
            if(l->geom==G_NODE){fx_cloud(s,l,at,t,life,fade,seed,dust);continue;}
            if(!(sz>.001f))continue;
            fade*=(float)(l->color>>24)/255.f;
            if(l->geom==G_MESH)fx_mesh(s,l,at,sz,t,fade,seed);
            else{
                unsigned before=dbfx.add.n;
                fx_card(s,l,at,sz,t,fade,seed,dust);
                if(k==FX_AIKI&&(t<1.f||t>=5.f))FX_LOG("[db] aiki cutout layer=%u age=%u vertices=%u",
                    l->index,(unsigned)t,dbfx.add.n-before);
                (void)before;
            }
        }
    }
    return alive;
}
