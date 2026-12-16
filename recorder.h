#pragma once
#include <3ds.h>
#include <stdatomic.h>
#include "takefile.h"

// Only the NDSP producer writes produced; the SD worker acknowledges committed frames.
enum {TAKE_IDLE,TAKE_STARTING,TAKE_LIVE,TAKE_END,TAKE_RETRY};
enum {TAKE_BUFFER=1<<18,TAKE_BATCH=8192,TAKE_LIMIT=SR*3600};
typedef struct {
    atomic_int state,produced,consumed,ioFailed;
    LightEvent wake;
    Thread worker;
    TakeFile disk;
    int16_t *ring,*tailPCM;
    Engine tail;
    Project project;
    int tailReady,tailSent,ok,stalled,maxBuffered;
} Recorder;
int prepareRecorder(Recorder *r,const char *dir,const char *title,int bpm);
void startPreparedRecorder(Recorder *r);
int beginRecorder(Recorder *r,const char *dir,const char *title,int bpm);
void stopRecorder(Recorder *r,const Engine *synth,const Project *p);
void checkRecorderRoom(Recorder *r,const Engine *synth,const Project *p,int frames);
void feedRecorder(Recorder *r,const int16_t *pcm,int frames);
int retryRecorder(Recorder *r);
int collectRecorder(Recorder *r,int wait);
void freeRecorder(Recorder *r);
