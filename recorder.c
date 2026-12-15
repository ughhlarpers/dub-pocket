#include "recorder.h"
#include <stdlib.h>
#include <string.h>

// The SD thread can wait on I/O while the high-priority mixer continues filling NDSP.
static void spool(void *arg){
    Recorder *r=arg;r->ok=0;
    for(;;){
        int state=atomic_load(&r->state);
        int first=atomic_load(&r->consumed),end=atomic_load(&r->produced);
        int pending=end-first;
        if(state==TAKE_END&&!pending)break;
        if(pending<TAKE_BATCH&&state!=TAKE_END){
            LightEvent_WaitTimeout(&r->wake,250000000);continue;
        }
        int index=first&(TAKE_BUFFER-1),count=TAKE_BUFFER-index;
        if(count>pending)count=pending;
        if(count>TAKE_BATCH)count=TAKE_BATCH;
        if(!appendTakeFile(&r->disk,r->ring+2*index,count))goto failed;
        atomic_store(&r->consumed,first+count);
    }
    if(!r->tailReady){
        r->project.breath=effectiveBreath(&r->tail,&r->project);
        holdTailPad(&r->tail,&r->project);
        setRepeatReady(&r->tail,0);
        r->tail.playing=0;r->tail.writeMotion=0;
        render(&r->tail,&r->project,r->tailPCM,TAIL);
        // Ease out over the final half second, even if the last throw is still ringing.
        const int fade=SR/2;
        for(int i=0;i<fade;i++){
            float x=i/(float)(fade-1),gain=1-x*x*(3-2*x);
            for(int c=0;c<2;c++)r->tailPCM[2*(TAIL-fade+i)+c]*=gain;
        }
        r->tailReady=1;
    }
    if(!r->tailSent){
        if(!appendTakeFile(&r->disk,r->tailPCM,TAIL))goto failed;
        r->tailSent=1;
    }
    if(!commitTakeFile(&r->disk))goto failed;
    r->ok=1;return;
failed:
    closeTakeFile(&r->disk);atomic_store(&r->ioFailed,1);
}
int beginRecorder(Recorder *r,const char *dir,const char *title,int bpm){
    if(atomic_load(&r->state)!=TAKE_IDLE||r->worker)return 0;
    if(!r->ring)r->ring=malloc(TAKE_BUFFER*4);
    if(!r->tailPCM)r->tailPCM=malloc(TAIL*4);
    if(!r->ring||!r->tailPCM||!openTakeFile(&r->disk,dir,title,bpm))return 0;
    r->ok=r->stalled=r->tailSent=r->tailReady=r->maxBuffered=0;
    atomic_store(&r->state,TAKE_STARTING);atomic_store(&r->produced,0);
    atomic_store(&r->consumed,0);atomic_store(&r->ioFailed,0);
    LightEvent_Init(&r->wake,RESET_ONESHOT);
    r->worker=threadCreate(spool,r,65536,0x34,-2,false);
    if(!r->worker){
        closeTakeFile(&r->disk);remove(r->disk.wav.partial);atomic_store(&r->state,TAKE_IDLE);return 0;
    }
    atomic_store(&r->state,TAKE_LIVE);return 1;
}
// Called under the synth lock, precisely between two complete mix blocks.
void stopRecorder(Recorder *r,const Engine *synth,const Project *p){
    if(atomic_load(&r->state)!=TAKE_LIVE)return;
    r->tail=*synth;r->project=*p;
    atomic_store(&r->state,TAKE_END);LightEvent_Signal(&r->wake);
}
void checkRecorderRoom(Recorder *r,const Engine *synth,const Project *p,int frames){
    if(atomic_load(&r->state)!=TAKE_LIVE)return;
    int end=atomic_load(&r->produced);
    if(end+frames-atomic_load(&r->consumed)>TAKE_BUFFER||atomic_load(&r->ioFailed)){
        r->stalled=1;stopRecorder(r,synth,p);
    }else if(end+frames>TAKE_LIMIT)stopRecorder(r,synth,p);
}
void feedRecorder(Recorder *r,const int16_t *pcm,int frames){
    if(atomic_load(&r->state)!=TAKE_LIVE)return;
    int end=atomic_load(&r->produced),index=end&(TAKE_BUFFER-1),first=TAKE_BUFFER-index;
    if(first>frames)first=frames;
    memcpy(r->ring+2*index,pcm,first*4);
    if(first<frames)memcpy(r->ring,pcm+2*first,(frames-first)*4);
    int buffered=end+frames-atomic_load(&r->consumed);
    if(buffered>r->maxBuffered)r->maxBuffered=buffered;
    atomic_store(&r->produced,end+frames);
    if(end/TAKE_BATCH!=(end+frames)/TAKE_BATCH)LightEvent_Signal(&r->wake);
}
int retryRecorder(Recorder *r){
    if(atomic_load(&r->state)!=TAKE_RETRY||r->worker||!resumeTakeFile(&r->disk))return 0;
    atomic_store(&r->ioFailed,0);atomic_store(&r->state,TAKE_END);
    r->worker=threadCreate(spool,r,65536,0x34,-2,false);
    if(!r->worker){closeTakeFile(&r->disk);atomic_store(&r->state,TAKE_RETRY);return 0;}
    return 1;
}
int collectRecorder(Recorder *r,int wait){
    if(!r->worker||atomic_load(&r->state)!=TAKE_END||threadJoin(r->worker,wait?U64_MAX:0)!=0)return 0;
    threadFree(r->worker);r->worker=NULL;
    atomic_store(&r->state,r->ok?TAKE_IDLE:TAKE_RETRY);return r->ok?1:-1;
}
void freeRecorder(Recorder *r){
    closeTakeFile(&r->disk);free(r->ring);free(r->tailPCM);
}
