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
    v->tag=tag;
}
static void liveVoxBlock(LiveVox *v,Engine *e,const Project *p,float bus[][2],int n,int edge){
    voxTune(v,e,p);
    int16_t wet[SPAN*2];
    for(int i=0;i<n;i++){
        float x=v->left>0?*v->input++/32768.f:0;
        if(v->left>0)v->left--;
        v->dc+=.015f*(x-v->dc);x-=v->dc;
        v->meter=fmaxf(fabsf(x),v->meter*.9996f);
        v->power+=(fabsf(x)-v->power)*(fabsf(x)>v->power?.012f:.0008f);
        float gate=fminf(1,fmaxf(0,(v->power-.0018f)*250));
        x*=gate*fminf(4,.115f/(.018f+v->power));
        float y=.5f*(v->last+v->now);
        if((v->odd^=1)){
            float carrier=0;
            for(int k=0;k<5;k++){
                v->rate[k]+=.008f*(v->goal[k]-v->rate[k]);
                float t=v->phase[k]+v->rate[k];if(t>=1)t-=1;
                v->phase[k]=t;
                float saw=t-.5f,dt=v->rate[k];
                // Round the discontinuity over two samples to soften aliasing.
                if(t<dt){float u=t/dt-1;saw+=.5f*u*u;}
                if(t>1-dt){float u=(t-1)/dt+1;saw-=.5f*u*u;}
                carrier+=v->style==2?(t<.38f?.62f:-.38f):saw;
            }
            float in=.25f*(x+2*v->x1+v->x2),sum=0;
            for(int j=0;j<12;j++){
                VoxBand *f=&v->band[j];
                float a=f->b*(in-v->in2)+f->c*f->a1+f->d*f->a2;
                float b=f->b*(carrier-v->osc2)+f->c*f->b1+f->d*f->b2;
                f->a2=f->a1;f->a1=a;f->b2=f->b1;f->b1=b;
                f->env+=(fabsf(a)-f->env)*(fabsf(a)>f->env?.032f:.0026f);
                sum+=f->env*b*(1+.14f*j);
            }
            v->in2=v->in1;v->in1=in;v->osc2=v->osc1;v->osc1=carrier;
            v->last=v->now;v->now=sum;y=v->last;
        }
        v->x2=v->x1;v->x1=x;
        v->body+=.32f*(x-v->body);
        v->gain+=.003f*(v->level*.01f-v->gain);
        y=v->gain*((v->style==0?1.34f:3.35f)*y+.46f*(x-v->body)+(v->style==0?1.52f:.48f)*x);
        y=y/(1+1.65f*fabsf(y));
        bus[i][0]+=y;bus[i][1]+=y;
        wet[2*i]=wet[2*i+1]=(int16_t)(32767*y);
    }
    rememberMix(&v->past,wet,n,edge?0:-1,e->playing?p->bpm:0);
}
