// Momentary, after the slip buffer. Printed into live takes and retrospective
// sampling. No file operations, delay allocation or transcendentals per sample.
static inline int16_t sweepPCM(float f){
    float x=fabsf(f);
    // A soft knee above 90% keeps a resonant sweep inside 16-bit range.
    if(x>29490.f){
        float d=x-29490.f;
        f=copysignf(29490.f+3276.f*d/(3276.f+d),f);
    }
    return (int16_t)f;
}
static void sweepBlock(Engine *e,const Project *p,int16_t *out,int n){
    Sweep *s=&e->sweep;
    int mode=s->mode;
    if(mode!=s->active){
        if(s->wet>0)mode=s->active;
        else s->active=mode;
    }
    int down=s->down&&mode==s->mode;
    float x=s->x*.01f,y=s->y*.01f;
    float g=0,k=0,a=0,depth=1.f;
    float clock=0,step=0,rate=0;
    if(mode==0){
        float side=fabsf(2*x-1);
        float hz=x<.5f?13500.f*exp2f(-7.2f*side):42.f*exp2f(7.f*side);
        g=tanf(3.14159265f*hz/SR);
        k=1.7f-1.28f*y;a=1.f/(1+g*(g+k));
        depth=fminf(1.f,side*3.6f);
    }else if(mode==1){
        rate=256.f/SR*(.043f+3.6f*x*x);depth=.22f+.63f*y;
    }else if(mode==2){
        // Straight subdivisions follow the actual swung pair boundary.
        int rateIndex=s->x*4/101;
        float pair=SR*30.f/p->bpm;
        float left=(float)e->remaining+n;
        if(!(e->step&1))left+=pair*(100-p->swing)*.01f;
        step=(1<<rateIndex)*.5f/pair;
        clock=((e->step&2)?pair:0)*step+(pair-left)*step;
        clock-=floorf(clock);depth=.15f+.85f*y;
    }
    int period=1+(s->x*23)/100,bits=15-s->y*10/100;
    float quantum=(float)(1<<(16-bits));
    for(int i=0;i<n;i++){
        float wet[2],v[2]={out[2*i],out[2*i+1]};
        // A different pad gets a short hand-off. A normal lift still fades gently.
        s->wet+=(s->mode==mode?.006f:.075f)*(down-s->wet);
        s->amount+=.009f*(depth-s->amount);
        if(mode==0){
            for(int ch=0;ch<2;ch++){
                float hp=(v[ch]-(k+g)*s->s1[ch]-s->s2[ch])*a;
                float bp=g*hp+s->s1[ch];
                float lp=g*bp+s->s2[ch];
                s->s1[ch]=bp+g*hp;s->s2[ch]=lp+g*bp;
                wet[ch]=(x<.5f?lp:hp)*(1-.21f*y);
            }
        }else if(mode==1){
            for(int ch=0;ch<2;ch++){
                float d=92.f+84.f*cycleAt(wrapped(s->phase+ch*27.f));
                int base=(int)d,j=(s->position-base+256)&255;
                float delayed=s->delay[j][ch]*(1-(d-base))+s->delay[(j+255)&255][ch]*(d-base);
                s->delay[s->position][ch]=v[ch]+(.12f+.52f*y)*delayed;
                wet[ch]=.56f*v[ch]+.52f*delayed;
            }
            s->position=(s->position+1)&255;s->phase=wrapped(s->phase+rate);
        }else if(mode==2){
            s->gain+=.018f*((clock<.57f)-s->gain);
            if((clock+=step)>=1)clock-=1;
            wet[0]=v[0]*s->gain;wet[1]=v[1]*s->gain;
        }else{
            if(s->hold<=0){
                for(int ch=0;ch<2;ch++){
                    float q=v[ch]/quantum;
                    s->last[ch]=(int)(q+(q<0?-.5f:.5f))*quantum;
                }
                s->hold=period;
            }
            s->hold--;wet[0]=s->last[0];wet[1]=s->last[1];
        }
        float mix=s->wet*s->amount;
        if(mix>.00001f)for(int ch=0;ch<2;ch++)
            out[2*i+ch]=(int16_t)(v[ch]+mix*(sweepPCM(wet[ch])-v[ch]));
        if(!down&&s->wet<.00001f){
            // Keep the controls but discard histories so a later touch cannot
            // leak an old song or a previous jet pass into silence.
            int desired=s->mode,held=s->down,px=s->x,py=s->y;
            memset(s,0,sizeof(*s));
            s->mode=desired;s->down=held;s->x=px;s->y=py;break;
        }
    }
}

// Touch overrides replay. Keep the hand position independent of the DSP
// target, including during the release after the last recorded point.
static void processSweep(Engine *e,Project *p,int16_t *out,int n){
    Sweep *s=&e->sweep;
    int k=p->activePattern,mode=s->mode,x=s->x,y=s->y,down=s->down;
    SweepRide *ride=&p->rides[k];
    SweepPoint pt={0};
    if(down)pt=(SweepPoint){mode+1,x,y};
    if(e->sweepWrite&&(!e->playing||e->sweepWrite!=k+1))e->sweepWrite=0;
    if(ride->on&&e->playing&&(unsigned)e->step<STEPS){
        int i=e->step*BREATH_POINTS+e->breathSub;
        if(down&&e->sweepWrite)ride->point[i]=pt;
        if(!down)pt=ride->point[i];
    }
    if(!down&&e->songRead.sweep){
        unsigned v=e->songRead.sweep-1;
        pt=(SweepPoint){1+v/10201,(v/101)%101,v%101};
    }
    SweepPoint last=e->sweepDisplay;
    if(pt.effect)last=pt;
    if(last.effect){
        s->mode=last.effect-1;s->x=last.x;s->y=last.y;
    }
    s->down=pt.effect!=0;
    if(s->down||s->wet)sweepBlock(e,p,out,n);
    e->sweepDisplay=s->wet?last:pt;
    s->mode=mode;s->x=x;s->y=y;s->down=down;
}
