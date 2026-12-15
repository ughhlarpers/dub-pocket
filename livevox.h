#pragma once
#include "audio.h"
typedef struct {float b,c,d,a1,a2,b1,b2,env;} VoxBand;
typedef struct {int pos,ready;float tail,frac;} VoxReader;
typedef struct LiveVox {
    VoxBand band[12];
    float goal[5],rate[8],phase[8],power,meter,dc,gain,body,x1,x2,last,now,in1,in2,osc1,osc2;
    float history[128],delay[1024],pitch,lead,lp,lp2,shift,width,lfo;
    float amp[8],blend,answer[2],raw[2048],grain[3],ratio[3],speed[3],ensemble;
    VocalRide draft;
    int writing,owner,points,finished;
    float lastInput,lowVoice,hallPhase[6],hallRate[6],hallLevel,hallL,hallR;
    Sample speech;
    unsigned bar;
    int source,syllable,time,window;
    int stack,formant,cursor,clock,count,write;
    int odd,tag,level,style,left;
    const int16_t *input;
    MixHistory past;
} LiveVox;
void armVocalRide(LiveVox *v,const Project *p);
void initLiveVox(LiveVox *v);
void readVoxRing(VoxReader *r,const int16_t *src,int size,int end,int16_t *out,int n);
