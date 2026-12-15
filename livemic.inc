#include <malloc.h>
#include "livevox.h"
static LiveVox voc;
static VoxReader reader;
static int16_t *micRing,liveInput[BLOCK];
static int liveBars=1,formantDrag,wordOn;
enum { MIC_RING=16384 };
static void endLive(void){
    LightLock_Lock(&lock);
    int16_t *mem=micRing;micRing=NULL;
    const int16_t *phrase=voc.speech.pcm;
    wordOn=0;voc.source=0;voc.writing=0;voc.speech=(Sample){0};
    LightLock_Unlock(&lock);
    free((void*)phrase);
    if(mem){MICU_StopSampling();micExit();free(mem);}
}
static void liveHook(APT_HookType type,void *unused){
    (void)unused;
    if(type==APTHOOK_ONSUSPEND||type==APTHOOK_ONSLEEP||type==APTHOOK_ONEXIT)endLive();
}
static void resetLiveInput(void){
    int style=voc.style,level=voc.level,stack=voc.stack,formant=voc.formant;
    initLiveVox(&voc);voc.style=style;voc.level=level;voc.stack=stack;voc.formant=formant;
}
static int beginLive(void){
    int16_t *mem=memalign(4096,4096+2*MIC_RING);
    if(!mem)return 0;
    memset(mem,0,4096+2*MIC_RING);
    if(R_FAILED(micInit((u8*)mem,4096+2*MIC_RING))){free(mem);return 0;}
    if(R_FAILED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED,MICU_SAMPLE_RATE_32730,0,MIC_RING*2,true))){
        micExit();free(mem);return 0;
    }
    resetLiveInput();
    reader=(VoxReader){0};
    LightLock_Lock(&lock);micRing=mem;LightLock_Unlock(&lock);
    return 1;
}
