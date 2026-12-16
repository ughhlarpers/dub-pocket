// Win32 adapter for the recorder stress test only. Not part of the 3DS build.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#define RESET_ONESHOT 0
#define U64_MAX UINT64_MAX
typedef HANDLE Thread;
typedef struct { SRWLOCK lock; CONDITION_VARIABLE cv; int ready; } LightEvent;
static void LightEvent_Init(LightEvent *e,int mode){
    (void)mode;InitializeSRWLock(&e->lock);InitializeConditionVariable(&e->cv);e->ready=0;
}
static void LightEvent_Signal(LightEvent *e){
    AcquireSRWLockExclusive(&e->lock);e->ready=1;WakeConditionVariable(&e->cv);ReleaseSRWLockExclusive(&e->lock);
}
static void LightEvent_WaitTimeout(LightEvent *e,uint64_t ns){
    AcquireSRWLockExclusive(&e->lock);
    if(!e->ready)SleepConditionVariableSRW(&e->cv,&e->lock,(DWORD)(ns/1000000),0);
    e->ready=0;ReleaseSRWLockExclusive(&e->lock);
}
typedef struct {void (*fn)(void*);void *arg;} Worker;
static DWORD WINAPI runWorker(void *arg){
    Worker w=*(Worker*)arg;free(arg);w.fn(w.arg);return 0;
}
static Thread threadCreate(void(*fn)(void*),void *arg,int size,int priority,int cpu,int detached){
    (void)size;(void)priority;(void)cpu;(void)detached;
    Worker *w=malloc(sizeof *w);if(!w)return NULL;*w=(Worker){fn,arg};
    HANDLE h=CreateThread(NULL,0,runWorker,w,0,NULL);if(!h)free(w);return h;
}
static int threadJoin(Thread t,uint64_t timeout){return WaitForSingleObject(t,timeout?INFINITE:0)!=WAIT_OBJECT_0;}
static void threadFree(Thread t){CloseHandle(t);}
