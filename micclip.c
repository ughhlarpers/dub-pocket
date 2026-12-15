#include "micclip.h"
#include <3ds.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

enum {MAX_FRAMES=8*SR, SHARED_BYTES=(MAX_FRAMES*2+4+4095)&~4095};

static void peaks(MicClip *clip,int first,int last,int length){
    if(length<1)return;
    int peak=0;
    for(int i=first;i<last;i++){
        int amplitude=abs((int)clip->pcm[i])>>7;
        if(amplitude>255)amplitude=255;
        int bin=(int)((unsigned)i*MIC_BINS/length);
        if(bin>=MIC_BINS)bin=MIC_BINS-1;
        if(amplitude>clip->peaks[bin])clip->peaks[bin]=(uint8_t)amplitude;
        if(amplitude>peak)peak=amplitude;
    }
    clip->level=peak;
}
static void readOffset(MicClip *clip){
    u32 offset=micGetLastSampleOffset()/2;
    if(offset>MAX_FRAMES)offset=MAX_FRAMES;
    if((int)offset>clip->frames){
        peaks(clip,clip->frames,offset,MAX_FRAMES);
        clip->frames=offset;
    }
}
int startMicrophone(MicClip *clip){
    if(clip->recording)return 0;
    u8 *memory=memalign(0x1000,SHARED_BYTES);
    if(!memory)return 0;
    memset(memory,0,SHARED_BYTES);
    if(R_FAILED(micInit(memory,SHARED_BYTES))){free(memory);return 0;}
    if(R_FAILED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED,MICU_SAMPLE_RATE_32730,0,MAX_FRAMES*2,false))){
        micExit();free(memory);return 0;
    }
    free(clip->pcm);*clip=(MicClip){0};
    clip->pcm=(int16_t*)memory;clip->recording=1;return 1;
}
void stopMicrophone(MicClip *clip){
    if(!clip->recording)return;
    readOffset(clip);MICU_StopSampling();readOffset(clip);micExit();
    clip->recording=0;clip->first=0;clip->last=clip->frames;
    memset(clip->peaks,0,sizeof(clip->peaks));peaks(clip,0,clip->frames,clip->frames);
}
int updateMicrophone(MicClip *clip){
    if(!clip->recording)return 0;
    readOffset(clip);
    bool sampling=true;Result result=MICU_IsSampling(&sampling);
    if(R_FAILED(result)||!sampling||clip->frames>=MAX_FRAMES){
        stopMicrophone(clip);return 1;
    }
    return 0;
}
void closeMicrophone(MicClip *clip){
    stopMicrophone(clip);free(clip->pcm);*clip=(MicClip){0};
}
Sample trimmedMic(const MicClip *clip){
    int frames=clip->last-clip->first;
    if(clip->recording||!clip->pcm||clip->first<0||clip->last>clip->frames||frames<1)return (Sample){0};
    int16_t *copy=malloc((size_t)frames*2);
    if(!copy)return (Sample){0};
    memcpy(copy,clip->pcm+clip->first,(size_t)frames*2);
    // A one-millisecond edge fade avoids clicks at arbitrary stylus trim points.
    int edge=frames/2<32?frames/2:32;
    for(int i=0;i<edge;i++){copy[i]=(int)copy[i]*i/edge;copy[frames-1-i]=(int)copy[frames-1-i]*i/edge;}
    return (Sample){copy,frames,SR,1,0,0,NULL,{0},0};
}
