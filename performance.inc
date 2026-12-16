// Live gestures do not rewrite pattern steps. Mix recalls are editable.
// Shared by the sequencer and the upper-screen monitor.
int liveHits(const Project *p,int gesture,int lane,int bar,int path,int bits){
    if(lane>=4||(p->lock&(1<<lane)))return bits;
    int keep=p->composer[p->activePattern].pinned[bar][lane];
    int next=bits;
    if(gesture==LIVE_FILL&&lane==1)next|=0xf400;
    if(gesture==LIVE_ANSWER){
        if(lane==2)next=(bits&255)|0x9200;
        if(lane==3&&(!p->moodOn||!(p->moodLocks&(1<<path))))next=(bits&255)|0x4400;
    }
    return (bits&keep)|(next&~keep);
}
void storeMix(Project *p,int slot){
    if((unsigned)slot>1)return;
    Snapshot *s=p->snaps+slot;
    *s=(Snapshot){.stored=1,.mute=p->mute,.filter=p->filter,.resonance=p->resonance,
                  .delay=p->delay,.room=p->room,.morph=p->morph};
    memcpy(s->level,p->level,5);memcpy(s->pan,p->pan,5);
    memcpy(s->strip,p->strip,sizeof p->strip);
    p->sendMix[slot].saved=1;p->sendMix[slot].byLane=p->byLane;
    memcpy(p->sendMix[slot].echo,p->echoSend,6);
    memcpy(p->sendMix[slot].room,p->roomSend,6);
}
static void liveBoundary(Engine *e,Project *p){
    int action=e->liveNext;e->liveNext=0;e->liveNow=0;
    if(e->stage.mode||(e->trackIndex&&action>=LIVE_A))return;
    if(action<LIVE_A){e->liveNow=action;return;}
    Snapshot *s=p->snaps+(action-LIVE_A);
    if(!s->stored)return;
    p->mute=s->mute;p->filter=s->filter;p->resonance=s->resonance;
    p->delay=s->delay;p->room=s->room;p->morph=s->morph;
    memcpy(p->level,s->level,5);memcpy(p->pan,s->pan,5);
    memcpy(p->strip,s->strip,sizeof p->strip);e->recallCount++;
    int slot=action-LIVE_A;
    if(p->sendMix[slot].saved){
        p->byLane=p->sendMix[slot].byLane;
        memcpy(p->echoSend,p->sendMix[slot].echo,6);
        memcpy(p->roomSend,p->sendMix[slot].room,6);
    }
}
void queueLive(Engine *e,Project *p,int action){
    if((unsigned)action>LIVE_B||(e->trackIndex&&action>=LIVE_A))return;
    if(action>=LIVE_A&&!p->snaps[action-LIVE_A].stored)return;
    e->liveNext=action;
    if(!action)e->liveNow=0;
    if(!e->playing&&action>=LIVE_A)liveBoundary(e,p);
}
// Two shelving bands and stereo-linked feed-forward gain reduction.
// Smooth parameters to avoid abrupt jumps on a snapshot recall.
// Independent post-fader, post-EQ sends. No per-voice allocations.
static inline void feedSend(Engine *e,int lane,int i,float l,float r,float delay,float room){
    float *g=e->sendGain[lane];
    g[0]+=.009f*(delay-g[0]);g[1]+=.009f*(room-g[1]);
    if(!delay&&g[0]<.00001f)g[0]=0;
    if(!room&&g[1]<.00001f)g[1]=0;
    e->sends[i][0]+=l*g[0];e->sends[i][1]+=r*g[0];
    e->sends[i][2]+=(l+r)*.5f*g[1];
}
// Phase offsets keep matching periods apart. Smoothstep avoids trig in the render loop.
// Independent sequencer clocks. Zero depth always leaves the source untouched.
static void driftTick(Engine *e,const Project *p){
    for(int k=0;k<6;k++){
        unsigned span=64u<<p->driftPeriod[k];
        unsigned pos=(e->swellStep+span*((const unsigned[]){0,3,5,1,7,2})[k]/8)&(span-1);
        float t=(pos>span/2?span-pos:pos)*(2.f/span);
        e->driftNow[k]=.01f*p->drift[k]*t*t*(3-2*t);
    }
}
static int driftPitch(const Engine *e,const Project *p,int lane,int step,int degree,int code,int original){
    float movement=e->driftNow[lane-2];
    if(!p->drift[lane-2]||movement<.12f||(p->lock&(1<<lane))||
       (p->composer[p->activePattern].pinned[step/16][lane]&(1u<<(step&15))))return original;
    if(lane==2&&!(step&15))return original;
    // Stagger changes across the phrase, repeating exactly at the clock boundary.
    int index=(int)(movement*4.f+.24f*((step*5+lane)%4));
    if(!index)return original;
    int offset=lane==2?((int[]){0,4,2,4,0})[index]:((int[]){0,6,8,11,9})[index];
    int pitch=(lane==2?36:60)+p->key+moodTone(degree+offset,code>35);
    if(lane==2){
        if(index==4)pitch+=12;
        while(pitch>52)pitch-=12;
        while(pitch<32)pitch+=12;
    }else{
        while(pitch>81)pitch-=12;
        while(pitch<68)pitch+=12;
    }
    return pitch;
}
static float swellTarget(const Engine *e,const Project *p,int lane){
    if(!p->swell[lane])return 0;
    unsigned span=64u<<p->period[lane];
    unsigned pos=(e->swellStep+span*((const unsigned[]){0,5,2,7,4,3})[lane]/8)&(span-1);
    float t=(pos>span/2?span-pos:pos)*(2.f/span);
    return .01f*p->swell[lane]*t*t*(3-2*t);
}
static inline float swellGain(Engine *e,int lane,float target){
    float *r=&e->reduction[lane];
    *r+=.0007f*(target-*r);
    if(!target&&*r<.000001f)*r=0;
    return 1-*r;
}
// Saturation and a four-stage phaser, one sweep per eight bars.
// Placed before ducking and sends, exclusively on resampled strips.
static void printTone(Engine *e,const Project *p,int lane,int n){
    struct Vinyl *v=&e->vinyl[lane-3];
    float drive=p->printColor?1.f:0,wet=p->printColor==2?.49f:0;
    float speed=p->bpm/(SR*1920.f);
    for(int i=0;i<n;i++){
        v->phase+=speed;if(v->phase>=1)v->phase-=1;
        v->drive+=.002f*(drive-v->drive);v->mix+=.002f*(wet-v->mix);
        float sweep=1.f-fabsf(2*v->phase-1);
        float coef=.967f-.52f*sweep*sweep;
        for(int c=0;c<2;c++){
            float *x=&e->laneBuf[lane][i][c];
            float hot=*x*1.9f/(1.f+3.6f*fabsf(*x));
            *x+=v->drive*(hot-*x);
            float y=*x+.32f*v->previous[c];
            float a=coef-c*.022f;
            for(int j=0;j<4;j++){
                float next=v->state[c][j]-a*y;
                v->state[c][j]=y+a*next;y=next;
            }
            v->previous[c]=y;
            *x+=v->mix*(y-*x);
        }
    }
    if(!drive&&v->drive<.0001f)memset(v,0,sizeof *v);
}
static void processStrip(Engine *e,const Project *p,int l,int frames,float dst[][2]){
    float target=swellTarget(e,p,l);
    StripState state=e->fx[l];
    Strip s=p->strip[l];
    float bass=s.low*(s.low<0?.055f:.082f),air=s.high*(s.high<0?.055f:.082f);
    float amt=s.squeeze*.01f;
    for(int i=0;i<frames;i++){
        float *x=e->laneBuf[l][i];
        state.low+=.009f*(bass-state.low);
        state.high+=.009f*(air-state.high);
        state.amount+=.009f*(amt-state.amount);
        for(int c=0;c<2;c++){
            float *lo=&state.lo[c],*mid=&state.mid[c];
            *lo+=.034f*(x[c]-*lo);*mid+=.42f*(x[c]-*mid);
            x[c]+=*lo*state.low+(x[c]-*mid)*state.high;
        }
        float left=fabsf(x[0]),right=fabsf(x[1]);
        float peak=left>right?left:right;
        state.env+=(peak>state.env?.022f:.00032f)*(peak-state.env);
        float gain=1;
        if(state.env>.12f&&state.amount>.0001f)
            gain-=.82f*state.amount*(state.env-.12f)/state.env;
        gain*=swellGain(e,l,target);
        dst[i][0]+=gain*x[0];dst[i][1]+=gain*x[1];
        if(e->toss.mask&(1u<<l))feedThrow(&e->toss,l,i,.5f*gain*(x[0]+x[1]));
        if(p->byLane&&!(p->lastEcho&&l==4))
            feedSend(e,l,i,gain*x[0],gain*x[1],p->echoSend[l]*.01f,p->roomSend[l]*.01f);
    }
    e->fx[l]=state;
}
