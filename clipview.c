#include "clipview.h"
#include <stdlib.h>
#include <string.h>

void analyzeClip(const Sample *s,ClipView *view){
    memset(view,0,sizeof(*view));view->lastEnd=1000;
    if(!s->pcm||s->frames<=0||s->rate<100)return;
    // Ten-millisecond windows; imported material is limited to eight seconds.
    enum {WINDOWS=820};int level[WINDOWS]={0},peak[CLIP_COLUMNS]={0};
    int window=(s->rate+99)/100,n=(s->frames+window-1)/window;
    if(n>WINDOWS)return;
    int loudest=0,maxPeak=1;
    for(int i=0;i<s->frames;i++){
        int amp=0;
        for(int ch=0;ch<s->channels;ch++)amp+=abs((int)s->pcm[i*s->channels+ch]);
        amp/=s->channels;level[i/window]+=amp;
        int bin=(int)((int64_t)i*CLIP_COLUMNS/s->frames);
        if(amp>peak[bin])peak[bin]=amp;
        if(amp>maxPeak)maxPeak=amp;
    }
    for(int i=0;i<CLIP_COLUMNS;i++)view->peak[i]=(uint8_t)(peak[i]*255/maxPeak);
    for(int i=0;i<n;i++){
        int length=s->frames-i*window;if(length>window)length=window;
        level[i]/=length;if(level[i]>loudest)loudest=level[i];
    }
    if(loudest<32)return;
    int threshold=loudest/12;if(threshold<32)threshold=32;
    int last=n-1;while(last>=0&&level[last]<threshold)last--;
    if(last<0)return;
    int quiet=0,begin=0;
    for(int i=last;i>=0;i--){
        if(level[i]<threshold){quiet++;continue;}
        if(quiet>=7){begin=i+quiet;view->hasGap=1;break;}
        quiet=0;
    }
    if(!view->hasGap)return;
    view->lastStart=(int)((int64_t)begin*window*1000/s->frames);
    int end=(last+2)*window;if(end>s->frames)end=s->frames;
    view->lastEnd=(int)((int64_t)end*1000/s->frames);
}
