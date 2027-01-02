// Frontier side effects that have no separate GU attack slot. Retain the
// original actor-relative spawn points even when the hunter or owner moves.
static void frost_mark(const RmMonsterFrameV1 *f,const float point[3],float age) {
    if(snow.marks>=LENGTH(snow.mark))return;
    FrostMark *m=&snow.mark[snow.marks++];
    *m=(FrostMark){.age=age,.yaw=f->yaw};
    memcpy(m->point,point,sizeof m->point);
    m->point[1]=ground(point[0],f->position[1],point[2]);
}

static void frost_marks(const RmMonsterFrameV1 *f,float prev,float now) {
    // Shell 11 survives the return to idle and subsequent turns. Freeze the
    // ground position once, then let release 165 change it into shell 13.
    for(unsigned i=0;i<snow.marks;i++)snow.mark[i].age+=f->delta;
    if(f->move==150 && prev<ICE_PLANT && now>=ICE_PLANT) {
        unsigned i=0;
        if(fz_read_world() && world.instance==f->instance) {
            for(unsigned j=0;j<LENGTH(world.hunter);j++) {
                if(!(world.hunters&(1u<<j)))continue;
                const float *p=world.hunter[j];
                float x=p[0]-f->position[0],z=p[2]-f->position[2];
                if(x*x+z*z>=ICE_REACH*ICE_REACH)continue;
                frost_mark(f,p,now-ICE_PLANT);
                i++;
            }
        }
        for(;i<LENGTH(ice_sites);i++) {
            float p[3];
            anchor(p,f,255,ice_sites[i]);
            frost_mark(f,p,now-ICE_PLANT);
        }
    }
    for(unsigned i=0;i<LENGTH(ice_trail);i++) {
        const float *r=ice_trail[i];
        if(f->move!=r[0] || prev>=r[1] || now<r[1])continue;
        float p[3],local[3]={r[2],0,r[3]};
        anchor(p,f,255,local);
        frost_mark(f,p,now-r[1]);
    }
    unsigned bloom=f->move==165 && prev<ICE_BLOOM_TIME && now>=ICE_BLOOM_TIME;
    unsigned live=0;
    for(unsigned i=0;i<snow.marks;i++) {
        FrostMark m=snow.mark[i];
        if(m.age>=ICE_SEED_LIFE)continue;
        if(bloom || m.age>=m.next) {
            float age=bloom?now-ICE_BLOOM_TIME:m.age-m.next;
            Plume *h=emit(bloom?ICE_BLOOM:ICE_SEED,m.point,m.yaw,age,0);
            if(h) {
                for(unsigned j=0;j<3;j++)h->scale[j]=bloom?ICE_BLOOM_SIZE:ICE_SEED_SIZE;
                if(bloom)h->detail=1+FZ_SHATTER;
            }
            m.next+=ICE_SEED_PERIOD;
        }
        if(!bloom)snow.mark[live++]=m;
    }
    snow.marks=live;
}

static void icefall(const RmMonsterFrameV1 *f,float prev,float now) {
    if(f->move==59 && prev<ICE_FALL && now>=ICE_FALL) {
        for(unsigned i=0;i<LENGTH(ice_corners);i++) {
            float p[3];
            if(!i && (f->flags&RM_MONSTER_TARGET) && f->distance>=ICE_RANGE)
                memcpy(p,f->target,sizeof p);
            else anchor(p,f,255,ice_corners[i]);
            float floor=ground(p[0],p[1],p[2]);
            p[1]=floor+ICE_HEIGHT;
            Plume *h=emit(ICE_BLOCK,p,mix(snow.serial+i)%360,now-ICE_FALL,0);
            if(h){h->motion=59;h->start=floor;}
        }
    }
    for(unsigned i=0;i<LENGTH(snow.plumes);i++) {
        Plume *h=&snow.plumes[i];
        if(!h->life || h->motion!=59)continue;
        if(h->age>=ICE_MIST_TIME && h->previous<ICE_MIST_TIME) {
            const unsigned mist[]={ICE_CHILL,ICE_PLUME,ICE_MIST,ICE_DUST,ICE_FOG};
            for(unsigned j=0;j<LENGTH(mist);j++) {
                float p[3]={h->p[0],j==4?h->start:h->p[1],h->p[2]};
                emit(mist[j],p,h->yaw,h->age-ICE_MIST_TIME,0);
            }
        }
        if(f->move!=60 || now<ICE_RELEASE)continue;
        float descent=(now-ICE_RELEASE)*ICE_SPEED;
        h->p[1]=h->start+ICE_HEIGHT-descent;
        if(descent<ICE_HEIGHT)continue;
        float over=(descent-ICE_HEIGHT)/ICE_SPEED;
        // Releasing h makes its storage reusable by the very next emit.
        float p[3]={h->p[0],h->start,h->p[2]},yaw=h->yaw;
        h->life=0;
        emit(ICE_VAPOR,p,yaw,over,0);
        Plume *chips=emit(ICE_BREAK,p,yaw,over,0);
        if(chips)chips->detail=1+FZ_SHATTER;
    }
}

static void ring_patches(const RmMonsterFrameV1 *f,float prev,float now) {
    for(unsigned i=0;i<LENGTH(ice_patches);i++) {
        const float *r=ice_patches[i];
        if(prev>=r[0] || now<r[0])continue;
        const float local[3]={r[1],0,r[2]};
        Ice visual={.shot=shots+ICE_PATCH,.yaw=f->yaw,.age=now-r[0]};
        anchor(visual.point,f,255,local);
        visual.point[1]=ground(visual.point[0],visual.point[1],visual.point[2]);
        stages(&visual);
    }
}

static void ice_fan_at(const RmMonsterFrameV1 *f,float age) {
    // The eight outward shards use selectors 4..7 twice. One read-only
    // segment per shard caps travel at terrain without consuming hit slots.
    for(unsigned j=0;j<8;j++) {
        float yaw=f->yaw+j*45.f;
        Basis m=heading(yaw);
        RmMonsterTraceV1 ray={.size=sizeof ray,.version=1};
        RmMonsterTraceResultV1 hit={.size=sizeof hit,.version=1};
        float life=ICE_FAN_LIFE;
        for(int k=0;k<3;k++) {
            ray.start[k]=f->position[k]+m.axis[2][k]*ICE_FAN_Z+(k==1?ICE_FAN_Y:0);
            ray.end[k]=ray.start[k]+m.axis[2][k]*ICE_FAN_SPEED*life;
        }
        if(!rm_monster_trace_v1(&ray,&hit) && hit.flags&RM_TRACE_HIT)
            life*=clamp(hit.fraction,0,1);
        if(age>=life)continue;
        Plume *h=emit(ice_fan[j%4],ray.start,yaw,age,life);
        if(!h)continue;
        for(int k=0;k<3;k++) {
            h->velocity[k]=m.axis[2][k]*ICE_FAN_SPEED;
            h->p[k]+=age*h->velocity[k];
        }
    }
}
