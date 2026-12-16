// Phase units are table samples. No allocations, random calls or trig in the mixer.
static inline float cycleAt(float phase){
    int i=(int)phase;
    return cycleSine[i]+(phase-i)*(cycleSine[i+1]-cycleSine[i]);
}
static inline float wrapped(float x){
    while(x>=256.f)x-=256.f;
    while(x<0)x+=256.f;
    return x;
}
static inline void express(Voice *v,const Patch *s,float *left,float *right){
    const int w=v->oscillator-1,stereo=v->mixLane==3;
    v->pressure+=.0014f*(s->sweep*.01f-v->pressure);
    float depth=v->pressure,hit=v->hit,env=v->strike,d=v->delta;
    float lfo=cycleAt(v->modPhase),color=v->waveColor*v->shadeMax;
    float a,b,c,l,r;
    v->modPhase=wrapped(v->modPhase+v->modRate);
    if(w>=16){
#include "stage_voices.inc"
    }else if(w==12){
        // Tine and pickup. An inharmonic hammer transient decays into a round fundamental.
        float bite=(.12f+env*hit*hit*depth)*color*6.2f;
        a=waveAt(w,color,wrapped(v->phase+bite*cycleAt(v->phase4)));
        b=cycleAt(v->phase2)*(.1f+.16f*env*hit);
        l=(a+b)*(1+.16f*lfo*depth);r=(a+b)*(1-.16f*lfo*depth);
        v->phase4=wrapped(v->phase4+d*3.011f);
        v->phase2=wrapped(v->phase2+d*2.003f);
        v->strike*=.99972f;
    }else if(w==13){
        // Free reeds: delayed vibrato, two ranks beating around a centered reed.
        float air=depth*(1-env);
        d*=1+.0046f*lfo*air;
        float bright=fminf(8,color*(.58f+.49f*hit)+1.2f*lfo*air+1.2f*env);
        bright=fmaxf(0,bright);
        a=waveAt(w,bright,v->phase);
        b=waveAt(w,bright*.74f,v->phase2);
        c=waveAt(w,bright*.88f,v->phase3);
        float push=.88f+.13f*lfo*air;
        l=push*(.62f*a+.37f*b+.08f*c);r=push*(.62f*a+.08f*b+.37f*c);
        v->phase2=wrapped(v->phase2+d*1.0064f);v->phase3=wrapped(v->phase3+d*.9947f);
        v->strike*=.99948f;
    }else if(w==14){
        // Paired strings. A short pitch bend and a high, rapidly damped pick partial.
        d*=1+.018f*env*depth*hit;
        float pick=env*hit*depth;
        a=waveAt(w,fminf(8,color*(.35f+.62f*v->releaseGain)+pick*3),v->phase);
        b=waveAt(w,color*.65f,v->phase2);
        c=cycleAt(v->phase4)*pick*.3f;
        l=.78f*a+.25f*b+c;r=.53f*a+.51f*b+.7f*c;
        v->phase2=wrapped(v->phase2+d*.9965f);v->phase4=wrapped(v->phase4+d*5.031f);
        v->strike*=.9987f;
    }else{
        // Slow independent rank drift, changing spectral balance and an octave halo.
        float drift=lfo*depth;
        a=waveAt(w,color,v->phase);
        b=waveAt(w,fminf(8,color*(1+.59f*drift)),v->phase2);
        c=waveAt(w,fminf(8,color*(1-.59f*drift)),v->phase3);
        float high=cycleAt(v->phase4)*(.11f+.1f*drift);
        l=.5f*a+.46f*b+.11f*c+high;r=.5f*a+.11f*b+.46f*c+high;
        v->phase2=wrapped(v->phase2+d*(1.0022f+.0046f*depth+.0019f*drift));
        v->phase3=wrapped(v->phase3+d*(.998f-.0041f*depth+.0016f*drift));
        v->phase4=wrapped(v->phase4+d*(2.001f+.003f*drift));
    }
    if(v->strike<.000001f)v->strike=0;
    v->phase=wrapped(v->phase+d);
    if(!stereo)l=r=.5f*(l+r);
    *left=l;*right=r;
}
