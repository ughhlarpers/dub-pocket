#pragma once
#include "audio.h"

// Each ball's first landing is its offset. Gaps differ by at most one step.
static inline Gravity gravityStart(const Project *p,int bar){
    return (Gravity){{4,2,3,1},{2,4,1,15},15,1,p->activePattern,bar};
}
static inline int gravityLands(const Gravity *g,int ball,int step){
    int j=(step+16-g->offset[ball])&15;
    int n=g->count[ball];
    return (g->enabled&(1<<ball))&&((j*n)&15)<n;
}
// Only fill unreserved rests. A collision always resolves to one voice.
static inline int gravityBall(const Gravity *g,const Project *p,int at){
    int b=at/16,j=at&15,bit=1<<j,k=g->slot;
    if(k!=p->activePattern||b>=p->bars||(g->bar&&b+1!=g->bar)||(p->lock&2)||
       ((p->grid[b][1]|p->composer[k].pinned[b][1])&bit)||p->rule[k][1][at])return -1;
    for(int i=3;i>=0;i--)if(gravityLands(g,i,j))return i;
    return -1;
}
static inline int gravityDrum(int ball){
    return ((const int[]){1,5,3,2})[ball];
}
static inline int gravityLevel(int ball,int step){
    return ((const int[]){75,88,62,58})[ball]+((step&3)?0:6);
}
static inline int gravityCommit(const Gravity *g,Project *p,int write){
    int hits=0;
    for(int at=0;at<p->bars*16;at++){
        int i=gravityBall(g,p,at);
        if(i<0)continue;
        hits++;
        if(!write)continue;
        int b=at/16,bit=1<<(at&15),k=g->slot;
        p->grid[b][1]|=bit;
        p->accent[b][1]&=~bit;
        p->chop[1][at]=0;
        p->percHit[k][at]=gravityDrum(i);
        p->shape[k][1][at]=(StepShape){gravityLevel(i,at),0};
    }
    return hits;
}
