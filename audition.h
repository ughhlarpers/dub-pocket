#ifndef DUB_AUDITION_H
#define DUB_AUDITION_H
#include "pack.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    char dir[64],title[20];
    int bpm,seconds;
} PackEntry;
static inline int packCompare(const PackEntry *a,const PackEntry *b,int mode){
    int diff=mode==1?a->bpm-b->bpm:mode==2?a->seconds-b->seconds:0;
    if(!diff)diff=strcmp(a->title,b->title);
    return diff?diff:strcmp(a->dir,b->dir);
}
// A separate engine keeps transport, loaded samples, undo and live FX intact.
typedef struct { Project song; Engine engine; } Audition;
static inline Audition *openAuditionCancellable(const char *path,SpeechLoader speech,PreviewCancel cancel,char reason[80]){
    reason[0]=0;
    if(cancel&&cancel())return NULL;
    Audition *a=calloc(1,sizeof(*a));
    if(!a){strcpy(reason,"Low memory / preview unavailable");return NULL;}
    if(!previewPackCancellable(path,&a->song,a->engine.own,speech,cancel,reason)){free(a);return NULL;}
    if(cancel&&cancel()){
        for(int i=0;i<5;i++)free((void*)a->engine.own[i].pcm);
        free(a);return NULL;
    }
    startTrack(&a->engine,&a->song);
    if(cancel&&cancel()){
        for(int i=0;i<5;i++)free((void*)a->engine.own[i].pcm);
        free(a);return NULL;
    }
    return a;
}
static inline Audition *openAudition(const char *path,SpeechLoader speech,char reason[80]){
    return openAuditionCancellable(path,speech,NULL,reason);
}
static inline void closeAudition(Audition *a){
    if(!a)return;
    for(int i=0;i<5;i++)free((void*)a->engine.own[i].pcm);
    free(a);
}
typedef struct { int sample[2],switching; } PreviewEdge;
// Fade from the previous output without mixing two engines on the audio core.
static inline void previewEdge(PreviewEdge *edge,int16_t *out,int frames){
    if(edge->switching){
        int n=frames<192?frames:192;
        for(int i=0;i<n;i++)for(int ch=0;ch<2;ch++)
            out[i*2+ch]=(int16_t)((edge->sample[ch]*(n-i)+out[i*2+ch]*i)/n);
        edge->switching=0;
    }
    for(int ch=0;ch<2;ch++)edge->sample[ch]=out[2*frames-2+ch];
}
#endif
