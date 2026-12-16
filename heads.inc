// Independent phrase clocks share transport and chord decisions with Ink.
// Phase accumulators wrap unsigned. The audio loop does no allocation or trig.
void startHeads(Project *p){
    const Playhead factory[]={
        {{1,0,3,0,2,0,4,0,3},9,4,2,0,63,15,1,11,{0}},
        {{0,0,4,0,2,0,0,0,5,0,0,3,0},13,1,0,1,76,15,1,23,{0}},
        {{1,3,2,0,4,2,0},7,5,1,2,58,15,1,37,{0}},
        {{0,2,0,0,4,0,3,0,0,5,0},11,2,0,3,49,15,1,47,{0}}
    };
    memcpy(p->heads,factory,sizeof factory);
}
void varyHead(Playhead *h,unsigned seed){
    h->seed=(uint8_t)seed;
    for(int i=0;i<h->length;i++){
        unsigned a=airHash(seed+i*797u);
        h->notes[i]=i&&a%100<46?0:1+((a>>8)%6);
    }
}
static int headPosition(const Playhead *h,unsigned clock){
    int len=h->length;
    if(len<=1)return 0;
    unsigned i=clock/headStride(h->speed);
    if(h->direction==1)return len-1-i%len;
    if(h->direction==2){
        int j=i%(2*len-2);return j<len?j:2*len-2-j;
    }
    if(h->direction==3)return airHash(i+917u*h->seed)%len;
    return i%len;
}
static float headSin(unsigned a){
    unsigned i=a>>24;
    return cycleSine[i]+(cycleSine[i+1]-cycleSine[i])*((a>>8)&65535)*(1.f/65536);
}
// Keep pitch, detuning and breath moving, but stop energy loss and new strikes.
static int heldPart(const Engine *e,const Project *p,int k){
    const HeadRun *r=&e->heads[k];
    return e->playing&&(p->ambience.held[p->activePattern]&(1<<k))&&
        (r->frozen||r->pair[0].decay>.035f||r->pair[1].decay>.035f);
}
static void tickHeads(Engine *e,const Project *p,int overlay){
    unsigned t=e->air.time-1;
    for(int k=0;k<4;k++){
        const Playhead *h=&p->heads[k];HeadRun *r=&e->heads[k];
        r->note=0;
        if(!h->length)continue;
        r->cell=headPosition(h,t);
        int height=h->notes[r->cell];
        if(heldPart(e,p,k)||!h->on||!h->level||!height||!(h->patterns&(1<<p->activePattern))||t%headStride(h->speed))continue;
        int code=overlay?moodAt(p,e->moodBar,e->step):0;
        int root=code?(code-1)%7:p->chordCycleOn&&!sceneHarmony(e,p)?e->cycleDegree:
            ((const int[]){0,3,4})[harmony(e,p)];
        int patch=h->tone;
        int pitch=inkPitch(p,code,root,height)+((int[]){0,0,-12,0,-12,12,0,0,0,0,-12,0})[patch];
        while(pitch>86)pitch-=12;
        while(pitch<43)pitch+=12;
        r->note=pitch;
        if(e->noteEvent){e->noteEvent(e->noteContext,5,pitch,h->level);continue;}
        if((e->stemOnly&&e->stemOnly<6)||(e->headStem&&e->headStem!=k+1))continue;
        HeadVoice *v=&r->pair[r->slot^=1];
        float rate=440*exp2f((pitch-69)/12.f)*(4294967296.f/SR);
        float motion=headSin(t*((unsigned[]){13593187,31415923,9539321,21234567})[k]+k*917123321u);
        float touch=.77f+(airHash(t+8191*h->seed)%101)*.0023f;
        float seconds=((float[]){2.6f,.84f,3.4f,.36f,1.7f,1.8f,2.8f,.62f,1.19f,.74f,.39f,1.6f})[patch];
        float attack=((float[]){.31f,.003f,.54f,.012f,.17f,.005f,.39f,.007f,.004f,.002f,.003f,.095f})[patch];
        float ratio=((float[]){2.003f,3.51f,.5f,3,1.999f,5.02f,1.5f,2.01f,3.005f,2.002f,4.02f,2.006f})[patch];
        float width=1+h->shape[3]*.02f;
        seconds*=exp2f(h->shape[2]*.028f);
        attack*=exp2f(h->shape[1]*.045f);
        *v=(HeadVoice){.tone=patch,.mod=airHash(t+811*k),.slow=airHash(t+19*k),
            .noise=airHash(t+71*k),.width=width,.hue=h->shape[0]*.02f,.rate=(unsigned)rate,.detune=(unsigned)(rate*(1+width*(.004f+.0027f*motion))),
            .overtone=(unsigned)(rate*ratio),.second=airHash(t+531*k),
            .step=1/(SR*attack),.tail=1-1/(seconds*SR),.decay=touch,
            .strike=.7f+.28f*motion,.pan=((float[]){-.28f,.24f,.05f,-.17f})[k]+.18f*motion,
            .drift=motion,.oldL=v->lastL,.oldR=v->lastR};
    }
}
static void mixHeads(Engine *e,const Project *p,float out[][2],int n){
    for(int k=0;k<4;k++){
        if(e->headStem&&e->headStem!=k+1)continue;
        HeadRun *r=&e->heads[k];const Playhead *h=&p->heads[k];
        float goal=h->on&&(h->patterns&(1<<p->activePattern))&&!e->soloMask?h->level*.00104f:0;
        r->frozen=goal&&heldPart(e,p,k);
        if(!goal&&r->gain<.00001f){
            if(r->gain){memset(r->pair,0,sizeof r->pair);r->gain=0;}
            continue;
        }
        // Shared reel per instrument. Bend the partials together, leaving drums on the grid.
        unsigned reel=r->reel;
        r->reel+=n*(35411u+k*5267u);
        float bend=0;
        if(p->ambience.tape&(1<<k))
            bend=.0061f*headSin(reel)+.0024f*headSin(reel*3+871236451u)+.0011f*headSin(reel*17);
        float travel=0;
        if(e->film.active){
            unsigned spin=r->spin+(k+1)*783519421u;
            r->spin+=n*(8853u+k*1317u);
            travel=.56f*e->film.level[3]*headSin(spin);
            bend+=e->film.level[4]*(.009f*headSin(reel*2)+.003f*headSin(reel*21));
        }
        float slew=(goal-r->gain)*.0015f;
        for(int q=0;q<2;q++){
            HeadVoice *v=&r->pair[q];
            if(v->decay<.00025f)continue;
            float gain=r->gain,tail=r->frozen?1.f:v->tail;
            float pan=fminf(.94f,fmaxf(-.94f,v->pan+travel));
            unsigned rate=v->rate+(int)(bend*v->rate),detune=v->detune+(int)(bend*v->detune);
            unsigned overtone=v->overtone+(int)(bend*v->overtone);
            for(int i=0;i<n;i++){
                gain+=slew;
                v->phase+=rate;v->second+=detune;v->partial+=overtone;
                float a=headSin(v->phase),b=headSin(v->second),c=headSin(v->partial);
                float octave=headSin(2*v->phase),side=.24f*(a-b),body;
                if(v->tone>=8){
                    v->noise=v->noise*1664525u+1013904223u;
                    float air=((v->noise>>16)-32768.f)/32768;
                    float bright=(1+.76f*v->hue);
                    float hit=v->strike*bright;
                    if(v->tone==8){
                        // Coupled piano strings, with a short felt impact and stretched upper partial.
                        body=.69f*a+.28f*b+.23f*octave+.115f*c+
                            hit*(.22f*c+.14f*headSin(2*v->partial)+.14f*headSin(4*v->phase));
                        v->sway+=.28f*(air-v->sway);
                        body+=.085f*v->sway*hit*hit;v->strike*=.99965f;side*=.53f;
                    }else if(v->tone==9){
                        float pluck=.46f*headSin(3*v->phase)-.19f*headSin(5*v->phase)+.11f*air;
                        body=.83f*a+.29f*c+.11f*b+hit*pluck;v->strike*=.99945f;side*=.33f;
                    }else if(v->tone==10){
                        body=.99f*a+.12f*b+hit*(.54f*c+.21f*headSin(2*v->partial)+.043f*air);
                        v->strike*=.99923f;side*=.22f;
                    }else{
                        v->mod+=709000;v->phase+=(int)(.0029f*v->rate*v->attack*headSin(v->mod));
                        v->sway+=.31f*(air-v->sway);
                        body=.82f*a+.14f*c+.13f*bright*headSin(v->phase*3)+(.08f+.27f*v->strike)*v->sway;
                        v->strike*=.99964f;side*=.14f;
                    }
                }else if(v->tone==1||v->tone==5){
                    // Inharmonic tine bite falls away faster than the resonating bar.
                    float strike=v->strike*(1+.86f*v->hue);
                    body=.84f*a+.16f*b+(.16f+.12f*v->hue)*octave+strike*(.42f*c+.19f*headSin(4*v->phase));
                    body+=.12f*strike*headSin(7*v->phase+v->partial);
                    side*=.31f;v->strike*=v->tone==1?.99961f:.99991f;
                }else if(v->tone==0||v->tone==4){
                    // The bow brightens with pressure. Two sections drift independently.
                    v->mod+=686000;v->slow+=47977;
                    float vibrato=headSin(v->mod),pressure=headSin(v->slow);
                    v->phase+=(int)(v->rate*.0026f*vibrato*v->attack);
                    float color=(v->tone==4?4.6f:5.9f)+1.35f*v->hue+.68f*pressure;
                    float l=waveAt(8,color,(v->phase>>8)*(1.f/65536));
                    float r=waveAt(8,color,(v->second>>8)*(1.f/65536));
                    v->noise=v->noise*1664525u+1013904223u;
                    float scrape=((v->noise>>16)-32768.f)*(.00000036f+.00000052f*(1-v->attack));
                    body=(.57f*l+.57f*r+.18f*a+.16f*c+.10f*octave+scrape)*(1+.10f*pressure);
                    side=.36f*(l-r)+.12f*(a-b);
                }else if(v->tone==2||v->tone==6){
                    v->slow+=32007;
                    float sweep=headSin(v->slow);
                    body=.51f*a+.48f*b+.24f*c+(.22f+.15f*v->hue+.11f*sweep)*octave;
                    body+=(.12f+.08f*sweep+.06f*v->hue)*headSin(3*v->second);
                    side+=.13f*headSin(2*v->second);
                }else{
                    body=.71f*a+(.31f+.21f*v->hue)*octave+.22f*c+v->strike*(.22f*b+.23f*headSin(4*v->phase));
                    v->strike*=.99954f;
                }
                v->attack+=v->step;if(v->attack>1)v->attack=1;
                side*=v->width;
                float amp=gain*v->decay*v->attack;
                v->decay*=tail;
                v->oldL*=.985f;v->oldR*=.985f;
                v->lastL=amp*(body*(1-pan)+side)+v->oldL;
                v->lastR=amp*(body*(1+pan)-side)+v->oldR;
                out[i][0]+=v->lastL;out[i][1]+=v->lastR;
            }
        }
        r->gain+=slew*n;
    }
}
