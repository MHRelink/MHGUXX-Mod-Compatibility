/* A guide command is lit if the press is acceptable now, including
 * pre-input windows. Do not mutate the queue while building the HUD. */
static unsigned guide_flags(Word a,unsigned *buffered){
    *buffered=0;
    unsigned state=node,g=H(a,0x2506),n=H(a,0x250a),mask=0;
    if(g==64){
        bool known=n==4||n==5||n==25;
        for(unsigned i=0;i<ARRAY_SIZE(wire_recovery_motions);i++)
            if(wire_recovery_motions[i].action==n)known=true;
        return known?TIP_STUN|(valid_reaction(a)&&ready_bugs()?TIP_RECOVER:0):0;
    }
    float f=active?F(a,0x500):0;
    if(swap_id(state))mask|=TIP_PAGE;
    if(travelling(state)){
        if(air.live)mask|=TIP_WIRE;
        if(field.holding){
            mask|=TIP_HANG;
            if(field.age>=30.f)mask|=TIP_A;
        }
        unsigned lookup=field.pulling&&field.age>=field.release?pull_end():state;
        const unsigned bits[8]={TIP_ZX,TIP_ZA,0,TIP_X,TIP_R,TIP_FOLLOW,TIP_A,TIP_SWAP};
        for(unsigned i=0;i<8;i++){
            const struct FieldGate *q=&field_gate[lookup][i];
            if(i==5&&!db_can_spend(a,150.f))continue;
            if(q->valid&&f+field_pre(q,i)>=q->start){
                mask|=bits[i];
                if(f<q->start)*buffered|=bits[i];
            }
        }
        if((field_cast(state)||recovering(state))&&air.live){
            unsigned last=moves[state].cut?moves[state].cut:length[clip]-1;
            if(f+10>=last){mask|=TIP_X|TIP_R;*buffered|=TIP_X|TIP_R;}
        }
        if(field.holding&&db_can_spend(a,150.f)){
            mask|=TIP_FOLLOW;
            if(field.age<10.f)*buffered|=TIP_FOLLOW;
        }
        return mask;
    }
    if(!active){
        if(!drawn(a))return g==4&&n<=8?TIP_ZX|TIP_ZA:field_idle(a)?TIP_ZX|TIP_ZA|TIP_SWAP:0;
        if(B(a,0x2505))return g==4&&n<=8?TIP_X|TIP_A|TIP_R|(silk_x?TIP_ZX:0):0;
        if(!((g==1&&!n)||g==2))return 0;
        state=ground_table(a);
        if(demon(a))mask|=TIP_R;
    }
    bool boost=arch(a)&&!demon(a);
    int dir=0;
    bool sampled=false;
    const struct Move *m=moves+state;
    for(unsigned i=0;i<m->n;i++){
        const struct Gate *q=gates+m->first+i;
        if(!gate_mode(a,q))continue;
        if(q->cmd==59||q->cmd==60||q->cmd==62||q->cmd==64||q->cmd==65||q->cmd==139){
            if(!sampled){dir=side(a);sampled=true;}
            mask|=TIP_DIR_ONLY;
            if(!matches_key(a,q->cmd,2,dir))continue;
            mask|=TIP_TURN;
        }
        if(q->cmd==2||q->cmd==56||q->cmd==63)mask|=TIP_PLAIN_X;
        if(q->cmd==4)mask|=TIP_DANCE;
        if(q->to==274||q->to==4053)mask|=TIP_UP;
        if(q->cmd==1&&(q->to==4127||q->to==316))mask|=TIP_A_TURN;
        if(q->to==4060||q->to==4061)mask|=TIP_SECOND;
        if(q->cmd==3&&q->to==4053)mask|=TIP_A_UP;
        if(q->to==4166||q->to==4282)mask|=TIP_SPIN;
        float start=boost?q->kbegin:q->begin,end=boost?q->kend:q->end,pre=boost?q->kpre:q->pre;
        if(f+pre<start||(end>0&&f>end))continue;
        unsigned dest=route(a,q->to,dir);
        if(!dest)continue;
        unsigned tag=0;
        switch(q->cmd){
        case 1:tag=TIP_A;break;
        case 63:
            if(!sampled){dir=side(a);sampled=true;}
            if(dir!=0)break;
            /* fall through */
        case 2:case 56:case 59:case 60:case 62:case 64:case 65:case 139:tag=TIP_X;break;
        case 3:tag=TIP_X|TIP_A;break;
        case 4:tag=TIP_BOTH;break;
        case 8:tag=TIP_R;break;
        case 24:if(db_can_spend(a,.2f*moves[dest].stamina))tag=TIP_FOLLOW;break;
        case 37:tag=TIP_ZX;break;
        case 38:tag=TIP_ZA;break;
        case 196:tag=TIP_SWAP;break;
        }
        /* As in use_command, the first accepting gate owns the key.
           On 4164 the rising slash buffer opens while the lower-priority
           landing finisher is still listed as immediately executable. */
        tag&=~mask;
        if(tag==(TIP_X|TIP_A)&&(dest==4169||dest==4283))mask|=TIP_SPIN;
        mask|=tag;
        if(f<start)*buffered|=tag;
    }
    return mask;
}
