// Tables are built before audio starts. The refill path only interpolates.
#include "extra_waves.h"
static float shapes[8][9][257];
static void prepareWaves(void){
    static int ready;
    if(!ready){makeWaves(shapes);extraWaves(shapes+4);ready=1;}
}
void initPatch(Patch *s,int lane,int wave){
    *s=(Patch){1,wave,((int[]){45,65,46,60,35,57,64,55})[wave],lane==2?2:wave==2?53:8,
               lane==2?43:wave==2?92:50,wave==0?72:46};
}
static inline float waveAt(int wave,float color,float phase){
    int i=(int)phase,k=(int)color;
    if(k>7)k=7;
    const float *a=shapes[wave][k],*b=shapes[wave][k+1];
    float f=phase-i,u=a[i]+f*(a[i+1]-a[i]),v=b[i]+f*(b[i+1]-b[i]);
    return u+(color-k)*(v-u);
}
float oscShape(int wave,int color,float phase){
    prepareWaves();return waveAt(wave,.08f*color,phase);
}
static void oscStart(Voice *v,const Patch *s,int lane,int note){
    v->oscillator=s->wave+1;
    v->delta=440.f*256.f/SR*exp2f((note-69)/12.f);
    v->waveColor=.08f*s->color;
    v->waveSweep=s->sweep*.01f;
    float time=.16f+s->decay*s->decay*(lane==2?.00013f:.00037f);
    float attack=.002f+s->attack*s->attack*.00005f;
    v->sample=(Sample){.frames=(int)((time+attack)*SR),.rate=SR,.channels=1};
    v->attackStep=1.f/(SR*attack);
    v->releaseGain=1;v->releaseMultiplier=expf(-5.7f/(time*SR));
    v->gain*=lane==2?1.04f:.78f;
}
static inline void oscSample(Voice *v,const Project *p,float *l,float *r){
    const Patch *s=p->synth+v->mixLane-2;
    v->waveColor+=.003f*(.08f*s->color-v->waveColor);
    float color=v->waveColor+v->waveSweep*(8-v->waveColor);
    float a=waveAt(v->oscillator-1,color,v->phase);
    *l=*r=a;
    if(v->mixLane==3){
        float b=waveAt(v->oscillator-1,color,v->phase2);
        *l=.82f*a+.18f*b;*r=.25f*a+.75f*b;
        v->phase2+=v->delta*1.004f;
        if(v->phase2>=256)v->phase2-=256;
    }
    v->phase+=v->delta;
    if(v->phase>=256)v->phase-=256;
    v->waveSweep*=.99943f;
}
