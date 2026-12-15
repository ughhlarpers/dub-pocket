#include "audio.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "flite.h"
extern cst_voice *register_cmu_us_kal16(const char *);
extern cst_voice *register_cmu_us_slt(const char *);
extern cst_voice *register_cmu_us_awb(const char *);
static cst_voice *voices[3];
// Keep the source articulation and add a quiet, band-limited breath that follows the syllables.
typedef struct {
    float body,soft,breathLow,breathHigh,envelope;
    float bodyRate,softRate,lowRate,highRate,attack,release;
    unsigned seed;
} Whisper;
static float pole(float hz,int rate){return 1-expf(-6.2831853f*hz/rate);}
static Whisper whisperInit(int rate){
    return (Whisper){.bodyRate=pole(1750,rate),.softRate=pole(3900,rate),
        .lowRate=pole(360,rate),.highRate=pole(1800,rate),
        .attack=1-expf(-1.f/(rate*.008f)),.release=1-expf(-1.f/(rate*.038f)),.seed=98765};
}
static float softWhisper(Whisper *w,float x,float *air){
    w->body+=w->bodyRate*(x-w->body);
    w->soft+=w->softRate*(x-w->soft);
    float level=fabsf(w->body);
    w->envelope+=(level-w->envelope)*(level>w->envelope?w->attack:w->release);
    w->seed=w->seed*1664525u+1013904223u;
    float noise=(w->seed>>8)/8388608.f-1;
    w->breathHigh+=w->highRate*(noise-w->breathHigh);
    w->breathLow+=w->lowRate*(w->breathHigh-w->breathLow);
    *air=w->envelope*(w->breathHigh-w->breathLow);
    return .74f*w->body+.26f*w->soft;
}
int makeSpeech(const char *phrase,int id,int mode,Sample *s){
    static int initialized=0;
    if(!initialized){flite_init();initialized=1;}
    if(!voices[id])voices[id]=id==0?register_cmu_us_kal16(NULL):id==1?register_cmu_us_slt(NULL):register_cmu_us_awb(NULL);
    cst_voice *speaker=voices[id];
    int whisper=mode==1;
    if(!speaker)return 0;
    feat_set_float(speaker->features,"int_f0_target_mean",mode==0?(id==1?136:86):(id==1?176:id==2?115:108));
    feat_set_float(speaker->features,"duration_stretch",whisper?1.07f:1.02f);
    cst_utterance *utt=flite_synth_text(phrase,speaker);
    if(!utt)return 0;
    cst_wave *w=utt_wave(utt);
    if(!w||!w->num_samples){delete_utterance(utt);return 0;}
    cst_relation *words=utt_relation(utt,"Word");
    int capacity=0;
    for(cst_item *word=words?relation_head(words):NULL;word;word=item_next(word))capacity++;
    int frames=w->num_samples,rate=w->sample_rate,layers=whisper?2:1;
    // Keep the timing table and PCM together so queued voices share their lifetime.
    size_t pcmBytes=(size_t)frames*layers*sizeof(int16_t);
    size_t offset=(pcmBytes+_Alignof(WordMap)-1)&~(size_t)(_Alignof(WordMap)-1);
    int16_t *out=malloc(offset+sizeof(WordMap)+capacity*sizeof(WordSpan));
    if(!out){delete_utterance(utt);return 0;}
    WordMap *map=(WordMap*)((char*)out+offset);map->count=0;
    int begin=0,end=0;
    for(cst_item *word=words?relation_head(words):NULL;word;word=item_next(word)){
        cst_item *node=item_as(word,"SylStructure");
        cst_item *first=node?item_daughter(node):NULL,*last=node?item_last_daughter(node):NULL;
        cst_item *a=first?item_daughter(first):NULL,*b=last?item_last_daughter(last):NULL;
        if(!a||!b)continue;
        cst_item *previous=item_prev(item_as(a,"Segment"));
        int from=previous?lroundf(item_feat_float(previous,"end")*rate):0;
        int to=lroundf(item_feat_float(item_as(b,"Segment"),"end")*rate);
        if(to>frames)to=frames;
        if(from<0||to<=from)continue;
        WordSpan *entry=&map->span[map->count++];entry->start=begin=from;entry->end=end=to;
        snprintf(entry->label,sizeof(entry->label),"%s",item_name(word));
    }
    Whisper breath=whisperInit(rate);
    float peak=1,dc=0,body=0;
    for(int t=0;t<frames;t++){
        float x=w->samples[t]/32768.f;
        float air=0;
        float y=whisper?softWhisper(&breath,x,&air):x;
        if(!whisper){
            dc+=.022f*(x-dc);
            body+=.42f*(x-dc-body);
            y=x-dc+.16f*(x-dc-body);
            y=y/(1+1.1f*fabsf(y));
        }
        out[t*layers]=(int16_t)(fminf(.99f,fmaxf(-.99f,y))*32767);
        if(whisper)out[2*t+1]=(int16_t)(32767*air);
        peak=fmaxf(peak,fabsf(out[t*layers]+.40f*air*32767));
    }
    float gain=whisper?fminf(2.f,15900.f/peak):fminf(4.f,24800.f/peak);
    for(int t=0;t<frames*layers;t++)out[t]=(int16_t)fminf(32767,fmaxf(-32768,gain*out[t]));
    delete_utterance(utt);*s=(Sample){out,frames,mode==0?rate*88/100:rate,layers,begin,end,map,{0},0};return 1;
}

