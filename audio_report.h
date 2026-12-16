#pragma once
#include "performance.h"
#include "version.h"
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>

// Counter updates cost a few integer operations. Only the UI writes a file.
typedef struct {
    unsigned blocks,playing,recording,heavy,guard,completed,retries,stalls;
    int peakBuffered;
} AudioReport;
static inline void countAudioBlock(AudioReport *r,int playing,int recording,
                                   int load,int guard,int buffered){
    r->blocks++;
    r->playing+=!!playing;
    r->recording+=!!recording;
    r->heavy+=load>=100;
    r->guard+=!!guard;
    if(buffered>r->peakBuffered)r->peakBuffered=buffered;
}
static inline int writeAudioReport(const char *dir,char name[32],AudioReport r,
                                   Performance pf,int peak,int empty,int voices,
                                   int frames,int rate){
    char path[320];struct stat info;
    for(int n=1;n<=9999;n++){
        snprintf(name,32,"Audio-check-%04d.txt",n);
        if(snprintf(path,sizeof path,"%s/%s",dir,name)>=(int)sizeof path)return 0;
        if(!stat(path,&info))continue;
        if(errno!=ENOENT)return 0;
        FILE *f=fopen(path,"w");
        if(!f)return 0;
        const char *mode=pf.choice==2?"Full":pf.choice==1?"Lite":liteMode(&pf)?"Auto Lite":"Auto Full";
        int ok=fprintf(f,"Dub Pocket " DUB_POCKET_VERSION " / Audio check\n"
            "Model = %s\nProfile at export = %s\n"
            "Seconds rendered = %llu\nSeconds playing = %llu\nSeconds recording = %llu\n"
            "Empty queue events = %d\nPeak mix block = %d%%\nBlocks at or above budget = %u\n"
            "Guard blocks = %u\nPeak voices = %d\nSD buffer peak (ms) = %llu\n"
            "Takes saved = %u\nTake write failures = %u\nTakes ended by slow SD = %u\n",
            modelName(pf.model),mode,1ULL*r.blocks*frames/rate,1ULL*r.playing*frames/rate,
            1ULL*r.recording*frames/rate,empty,peak,r.heavy,r.guard,voices,
            1000ULL*r.peakBuffered/rate,r.completed,r.retries,r.stalls)>0;
        if(fclose(f)||!ok){remove(path);return 0;}
        return 1;
    }
    return 0;
}
