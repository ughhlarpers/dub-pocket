// Tables are built before audio starts. The refill path only interpolates.
#include "extra_waves.h"
static float shapes[24][9][257],cycleSine[257];
#include "voices.inc"
// Harmonic spectra for bowed ensemble, struck glass, drawbars and tape keys.
// Phase is periodic and all expensive synthesis happens before playback.
static void layerTables(void){
    for(int k=0;k<=8;k++){
        float b=k*.125f;
        for(int i=0;i<256;i++){
            float t=i*.0245436926f,a=sinf(t),o=sinf(2*t),f=sinf(3*t);
            float bowed=a;
            for(int h=2;h<=12;h++)bowed+=sinf(h*t+.11f*h)*powf(.58f+.39f*b,h-1)/h;
            cycleSine[i]=a;
            shapes[12][k][i]=.71f*a+.15f*o+.12f*b*sinf(4*t);
            shapes[13][k][i]=.58f*a+.27f*o+.19f*f+b*(.22f*sinf(4*t)+.15f*sinf(5*t)+.1f*sinf(6*t)+.07f*sinf(8*t));
            shapes[14][k][i]=.66f*a+.18f*o+b*(.25f*f-.15f*sinf(5*t)+.11f*sinf(7*t)-.075f*sinf(9*t));
            shapes[15][k][i]=.66f*a+.14f*sinf(2*t+.6f)+b*(.28f*f+.14f*sinf(4*t)+.12f*sinf(6*t)+.06f*sinf(8*t));
            shapes[8][k][i]=.62f*bowed;
            shapes[9][k][i]=.53f*sinf(t+(.2f+1.55f*b)*sinf(3*t))+.2f*a+.14f*sinf(5*t);
            shapes[10][k][i]=.52f*a+.23f*o+.18f*f+b*(.14f*sinf(4*t)+.09f*sinf(6*t)+.08f*sinf(8*t));
            shapes[11][k][i]=.57f*a+.20f*sinf(2*t+.45f)+(.04f+.21f*b)*f+.09f*b*sinf(7*t);
        }
        cycleSine[256]=0;
        for(int w=8;w<16;w++)shapes[w][k][256]=shapes[w][k][0];
    }
}
static void prepareWaves(void){
    static int ready;
    if(!ready){makeWaves(shapes);extraWaves(shapes+4);layerTables();stageTables();ready=1;}
}
void initPatch(Patch *s,int lane,int wave){
    if((unsigned)wave>=24)wave=0;
    if(wave>=16){stagePatch(s,lane,wave);return;}
    if(wave>=12&&wave<16){
        static const Patch voices[]={{1,12,47,3,84,69},{1,13,56,14,57,54},{1,14,54,1,56,74},{1,15,46,68,98,80}};
        *s=voices[wave-12];
        if(lane==2){s->color=31;s->attack=2;s->decay=45;}
        return;
    }
    if(wave>=8&&wave<12){
        static const Patch layers[]={{1,8,52,47,96,17},{1,9,20,2,78,84},{1,10,52,9,68,32},{1,11,37,4,86,73}};
        *s=layers[wave-8];
        if(lane==2){s->attack=3;s->decay=41;s->color/=2;}
        return;
    }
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
static void oscStart(Voice *v,const Patch *s,int lane,int note,float velocity){
    v->oscillator=s->wave+1;
    v->delta=440.f*256.f/SR*exp2f((note-69)/12.f);
    v->waveColor=.08f*s->color;
    v->waveSweep=s->sweep*.01f;
    float time=.16f+s->decay*s->decay*(lane==2?.00013f:.00037f);
    float attack=.002f+s->attack*s->attack*.00005f;
    if(s->wave>=12){
        v->hit=fminf(1.4f,velocity);v->strike=1.f;v->pressure=s->sweep*.01f;
        v->modPhase=(note*71)&255;
        float speed=s->wave==15?.097f:s->wave==13?5.18f:s->wave==12?3.73f:1.7f;
        v->modRate=256.f/SR*(speed+.007f*(note%11));
        v->shadeMax=fminf(1,7.5f/v->delta);
        if(s->wave>=16)stageStart(v,s->wave,note,lane==3,&time);
        else if(lane==3){
            time*=s->wave==15?2.65f:s->wave==12?1.56f:1.18f;
            v->gain*=s->wave==15?1.23f:1.13f;
            v->phase2=(note*13)&255;v->phase3=(note*29)&255;
        }
    }else if(s->wave>=8&&lane==3){
        time*=s->wave==8?1.7f:1.25f;
        v->phase2=(float)((note*41)%256);v->phase3=(float)((note*17)%256);
        v->gain*=1.16f;
    }
    v->sample=(Sample){.frames=(int)((time+attack)*SR),.rate=SR,.channels=1};
    v->attackStep=1.f/(SR*attack);
    v->releaseGain=1;v->releaseMultiplier=expf(-5.7f/(time*SR));
    v->gain*=lane==2?1.04f:.78f;
}
#include "expression.inc"
static inline void oscSample(Voice *v,const Patch *s,float *l,float *r){
    v->waveColor+=.003f*(.08f*s->color-v->waveColor);
    if(v->oscillator>=13){express(v,s,l,r);return;}
    float color=v->waveColor+v->waveSweep*(8-v->waveColor);
    float a=waveAt(v->oscillator-1,color,v->phase);
    *l=*r=a;
    if(v->mixLane==3){
        float b=waveAt(v->oscillator-1,color,v->phase2);
        if(v->oscillator>=9){
            int w=v->oscillator-1;
            float spread=w==8?.0051f:w==9?.0018f:w==10?.0024f:.0036f;
            float c=waveAt(w,color*.82f,v->phase3);
            *l=.64f*a+.38f*b+.06f*c;*r=.64f*a+.06f*b+.38f*c;
            v->phase2+=v->delta*(1.f+spread);
            v->phase3+=v->delta*(w==9?2.006f:1.f-spread*.81f);
            if(v->phase2>=256)v->phase2-=256;
            while(v->phase3>=256)v->phase3-=256;
        }else{
        *l=.82f*a+.18f*b;*r=.25f*a+.75f*b;
        v->phase2+=v->delta*1.004f;
        if(v->phase2>=256)v->phase2-=256;
    }
    }
    v->phase+=v->delta;
    if(v->phase>=256)v->phase-=256;
    v->waveSweep*=v->oscillator==10?.99973f:v->oscillator==12?.99982f:.99943f;
}
