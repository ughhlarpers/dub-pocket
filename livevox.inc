// Audio thread only. No service calls or file writes. One input stream per device.
#include "livevox.h"
void initLiveVox(LiveVox *v){
    memset(v,0,sizeof *v);
    v->level=75;
    static const int hz[]={150,230,340,490,690,950,1290,1730,2310,3100,4180,5600};
    for(int j=0;j<12;j++){
        float w=12.5663706f*hz[j]/SR,a=.23f*sinf(w);
        v->band[j]=(VoxBand){.b=a/(1+a),.c=2*cosf(w)/(1+a),.d=(a-1)/(1+a)};
    }
}
// Elastic read head absorbs the small clock difference and late buffer refills.
// Leave one sample for interpolation. Re-prime after a complete underrun.
void readVoxRing(VoxReader *r,const int16_t *src,int size,int end,int16_t *out,int n){
    int have=(end-r->pos+size)%size;
    if(have>5*n){r->pos=(end+size-2*n)%size;have=2*n;r->frac=0;}
    if(!r->ready&&have>=2*n)r->ready=1;
    float speed=1.f+fmaxf(-.003f,fminf(.003f,(have-2*n)*.00002f));
    for(int i=0;i<n;i++){
        if(!r->ready||have<3){r->ready=0;r->tail*=.95f;}
        else{
            int next=(r->pos+1)%size;
            r->tail=src[r->pos]+r->frac*(src[next]-src[r->pos]);
            r->frac+=speed;
            int step=(int)r->frac;r->frac-=step;
            r->pos=(r->pos+step)%size;have-=step;
        }
        out[i]=(int16_t)r->tail;
    }
}
// Pitch of voiced input at SR/8. Prefer the first strong match over subharmonics.
// Unvoiced consonants keep the last pitch and use the direct high band.
static void voxPitch(LiveVox *v){
    float best=.64f;
    int period=0,rising=0;
    for(int lag=3;lag<=54;lag++){
        float dot=0,power=.0001f;
        for(int i=0;i<72;i++){
            float x=v->history[(v->cursor+i)&127],y=v->history[(v->cursor+i+lag)&127];
            dot+=x*y;power+=x*x+y*y;
        }
        float score=2*dot/power;
        if(score<0)rising=1;
        if(rising&&lag>=6&&score>best){best=score;period=lag;}
        if(period&&score<best-.10f)break;
    }
    if(period)v->pitch=2.f/(8*period);
}
static void voxLead(LiveVox *v){
    int nearest=0;
    float best=1e9f,lead=v->goal[0];
    if(v->pitch>0)for(int i=0;i<v->count;i++){
        float f=v->goal[i];
        while(f>v->pitch*1.414214f)f*=.5f;
        while(f<v->pitch*.707107f)f*=2;
        float dist=fabsf(f-v->pitch)/(f+v->pitch);
        if(fabsf(f-v->lead)<f*.01f)dist-=.012f;
        if(dist<best){best=dist;lead=f;nearest=i;}
    }
    v->lead=lead;
    for(int k=0;k<2;k++)v->answer[k]=v->goal[(nearest+k+1)%v->count];
    for(int k=0;k<3;k++){
        float ratio=v->pitch>0?(k?v->answer[k-1]:lead)/v->pitch:1;
        while(ratio>1.56f)ratio*=.5f;
        while(ratio<.76f)ratio*=2;
        v->ratio[k]=ratio;
        if(!v->speed[k])v->speed[k]=ratio;
    }
}
// Two overlapping read heads per sung part. A silent head wraps while the
// other carries the sound. Never wait for the tracker to output consonants.
static float harmonyRead(const LiveVox *v,float phase){
    float d=48+phase*1760;
    int i=(v->write-(int)d)&2047;
    return v->raw[i]+(d-(int)d)*(v->raw[(i-1)&2047]-v->raw[i]);
}
static float harmonyPart(LiveVox *v,int k){
    v->speed[k]+=.0019f*(v->ratio[k]-v->speed[k]);
    float t=v->grain[k]+(1-v->speed[k])/1760;
    if(t<0)t+=1;
    if(t>=1)t-=1;
    v->grain[k]=t;
    float w=1-fabsf(2*t-1);
    w=w*w*(3-2*w);
    return w*harmonyRead(v,t)+(1-w)*harmonyRead(v,t<.5f?t+.5f:t-.5f);
}
static float choirTap(const LiveVox *v,float delay){
    int d=(int)delay,j=(v->write-d)&1023;
    return v->delay[j]+(delay-d)*(v->delay[(j-1)&1023]-v->delay[j]);
}
static void voxTune(LiveVox *v,Engine *e,const Project *p){
    int scene=sceneHarmony(e,p),ch=harmony(e,p);
    int code=p->moodOn&&!scene?moodAt(p,e->step<0?0:e->moodBar,e->step<0?0:e->step):0;
    int cycle=p->chordCycleOn&&!scene?(e->step<0?p->chordPath[0]:e->cycleDegree):-1;
    int tag=1+p->key+12*(ch+3*(p->ninth+3*(cycle+1+8*(code+71*v->style))));
    if(tag==v->tag)return;
    int notes[5],count=p->ninth==1?5:3;
    if(code){
        int prev[5],num=e->ledCount;
        memcpy(prev,e->led,sizeof prev);
        count=leadChord(e,p->key,code,notes);
        memcpy(e->led,prev,sizeof prev);e->ledCount=num;
    }else for(int i=0;i<count;i++){
        int offset=cycle<0?((int[]){0,5,7})[ch]+((int[]){0,3,7,10,ch==2?13:14})[i]:scaleSemitone(cycle+2*i);
        if(cycle>=0&&offset>16)offset-=12;
        notes[i]=60+p->key+offset-(cycle>=0&&p->key>6?12:0);
    }
    for(int i=0;i<5;i++){
        int note=notes[i%count]-(v->style==1?12:0);
        v->goal[i]=880.f/SR*exp2f((note-69+.025f*(i-2))/12.f);
        if(!v->tag)v->rate[i]=v->goal[i];
    }
    v->count=count;
    voxLead(v);
    v->tag=tag;
}
// The UI owns a snapshot of the speech sample. Read it only while attached.
// Words advance once a beat. Hold stretches one vowel over each bar.
static float speechAt(const Sample *s,float at){
    int i=(int)at;
    if(i<0||i+1>=s->frames)return 0;
    int a=s->pcm[i*s->channels],b=s->pcm[(i+1)*s->channels];
    return (a+(at-i)*(b-a))/32768.f;
}
static float singWord(LiveVox *v,int bpm){
    const Sample *s=&v->speech;
    if(!v->bar||!s->words||s->words->count<1)return 0;
    int len=v->source==2?SR*240/bpm:SR*60/bpm;
    if(v->time>=len){
        v->time=0;v->syllable++;
    }
    int t=v->time++;
    if(v->syllable>=(v->source==2?1:4))return 0;
    unsigned j=(v->bar-1)*(v->source==2?1u:4u)+v->syllable;
    WordSpan const *w=&s->words->span[j%s->words->count];
    int size=w->end-w->start;
    if(size<2)return 0;
    if(v->source==1){
        int duration=(int)fminf(len*.98f,size*.94f*SR/s->rate);
        if(t>=duration)return 0;
        return speechAt(s,w->start+t*(float)(size-1)/duration)*fminf(1,fminf(t/65.f,(duration-t)/220.f));
    }
    float center=w->start+size*(.29f+.12f*t/len);
    float span=fminf(size*.53f,3050.f*s->rate/SR);
    float u=v->window/3050.f;
    if(++v->window==3050)v->window=0;
    float f=1-fabsf(2*u-1);f=f*f*(3-2*f);
    float a=speechAt(s,center+u*span),b=speechAt(s,center+(u<.5f?u+.5f:u-.5f)*span);
    return (b+(a-b)*f)*fminf(1,fminf(t/5600.f,(len-t)/6800.f));
}
// Commit only a complete pass. A cancelled overdub leaves the old gesture intact.
void armVocalRide(LiveVox *v,const Project *p){
    v->owner=p->activePattern;v->points=v->finished=0;v->writing=1;
    v->draft=(VocalRide){.on=1,.bars=p->bars};
}
static void vocalMotion(LiveVox *v,Project *p,int step,int sub){
    int slot=p->activePattern,at=step*BREATH_POINTS+sub;
    VocalRide *r=&p->vocalRide[slot];
    if(v->writing&&(v->owner!=slot||v->draft.bars!=p->bars))v->writing=0;
    if(v->writing==1&&at==0)v->writing=2;
    if(v->writing==2){
        if(at==v->points){
            v->draft.point[at]=(uint8_t)(17*v->stack+v->formant+8);
            if(++v->points==16*p->bars*BREATH_POINTS){
                *r=v->draft;v->writing=0;v->finished=1;
            }
        }else if(at!=v->points-1)v->writing=0;
    }
    if(!v->writing&&r->on&&r->bars){
        int value=r->point[at%(16*r->bars*BREATH_POINTS)];
        v->stack=value/17;v->formant=value%17-8;
    }
}
// A soft voiced layer follows the sung envelope. Paired singers diverge
// by a few cents, with alternate tones placed on opposite sides.
static void choirVoices(LiveVox *v,float gate){
    float strength=fminf(1.f,v->power*29)*gate;
    v->hallLevel+=(strength-v->hallLevel)*(strength>v->hallLevel?.002f:.00076f);
    float left=0,right=0;
    for(int j=0;j<6;j++){
        float target=v->goal[j/2]*(j&1?1.006f:.994f);
        if(!v->hallRate[j])v->hallRate[j]=target;
        v->hallRate[j]+=.003f*(target-v->hallRate[j]);
        float phase=v->hallPhase[j]+v->hallRate[j];
        if(phase>=1)phase-=1;
        v->hallPhase[j]=phase;
        int t=(int)(phase*256);
        float voice=cycleSine[t&255]+(.54f+.08f*v->shift)*cycleSine[(2*t)&255]
                   +.36f*cycleSine[(3*t)&255]+(.12f+.04f*v->shift)*cycleSine[(5*t)&255];
        if(j&1)right+=voice;else left+=voice;
    }
    v->hallL=left*v->hallLevel;v->hallR=right*v->hallLevel;
}
static void liveVoxBlock(LiveVox *v,Engine *e,const Project *p,float bus[][2],int n,int edge){
    if(!e->playing)v->writing=0;
    voxTune(v,e,p);
    if(v->source){
        if(!e->playing)v->bar=0;
        if(edge){v->bar++;v->time=v->syllable=v->window=0;}
    }
    int16_t wet[SPAN*2];
    for(int i=0;i<n;i++){
        float x=v->source?singWord(v,p->bpm):v->left>0?*v->input++/32768.f:0;
        if(v->left>0)v->left--;
        v->dc+=.021f*(x-v->dc);x-=v->dc;
        v->meter=fmaxf(fabsf(x),v->meter*.9996f);
        v->power+=(fabsf(x)-v->power)*(fabsf(x)>v->power?.012f:.0008f);
        float gate=fminf(1,fmaxf(0,(v->power-.0018f)*250));
        x*=gate*fminf(4,.115f/(.018f+v->power));
        if(v->stack){
            v->lp+=.19f*(x-v->lp);v->lp2+=.19f*(v->lp-v->lp2);
            if(!(++v->clock&7)){
                v->history[v->cursor]=v->lp2;v->cursor=(v->cursor+1)&127;
                if(!(v->clock&511)&&v->power>.004f){voxPitch(v);voxLead(v);}
                v->clock&=511;
            }
        }
        float y=.5f*(v->last+v->now);
        if((v->odd^=1)){
            if(v->width>.0001f||v->stack==3)choirVoices(v,gate);
            float carrier=0;
            // Lead, two answering chord tones, then an octave and four detuned doubles.
            float lead=v->lead;
            for(int k=0;k<8;k++){
                float target=v->stack?(k==0?lead:k==3?lead*.5f:k==4?lead*1.006f:
                    k==5?v->goal[0]*.994f:k==6?v->goal[1]*1.008f:k==7?v->goal[2]*.992f:v->answer[k-1]):v->goal[k%5];
                float weight=!v->stack?(k<5):k==0?1.55f:v->stack==1?0:k<3?1.f:v->stack==2?0:k==3?.72f:.56f;
                v->amp[k]+=.004f*(weight-v->amp[k]);
                if(v->amp[k]<.0001f)continue;
                if(!v->rate[k])v->rate[k]=target;
                v->rate[k]+=.003f*(target-v->rate[k]);
                float t=v->phase[k]+v->rate[k];if(t>=1)t-=1;
                v->phase[k]=t;
                float saw=t-.5f,dt=v->rate[k];
                // Round the discontinuity over two samples to soften aliasing.
                if(t<dt){float u=t/dt-1;saw+=.5f*u*u;}
                if(t>1-dt){float u=(t-1)/dt+1;saw-=.5f*u*u;}
                carrier+=v->amp[k]*(v->style==2?(t<.38f?.62f:-.38f):saw);
            }
            float in=.25f*(x+2*v->x1+v->x2),sum=0;
            float raw=in;in-=.69f*v->lastInput;v->lastInput=raw;
            for(int j=0;j<12;j++){
                VoxBand *f=&v->band[j];
                float a=f->b*(in-v->in2)+f->c*f->a1+f->d*f->a2;
                float b=f->b*(carrier-v->osc2)+f->c*f->b1+f->d*f->b2;
                f->a2=f->a1;f->a1=a;f->b2=f->b1;f->b1=b;
                f->env+=(fabsf(a)-f->env)*(fabsf(a)>f->env?.032f:.0026f);
            }
            // Each analysis band is roughly a third of an octave apart.
            v->shift+=.003f*(v->formant*.25f-v->shift);
            for(int j=0;j<12;j++){
                float pos=j-v->shift;
                if(pos<0)pos=0;
                if(pos>11)pos=11;
                int k=(int)pos;
                float env=v->band[k].env;
                if(k<11)env+=(pos-k)*(v->band[k+1].env-env);
                sum+=env*v->band[j].b1*(j<2?.47f:1.12f+.21f*j);
            }
            v->in2=v->in1;v->in1=in;v->osc2=v->osc1;v->osc1=carrier;
            v->last=v->now;v->now=sum;y=v->last;
        }
        v->x2=v->x1;v->x1=x;
        v->body+=.32f*(x-v->body);
        v->gain+=.003f*(v->level*.01f-v->gain);
        v->blend+=.002f*((v->stack!=0)-v->blend);
        v->width+=.001f*((v->stack==3)-v->width);
        float tone=v->style==0?1.34f:3.35f,dry=v->style==0?1.52f:.48f;
        v->ensemble+=.002f*((v->stack>=2)-v->ensemble);
        v->raw[v->write]=x;
        float human=0,side=0;
        if(v->blend>.0001f){
            human=.36f*harmonyPart(v,0);
            if(v->ensemble>.0001f){
                float a=harmonyPart(v,1),b=harmonyPart(v,2);
                human+=.46f*v->ensemble*(a+b);
                side=.51f*v->width*(a-b)*v->gain;
            }
        }
        // Keep the lead and consonants up front. Remove the low buildup from doubles.
        v->lowVoice+=.053f*(human-v->lowVoice);
        float synth=v->style==0?.28f+.54f*v->ensemble:1.38f;
        float direct=1.62f-.49f*v->ensemble;
        y=v->gain*((tone+(synth-tone)*v->blend)*y+.91f*(x-v->body)+(dry+(direct-dry)*v->blend)*x+
            (human-.78f*v->lowVoice)*v->blend);
        if(v->width>.0001f){
            float amount=v->width*v->gain*(v->source==2?.092f:.049f);
            y+=amount*(v->hallL+v->hallR);
            side+=amount*.76f*(v->hallL-v->hallR);
        }
        v->delay[v->write&1023]=y;
        if(v->width>.0001f){
            v->lfo+=.34f/SR;if(v->lfo>=1)v->lfo-=1;
            float sweep=fabsf(v->lfo-.5f)*128;
            float l=choirTap(v,365+sweep),r=choirTap(v,752-sweep);
            side+=.28f*v->width*(l-r);
            y+=v->width*(.20f*(l+r)-.17f*y);
        }
        v->write=(v->write+1)&2047;
        for(int ch=0;ch<2;ch++){
            float z=y+(ch?-side:side);
            z=z/(1+1.65f*fabsf(z));
            bus[i][ch]+=z;
            wet[2*i+ch]=(int16_t)(32767*z);
        }
    }
    rememberMix(&v->past,wet,n,edge?0:-1,e->playing?p->bpm:0);
}
