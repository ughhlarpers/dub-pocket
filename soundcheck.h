#pragma once
#include "audio.h"
// Side A plays the unmodified packs. Cue the next song on a bar boundary.
// The shortened entries add up to 1800.001 s before the recording tail.
enum { SOUND_SONGS=8 };
static const char *const soundBank[SOUND_SONGS]={
    "Afterimage-118","Relay-Keys-120","Reprise-122","No-Vacancy-124",
    "Undertow-128","Rotor-140","Signal-Mix-132","Tracking-070"
};
static const int soundBars[SOUND_SONGS]={104,84,116,92,124,140,132,88};
static inline void soundMoves(SetRun *s){
    Engine *e=&s->engine;
    if(!e->trackIndex||e->step<0||s->index>=SOUND_SONGS)return;
    int bar=e->sectionBar,j=e->step&15;
    for(int i=0;i<e->trackIndex-1;i++)bar+=s->song.sections[i].bars;
    if(s->ready&&!s->hold&&bar>=soundBars[s->index]-1)s->jump=1;
    if(bar%16==11&&j>=12&&j<15)e->throwD=1;
    if(bar%16==7&&j>=10&&j<15)e->throwR=1;
}
