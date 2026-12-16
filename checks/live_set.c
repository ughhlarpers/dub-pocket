#include "rack.h"
#include "pack.h"
#include "audition.h"
#include "recorder.h"
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
static Recorder tape;
static SetRun gig;
#include "soundcheck.h"
#define SONGS SOUND_SONGS
static void load(const char *root,int n,Project *p,Sample *samples){
    char path[512],message[80];
    snprintf(path,sizeof path,"%s/Song-%s-00001",root,soundBank[n]);
    if(!previewPack(path,p,samples,makeSpeech,message)){fprintf(stderr,"%s: %s\n",path,message);exit(2);}
}
static void discardSamples(Sample *a){
    for(int i=0;i<5;i++){free((void*)a[i].pcm);a[i]=(Sample){0};}
}
// Stall the consumer until the producer is four seconds ahead. The production
// append, resume, commit and thread protocol are unchanged.
static int stalls,failOnce,pauseWriter;
static int diskWrite(TakeFile *t,const int16_t *pcm,int frames){
    while(pauseWriter&&atomic_load(&tape.state)==TAKE_LIVE)Sleep(1);
    if(failOnce==1||(failOnce==2&&pcm==tape.tailPCM)){failOnce=0;return 0;}
    if(stalls<3&&t->frames>=(120+stalls*700)*SR){
        while(atomic_load(&tape.state)==TAKE_LIVE&&atomic_load(&tape.produced)-t->frames<4*SR)Sleep(1);
        stalls++;
    }
    return appendTakeFile(t,pcm,frames);
}
#define appendTakeFile diskWrite
#include "recorder.c"
#undef appendTakeFile
static int16_t pcm[512];
static Panel ui;
static unsigned char fb[400*240*3];
static int framesDrawn;
static void paint(void){
    Engine *e=&gig.engine;
    ui.p=gig.song;ui.page=SET_PAGE;ui.recording=1;ui.setIndex=gig.index;ui.setCount=gig.count;
    ui.setReady=gig.ready;ui.setEcho=gig.echo;ui.setJump=gig.jump;
    ui.trackIndex=e->trackIndex;ui.sectionBar=e->sectionBar;
    ui.step=e->step;ui.playing=e->playing;ui.bar=e->step/16;ui.pass=e->pass;
    ui.moodBar=e->moodBar;ui.seconds=atomic_load(&tape.produced)/SR;
    ui.liveNext=e->throwD;ui.liveNow=e->throwR;
    ui.bufferMs=(int)(1000LL*(atomic_load(&tape.produced)-atomic_load(&tape.consumed))/SR);
    memcpy(ui.peak,e->peak,sizeof ui.peak);
    memmove(ui.echo,ui.echo+1,63*sizeof(float));ui.echo[63]=e->echo;
    for(int i=0;i<96;i++)ui.scope[i]=pcm[i*4];
    drawTop(fb,&ui);drawBottom(fb,&ui);framesDrawn++;
}
static void preload(const char *root){
    if(gig.index+1<(int)SONGS){
        load(root,gig.index+1,&gig.next,gig.incoming);gig.ready=1;
        snprintf(ui.setNext,sizeof ui.setNext,"%.19s",gig.next.songName);
    }else ui.setNext[0]=0;
}
// Exercise error paths outside the music take. Never depend on real disk load.
static void faults(void){
    static Project p;
    starter(&p);resetEngine(&gig.engine);
    for(int i=0;i<512;i++)pcm[i]=(int16_t)(i-256);
    for(int pass=0;pass<3;pass++){
        pauseWriter=pass==0;
        failOnce=pass==1?1:pass==2?2:0;
        assert(beginRecorder(&tape,".","Fault",120));
        int target=pass==0?TAKE_BUFFER:2*TAKE_BATCH;
        for(int i=0;i<target;i+=256)feedRecorder(&tape,pcm,256);
        if(!pass){
            checkRecorderRoom(&tape,&gig.engine,&p,256);
            assert(tape.stalled&&atomic_load(&tape.state)==TAKE_END);
            feedRecorder(&tape,pcm,256);
        }else stopRecorder(&tape,&gig.engine,&p);
        if(pass){
            assert(collectRecorder(&tape,1)==-1);
            assert(atomic_load(&tape.state)==TAKE_RETRY&&retryRecorder(&tape));
        }
        assert(collectRecorder(&tape,1)==1);
        assert(tape.disk.frames==target+tape.tailReady&&atomic_load(&tape.consumed)==target);
        FILE *f=fopen(tape.disk.wav.final,"rb");assert(f);
        assert(!fseek(f,44,SEEK_SET));
        int16_t readback[512];
        for(int i=0;i<target;i+=256){
            assert(fread(readback,4,256,f)==256&&!memcmp(readback,pcm,sizeof pcm));
        }
        for(int i=0;i<tape.tailReady;i++)assert(fread(readback,4,1,f)==1&&!memcmp(readback,tape.tailPCM+2*i,4));
        assert(fgetc(f)==EOF);fclose(f);
        printf("PASS %s / %d body frames, verified tail %d\n",pass==0?"buffer exhaustion":pass==1?"write failure retry":"tail retry",target,tape.tailReady);
    }
    freeRecorder(&tape);
}
int main(int argc,char **argv){
    assert(argc>=2);
    static Project first;Sample sounds[5]={0};
    if(argc>2&&!strcmp(argv[2],"faults")){faults();return 0;}
    const int total=1800*SR;
    load(argv[1],0,&first,sounds);
    assert(prepareRecorder(&tape,".","Side A",118));
    feedRecorder(&tape,pcm,256);assert(!atomic_load(&tape.produced));
    beginSet(&gig,&first,sounds,SONGS);
    startPreparedRecorder(&tape);
    preload(argv[1]);
    FILE *reference=fopen("mix.pcm","wb");assert(reference);
    int at=0,hits=0,wet=0,slips=0,echoes=0,blocks=0;
    double next=0;
    ULONGLONG start=GetTickCount64();
    printf("0 %s\n",gig.song.songName);fflush(stdout);
    Engine *e=&gig.engine;
    while(at<total){
        int first=!at||gig.landed;
        if(gig.landed){
            printf("boundary error %.3f frames / ",at-next);fflush(stdout);assert(fabs(at-next)<258);
            printf("%d %s / %.3f sec / peak queue %.3f sec\n",at,gig.song.songName,at/(double)SR,tape.maxBuffered/(double)SR);fflush(stdout);
            discardSamples(gig.retired);gig.landed=0;preload(argv[1]);
        }
        if(first)next+=soundBars[gig.index]*240.*SR/gig.song.bpm;
        e->throwD=e->throwR=0;
        soundMoves(&gig);
        if(e->throwD||e->throwR)hits++;
        int n=total-at<256?total-at:256;
        checkRecorderRoom(&tape,e,&gig.song,n);
        assert(atomic_load(&tape.state)==TAKE_LIVE);
        renderSet(&gig,pcm,n);
        e->throwD=e->throwR=0;
        assert(e->playing);
        if(e->sweepDisplay.effect)wet++;
        if(e->repeatPlaying)slips++;
        if(e->echoOutActive)echoes++;
        assert(fwrite(pcm,4,n,reference)==n);
        feedRecorder(&tape,pcm,n);
        at+=n;blocks++;
        if((int64_t)at*30>(int64_t)framesDrawn*SR)paint();
    }
    assert(gig.index==SONGS-1&&fabs(next-total)<256&&hits&&wet&&slips&&echoes);
    assert(fclose(reference)==0);
    stopRecorder(&tape,e,&gig.song);
    assert(collectRecorder(&tape,1)==1);
    assert(!tape.stalled&&stalls==3&&atomic_load(&tape.consumed)==total&&atomic_load(&tape.produced)==total);
    assert(tape.tailReady>=TAIL&&tape.tailReady<=TAKE_TAIL_MAX&&tape.disk.frames==total+tape.tailReady);
    printf("MAIN %s / %d frames / %d tail / %d blocks / %d screen pairs / %d queue peak / %d stalls / %llu ms elapsed\n",tape.disk.name,total,tape.tailReady,blocks,framesDrawn,tape.maxBuffered,stalls,GetTickCount64()-start);
    printf("blocks with hands %d sweep %d slip %d out %d\n",hits,wet,slips,echoes);
    // The console finishes on the first block after the final downbeat.
    renderSet(&gig,pcm,256);
    assert(!e->playing);
    puts("PASS final song stops within one block");
    freeRecorder(&tape);discardSamples(e->own);return 0;
}