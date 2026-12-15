#pragma once
#include "audio.h"
typedef struct {float b,c,d,a1,a2,b1,b2,env;} VoxBand;
typedef struct {int pos,ready;float tail,frac;} VoxReader;
typedef struct LiveVox {
    VoxBand band[12];
    float goal[5],rate[5],phase[5],power,meter,dc,gain,body,x1,x2,last,now,in1,in2,osc1,osc2;
    int odd,tag,level,style,left;
    const int16_t *input;
    MixHistory past;
} LiveVox;
void initLiveVox(LiveVox *v);
void readVoxRing(VoxReader *r,const int16_t *src,int size,int end,int16_t *out,int n);
