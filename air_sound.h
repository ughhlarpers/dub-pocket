#pragma once
#include <math.h>
// Two rotating partials per voice. Reuse the quieter half of each pair.
typedef struct {float x,y,c,s;} AirPartial;
typedef struct {AirPartial a,b;float attack,env,decay,l,r;} AirVoice;
typedef struct {AirVoice v[8];float spillL,spillR;} AirSound;
static inline AirPartial airPartial(float hz,float amp){
    float phase=hz*(6.28318530718f/SR);
    return (AirPartial){amp,0,cosf(phase),sinf(phase)};
}
static inline void airStrike(AirSound *s,int head,int midi,int tone){
    float f=440.f*exp2f((midi-69)/12.f),pan=(float[]){.31f,.74f,.18f,.57f}[head];
    AirVoice *v=s->v+2*head;
    if(v[1].env<v->env)v++;
    float tail=(v->a.y+v->b.y)*v->env;
    s->spillL+=tail*v->l;s->spillR+=tail*v->r;
    float level=tone==2?.052f:.063f;
    *v=(AirVoice){airPartial(f,level),airPartial(f*(float[]){2.003f,2.756f,1.002f}[tone],
       level*(float[]){.31f,.24f,.71f}[tone]),(float[]){.018f,.004f,.00022f}[tone],
       0,(float[]){.999911f,.99996f,.999969f}[tone],1-pan,pan};
}
static inline float airRotate(AirPartial *a){
    float x=a->x*a->c-a->y*a->s;
    a->y=a->y*a->c+a->x*a->s;a->x=x;return a->y;
}
static inline void airMix(AirSound *s,float (*out)[2],int n,float gain){
    for(int j=0;j<8;j++){
        AirVoice *v=&s->v[j];
        if(!v->decay)continue;
        for(int i=0;i<n;i++){
            if(v->attack){
                v->env+=(1-v->env)*v->attack;
                if(v->env>.96f)v->attack=0;
            }else v->env*=v->decay;
            float sample=(airRotate(&v->a)+airRotate(&v->b))*v->env*gain;
            out[i][0]+=sample*v->l;out[i][1]+=sample*v->r;
        }
        if(!v->attack&&v->env<.0001f)*v=(AirVoice){0};
    }
    if(s->spillL||s->spillR){
        for(int i=0;i<n;i++){
            out[i][0]+=gain*s->spillL;out[i][1]+=gain*s->spillR;
            s->spillL*=.94f;s->spillR*=.94f;
        }
        if(fabsf(s->spillL)+fabsf(s->spillR)<.00001f)s->spillL=s->spillR=0;
    }
}
