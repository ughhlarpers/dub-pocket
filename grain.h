#pragma once
#include "audio.h"
#include <stdlib.h>

enum { GRAIN_RAW, GRAIN_DOUBLE, GRAIN_QUAD, GRAIN_HOLD };

// Bake one mono clip on the editing side. No live mixer work or source edits.
// Four grains overlap. Two complementary smoothstep pairs sum to unity.
static inline Sample grainBake(Sample src,int mode){
    if(!src.pcm||src.channels!=1||src.rate!=SR||src.frames<128||src.frames>8*SR||
       mode<GRAIN_DOUBLE||mode>GRAIN_HOLD)return (Sample){0};
    int length=mode==GRAIN_HOLD?4*SR:src.frames*(mode==GRAIN_DOUBLE?2:4);
    if(length>8*SR)length=8*SR;
    int16_t *out=malloc(length*sizeof *out);
    if(!out)return (Sample){0};
    int hop=mode==GRAIN_HOLD?1024:768;
    if(hop*4>src.frames)hop=src.frames/4;
    int window=4*hop,span=src.frames-window;
    uint16_t weights[2048];
    for(int i=0;i<2*hop;i++){
        float x=i/(2.f*hop);
        weights[i]=(int)(16384.f*x*x*(3-2*x)+.5f);
    }
    int from[4]={0},peak=0;
    unsigned seed=0x2172b6u;
    int edge=length/5<SR/32?length/5:SR/32;
    for(int base=-3*hop;base<length;base+=hop){
        seed=1664525u*seed+1013904223u;
        int radius=mode==GRAIN_HOLD?hop:hop/8;
        int jitter=(int)((seed>>16)%(2*radius+1))-radius;
        int center=mode==GRAIN_HOLD?span/2:(int)((int64_t)(base+2*hop)*span/length);
        int start=center+jitter;
        from[3]=from[2];from[2]=from[1];from[1]=from[0];
        from[0]=start<0?0:start>span?span:start;
        if(base<0)continue;
        for(int j=0;j<hop&&base+j<length;j++){
            int a=weights[j],b=weights[hop+j];
            int total=src.pcm[from[0]+j]*a+src.pcm[from[1]+hop+j]*b+
                src.pcm[from[2]+2*hop+j]*(16384-a)+src.pcm[from[3]+3*hop+j]*(16384-b);
            int sample=total/32768,at=base+j;
            if(at<edge)sample=sample*at/edge;
            if(length-1-at<edge)sample=sample*(length-1-at)/edge;
            out[at]=(int16_t)sample;
            if(abs(sample)>peak)peak=abs(sample);
        }
    }
    // Quiet centers can lose level when grains overlap. Leave very quiet
    // room noise and existing hot transients alone. Limit boost to 3x.
    if(peak>=768&&peak<16800){
        int gain=16800*4096/peak;
        if(gain>3*4096)gain=3*4096;
        for(int i=0;i<length;i++)out[i]=(int16_t)(out[i]*gain/4096);
    }
    return (Sample){out,length,SR,1,0,0,NULL,{0},0};
}
