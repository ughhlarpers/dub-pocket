#include <3ds.h>
#include "rack.h"
#include "audio_report.h"
#include "soundcheck.h"
#include "grain.h"
#include "guide.h"
static int lesson;
#include "recorder.h"
#include "pack.h"
#include "audition.h"
#include <dirent.h>
#include <sys/stat.h>
#include <strings.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include <stdatomic.h>

#define BASE "sdmc:/3ds/dub-pocket"
#define PROJECTS BASE "/projects"
#define EXPORTS BASE "/exports"
#define SAMPLES_DIR BASE "/samples"
#define IMPORTS BASE "/imports"
u32 __stacksize__=512*1024;
#define BLOCK 256
static Engine synth;
static MixHistory past;
static LiveRange grab;
static int jobLive,printLive;
static SetRun concert;
static int setActive,setMode,setRecord,checkConfirm;
static Recorder tape;
#define capturing (atomic_load(&tape.state)==TAKE_LIVE)
#define takePending (atomic_load(&tape.state)==TAKE_END||atomic_load(&tape.state)==TAKE_RETRY)
static Project project,history[12],jobProject;
static int housePick=-1,chordBrush=8;
static int mixEQ,lastRecall,pulseDrag=-1;
static int muteBar,muteLane,muteDrag=-1,muteOff;
static int muteHistory[12];
static int bassBrush,brush,selected,mixDrag=-1,mixPan;
static int sweepDrag,sweepArm,slipArm,slipHeld;
static int throwArm,throwLane,throwDrag;
static int oldest,histories,page,editBar,lane,dirty,framesSinceEdit;
static LightLock lock;
#include "livemic.inc"
static LightEvent refill;
static ndspWaveBuf waveBuf[4];
static Performance perf;
static int slots;
_Static_assert(CFG_MODEL_3DS==0&&CFG_MODEL_3DSXL==1&&CFG_MODEL_N3DS==2&&
    CFG_MODEL_2DS==3&&CFG_MODEL_N3DSXL==4&&CFG_MODEL_N2DSXL==5,"Update console map");

static void selectConsole(void){
    u8 model=255;bool fast=false;
    if(R_SUCCEEDED(cfguInit())){
        if(R_FAILED(CFGU_GetSystemModel(&model)))model=255;
        cfguExit();
    }
    int hint=-1;
    if(model>5&&R_SUCCEEDED(APT_CheckNew3DS(&fast)))hint=fast;
    perf=detectProfile(model,hint);
    slots=queueDepth(&perf);
    osSetSpeedupEnable(perf.fast);
}
static int16_t *buffers;
static int running,jobType,jobOK;
static Sample printed,incomingPrint;
static Sample vocalBank,vocInputCopy,vocResult;
static int vocStyle,vocWet=70,vocMic,vocPieces,vocConfirm;
static int renderStyle,renderWet,renderMajor,renderCount;
static char vocName[48];
static int vocMajor(const Project *p){return p->moodOn&&p->changes[0]>35;}
static int printFrom,printBars=1,printSource,printLength,printTempo,jobFrom,jobBars;
static char printName[48];
static ClipView printView;
static int mixPct,mixPeak,queueEmpty,maxVoices;
static AudioReport report;
static AlbumBook albumBook,albumHistory[8];static int albumHistoryCount;
static int packCount,packSelected,packOrder,repaint=2;
static PackEntry packList[128];
static Audition *listening;
static PreviewEdge edge;
static int albumPage,albumSelected,pickShelf;
static AlbumPlan jobAlbum;
static Project *jobSongs;
static char albumMessage[80];
static atomic_int jobTrack,jobPercent,jobCancel;

static Thread audioThread,writer,voiceWorker;
static Project voiceRequest;
static Sample generatedVoice;
static int wordPage;
static void checkpoint(void);
static void discard(Sample *s);
static void tell(const char *s);
static void synthesizePhrase(void *arg){
    (void)arg;makeSpeech(voiceRequest.phrase,voiceRequest.speaker,voiceRequest.whisper,&generatedVoice);
}
static void finishVoice(int wait){
    if(!voiceWorker||threadJoin(voiceWorker,wait?U64_MAX:0)!=0)return;
    if(writer||takePending)return;
    LightLock_Lock(&lock);
    if(takePending){LightLock_Unlock(&lock);return;}
    Sample retired={0};
    if(generatedVoice.frames){
        checkpoint();if(strcmp(project.phrase,voiceRequest.phrase)){project.echoWord=LAST_WORD;wordPage=0;}
        strcpy(project.phrase,voiceRequest.phrase);project.vocalFile[0]=0;project.layerBpm=0;
        if(voiceRequest.whisper!=1)synth.breathWrite=BREATH_IDLE;
        project.whisper=voiceRequest.whisper;project.speaker=voiceRequest.speaker;
        retired=synth.own[4];
        if(retired.pcm)for(int j=0;j<24;j++)
            if(synth.voice[j].sample.pcm==retired.pcm)synth.voice[j]=(Voice){0};
        synth.own[4]=generatedVoice;generatedVoice=(Sample){0};
        playLane(&synth,&project,4);tell("Voice ready  /  B to fire");
    }else tell("Could not render phrase");
    LightLock_Unlock(&lock);free((void*)retired.pcm);threadFree(voiceWorker);voiceWorker=NULL;
}
static Sample jobOwn[5],audition;

static char finalName[48],status[52];
static char **files;
static int fileCount,fileIndex;
static Panel panel;
static int freshMode,chordSlot,toolsOpen;
static int16_t scope[96],stereo[2][96];
static int studioLane,studioDrag=-1,xyDrag;
static int deckHold,deckFeedback,echoOutHeld,echoArm;
static int gridDialDrag=-1,dialTouched,dialStartX,dialStartY,dialStartValue;
static int slice=1,stamp=0;
static MicClip micClip;
static int micEdge,micDrag,micLane=4,micTexture;
static ClipView clipView;static int clipEdge,clipDrag;
static unsigned randomState=767;
static void tell(const char *s){snprintf(status,sizeof(status),"%.51s",s);}
static void changed(void){dirty=1;framesSinceEdit=0;}
static void checkpoint(void){
    if(histories==12){oldest=(oldest+1)%12;histories--;}
    muteHistory[(oldest+histories)%12]=0;
    history[(oldest+histories++)%12]=project;changed();
}
static void audioWake(void *arg){(void)arg;LightEvent_Signal(&refill);}
static void mixCueBlock(int16_t *out,int count);
static void stream(void *arg){
    (void)arg;int slot=0,primed=0,wasEmpty=0;
    for(;;){
        LightLock_Lock(&lock);
        if(!running){LightLock_Unlock(&lock);return;}
        ndspWaveBuf *w=&waveBuf[slot];
        if(w->status!=NDSP_WBUF_DONE&&w->status!=NDSP_WBUF_FREE){
            LightLock_Unlock(&lock);LightEvent_WaitTimeout(&refill,5000000);continue;
        }
        int drained=0;
        if(primed>=slots){
            int empty=1;for(int i=0;i<slots;i++)if(waveBuf[i].status==NDSP_WBUF_QUEUED||waveBuf[i].status==NDSP_WBUF_PLAYING)empty=0;
            if(empty&&!wasEmpty){queueEmpty++;drained=1;}
            wasEmpty=empty;
        }else primed++;
        int16_t *out=buffers+slot*2*BLOCK;u64 mixStart=svcGetSystemTick();
        Engine *live=listening?&listening->engine:setActive?&concert.engine:&synth;
        live->film.guard=perf.stage==2;
        if(listening)render(live,&listening->song,out,BLOCK);
        else if(setActive){
            checkRecorderRoom(&tape,&concert.engine,&concert.song,BLOCK);
            int handD=live->throwD,handR=live->throwR;
            if(setRecord==2)soundMoves(&concert);
            renderSet(&concert,out,BLOCK);
            live->throwD=handD;live->throwR=handR;past.marks=0;
        }else{
        checkRecorderRoom(&tape,&synth,&project,BLOCK);
        if(micRing){
            readVoxRing(&reader,micRing,MIC_RING,micGetLastSampleOffset()/2%MIC_RING,liveInput,BLOCK);
            voc.input=liveInput;voc.left=BLOCK;synth.liveVox=&voc;
        }
        if(wordOn)synth.liveVox=&voc;
        mixCueBlock(out,BLOCK);
        synth.liveVox=NULL;
        rememberMix(&past,out,BLOCK,synth.barEdge,synth.playing?project.bpm:0);
        }
        previewEdge(&edge,out,BLOCK);
        for(int i=0;i<96;i++){
            int a=out[i*4],b=out[i*4+1];
            scope[i]=abs(a)>abs(b)?a:b;
            stereo[0][i]=a;stereo[1][i]=b;
        }
        feedRecorder(&tape,out,BLOCK);
        if(setActive&&!live->playing&&capturing)stopRecorder(&tape,live,&concert.song);
        u64 ticks=svcGetSystemTick()-mixStart;
        mixPct=(int)(100*ticks/(SYSCLOCK_ARM11*(u64)BLOCK/SR));if(mixPct>mixPeak)mixPeak=mixPct;
        int recording=capturing;
        countAudioBlock(&report,live->playing,recording,mixPct,perf.stage==2,recording?tape.maxBuffered:0);
        observeLoad(&perf,mixPct,drained);
        int voices=0;for(int i=0;i<24;i++)if(live->voice[i].pos<live->voice[i].sample.frames&&live->voice[i].fade>0)voices++;
        if(voices>maxVoices)maxVoices=voices;
        LightLock_Unlock(&lock);
        DSP_FlushDataCache(out,BLOCK*4);
        ndspChnWaveBufAdd(0,w);slot=(slot+1)%slots;
    }
}
static int reportAlbum(void *context,int track,int percent){
    (void)context;atomic_store(&jobTrack,track);atomic_store(&jobPercent,percent);return !atomic_load(&jobCancel);
}
static int reportTrack(void *context,int done,int total){
    (void)context;atomic_store(&jobPercent,(int)(100.0*done/total));return !atomic_load(&jobCancel);
}
static int writeLive(void){
    int16_t *pcm=malloc(4*grab.frames);
    if(!pcm)return 0;
    for(int at=0;at<grab.frames;){
        int n=grab.frames-at;
        if(n>1024)n=1024;
        LightLock_Lock(&lock);
        int ok=copyMix(jobLive==2?&voc.past:&past,grab,at,n,pcm+2*at);
        LightLock_Unlock(&lock);
        if(!ok){free(pcm);return 0;}
        at+=n;
        atomic_store(&jobPercent,90*at/grab.frames);
    }
    if(saveMix(SAMPLES_DIR,grab,pcm,&incomingPrint,finalName))return 1;
    free(pcm);return 0;
}
static void writeJob(void *arg){
    (void)arg;
    if(jobType==10){
        jobOK=vocode(&vocInputCopy,jobProject.key,renderMajor,renderStyle,renderWet,&vocResult,&renderCount);
        if(jobOK&&!saveVocoder(SAMPLES_DIR,&vocResult,finalName))jobOK=-1;
        free((void*)vocInputCopy.pcm);vocInputCopy=(Sample){0};
    }else if(jobType==9&&jobLive)jobOK=writeLive();
    else if(jobType==9)jobOK=printLoop(SAMPLES_DIR,jobProject,jobOwn,jobFrom,jobBars,&incomingPrint,finalName,reportTrack,NULL);
    else if(jobType==11)jobOK=exportSplitStems(EXPORTS,jobProject,jobOwn,finalName,reportTrack,NULL);
    else if(jobType==8)jobOK=exportStems(EXPORTS,jobProject,jobOwn,finalName,reportTrack,NULL);
    else if(jobType==7)jobOK=exportMidi(EXPORTS,jobProject,finalName);
    else if(jobType==6){jobOK=writeSongPack(EXPORTS,SAMPLES_DIR,&jobProject,finalName,albumMessage);}
    else if(jobType==4){
        jobOK=renderAlbum(EXPORTS,SAMPLES_DIR,&jobAlbum,jobSongs,makeSpeech,reportAlbum,NULL,finalName,albumMessage);
    }else if(jobType==3)jobOK=exportTrackProgress(EXPORTS,jobProject,jobOwn,finalName,reportTrack,NULL);
    else jobOK=exportPattern(EXPORTS,jobProject,jobOwn,jobType==5,finalName,reportTrack,NULL);
}
static void startJob(int type){
    if(writer){tell("Finishing previous WAV");return;}
    LightLock_Lock(&lock);
    if(synth.nature.writing){LightLock_Unlock(&lock);tell("Finish the bowl recording first");return;}
    if(type==9&&jobLive){
        grab=lastMix(jobLive==2?&voc.past:&past,jobBars);
        if(!grab.frames){LightLock_Unlock(&lock);tell("Play more full bars at one tempo");return;}
    }
    jobProject=project;memcpy(jobOwn,synth.own,sizeof(jobOwn));
    LightLock_Unlock(&lock);
    atomic_store(&jobCancel,0);atomic_store(&jobPercent,0);jobType=type;writer=threadCreate(writeJob,NULL,458752,0x34,-2,false);
    if(!writer){tell("WAV writer unavailable / retry");return;}
    tell(type==10?"Vocoding 16 pads / keep playing":type==9?(jobLive?"Saving live mix / keep playing":"Resampling pattern / keep playing"):(type==8||type==11)?"Rendering stems / wait for folder name":type==7?"Writing track notes to MIDI":type==3?"Rendering stereo track":type==5?"Rendering full pattern cycle":"Rendering loop");
}
static void reap(int wait){
    if(!writer||threadJoin(writer,wait?U64_MAX:0)!=0)return;
    threadFree(writer);writer=NULL;
    if(jobType==10){
        if(jobOK!=1){
            free((void*)vocResult.pcm);vocResult=(Sample){0};
            tell(jobOK<0?"Could not save chops / check SD":"No clear voice / try a louder phrase");return;
        }
        LightLock_Lock(&lock);discard(&vocalBank);vocalBank=vocResult;vocResult=(Sample){0};LightLock_Unlock(&lock);
        snprintf(vocName,sizeof vocName,"%s",finalName);
        vocPieces=renderCount;vocConfirm=0;
        tell("16 chops saved / tap pads to hear");return;
    }
    if(jobType==9){
        if(!jobOK){tell("No capture / check sound and free SD space");return;}
        LightLock_Lock(&lock);
        discard(&printed);printed=incomingPrint;incomingPrint=(Sample){0};
        LightLock_Unlock(&lock);
        snprintf(printName,sizeof printName,"%s",finalName);
        printLive=jobLive;printSource=jobFrom;printLength=jobBars;printTempo=jobLive?grab.bpm:jobProject.bpm;
        analyzeClip(&printed,&printView);
        tell(jobLive==2?"Voice saved / Chops replaces Chord / Y undo":"Ready / Chops or Pad on Chord, Layer on Voice");return;
    }
    if(jobType==4){
        free(jobSongs);jobSongs=NULL;
        tell(jobOK?finalName:atomic_load(&jobCancel)?"Album export cancelled":albumMessage);
        return;
    }
    if(!jobOK&&(jobType==8||jobType==11)&&atomic_load(&jobCancel)){
        tell("Stem export cancelled");return;
    }
    tell(jobOK?finalName:jobType==6?albumMessage:"Export failed / check SD space");
}
static void finishRecorder(int wait){
    if(atomic_load(&tape.ioFailed)&&capturing){
        LightLock_Lock(&lock);stopRecorder(&tape,setActive?&concert.engine:&synth,setActive?&concert.song:&project);LightLock_Unlock(&lock);
    }
    int result=collectRecorder(&tape,wait);
    if(result){
        LightLock_Lock(&lock);
        if(result>0){report.completed++;report.stalls+=!!tape.stalled;}
        else report.retries++;
        LightLock_Unlock(&lock);
    }
    if(result>0){
        if(tape.stalled)tell("Slow SD / saved all buffered audio");
        else tell(tape.disk.name);
    }else if(result<0)tell("Take paused / free SD space then retry Save");
}
static void record(void){
    if(writer){tell("Finishing previous WAV");return;}
    int state=atomic_load(&tape.state);
    if(state==TAKE_RETRY){
        tell(retryRecorder(&tape)?"Retrying take write":"Could not reopen take / check SD");return;
    }
    if(state==TAKE_END){tell("Finishing take and echo tail");return;}
    if(state==TAKE_LIVE){
        LightLock_Lock(&lock);stopRecorder(&tape,setActive?&concert.engine:&synth,setActive?&concert.song:&project);LightLock_Unlock(&lock);
        tell("Saving take and FX tail");return;
    }
    char title[sizeof project.songName];
    LightLock_Lock(&lock);
    memcpy(title,setActive?concert.song.songName:project.songName,sizeof title);
    int bpm=setActive?concert.song.bpm:project.bpm;
    LightLock_Unlock(&lock);
    if(beginRecorder(&tape,EXPORTS,title,bpm))tell("Recording / Select or Save take to finish");
    else tell("Recording unavailable / check SD space");
}
static void recoverTake(void){
    if(writer||capturing||takePending){tell("Finish the current audio job first");return;}
    DIR *d=opendir(EXPORTS);if(!d){tell("Could not open exports");return;}
    struct dirent *entry;int found=0;char name[48];
    while((entry=readdir(d)))if(recoverTakeFile(EXPORTS,entry->d_name,name))found++;
    closedir(d);
    if(found)snprintf(status,sizeof(status),"Recovered %d interrupted take%s",found,found==1?"":"s");
    else tell("No recoverable interrupted takes");
}
static int ruleLane=3,ruleStep,songSlot,gridMode,bassDegree=1;
static uint32_t revision;
static int shelf,airBar;
static char songNames[SONG_SLOTS][20];
static int songSeconds[SONG_SLOTS];
static int songLength(const Project *p){return (int)(240.0*trackBars(p)/p->bpm+2.5);}
static const char *songDir(int slot){
    static char path[160];
    if(slot==0)return PROJECTS;
    snprintf(path,sizeof(path),"%s/song%d",PROJECTS,slot+1);return path;
}
static int save(void){
    static Project copy;LightLock_Lock(&lock);copy=project;
    if(synth.trackIndex)switchPattern(&copy,synth.homePattern);
    if(synth.stage.mode)switchPattern(&copy,synth.stage.origin);
    LightLock_Unlock(&lock);
    copy.revision=revision+1;
    if(!saveProject(songDir(songSlot),&copy)){tell("Song save failed - check SD space");framesSinceEdit=0;return 0;}
    revision=copy.revision;LightLock_Lock(&lock);project.revision=revision;LightLock_Unlock(&lock);
    dirty=0;songSeconds[songSlot]=songLength(&copy);snprintf(songNames[songSlot],20,"%s",copy.songName);return 1;
}
static void discard(Sample *s){
    if(!s->pcm)return;
    for(int j=0;j<24;j++)if(synth.voice[j].sample.pcm==s->pcm)synth.voice[j]=(Voice){0};
    free((void*)s->pcm);*s=(Sample){0};
}
static int loadFile(const char *name,Sample *s){
    if(!*name)return 1;
    char path[320];snprintf(path,sizeof(path),"%s/%s",SAMPLES_DIR,name);return loadWav(path,s);
}
static void transport(void);
#include "cue.inc"
static void restore(Project target){
    Sample replacements[4]={0},vocal={0};int bad=0;
    int newPhrase=strcmp(target.vocalFile,project.vocalFile)||strcmp(target.phrase,project.phrase)||target.whisper!=project.whisper||target.speaker!=project.speaker||!synth.own[4].pcm;
    if(newPhrase){
        if(target.vocalFile[0]){
            if(!loadFile(target.vocalFile,&vocal))bad=1;
            else vocal.wordEnd=vocal.frames;
        }else if(!makeSpeech(target.phrase,target.speaker,target.whisper,&vocal))bad=1;
    }
    for(int l=0;l<4;l++)if(strcmp(target.file[l],project.file[l]))
        if(!loadFile(target.file[l],&replacements[l]))bad=1;
    LightLock_Lock(&lock);
    if(takePending){LightLock_Unlock(&lock);for(int l=0;l<4;l++)free((void*)replacements[l].pcm);free((void*)vocal.pcm);return;}
    for(int l=0;l<4;l++)if(strcmp(target.file[l],project.file[l])){
        discard(&synth.own[l]);synth.own[l]=replacements[l];
    }
    if(newPhrase){discard(&synth.own[4]);synth.own[4]=vocal;}
    queueLive(&synth,&project,0);stopTrack(&synth,&project);synth.soloMask=0;synth.callWrite=synth.callOwner=synth.callEnd=0;synth.rideState=synth.rideOwner=0;synth.padMotionWrite=0;memset(synth.skipPad,0,sizeof(synth.skipPad));synth.previousBass=0;project=target;synth.air.count=0;selected=0;synth.queuedPattern=0;synth.breathWrite=BREATH_IDLE;synth.writeMotion=0;editBar%=project.bars;LightLock_Unlock(&lock);
    if(bad)tell("Sample missing / check User WAVs");
}
static int songBusy(void){
    LightLock_Lock(&lock);
    int writing=synth.nature.writing;
    LightLock_Unlock(&lock);
    if(writing){tell("Finish the bowl recording first");return 1;}
    if(capturing||writer||takePending||voiceWorker){
        tell("Finish the recording or audio job first");return 1;
    }
    return 0;
}
static int emptySlot(int slot){
    if(songNames[slot][0]||slot==songSlot)return 0;
    const char *dir=songDir(slot);char path[200];struct stat st;
    for(int i=0;i<2;i++){
        snprintf(path,sizeof(path),"%s/session%d.dp",dir,i);
        if(stat(path,&st)==0||errno!=ENOENT)return 0;
    }
    return 1;
}
static int nextEmptySong(void){
    for(int slot=0;slot<SONG_SLOTS;slot++)if(emptySlot(slot))return slot;
    tell("All 32 song slots are in use");return -1;
}
static int useSong(int slot,Project *target){
    const char *dir=songDir(slot);mkdir(dir,0777);
    target->revision=revision+1;
    if(!saveProject(dir,target)){tell("Could not save this song");return 0;}
    revision=target->revision;restore(*target);
    LightLock_Lock(&lock);
    Sample own[5];memcpy(own,synth.own,sizeof own);
    int playing=synth.playing;
    past.marks=0;resetEngine(&synth);memcpy(synth.own,own,sizeof own);
    synth.playing=playing;synth.pass=1;
    LightLock_Unlock(&lock);
    songSlot=slot;shelf=slot/SONG_PAGE_SIZE;editBar=airBar=0;histories=dirty=stamp=0;
    songSeconds[slot]=songLength(target);snprintf(songNames[slot],20,"%s",target->songName);return 1;
}
static void openSong(int slot){
    if(slot<0||slot>=SONG_SLOTS||slot==songSlot||songBusy())return;
    if(!save())return;
    static Project target;
    int state=projectStatus(songDir(slot),&target);
    if(state==SONG_NEWER){tell("Update Dub Pocket / newer song protected");return;}
    if(state==SONG_IO){tell("Read failed / check SD / files kept");return;}
    if(state!=SONG_OK){
        if(!emptySlot(slot)){tell("Song unreadable / original files kept");return;}
        starter(&target);memset(target.grid,0,sizeof(target.grid));target.bars=1;
        snprintf(target.songName,sizeof(target.songName),"Song %d",slot+1);
    }
    if(useSong(slot,&target))tell("Song opened");
}
static void newFrom(int style){
    if(songBusy())return;
    int slot=nextEmptySong();if(slot<0||!save())return;
    static Project target;
    if(style>=8){
        styleStart(&target,style-8);
        target.palette=project.palette;
    }else if(style>=0){
        quickStart(&target,style);
        if(freshMode)freshPressing(&target,(uint32_t)osGetTime()^(++randomState));
    }
    else if(style==-2){
        starter(&target);memset(target.grid,0,sizeof(target.grid));target.bars=1;
        snprintf(target.songName,sizeof(target.songName),"Song %d",slot+1);
    }else{
        LightLock_Lock(&lock);target=project;
        if(synth.trackIndex)switchPattern(&target,synth.homePattern);
        LightLock_Unlock(&lock);
        char title[20];snprintf(title,sizeof(title),"%.13s v%02d",target.songName,slot+1);
        strcpy(target.songName,title);
    }
    if(useSong(slot,&target)){
        if(style>=8){
            page=GRID;gridMode=toolsOpen=0;
            LightLock_Lock(&lock);if(!synth.playing)transport();LightLock_Unlock(&lock);
            tell("Tap squares to change the beat / Undo goes back");return;
        }
        page=style==-1?LIBRARY:GRID;tell(style==-1?"Version saved as a separate song":"Song ready / tap a step or press Play");}
}
static int comparePack(const void *a,const void *b){return packCompare(a,b,packOrder);}
static void scanPacks(void){
    packCount=packSelected=0;
    DIR *d=opendir(IMPORTS);if(!d)return;
    struct dirent *entry;static Project probe;
    while(packCount<(int)(sizeof packList/sizeof packList[0])&&(entry=readdir(d))){
        const char *name=entry->d_name;
        if(strncmp(name,"Song-",5)||strlen(name)>=sizeof(packList[0].dir)||strpbrk(name,"/\\:."))continue;
        char dir[180];snprintf(dir,sizeof(dir),"%s/%.63s",IMPORTS,name);
        if(!readProject(dir,&probe))continue;
        snprintf(packList[packCount].dir,sizeof(packList[0].dir),"%.63s",name);
        packList[packCount].bpm=probe.bpm;packList[packCount].seconds=songLength(&probe);
        snprintf(packList[packCount++].title,20,"%s",probe.songName);
    }
    closedir(d);qsort(packList,packCount,sizeof(packList[0]),comparePack);
}
static void beginPreview(void);
static void packsTouch(int x,int y){
    if(y<50){
        if(x<95)page=LIBRARY;
        else if(x>=226){scanPacks();tell("Song packs refreshed");}
        else if(packCount){
            PackEntry selectedPack=packList[packSelected];packOrder=(packOrder+1)%3;
            qsort(packList,packCount,sizeof(packList[0]),comparePack);
            for(int i=0;i<packCount;i++)if(!strcmp(packList[i].dir,selectedPack.dir))packSelected=i;
            tell("Sort by name, BPM or duration / tap Preview");
        }
    }else if(y>=54&&y<146){
        int at=(packSelected/4)*4+(y-54)/23;if(at<packCount)packSelected=at;
    }else if(y>=149&&y<175&&packCount){
        if(x<80&&packSelected>=4)packSelected-=4;
        else if(x>=240&&packSelected/4<(packCount-1)/4)packSelected=4*(packSelected/4+1);
    }else if(y>=178&&y<210){
        if(songBusy())return;
        if(x<106){beginPreview();return;}
        if(x>=213){
            if(!save())return;
            if(!readProject(songDir(songSlot),&jobProject)){tell("Could not read saved song");return;}
            jobType=6;jobOK=0;writer=threadCreate(writeJob,NULL,458752,0x34,-2,false);
            tell(writer?"Packing song and referenced WAVs":"Pack writer unavailable");return;
        }
        if(!packCount){tell("Add song folders to /3ds/dub-pocket/imports");return;}
        int slot=nextEmptySong();if(slot<0||!save())return;
        char dir[180],message[80];static Project incoming;PackImport files={0};
        snprintf(dir,sizeof(dir),"%s/%s",IMPORTS,packList[packSelected].dir);
        if(!loadSongPack(dir,SAMPLES_DIR,&incoming,&files,message)){tell(message);return;}
        if(!useSong(slot,&incoming)){undoPackImport(SAMPLES_DIR,&files);return;}
        tell("Imported into a new editable song");page=GRID;
    }
}
static int limit(int n,int lo,int hi);
#include "preview_control.inc"
static void buildFamily(void){
    if(songBusy())return;
    if(synth.trackIndex||synth.queuedPattern){tell("Finish section launch before building family");return;}
    if(project.patternMask==1){
        LightLock_Lock(&lock);checkpoint();makeFamily(&project);LightLock_Unlock(&lock);
        tell("B breakdown / C answer / D fill");return;
    }
    int slot=nextEmptySong();if(slot<0||!save())return;
    static Project family;
    LightLock_Lock(&lock);family=project;LightLock_Unlock(&lock);
    int src=family.activePattern;
    if(src){
        memcpy(family.shape[0],family.shape[src],sizeof(family.shape[0]));
        memcpy(family.rule[0],family.rule[src],sizeof(family.rule[0]));
        memcpy(family.keys[0],family.keys[src],STEPS);memcpy(family.bassStyle[0],family.bassStyle[src],STEPS);memcpy(family.percHit[0],family.percHit[src],STEPS);
        family.composer[0]=family.composer[src];
    }
    family.activePattern=0;family.patternMask=1;makeFamily(&family);
    snprintf(family.songName,20,"%.12s family",project.songName);
    memset(family.songFX,0,sizeof family.songFX);memset(family.muteSteps,0,sizeof family.muteSteps);
    family.sectionCount=4;
    for(int i=0;i<4;i++)family.sections[i]=(Section){i,family.bars,0,0};
    if(useSong(slot,&family))tell("Family saved in a new song / A B C D");
}
static void startAlbumJob(void){
    if(songBusy())return;
    AlbumPlan *plan=&albumBook.plan[albumBook.active];
    if(!plan->count){tell("Add a song before exporting");return;}
    if(!save())return;
    Project *songs=calloc(plan->count,sizeof(*songs));
    if(!songs){tell("No memory for the album snapshot");return;}
    for(int i=0;i<plan->count;i++){
        if(!readProject(songDir(plan->slots[i]),&songs[i])){
            snprintf(status,sizeof(status),"Album track %d / saved song unavailable",i+1);free(songs);return;
        }
    }
    jobAlbum=*plan;jobSongs=songs;jobType=4;jobOK=0;albumMessage[0]=0;
    atomic_store(&jobPercent,0);atomic_store(&jobTrack,0);atomic_store(&jobCancel,0);
    writer=threadCreate(writeJob,NULL,458752,0x34,-2,false);
    if(!writer){free(jobSongs);jobSongs=NULL;tell("Album writer unavailable");return;}
    tell("Rendering numbered WAVs and playlist");
}
static int keepAlbum(const AlbumBook *previous){
    if(saveAlbums(PROJECTS,&albumBook)){
        if(albumHistoryCount==8){memmove(albumHistory,albumHistory+1,7*sizeof(*albumHistory));albumHistoryCount--;}
        albumHistory[albumHistoryCount++]=*previous;return 1;
    }
    albumBook=*previous;tell("Album draft save failed / check SD space");return 0;
}
static void showAlbum(void){
    AlbumPlan *plan=&albumBook.plan[albumBook.active];
    if(albumSelected>=plan->count)albumSelected=plan->count?plan->count-1:0;
    albumPage=albumSelected/8;page=ALBUM_PAGE;
}
static void undoAlbum(void){
    if(!albumHistoryCount){tell("No previous album edit");return;}
    AlbumBook before=albumHistory[albumHistoryCount-1];
    if(!saveAlbums(PROJECTS,&before)){tell("Album undo could not save");return;}
    albumHistoryCount--;albumBook=before;
    if(page==ALBUM_PAGE)showAlbum();
    tell("Album edit undone");
}
#include "concert.inc"
static void albumTouch(int x,int y){
    AlbumBook previous=albumBook;AlbumPlan *plan=&albumBook.plan[albumBook.active];
    if(page==ALBUM_PICK){
        if(y<49){
            if(x<92)showAlbum();
            else if(x>=180)pickShelf=(pickShelf+(x<250?3:1))%4;
        }else if(y>=52&&y<160){
            int slot=pickShelf*8+(y-52)/27*2+x/160;
            if(!songNames[slot][0]){tell("No saved song in that slot");return;}
            int at=addAlbumTrack(plan,slot);
            if(at>=0){albumSelected=at;albumPage=at/8;if(keepAlbum(&previous))tell("Song on album / choose more or Done");}
        }else if(y>=166&&y<208)showAlbum();
        return;
    }
    if(y<49){
        if(x<85){page=LIBRARY;shelf=songSlot/8;return;}
        if(x<220){
            albumBook.active=(albumBook.active+1)%ALBUM_DRAFTS;albumSelected=albumPage=0;keepAlbum(&previous);return;
        }
        SwkbdState kb;char title[28]={0};swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,27);
        swkbdSetInitialText(&kb,plan->title);swkbdSetHintText(&kb,"Album title");
        if(swkbdInputText(&kb,title,sizeof(title))==SWKBD_BUTTON_CONFIRM&&title[0]){
            snprintf(plan->title,sizeof(plan->title),"%s",title);keepAlbum(&previous);
        }
    }else if(y>=65&&y<121){
        int index=albumPage*8+(y-65)/28*4+x/80;if(index<plan->count)albumSelected=index;
    }else if(y>=123&&y<145){
        int maxPage=plan->count?(plan->count-1)/8:0;
        if(x<50&&albumPage>0)albumSelected=8*--albumPage;
        if(x>=270&&albumPage<maxPage)albumSelected=8*++albumPage;
    }else if(y>=147&&y<173){
        if(x<80){pickShelf=songSlot/8;page=ALBUM_PICK;return;}
        if(!plan->count)return;
        if(x>=240){
            removeAlbumTrack(plan,albumSelected);
            if(albumSelected>=plan->count)albumSelected=plan->count?plan->count-1:0;
        }else{
            int to=albumSelected+(x<160?-1:1);
            if(!moveAlbumTrack(plan,albumSelected,to))return;
            albumSelected=to;
        }
        albumPage=albumSelected/8;keepAlbum(&previous);
    }else if(y>=177&&y<210){
        if(writer&&jobType==4){atomic_store(&jobCancel,1);tell("Cancelling album render");}
        else if(x<212)startConcert(plan,x>=100);else startAlbumJob();
    }
}
static void renameSong(void){
    SwkbdState kb;char text[20]={0};swkbdInit(&kb,SWKBD_TYPE_NORMAL,2,19);
    swkbdSetInitialText(&kb,project.songName);swkbdSetHintText(&kb,"Song name");
    if(swkbdInputText(&kb,text,sizeof(text))!=SWKBD_BUTTON_CONFIRM||!text[0])return;
    LightLock_Lock(&lock);checkpoint();snprintf(project.songName,20,"%s",text);LightLock_Unlock(&lock);save();
}
static void undo(void){
    if(writer||takePending||voiceWorker){tell("Finish audio job before undo");return;}
    if(!histories){tell("No previous edit");return;}
    int slot=(oldest+histories-1)%12,part=muteHistory[slot]-1;
    if(part>=0){
        LightLock_Lock(&lock);
        muteDrag=-1;
        if(part>=project.sectionCount||part>=history[slot].sectionCount){
            LightLock_Unlock(&lock);tell("Section no longer available");return;
        }
        project.sections[part].mutes=history[slot].sections[part].mutes;
        memcpy(project.muteSteps[part],history[slot].muteSteps[part],sizeof project.muteSteps[part]);
        histories--;changed();LightLock_Unlock(&lock);tell("Mute stroke undone");return;
    }
    LightLock_Lock(&lock);
    if(page==MUTE_GRID&&synth.trackIndex){
        LightLock_Unlock(&lock);tell("No more strokes / stop to undo older edits");return;
    }
    synth.remix.pad=0;synth.nature.writing=synth.nature.input=0;LightLock_Unlock(&lock);
    housePick=-1;restore(history[(oldest+ --histories)%12]);changed();tell("Edit undone");
}
static int compareFiles(const void *a,const void *b){return strcasecmp(*(char*const*)a,*(char*const*)b);}
static void listFiles(void){
    for(int i=0;i<fileCount;i++)free(files[i]);
    free(files);files=NULL;fileCount=0;fileIndex=0;
    DIR *d=opendir(SAMPLES_DIR);if(!d)return;
    struct dirent *item;
    while((item=readdir(d))){
        const char *n=item->d_name;size_t len=strlen(n);
        if(len<5||len>=PATHLEN||strcasecmp(n+len-4,".wav"))continue;
        char **grow=realloc(files,(fileCount+1)*sizeof(*grow));if(!grow)break;
        files=grow;files[fileCount]=strdup(n);if(!files[fileCount])break;fileCount++;
    }
    closedir(d);if(fileCount>1)qsort(files,fileCount,sizeof(*files),compareFiles);
}
static void showClipEcho(void){
    // Sample storage is immutable and only the UI thread can replace it.
    analyzeClip(&synth.own[4],&clipView);page=WORD_ECHO;clipEdge=0;
}
static void sampleAction(int action){
    if(writer||takePending){tell("Finish WAV before loading a sample");return;}
    if(lane==4&&action==4){
        if(voiceWorker){tell("Voice is rendering");return;}
        voiceRequest=project;voiceWorker=threadCreate(synthesizePhrase,NULL,65536,0x33,-2,false);
        tell(voiceWorker?"Rendering synthesized phrase":"Voice worker unavailable");return;
    }
    if(lane==4&&voiceWorker){tell("Finish the voice change first");return;}
    if(!fileCount&&action!=4){tell("Add WAVs to /3ds/dub-pocket/samples");return;}
    Sample tmp={0};
    if(action!=4&&!loadFile(files[fileIndex],&tmp)){tell("Need PCM WAV 8/16 bit - see guide");return;}
    LightLock_Lock(&lock);
    if(takePending){LightLock_Unlock(&lock);free((void*)tmp.pcm);return;}
    if(action==2){discard(&audition);audition=tmp;preview(&synth,audition);}
    else if(lane==4){
        checkpoint();tmp.wordEnd=tmp.frames;discard(&synth.own[4]);synth.own[4]=tmp;
        project.layerBpm=0;snprintf(project.vocalFile,PATHLEN,"%s",files[fileIndex]);project.clipEchoStart=project.clipEchoEnd=0;
        project.echoWord=LAST_WORD;synth.breathWrite=BREATH_IDLE;tell("Recorded voice assigned / B to fire");
    }else{
        checkpoint();if(lane>=2&&lane<4)editPatch(&project,lane-2)->on=0;project.useFactory&=~(1<<lane);discard(&synth.own[lane]);synth.own[lane]=tmp;
        if(lane==3){project.printBpm=0;project.texture.slices=0;memset(project.sliceFX,0,sizeof project.sliceFX);memset(project.stepFX,0,sizeof project.stepFX);}
        snprintf(project.file[lane],PATHLEN,"%s",action==4?"":files[fileIndex]);
        tell(action==4?"Kit voice restored":"Sample assigned");
    }
    LightLock_Unlock(&lock);
}
static int limit(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static void setMicTrim(int x){
    if(micClip.recording||micClip.frames<2)return;
    int at=limit(x-8,0,304)*micClip.frames/304;
    int *edge=micEdge?&micClip.last:&micClip.first;
    at=micEdge?limit(at,micClip.first+1,micClip.frames):limit(at,0,micClip.last-1);
    if(at!=*edge){*edge=at;micClip.saved[0]=0;}
}
static void micAction(int x,int y){
    if(y>=23&&y<48){if(x<110||x>=230){if(x>=230)lane=4;stopMicrophone(&micClip);page=SAMPLES;listFiles();}return;}
    if(y>=50&&y<82){
        if(micClip.recording){stopMicrophone(&micClip);tell(micClip.frames?"Mic clip ready":"No microphone samples received");}
        else if(micClip.frames&&x>=80){
            int mode=(x-80)/60;
            if(mode!=micTexture){micTexture=mode;micClip.saved[0]=0;}
            const char *tips[]={"Raw / original trim","Twice as long / up to 8 seconds","Four times as long / up to 8 seconds","Hold / four seconds from trim center"};
            tell(tips[mode]);
        }
        else if(!startMicrophone(&micClip))tell("Microphone unavailable");
        else{micTexture=0;tell("Mic recording / tap Stop");}
        return;
    }
    if(y>=84&&y<136){micDrag=1;setMicTrim(x);return;}
    if(y>=138&&y<168){
        if(x<106)micEdge=0;else if(x<212)micEdge=1;else micLane=(micLane+1)%5;
        return;
    }
    if(y<173||y>=210||micClip.recording||!micClip.frames)return;
    if(takePending||(x>=106&&writer)){tell("Finish the WAV before using this clip");return;}
    if(micTexture&&micClip.last-micClip.first<128){tell("Widen the trim for stretching");return;}
    Sample sample=trimmedMic(&micClip);
    if(micTexture&&sample.pcm){
        Sample processed=grainBake(sample,micTexture);
        free((void*)sample.pcm);sample=processed;
    }
    if(!sample.pcm){tell("No sample memory available");return;}
    if(x<106){
        LightLock_Lock(&lock);
        if(takePending){LightLock_Unlock(&lock);free((void*)sample.pcm);tell("Finish saving the take before preview");return;}
        discard(&audition);audition=sample;preview(&synth,audition);LightLock_Unlock(&lock);return;
    }
    if(!micClip.saved[0]){
        char name[48];
        if(!writeMicClip(SAMPLES_DIR,sample.pcm,sample.frames,name)){free((void*)sample.pcm);tell("Mic WAV save failed / clip kept");return;}
        snprintf(micClip.saved,sizeof(micClip.saved),"%s",name);
    }
    if(x<212){free((void*)sample.pcm);tell(micClip.saved);return;}
    if(micLane==3)findAttacks(&sample);
    LightLock_Lock(&lock);
    if(takePending){LightLock_Unlock(&lock);free((void*)sample.pcm);tell("Clip saved / finish take before assigning");return;}
    checkpoint();
    if(micLane==4){
        sample.wordEnd=sample.frames;project.echoWord=LAST_WORD;project.clipEchoStart=project.clipEchoEnd=0;
        synth.breathWrite=BREATH_IDLE;project.layerBpm=0;snprintf(project.vocalFile,PATHLEN,"%s",micClip.saved);
    }else{
        if(micLane>=2&&micLane<4)editPatch(&project,micLane-2)->on=0;
        project.useFactory&=~(1<<micLane);snprintf(project.file[micLane],PATHLEN,"%s",micClip.saved);
    }
    if(micLane==3){project.printBpm=0;project.texture.slices=0;memset(project.sliceFX,0,sizeof project.sliceFX);memset(project.stepFX,0,sizeof project.stepFX);}
    discard(&synth.own[micLane]);synth.own[micLane]=sample;
    playLane(&synth,&project,micLane);LightLock_Unlock(&lock);
    snprintf(status,sizeof(status),"%.27s / assigned to %s",micClip.saved,micLane==4?"Voice":lanes[micLane]);
}
static void openStage(void){
    enterStage(&synth,&project);synth.stage.quick=1;page=STAGE_PAGE;
    tell("Patterns next bar / tap lit lanes to mute");
}
static void saveStage(int play){
    if(synth.stage.mode!=STAGE_READY)return;
    checkpoint();switchPattern(&history[(oldest+histories-1)%12],synth.stage.origin);
    keepStage(&synth,&project);selected=0;page=ARRANGE;
    if(play)startTrack(&synth,&project);
    tell(play?"Playing your song / Y to undo":"Arrangement kept / Y to undo");
}
static void transport(void){
    synth.callWrite=synth.callOwner=synth.callEnd=0;
    past.marks=0;synth.remix.pad=0;
    if(synth.nature.writing&&synth.playing){
        synth.nature.writing=0;project.nature.repeat=synth.nature.steps>0;changed();
    }
    Stage *st=&synth.stage;
    if(st->mode==STAGE_WRITE||st->mode==STAGE_FINISH){st->mode=STAGE_FINISH;return;}
    if(st->mode==STAGE_READY){
        saveStage(1);return;
    }
    if(st->mode==STAGE_ARMED)st->mode=STAGE_JAM;
    if(synth.trackIndex){stopTrack(&synth,&project);return;}
    if(synth.playing)synth.rideState=0;
    if(synth.playing&&synth.breathWrite==BREATH_WRITING)synth.breathWrite=BREATH_IDLE;
    if(synth.playing)queueLive(&synth,&project,0);
    synth.previousBass=0;synth.pending=0;memset(synth.skipPad,0,sizeof(synth.skipPad));synth.playing=!synth.playing;if(!synth.playing&&synth.queuedPattern)launchPattern(&synth,&project,synth.queuedPattern-1);if(synth.playing){synth.remaining=0;synth.step=-1;}
}
static void vary(void){
    static Project trial;trial=project;variation(&trial,++randomState);
    if(!memcmp(trial.grid,project.grid,sizeof project.grid)){
        tell("No free steps / check Pattern locks and pins");return;
    }
    checkpoint();memcpy(project.grid,trial.grid,sizeof project.grid);
    tell("Beat changed / tap Undo to go back");
}
static int velocityDrag,soundView,soundHigh,soundDrag,soundPrev,soundLast;
static void drawSound(int x,int y){
    int j=limit(x/20,0,15),val=limit((182-y)*10/74,0,9);
    int dist=abs(j-soundPrev),dir=j>=soundPrev?1:-1;
    for(int i=0;i<=dist;i++){
        int at=16*editBar+soundPrev+dir*i;
        if(soundHit(&project,ruleLane,at,soundHigh)){
            int value=dist?soundLast+(val-soundLast)*i/dist:val;
            setSoundValue(&project,ruleLane,at,soundHigh,value);
        }
    }
    ruleStep=soundPrev=j;soundLast=val;changed();
}
static void touchSound(int x,int y){
    if(y<78)return;
    if(y<108){
        if(x>=224)soundHigh=(soundHigh/2*2+2)%(ruleLane<2?6:8);
        else if(soundHigh<6)soundHigh=(soundHigh&~1)+(x>=112);
        if(soundHigh==6)tell("Wave changes synth notes only");
        else if(soundHigh==3)tell("Evolve / move tone or tail over bars");
        else if(soundHigh==4)tell("Chance / bottom always plays");
        return;
    }
    if(synth.trackIndex||synth.stage.mode){tell("Use pattern playback to draw sound");return;}
    if(project.lock&(1<<ruleLane)){tell("Unlock this lane first");return;}
    if(ruleLane==3&&project.texture.slices){tell("For slices use Chops / Step FX");return;}
    checkpoint();
    if(y<182){
        soundDrag=1;soundPrev=x/20;drawSound(x,y);return;
    }
    if(x<212){
        int n=soundRamp(&project,ruleLane,soundHigh,x>=106);
        tell(n?"Whole pattern / pinned hits kept / Y undo":"No free hits / check pins");
    }else{
        for(int i=0;i<16;i++)setSoundValue(&project,ruleLane,16*editBar+i,soundHigh,0);
        tell("This control follows the lane again");
    }
}
static int padMode,padWrite,padAccent,padEighth,padLane,padIndex,padLight,padFirst;
static void tapPad(PadNote note){
    if(padWrite){
        if(padFirst){checkpoint();padFirst=0;}else changed();
    }
    note.accent=padAccent;playPad(&synth,&project,note,padWrite,padEighth);
}
#include "groove_patterns.h"
#include "bass_patterns.h"
#include "ink.h"
#include "heads_control.inc"
#include "master_control.inc"
static int inkBar,inkDrag,inkErase,inkX,inkHeight;
static void inkMove(int x,int y){
    Ink *d=&project.phraseInk;
    if(inkDrag==2){d->level=limit((x-169)*100/146,0,100);changed();return;}
    if(y<51||y>=163)return;
    int col=x/20,h=inkErase?0:8-(y-51)/14;
    if(inkX<0){inkX=col;inkHeight=h;}
    inkLine(d->notes+16*inkBar,inkX,inkHeight,col,h);
    inkX=col;inkHeight=h;changed();
}
static void inkAction(int x,int y){
    Ink *d=&project.phraseInk;
    if(!d->two)inkBar=0;
    uint8_t *row=d->notes+16*inkBar;
    if(y<23||y>=211)return;
    if(y<50){
        if(x<54){page=PATTERN;return;}
        if(x>=190){
            inkBar=x>=255;
            if(inkBar&&!d->two){checkpoint();d->two=1;}
            return;
        }
        checkpoint();
        if(x<114){d->on=!d->on;if(d->on&&!d->level)d->level=72;}
        else d->tone=(d->tone+1)%3;
    }else if(y>=51&&y<163){
        checkpoint();inkDrag=1;inkX=-1;
        if(!inkErase){d->on=1;if(!d->level)d->level=72;}
        inkMove(x,y);
    }else if(y>=163&&y<187){
        if(x<72){inkErase=!inkErase;tell(inkErase?"Drag across notes to erase":"Draw high or low / Y undoes a stroke");return;}
        if(x<240&&!inkCount(row)){tell("Draw a line first or tap + for notes");return;}
        checkpoint();
        if(x<136)inkTurn(row);
        else if(x<240){inkAnswer(d,inkBar);inkBar=1-inkBar;tell("Reply written / Y restores the other bar");}
        else{d->two=!d->two;inkBar=0;tell(d->two?"Both bars play":"Bar 1 loops / bar 2 kept");}
    }else if(y>=187){
        checkpoint();
        if(x>=164){inkDrag=2;inkMove(x,y);return;}
        int n=inkCount(row);
        if(!n)n=5;
        else if(x<44)n--;
        else if(x>=120&&n<16)n++;
        inkSpread(row,n);
        inkErase=0;d->on=1;if(!d->level)d->level=72;
        tell("Hits spread evenly / Shift moves them right");
    }
}
static int grooveTarget,grooveBar,bowlDrag,bowlX,bowlY,bowlPhase;
#include "gravity.h"
static int gravityDrag,gravityFromDrums;
static void openGravity(int bar){
    if(project.lock&2){tell("Unlock Perc on Pattern to use Gravity");return;}
    if(synth.trackIndex||synth.stage.mode||synth.liveNow||synth.queuedPattern){
        tell("Finish live changes before Gravity");return;
    }
    gravityFromDrums=page==DRUMS;
    synth.gravity=gravityStart(&project,bar);
    padWrite=0;padMode=8;page=PADS;
    tell(project.mute&2?"Perc muted / unmute on Grid to hear":"Drag a ball / Keep adds colored hits");
}
static void gravityMove(int x){
    int i=gravityDrag-1;
    Gravity *g=&synth.gravity;
    g->offset[i]=limit((x-52)/13,0,15);
    g->enabled|=1<<i;g->preview=1;
}
static void gravityAction(int x,int y){
    Gravity *g=&synth.gravity;
    if(y<23)return;
    if(y<49){
        if(x<56){g->preview=0;padMode=6;if(gravityFromDrums)page=DRUMS;tell("Original beat kept");return;}
        if(x<144){g->preview=!g->preview;tell(g->preview?"Preview / colored hits fill gaps":"Original / tap again to compare");return;}
        if(x<228)g->bar=(g->bar+1)%(project.bars+1);
        else{
            for(int i=0;i<4;i++){
                randomState=1664525u*randomState+1013904223u;
                g->count[i]=1+(randomState>>16)%(i==0?6:4);
                g->offset[i]=randomState>>28;
            }
            if(!g->enabled)g->enabled=15;
        }
        g->preview=1;
    }else if(y>=50&&y<178){
        int i=(y-50)/32;
        if(x<52)g->enabled^=1<<i;
        else if(x>=260){g->count[i]=g->count[i]%8+1;g->enabled|=1<<i;}
        else{gravityDrag=i+1;gravityMove(x);}
        g->preview=1;
        tell("Drag to move / tap hit count for more");
    }else if(y>=179&&y<210&&x>=196){
        if(!g->preview){g->preview=1;tell("Listen first / tap Keep again to add");return;}
        if(!gravityCommit(g,&project,0)){tell("No gaps / try Mix it up or unlock Perc");return;}
        checkpoint();int n=gravityCommit(g,&project,1);
        if(g->bar)editBar=g->bar-1;
        g->preview=0;padMode=6;page=DRUMS;
        snprintf(status,sizeof status,"Added %d hits / edit here or Y to undo",n);
    }
}
static void grooveAction(int x,int y){
    if(y>=23&&y<50){
        if(x<80)page=PATTERN;else grooveTarget=x/80-1;
    }else if(y>=51&&y<179){
        int pick=(y-51)/32*3+x*3/320;
        if(pick<0||pick>=12)return;
        int mask=grooveTarget==0?3:grooveTarget==1?4:7;
        if((project.lock&mask)==mask){tell("Unlock a lane on Pattern first");return;}
        checkpoint();
        for(int bar=0;bar<project.bars;bar++)if(!grooveBar||grooveBar==bar+1){
            if(mask&3)groovePattern(&project,pick,bar);
            if(mask&4)bassPattern(&project,pick,bar);
        }
        snprintf(status,sizeof status,"%s / locked and pinned hits stay",grooveNames[pick]);
    }else if(y>=180&&y<210){
        if(x<190)grooveBar=(grooveBar+1)%(project.bars+1);
        else openGravity(grooveBar);
    }
}
static int droneDrag;
static void droneMove(int x){
    int value=limit((x-8)*100/304,0,100);
    if(droneDrag==1)project.droneColor=value;
    else project.droneLevel=value;
    changed();
}
static void droneAction(int x,int y){
    if(y>=23&&y<50){
        if(x<86)padMode=5;
        else if(x>=214){page=MIXER;mixEQ=2;tell("Air + controls Drone, Ink, Air and Bowl");}
    }else if(y>=51&&y<84){
        checkpoint();project.drone=x/80;
        if(project.drone&&!project.droneLevel){project.droneLevel=65;project.droneColor=36;}
        if(project.drone&&!synth.playing)transport();
        tell(project.drone?"Sustained chord / slide Color and Level":"Drone off / tail fades");
    }else if(y>=140&&y<210){
        checkpoint();droneDrag=y<175?1:2;droneMove(x);
    }
}
static void natureAction(int x,int y){
    Nature *p=&project.nature;
    NatureRun *r=&synth.nature;
    if(y>=23&&y<50){
        if(x<64){page=PATTERN;return;}
        checkpoint();p->texture=x/64-1;
        if(!p->volume)p->volume=55;
    }else if(y>=51&&y<178&&x<162){
        bowlDrag=1;bowlX=x-80;bowlY=y-114;bowlPhase=(int)roundf(-atan2f(bowlY,bowlX)*5.092958f);r->input=90;
    }else if(y>=51&&y<178){
        if(y<83){checkpoint();p->degree=(p->degree+1)%8;}
        else if(y<116){
            if(r->writing){r->writing=0;p->repeat=1;tell("Bowl loop kept");}
            else{
                checkpoint();memset(p->curve,0,32);p->repeat=0;r->writing=1;r->steps=0;
                if(!synth.playing)transport();
                tell("Circle the bowl / recording two bars");
            }
        }else if(y<148){
            if(r->writing){tell("Finish writing the bowl first");return;}
            checkpoint();p->repeat=!p->repeat;
        }else{checkpoint();memset(p->curve,0,32);p->repeat=r->writing=r->steps=0;}
    }else if(y>=180&&y<211){
        if(x>=208){padMode=9;tell("Pick Organ, Strings or Choir to start");}
        else{checkpoint();bowlDrag=2;p->volume=limit((x-8)*100/192,0,100);}
    }
}
static void moveBowl(int x,int y){
    int dx=x-80,dy=y-114;
    int cross=dx*bowlY-dy*bowlX;
    int r=dx*dx+dy*dy;
    int force=r>220&&r<5100?limit(abs(cross)/5,0,100):0;
    synth.nature.input=(synth.nature.input*3+force)/4;
    if(force)bowlPhase=(int)roundf(-atan2f(dy,dx)*5.092958f);
    bowlX=dx;bowlY=dy;
}

static void airAction(int x,int y){
    Air *a=&project.air;
    if(y<51||y>=210)return;
    if(!a->heads){if(x<8||x>=312||y<60||y>=124)return;checkpoint();airDefaults(a);synth.air.count=0;tell("Air on / Catch keeps your last two bars");return;}
    if(y<82){
        if(x<80){checkpoint();a->on=!a->on;synth.air.count=0;return;}
        if(x<180){checkpoint();a->tone=(a->tone+1)%3;return;}
        if(!a->on){tell("Turn Air on first");return;}
        if(a->caught){
            checkpoint();a->caught=0;project.airLink=project.airMove=0;synth.air.count=0;tell("Evolving / Undo brings your loop back");
        }else if(synth.air.count<32)tell("Play two bars before tapping Catch");
        else{checkpoint();airCatch(&synth,&project);airBar=0;tell("Tap Fixed to follow chords / Move to vary");}
    }else if(y<150){
        if(!a->caught){tell("Catch two bars to edit the notes");return;}
        int k=(y-82)/17,i=x/20+16*airBar;
        uint8_t *note=&a->loop[i][k];
        checkpoint();synth.air.count=0;*note=*note?0:60+project.key-(project.key>6?12:0)+((const int[]){0,7,12,-5})[k];
    }else if(y<180){
        if(a->caught){
            if(x<136){airBar=x/68;return;}
            if(x<224){
                checkpoint();project.airLink=!project.airLink;synth.air.count=0;
                tell(project.airLink?"Follow / notes fit the current chord":"Fixed / original pitches");
            }else{
                if(!project.airLink){tell("Tap Fixed to follow the chords first");return;}
                if(!a->on||synth.air.count<32){tell("Play two bars before keeping the sound");return;}
                checkpoint();airKeep(&synth,&project);tell("Kept last two bars / Y restores the source");
            }
            return;
        }
        checkpoint();
        if(x<80)a->heads=a->heads%4+1;
        else if(x<160)a->layout=(a->layout+1)%11;
        else if(x<240)a->follow=!a->follow;
        else a->seed=a->seed*1664525u+1013904223u;
    }else{
        if(x<160&&a->caught){
            checkpoint();synth.air.count=0;
            project.airMove=project.airLink?(project.airMove+1)%5:1;
            project.airLink=1;
            if(!project.airMove)tell("Follow only / movement off");
            else snprintf(status,sizeof status,"Notes open and return over %d bars",airSpan(&project));
            return;
        }
        checkpoint();
        if(x<160)a->chance=a->chance>=100?25:((a->chance/25)+1)*25;
        else a->level=limit((x-166)*100/146,0,100);
    }
}
static void padAction(int x,int y){
    if(y>=23&&y<49){
        if(x<53){padWrite=0;page=PATTERN;}else{padMode=((x+1)*6-1)/320-1;if(padMode==4){padWrite=0;tell("Tap Air to start / Catch saves two bars");}if(padMode==3)tell("Overdub writes notes on the Chord row");}
    }else if(y>=51&&y<174){
        int index=x/80+(y>=112?4:0);PadNote note={0};
        if(padMode==2){
            if(y<80){padLane=x/80;return;}
            index=x/80;note.lane=padLane;note.slice=index+1;note.degree=1;
        }else if(padMode==3){note.lane=3;note.degree=index+1;}
        else if(padMode==1){note.lane=2;note.degree=index+1;}
        else{
            note.lane=((const int[]){0,1,1,1,1,2,3,4})[index];
            note.drum=((const int[]){0,0,2,5,6,0,0,0})[index];note.degree=note.lane==2?1:0;
        }
        padIndex=index;padLight=8;tapPad(note);
    }else if(y>=177&&y<210){
        if(x<126){
            if(synth.trackIndex||synth.queuedPattern){tell("Stop arrangement or finish pattern launch first");return;}
            padWrite=!padWrite;padFirst=1;
            if(padWrite&&!synth.playing)transport();
            tell(padWrite?"Play pads / one Undo restores this overdub":"Overdub kept / Y to undo");
        }else if(x<232)padEighth=!padEighth;
        else padAccent=!padAccent;
    }
}
#include "studio_control.inc"
#include "mood_control.inc"
#include "playfx_control.inc"

static void pulseMove(int x){
    int v=limit(((x-12)*100+147)/295,0,100);
    if(pulseDrag==0)project.level[1]=v;
    if(pulseDrag==1)project.thinning=100-v;
    if(pulseDrag==2)project.swing=50+(v+2)/5;
    if(pulseDrag==3)project.ducking=(v+25)/50;
}
static void mixMove(int x){
    int i=mixDrag;
    if(mixEQ==5)project.rhythmDepth[i]=limit((x-147)*100/161,0,100);
    else if(mixEQ==4)project.drift[i]=limit((x-147)*100/161,0,100);
    else if(mixEQ==3)project.swell[i]=limit((x-147)*100/161,0,100);
    else if(mixEQ==2){
        int level=limit((x-62-132*mixPan)*100/118,0,100);
        if(mixPan)project.roomSend[i]=level;else project.echoSend[i]=level;
        project.byLane=1;
    }else if(mixPan>=2){
        int col=mixPan-2,v=limit(x-60-88*col,0,80);
        if(col==2)project.strip[i].squeeze=v*100/80;
        else{
            int gain=(v+2)/4-10;
            if(!col)project.strip[i].low=gain;else project.strip[i].high=gain;
        }
    }else if(mixPan)project.pan[i]=limit((x-202)*100/110,0,100);
    else project.level[i]=limit((x-62)*100/126,0,100);
}
static int callBars=4;
static int blendView,blendDrag,blendPad,rideBars=4;
static void freeRide(void){
    int a=project.activePattern;
    if(project.ride[a].on){
        project.ride[a].on=0;
        if(synth.rideOwner==a+1&&synth.rideTarget)project.blend[a].target=synth.rideTarget;
        project.blend[a].amount=synth.blendNow;project.blend[a].cycle=0;
    }
}
static void handBlend(int x){
    Blend *b=&project.blend[project.activePattern];
    if(synth.rideState){synth.hand.amount=limit((x-8)/3,0,100);return;}
    freeRide();
    b->cycle=0;b->amount=limit((x-8)/3,0,100);changed();
}
static void liveAction(int x,int y){
    if(blendView){
        int a=project.activePattern;
        Blend *b=&project.blend[a];
        if(y<53){
            if(x<80){blendView=0;return;}
            int k=(x-80)/60;
            if(k==a&&synth.rideState){synth.hand.amount=0;return;}
            if(k==a){checkpoint();project.ride[a].on=0;*b=(Blend){0};tell("Back to the written pattern");return;}
            if(!(project.patternMask&(1<<k))){tell("Write that pattern first");return;}
            if(project.patterns[k].bars!=project.bars){tell("Choose a pattern with the same bars");return;}
            if(synth.rideState){synth.hand.target=k+1;return;}
            checkpoint();freeRide();b->target=k+1;tell("Drag the bar or move Circle left / right");return;
        }
        if(y>=185){
            Ride *r=&project.ride[a];
            if(x>=160&&x<240){
                if(synth.rideState){synth.rideState=0;tell("Cancelled / previous moves kept");return;}
                if(!armRide(&synth,&project,rideBars)){
                    tell("Play a pattern / choose a matching target");return;
                }
                checkpoint();
                tell(synth.playing?"Armed / start at step 1":"Armed / press Play to start");return;
            }
            if(synth.rideState){tell("Tap Cancel to stop writing moves");return;}
            if(x>=240){
                if(!r->bars){tell("Tap Write to capture a move first");return;}
                checkpoint();
                if(r->on)freeRide();else{r->on=1;synth.rideOwner=0;}
                tell(r->on?"Playing saved moves":"Moves paused / hand control");return;
            }
            if(x>=80){
                rideBars=rideBars==4?8:rideBars==8?16:rideBars==16?48:4;
                tell("Recording length / starts on step one");return;
            }
            checkpoint();b->fx=(b->fx+1)%4;return;
        }
        if(!b->target){tell("Choose a second pattern above");return;}
        if(synth.rideState&&y>=98){tell("Recording position and destination");return;}
        if(y<98){if(!synth.rideState)checkpoint();blendDrag=1;handBlend(x);}
        else if(y<158){
            int l=x/64;
            if(l<4&&(project.lock&(1<<l))){tell("Locked lane stays on the original");return;}
            checkpoint();b->curve[l]=(b->curve[l]+1)%4;
        }else if(y<185){
            checkpoint();freeRide();if(b->cycle)b->amount=synth.blendNow;
            b->cycle=x/64;tell(b->cycle?"Bars each way / follows song clock":"Hand / position held");
        }
        return;
    }
    if(y<46&&x>=224){blendView=1;tell("Choose a pattern / tap lane for timing");return;}
    if(y<46)return;
    if(y<74){checkpoint();project.mute^=1<<(x/64);tell(synth.trackIndex?"Lane enabled unless muted by this part":"Lit lanes play / tap to mute");return;}
    if(y>=167&&x>=240){page=MIXER;return;}
    if(synth.stage.mode){tell("Stop Stage first");return;}
    if(synth.trackIndex&&y>=114){
        if(y<148){
            int n=x/80;
            if(n==3){synth.nextPart=0;tell("Jump cancelled");return;}
            synth.nextPart=limit(synth.trackIndex+n-1,1,project.sectionCount);
            tell("Part queued / lands on the next bar");
        }else if(y>=167){
            page=x<80?TRACK_PAGE:x<160?DJ_PAGE:SYNTH_PAGE;
        }
        return;
    }
    if(y>=75&&y<113){
        int action=(x/80+1)%4;
        queueLive(&synth,&project,action);
        tell(!action?"Back to the groove":synth.playing?"Next bar only / Cancel returns early":"Press Play for one bar");
    }else if(y>=114&&y<148){
        int slot=x/160;
        if(x%160>=98){
            checkpoint();storeMix(&project,slot);
            tell("Mix stored / Recall brings it back / Undo safe");
        }else if(!project.snaps[slot].stored)tell("Tap Store to remember a mix first");
        else{
            checkpoint();queueLive(&synth,&project,LIVE_A+slot);
            tell(synth.playing?"Mix queued / playing motion stays in control":"Mix recalled");
        }
    }else if(y>=167&&y<210){
        int lane=x/80+1;
        if(project.lock&(1<<lane)){tell("Lane locked / unlock it in Pattern");return;}
        if(synth.queuedPattern){tell("Wait for the next pattern");return;}
        if(synth.liveNext>=LIVE_A){tell("Let your mix land first or tap Cancel");return;}
        checkpoint();
        int start=synth.step<0?0:(synth.moodBar+8-synth.step/16)&7;
        const Project *before=&history[(oldest+histories-1)%12];
        for(int i=0;i<8;i++){
            accompany(&project,lane,++randomState,start);
            if(memcmp(before->grid,project.grid,sizeof project.grid)||
               memcmp(before->strum,project.strum,sizeof project.strum)||
               memcmp(before->bass,project.bass,sizeof project.bass)){
                tell("Part changed / tap again for another / Undo");return;
            }
        }
        project=*before;histories--;tell("No free steps / check locks and pins");
    }
}
#include "track_control.inc"
static unsigned deleteRevision;
static void chooseDelete(int slot){
    if(songBusy())return;
    if(!songNames[slot][0]){tell("Choose a saved song");return;}
    if(cue.loader||cue.selected>=0){tell("Clear the DJ cue before deleting");return;}
    for(int i=0;i<ALBUM_DRAFTS;i++){
        const AlbumPlan *plan=&albumBook.plan[i];
        for(int j=0;j<plan->count;j++)if(plan->slots[j]==slot){
            snprintf(status,sizeof status,"Remove song from album %d first",i+1);return;
        }
    }
    static Project saved;
    if(!readProject(songDir(slot),&saved)){tell("Could not verify song / kept");return;}
    deleteRevision=saved.revision;panel.deleteMode=2;panel.deleteSlot=slot;
}
static void confirmDelete(void){
    int slot=panel.deleteSlot;
    panel.deleteMode=0;
    if(songBusy())return;
    if(slot==songSlot){
        // Switch away first so autosave and shutdown cannot recreate this slot.
        int other=-1;
        for(int i=0;i<SONG_SLOTS;i++)if(i!=slot&&songNames[i][0]&&songSeconds[i]>0){other=i;break;}
        if(other<0)other=nextEmptySong();
        if(other<0)return;
        static Project next;
        if(songNames[other][0]){
            if(!readProject(songDir(other),&next)){tell("Open another song first");return;}
        }else starter(&next);
        if(!useSong(other,&next))return;
    }
    if(!deleteSongFiles(songDir(slot),deleteRevision)){tell("Delete failed / check SD");return;}
    albumHistoryCount=0;songNames[slot][0]=0;songSeconds[slot]=0;shelf=slot/8;
    tell("Song deleted / slot available");
}
static void applyPhrase(void){
    if(writer||voiceWorker||takePending){tell("Finish audio job first");return;}
    LightLock_Lock(&lock);
    int same=!strcmp(panel.draft.text,project.phrase)&&synth.own[4].pcm;
    if(same)playLane(&synth,&project,4);
    else voiceRequest=project;
    LightLock_Unlock(&lock);
    if(same){panel.editingText=0;tell("Playing current phrase");return;}
    strcpy(voiceRequest.phrase,panel.draft.text);
    voiceWorker=threadCreate(synthesizePhrase,NULL,65536,0x33,-2,false);
    if(voiceWorker){panel.editingText=0;tell("Making voice / old voice stays live");}
    else tell("Voice worker unavailable / try again");
}
static void printTouch(int x,int y){
    if(writer){tell("Wait for capture or file job");return;}
    if(y<55){printFrom=x/64;return;}
    if(y<88){
        int bars=x<107?1:x<214?2:4;
        if(240*bars>8*project.bpm){tell("Eight second limit / choose fewer bars");return;}
        printBars=bars;return;
    }
    if(songBusy())return;
    if(y<124){
        if(x>=228){
            LightLock_Lock(&lock);checkpoint();project.printColor=(project.printColor+1)%3;LightLock_Unlock(&lock);
            tell("Tone on applied captures / Hear previews raw");return;
        }
        if(x<154){
            if(240*printBars>8*project.bpm){tell("Choose fewer bars first");return;}
            jobLive=printFrom==4;jobFrom=jobLive?PRINT_MIX:printFrom;jobBars=printBars;startJob(9);
        }else if(printed.pcm){
            LightLock_Lock(&lock);
            for(int i=0;i<24;i++)if(synth.voice[i].sample.pcm==printed.pcm)synth.voice[i]=(Voice){0};
            preview(&synth,printed);LightLock_Unlock(&lock);
        }else tell("Capture a loop first");
        return;
    }
    if(y<172)return;
    if(!printed.pcm){tell("Capture a loop first");return;}
    int layer=x>=214,pad=x>=107&&!layer;
    if(!layer&&(project.lock&8)){tell("Unlock Chord before replacing it");return;}
    if(!pad&&printLength>project.bars){tell("Add bars in Pattern to fit this loop");return;}
    if(synth.trackIndex){tell("Stop Track before applying a capture");return;}
    Sample next=printed;
    size_t bytes=(size_t)next.frames*4;
    int16_t *copy=malloc(bytes);
    if(!copy){tell("Not enough RAM / try fewer bars");return;}
    memcpy(copy,next.pcm,bytes);next.pcm=copy;
    LightLock_Lock(&lock);
    checkpoint();
    for(int i=0;i<24;i++)if(synth.voice[i].sample.pcm==printed.pcm)synth.voice[i]=(Voice){0};
    if(layer){
        discard(&synth.own[4]);next.wordEnd=next.frames;synth.own[4]=next;
        layerPrint(&project,printName,printTempo,printLength);
        LightLock_Unlock(&lock);tell("Layer on Voice / Y undoes");return;
    }
    discard(&synth.own[3]);synth.own[3]=next;
    uint32_t edits[4][STEPS];
    if(printLive==2)memcpy(edits,project.stepFX,sizeof edits);
    usePrint(&project,printName,pad,printSource,printLength);project.printBpm=printTempo;
    if(printLive==2)for(int k=0;k<4;k++)if(k!=project.activePattern)
        memcpy(project.stepFX[k],edits[k],sizeof edits[k]);
    LightLock_Unlock(&lock);
    fxTab=pad?1:2;fxBar=0;cutPad=1;page=PLAY_FX;
    tell(!pad?"16 cuts on Chord / Y undoes":"Pad on Chord / try Length and Scatter");
}
#include "vocoder_control.inc"
static void sweepMove(int x,int y){
    synth.sweep.down=1;synth.sweep.x=limit((x-10)*100/299,0,100);
    synth.sweep.y=limit((169-y)*100/103,0,100);
}
static int throwAmount(int room,int x){return limit(1+(x-56-132*room)*15/132,1,15);}
static void touch(int x,int y){
    if(page==STEMS_PAGE&&y>=23&&y<212){
        if(y<52&&x<94)page=TRACK_PAGE;
        else if(writer&&(jobType==8||jobType==11)){
            if(y>=144&&y<210){atomic_store(&jobCancel,1);tell("Cancelling stem export");}
        }else if(y>=85&&y<143&&!songBusy())startJob(8);
        else if(y>=144&&y<210&&!songBusy()){
            if(headsOn(&project))startJob(11);
            else tell("No Heads playing / use Grouped");
        }
        return;
    }
    if(page==TRACK_PAGE&&y>=178&&y<210&&x>=254){
        page=STEMS_PAGE;tell("Choose a set of aligned WAV files");
        return;
    }
    if(page==TRACK_PAGE&&y>=212&&x>=160){
        if(!songBusy())startJob(x<240?3:7);
        return;
    }
    if(page==TRACK_PAGE&&y>=80&&y<116&&x<106){buildCopy();return;}
    if(page==LIVE_PAGE&&x>=240&&y>=212){record();return;}
    if(page==CUE_PAGE){cueTouch(x,y);return;}
    if(page==DJ_PAGE&&y>=212&&x>=160&&x<240){
        if(writer||voiceWorker||takePending){tell("Finish the audio job before cueing");return;}
        LightLock_Lock(&lock);
        int busy=synth.trackIndex||synth.queuedPattern||synth.writeMotion||synth.breathWrite||synth.nature.writing;
        LightLock_Unlock(&lock);
        if(busy){tell("Finish arrangement or motion before cueing");return;}
        if(!save())return;
        shelf=songSlot/8;page=CUE_PAGE;tell("Tap a saved song to preload it");return;
    }
    if(page==STUDIO_PAGE&&y>=183&&y<210&&x>=210){page=QUICK_START;return;}
    if(page==STAGE_PAGE){
        if(y>=212&&x>=200){record();return;}
        LightLock_Lock(&lock);Stage *st=&synth.stage;
        if(y<22||(y<49&&x<80)){
            if(st->mode>=STAGE_ARMED){tell("Finish or keep this form before leaving");}
            else{leaveStage(&synth,&project);page=y<22?((x+1)*6-1)/320:SONGS;}
        }else if(y>=212){if(x<80)transport();else st->next=st->current;}
        else if(y>=178&&y<210){
            if(st->mode==STAGE_READY&&x>=96)saveStage(x>=192);
            else if(st->mode==STAGE_READY){st->mode=STAGE_JAM;st->count=st->bars=0;tell("Rehearsal / tap Write when ready");}
            else armStage(&synth);
        }else if(st->mode!=STAGE_READY){
            if(y>=23&&y<50&&x>=210){
                st->quick=!st->quick;
                tell(st->quick?"Lane taps land on the next step":"Lane taps land on the next bar");
            }else if(y>=52&&y<101){
                int target=x/80;
                if(project.patternMask&(1<<target))st->next.pattern=target;
                else tell("Build a family or create this pattern first");
            }else if(y>=117&&y<145)st->next.mutes^=1<<(x/64);
            else if(y>=148&&y<174)st->next.harmony=x/80;
        }
        LightLock_Unlock(&lock);return;
    }
    if(y<22){
        vocConfirm=0;stamp=padWrite=0;page=((x+1)*6-1)/320;
        if(page==GRID){toolsOpen=gridMode=0;tell("Tap a square to edit / tap a name to mute");}
        if(page==KIT)tell("Sound edit / try Bite bass and Drift chords");
        if(page==PATTERN)tell("Set speed and length / lock rows before Change");
        if(page==REC)tell("Take records live / Export loop saves one repeat");
        if(page==FX)tell(perf.fast?"Slide for tone / tap a siren to hear the echo":"D-pad up/down siren / left/right chord");
        if(page==VOICE)tell("Edit the words / B plays your voice");
        return;
    }
    if(page==STYLE_PAGE&&y<212){
        if(y>=23&&y<51){
            if(x<160){page=GRID;tell("Tap a square to edit / tap a name to mute");}
            else{shelf=songSlot/8;page=LIBRARY;tell("Tap a saved name to open it");}
        }else if(y>=53&&y<208)newFrom(8+2*((y-53)/31)+x/160);
        return;
    }
    if(page==GRID&&!lesson&&!toolsOpen&&!gridMode&&y>=23&&y<49){
        switch(x*7/320){
        case 0:page=STYLE_PAGE;tell("Pick a style / your current song will be saved");break;
        case 1:LightLock_Lock(&lock);vary();LightLock_Unlock(&lock);break;
        case 2:page=MIXER;tell("Slide for volume or pan / hold a name for solo");break;
        case 3:page=TRACK_PAGE;tell("Pick a shape and time / Build keeps the original");break;
        case 4:page=LIVE_PAGE;tell("Lit lanes play / X fills now / L adds echo");break;
        case 5:if(save())tell("Song saved / Record exports audio");break;
        case 6:toolsOpen=1;tell("Notes for bass / Song for sections / Grid returns");break;
        }
        return;
    }
    if(y>=212 && x>=80&&x<160){padWrite=0;if(page==ALBUM_PAGE||page==ALBUM_PICK)undoAlbum();else undo();return;}
    if(page==VOICE&&x>=212&&y>=178&&y<209){
        page=VOCODER_PAGE;vocMic=vocConfirm=0;tell("Make pads from Voice or record a mic clip");return;
    }
    if(page==MIC_PAGE&&y>=23&&y<48&&x>=230&&micClip.frames&&!micClip.recording){
        page=VOCODER_PAGE;vocMic=1;vocConfirm=0;tell("Using raw mic trim / tap Make WAV");return;
    }
    if(page==LIVE_VOX&&y>=23&&y<212){
        if(y>=81&&y<146){
            LightLock_Lock(&lock);
            VocalRide *r=&project.vocalRide[project.activePattern];
            if(!voc.writing&&r->on){checkpoint();r->on=0;tell("Manual / tap Loop to replay the saved move");}
            LightLock_Unlock(&lock);
        }
        if(y<54&&x>=250){
            LightLock_Lock(&lock);voc.level=voc.level%100+25;LightLock_Unlock(&lock);
        }else if(y<54){
            if(micRing||voc.source){endLive();tell("Input off / complete bars kept");}
            else if(x>=100){
                if(writer||voiceWorker||micClip.recording||setActive||cue.armed){tell("Finish current job or set first");return;}
                if(!synth.own[4].words){tell("Voice / apply a typed phrase first");return;}
                Sample phrase=copySpeech(synth.own[4]);
                if(!phrase.pcm){tell("Not enough memory for phrase");return;}
                resetLiveInput();
                LightLock_Lock(&lock);
                voc.speech=phrase;voc.source=x<175?1:2;wordOn=1;
                LightLock_Unlock(&lock);
                tell(x<175?"One word per beat / tap top to stop":"One vowel per bar / tap top to stop");
            }
            else if(!writer&&!micClip.recording&&!setActive&&!cue.armed)
                tell(beginLive()?"Mic ON / sing with headphones / leave to stop":"Mic unavailable");
            else tell("Finish current job or set first");
        }else if(y<81){
            LightLock_Lock(&lock);voc.style=x*3/320;LightLock_Unlock(&lock);
        }else if(y<110){
            LightLock_Lock(&lock);voc.stack=x/80;LightLock_Unlock(&lock);
        }else if(y<146){
            formantDrag=1;
            LightLock_Lock(&lock);voc.formant=limit((x+1)/19-8,-8,8);LightLock_Unlock(&lock);
        }else if(y<175){
            if(x<162){liveBars=1<<(x/54);return;}
            LightLock_Lock(&lock);
            VocalRide *r=&project.vocalRide[project.activePattern];
            if(voc.writing){voc.writing=0;tell("Cancelled / previous motion kept");}
            else if(x>=243){
                if(!r->bars)tell("Tap Write to record harmony and formant");
                else{checkpoint();r->on=!r->on;tell(r->on?"Motion follows pattern":"Motion off / manual controls");}
            }else if((!wordOn&&!micRing)||!synth.playing)tell("Play and start Mic, Words or Hold first");
            else if(synth.trackIndex||cue.armed)tell("Exit Track or Cue to record a loop");
            else{checkpoint();armVocalRide(&voc,&project);tell("Next pattern start / move Formant and harmony");}
            LightLock_Unlock(&lock);
        }
        else if(!songBusy()){
            if(x<160){
                if(liveBars*240>8*project.bpm){tell("Over 8 seconds / choose fewer bars");return;}
                if(liveBars>project.bars){tell("Add bars in Pattern or grab fewer");return;}
                jobLive=2;jobFrom=PRINT_CHORD;jobBars=liveBars;startJob(9);
            }else if(printLive==2&&printed.pcm)printTouch(30,190);
            else tell("Grab voice first / wait for Ready");
        }
        return;
    }
    if(page==VOCODER_PAGE&&y<212){vocoderTouch(x,y);return;}
    if(page==MIC_PAGE&&y<212){micAction(x,y);return;}
    if((page==SAMPLES&&x>=218&&y>=24&&y<50)||(page==REC&&x>=160&&y>=142&&y<176)){page=MIC_PAGE;return;}
    if(page==VOICE&&y>=24&&y<47&&x>=180){
        if(project.vocalFile[0]){showClipEcho();return;}
        LightLock_Lock(&lock);page=WORD_ECHO;
        const WordMap *map=synth.own[4].words;
        int count=map?map->count:0;
        wordPage=count?(project.echoWord<count?project.echoWord:count-1)/6:0;
        LightLock_Unlock(&lock);return;
    }
    if(page==VOICE&&project.vocalFile[0]&&y>=48&&y<103){
        if(y<77){page=MIC_PAGE;return;}
        if(writer||takePending||voiceWorker){tell("Finish the audio job first");return;}
        LightLock_Lock(&lock);voiceRequest=project;LightLock_Unlock(&lock);
        voiceWorker=threadCreate(synthesizePhrase,NULL,65536,0x33,-2,false);
        tell(voiceWorker?"Restoring synthesized phrase":"Voice worker unavailable");return;
    }
    if(page==VOICE&&project.vocalFile[0]&&y>=24&&y<47&&x<180){page=MIC_PAGE;return;}
    if(page==VOICE&&y>=48&&y<77&&x<264){
        LightLock_Lock(&lock);
        const WordMap *map=synth.own[4].words;
        int item=x/88;
        if(map&&item<map->count){
            if(item!=2||map->count<=3){checkpoint();project.echoWord=item;project.lastEcho=1;}
            wordPage=0;page=WORD_ECHO;
        }
        LightLock_Unlock(&lock);return;
    }
    if(page==VOICE&&y>=24&&y<103){
        if(writer||takePending||voiceWorker){tell("Finish audio job before changing the phrase");return;}
        Project next;LightLock_Lock(&lock);next=project;LightLock_Unlock(&lock);
        if(y<47)next.speaker=(next.speaker+1)%3;
        else if(y<78){
            panel.draft=(PhraseEdit){0};strcpy(panel.draft.text,next.phrase);
            panel.draft.pos=strlen(panel.draft.text);panel.editingText=1;
            tell("Tap words to move / B cancels");return;
        }else if(y>=78)next.whisper=limit(x/106,0,2);else return;
        if(next.speaker==project.speaker&&next.whisper==project.whisper&&synth.own[4].pcm){
            LightLock_Lock(&lock);playLane(&synth,&project,4);LightLock_Unlock(&lock);return;
        }
        voiceRequest=next;voiceWorker=threadCreate(synthesizePhrase,NULL,65536,0x33,-2,false);
        tell(voiceWorker?"Rendering phrase  /  pads stay live":"No voice worker available");return;
    }
    if(page==PACKS&&y<212){packsTouch(x,y);return;}
    if((page==ALBUM_PAGE||page==ALBUM_PICK)&&y<212){albumTouch(x,y);return;}
    if(page==REC&&x>=160&&y>=178&&y<210){showAlbum();return;}
    if(page==LIBRARY&&y<212){
        if(y>=23&&y<50&&x>=180){
            panel.deleteMode=!panel.deleteMode;
            tell(panel.deleteMode?"Tap a song to delete / confirm next":"Tap a saved name to open it");return;
        }
        if(panel.deleteMode){
            if(y>=52&&y<160)chooseDelete(8*shelf+(y-52)/27*2+x/160);
            else if(y<50&&x<85){panel.deleteMode=0;page=SONGS;}
            else if(y>=166&&y<208){panel.deleteMode=0;tell("Song kept");}
            return;
        }
        if(y<50){
            if(x<85){page=SONGS;shelf=songSlot/8;}

        }else if(y>=52&&y<160){
            int slot=8*shelf+(y-52)/27*2+x/160;openSong(slot);
            if(slot==songSlot){page=SONGS;shelf=songSlot/8;}
        }else if(y>=166&&y<208){if(x<80)page=QUICK_START;else if(x<160)newFrom(-1);else if(x<240){scanPacks();page=PACKS;tell("D-pad browses / X preview / B back");}else showAlbum();}
        return;
    }
    if(page==QUICK_START&&y<212){
        if(y>=23&&y<51){if(x<100)page=LIBRARY;else if(x<208)freshMode=!freshMode;else newFrom(-2);}
        else if(y>=53&&y<205)newFrom((y-53)/38+4*(x/160));
        return;
    }
    if(page==SONGS&&y>=23&&y<43&&x>=164&&x<246){shelf=songSlot/8;page=LIBRARY;return;}
    if(page==SONGS&&y>=101&&y<122){buildFamily();return;}
    if(page==SONGS&&y>=45&&y<101){openSong(8*(songSlot/8)+x/80+4*((y-45)/28));return;}
    if(page==SONGS&&y>=23&&y<43&&x>=246){renameSong();return;}
    if(page==PLAY_FX&&fxTab==2&&!remixView&&x<54&&y>=54&&y<86){
        lane=3;page=SAMPLES;listFiles();tell("Assign Chord WAV / Tone FX then Chops");return;
    }
    if(page==KIT&&y>=184&&y<209&&x>=160&&x<240){listFiles();page=SAMPLES;return;}
    if((page==REC&&y>=178&&y<210)||(page==ARRANGE&&y>=23&&y<50&&x>=232)){
        if(!capturing&&!takePending&&!voiceWorker)startJob(3);else tell("Finish recording or voice change first");
        return;
    }
    if(page==HEALTH&&y<212){
        if(y>=23&&y<51&&x<90)page=REC;
        else if(y>=23&&y<51&&x>=224){
            if(songBusy())return;
            LightLock_Lock(&lock);
            AudioReport snapshot=report;Performance profile=perf;
            int peak=mixPeak,empty=queueEmpty,voices=maxVoices;
            LightLock_Unlock(&lock);
            char name[32];
            if(writeAudioReport(EXPORTS,name,snapshot,profile,peak,empty,voices,BLOCK,SR))
                snprintf(status,sizeof status,"exports/%s",name);
            else tell("Report failed / check SD space");
        }
        else if(y>=51&&y<79){
            LightLock_Lock(&lock);cycleProfile(&perf);LightLock_Unlock(&lock);
            tell(perf.choice==2?"Full / automatic protection off":perf.choice?"Lite / slower display, stereo stays on":"Auto / console profile restored");
        }
        else if(y>=175&&y<210&&x>=86&&x<198){
            if(checkConfirm){
                checkConfirm=0;
                AlbumPlan plan={0};plan.count=SOUND_SONGS;
                startConcert(&plan,2);
            }else{
                checkConfirm=300;tell("30 min WAV / need 250 MB / tap again to start");
            }
        }
        else if(y>=175&&y<210&&x>=198){
            static Project old;
            if(songBusy())return;
            if(!readBackup(songDir(songSlot),&old)){tell("No pre-15 backup for this song");return;}
            int dest=nextEmptySong();
            if(dest>=0&&save()&&useSong(dest,&old)){page=GRID;tell("Backup opened as new song / original kept");}
        }
        else if(y>=175&&y<210){LightLock_Lock(&lock);report=(AudioReport){0};mixPeak=queueEmpty=maxVoices=tape.maxBuffered=0;LightLock_Unlock(&lock);tell("Audio counters reset");}
        return;
    }
    if(page==PRINT_PAGE&&y<212){printTouch(x,y);return;}
    if(page==REC && y<212){
        if(y>=23&&y<45&&x>=132&&x<202){
            if(!songBusy()){lesson=INTRO_GUIDE;tell("Practice creates a new song / B cancels");}
            return;
        }
        if(y>=23&&y<45&&x<132){page=HEALTH;return;}
        if(y>=23&&y<45&&x>=202){recoverTake();return;}
        if(y>=48&&y<91){
            if(x<160)record();
            else if(!songBusy()){
                page=PRINT_PAGE;printFrom=4;
                printTouch(20,100);
            }
        }
        else if(y>=95&&y<138){
            if(!capturing&&!takePending)startJob(x>=160&&patternPasses(&project)>1?5:2);else tell("Save the take before exporting a loop");
        }else if(y>=142&&y<176){save();if(!dirty)tell("Project saved");}
        return;
    }
    if(page==SAMPLES && y>=118&&y<152){
        int a=x/80;if(a>=2)sampleAction(a);
        else if(fileCount)fileIndex=(fileIndex+(a?1:fileCount-1))%fileCount;
        return;
    }
    if(page==SAMPLES&&lane==4&&y>=155&&y<183){
        if(x<160){LightLock_Lock(&lock);playLane(&synth,&project,4);LightLock_Unlock(&lock);}
        else if(project.vocalFile[0])showClipEcho();else page=VOICE;
        return;
    }
    if(page==SAMPLES&&y>=184&&y<210){if(x>=160)sampleAction(4);else if(lane==4)page=VOICE;else{stamp=1;gridMode=0;page=GRID;snprintf(status,sizeof(status),"Tap a %s step  /  chop %d",lanes[lane],slice);}return;}
    LightLock_Lock(&lock);
    editBar%=project.bars;
    if(y>=212){
        if(x<80)transport();else if(x>=160&&page==MUTE_GRID)muteBar=limit(muteBar+(x<240?-1:1),0,project.sections[limit(selected,0,project.sectionCount-1)].bars-1);
        else if(x>=160&&page==ARRANGE)selected=limit(selected+(x<240?-1:1),0,project.sectionCount-1);
        else if(x>=160){
            int dir=x<240?-1:1;
            if(page==REC&&dir<0){page=PRINT_PAGE;tell("Live grabs finished bars / includes FX");}
            else if(page==VOCODER_PAGE){
                page=dir<0?VOICE:LIVE_VOX;
                if(page==LIVE_VOX)tell("Use headphones / Mic or typed Words / Hold");
            }
            else if(page==LIVE_VOX)page=dir<0?VOCODER_PAGE:PLAY_FX;
            else if(page==PRINT_PAGE)page=dir<0?REC:PLAY_FX;
            else if(page==FX&&dir>0){page=MASTER_PAGE;tell("Rec sweep / drag Shimmer / lift to loop");}
            else if(page==VHS_PAGE)page=dir<0?FX:MASTER_PAGE;
            else if(page==MASTER_PAGE)page=dir<0?FX:MIXER;
            else if(page==FX&&dir<0){page=PLAY_FX;tell("Chords, grains, cuts and acid / Y undoes");}
            else if(page==MIXER&&dir<0){page=PULSE_PAGE;tell("Hits keeps chops and locked steps / 100 restores");}
            else if(page==PULSE_PAGE)page=dir<0?MIXER:PLAY_FX;
            else if(page==PLAY_FX)page=dir<0?PULSE_PAGE:GRID;
            else if(page==CUT_PAGE&&dir>0){page=PLAY_FX;fxTab=2;}
            else if(page==SAMPLES&&dir<0){page=CUT_PAGE;tell("Choose bits or filters / Hear plays lane");}
            else if(page==CUT_PAGE&&dir<0)page=SAMPLES;
            else if(page==KIT&&dir>0){page=SYNTH_PAGE;tell("Presets for sounds / Bright changes tone");}
            else if(page==DJ_PAGE&&dir>0){
                page=SWEEP_PAGE;tell("Write to loop moves / D-pad rolls");
            }else if(page==SWEEP_PAGE)page=dir<0?DJ_PAGE:THROWS_PAGE;
            else if(page==THROWS_PAGE)page=dir<0?FX:DJ_PAGE;
            else if(page==STEMS_PAGE)page=dir<0?TRACK_PAGE:REC;
            else if(page==SYNTH_PAGE){page=dir<0?TONES_PAGE:TRACK_PAGE;}
            else if(page==TONES_PAGE){
                if(dir<0)playLane(&synth,&project,2+synthLane);
                else page=KIT;
            }
            else if(page==MIXER&&dir>0){page=LIVE_PAGE;tell("Store your mix / tap Recall for next bar");}
            else if(page==CHORD_PADS){
                page=dir<0?MOOD_PAGE:DRAW_PAGE;
                moodEdit=synth.moodBar;chordBrush=padHarmony(chordLit,chordQuality,chordMajor);
                tell(dir<0?"Tap a mood or lock a bar":"Tap a chord then a step / same chord erases");
            }
            else if(page==MOOD_PAGE||page==HOUSE_PAGE||page==DRAW_PAGE){
                int dest=page==MOOD_PAGE?(dir<0?HOUSE_PAGE:DRAW_PAGE):
                    dir<0?MOOD_PAGE:page==HOUSE_PAGE?DRAW_PAGE:HOUSE_PAGE;
                if(dest==DRAW_PAGE){
                    moodEdit=0;chordBrush=project.mood?project.changes[0]:moodCode(0,1,0);
                    if(chordBrush<1||chordBrush>70)chordBrush=moodCode(0,1,0);
                    tell("Pick a chord then tap steps / repeat to erase");
                }else if(dest==HOUSE_PAGE){housePick=-1;tell("Tap a house pattern / Draw edits the hits");}
                else tell("Tap a bar to lock or unlock it");
                page=dest;
            }else if(page==PATTERN&&dir<0)page=HARMONY_PAGE;
            else if(page==KIT&&dir<0){page=STUDIO_PAGE;tell("Pick a row then try 08 or 09 / Undo goes back");}
            else if(hasBarButtons(page))editBar=(editBar+project.bars+dir)%project.bars;
            else if(page==LIBRARY)shelf=(shelf+4+dir)%4;
            else if(page==ALBUM_PICK)pickShelf=(pickShelf+4+dir)%4;
            else if(page==PACKS&&packCount)packSelected=limit(packSelected+dir,0,packCount-1);
            else if(page==ALBUM_PAGE){
                int count=albumBook.plan[albumBook.active].count;
                if(count){albumSelected=limit(albumSelected+dir,0,count-1);albumPage=albumSelected/8;}
            }else if(page!=PACKS){padWrite=0;page=dir<0?GRID:page==PADS?SONGS:PADS;}
        }
     }else if(page==THROWS_PAGE){
        ThrowLoop *a=&project.throws[project.activePattern];
        if(y>=23&&y<53){
            if(x<60){
                throwArm=!throwArm;
                tell(throwArm?"Write armed / play then hold a pad":"Live only / Loop plays recorded throws");
            }else if(x<114){
                checkpoint();a->on=!a->on;throwArm=0;
                tell(a->on?"Loop on / gestures follow each pattern":"Loop bypassed / gestures kept");
            }else if(x<202){
                checkpoint();memset(a->points[throwLane],0,sizeof a->points[0]);
                tell("Lane throws cleared / Undo brings them back");
            }else if(x<267){
                checkpoint();project.djEchoMode=(project.djEchoMode+1)%4;
                tell("Echo colour / shared with DJ deck");
            }else{
                checkpoint();project.djBeat=(project.djBeat+1)%4;
                tell("Time in beats / shared with DJ deck");
            }
        }else if(y>=54&&y<210){
            throwLane=(y-54)/26;
            int room=x>=188;
            if(x<56)tell("Clear removes Echo and Room on this row");
            else if(!room&&throwLane==4&&project.lastEcho)tell("Turn off word echo to throw the whole voice");
            else if(throwArm&&!synth.playing)tell("Press Play first to record throws");
            else{
                if(throwArm)checkpoint();
                throwDrag=holdThrow(&synth,&project,throwLane,room,throwAmount(room,x),throwArm);
                tell(throwArm?"Writing / lift to loop this gesture":"Live / lift to let the tail ring");
            }
        }
    }else if(page==PLAY_FX){textureTouch(x,y);
    }else if(page==PULSE_PAGE){
        if(y>=23&&y<211){checkpoint();pulseDrag=(y-23)/47;pulseMove(x);}
    }else if(page==CUT_PAGE){
        if(y>=24&&y<56){
            if(x<106)lane=(lane+1)%5;
            else if(lane==3){
                checkpoint();
                if(x<195)project.chordFX=(project.chordFX+1)%4;
                else if(x<264){project.leading^=1;tell("Raises note 7 on Keys by one semitone");}
                else project.leading=project.chordFX=project.crush[3]=project.lowCut[3]=project.highCut[3]=0;
                if(!synth.playing)playLane(&synth,&project,lane);
            }
            else if(x<213)playLane(&synth,&project,lane);
            else{checkpoint();project.crush[lane]=project.lowCut[lane]=project.highCut[lane]=0;}
        }else if(y>=73&&y<209&&(y-73)%51<34){
            int row=(y-73)/51;
            checkpoint();
            (row==0?project.crush:row==1?project.lowCut:project.highCut)[lane]=x/64;
            if(!synth.playing)playLane(&synth,&project,lane);
        }
    }else if(page==TRACK_PAGE){trackAction(x,y);
    }else if(page==SYNTH_PAGE){synthAction(x,y);
    }else if(page==TONES_PAGE){toneAction(x,y);
    }else if(page==LIVE_PAGE){liveAction(x,y);
    }else if(page==SWEEP_PAGE){
        if(y>=23&&y<56){
            synth.sweep.mode=x/80;
            tell(((const char*[]){"Left low pass / right high pass / up adds bite",
                "Right faster / up adds more jet feedback","Right faster / up cuts deeper / follows tempo",
                "Right lowers rate / up lowers bit depth"})[synth.sweep.mode]);
        }else if(y>=180&&y<211){
            SweepRide *ride=&project.rides[project.activePattern];
            if(synth.trackIndex)trackFXAction(x<106?0:x<214?1:2,0);
            else if(x<106){
                sweepArm=!sweepArm;
                tell(sweepArm?"Write on / drag during play / lift to loop":"Live override / lift to resume loop");
            }else if(x<214){
                checkpoint();ride->on=!ride->on;sweepArm=0;
                tell(ride->on?"Loop on / drag to override":"Loop off / moves kept");
            }else{
                checkpoint();memset(ride,0,sizeof *ride);sweepArm=0;
                tell("Cleared this pattern / Undo restores");
            }
        }else if(y>=57&&y<180){
            if(synth.trackIndex)sweepArm=0;
            if(sweepArm&&!synth.playing)tell("Press Play first to record a sweep");
            else{
                if(sweepArm){
                    checkpoint();project.rides[project.activePattern].on=1;
                    synth.sweepWrite=project.activePattern+1;
                }
                sweepDrag=1;sweepMove(x,y);
                if(synth.songWrite)tell("Song FX / writing sweep");else tell(sweepArm?"Writing / lift to loop / Undo to restore":"Live / lift to resume");
            }
        }
    }else if(page==DJ_PAGE){djAction(x,y);
    }else if(page>=MOOD_PAGE&&page<=DRAW_PAGE){moodTouch(x,y);
    }else if(page==MASTER_PAGE){masterAction(x,y);
    }else if(page==CHORD_PADS){chordPadTouch(x,y);
    }else if(page==HARMONY_PAGE){harmonyAction(x,y);
    }else if(page==STUDIO_PAGE||page==XY_PAGE){studioAction(x,y);
    }else if(page==VHS_PAGE){filmAction(x,y);
    }else if(page==FX&&y>=105&&y<131&&x>=80){
        page=x>=240?VHS_PAGE:x>=160?DJ_PAGE:XY_PAGE;
        if(page==VHS_PAGE)tell("Try Worn VHS / Reverse and Clouds use Room");
    }else if(page==STEP_PAGE){
        int at=16*editBar+ruleStep,bit=1<<ruleStep;
        StepShape *sh=&project.shape[project.activePattern][ruleLane][at];
        if(y>=23&&y<49){if(x<76)page=GRID;
        else if(x<224)soundView=!soundView;
        else if(soundView)editBar=(editBar+1)%project.bars;
        else{
            checkpoint();project.grid[editBar][ruleLane]^=bit;project.composer[project.activePattern].pinned[editBar][ruleLane]|=bit;
        }}
        else if(y>=51&&y<77){ruleLane=x/80;if(ruleLane<2&&soundHigh==6)soundHigh=0;}
        else if(soundView)touchSound(x,y);
        else if(y>=79&&y<109)ruleStep=x/20;
        else if(y>=115&&y<149){
            checkpoint();velocityDrag=1;sh->velocity=limit(1+(x-8)*126/303,1,127);
            project.composer[project.activePattern].pinned[editBar][ruleLane]|=bit;
        }else if(y>=154&&y<183){
            checkpoint();sh->repeats=x/80;project.composer[project.activePattern].pinned[editBar][ruleLane]|=bit;
        }else if(y>=185&&y<211){
            checkpoint();uint8_t *rule=&project.rule[project.activePattern][ruleLane][at];
            int hit=*rule&3,send=*rule>>2;
            if(x<106)hit=hit<=1?2:hit==2?3:0;else if(x<212)send=(send+1)%4;
            else{*sh=(StepShape){0};hit=send=0;}
            *rule=4*send+hit;
        }
    }else if(page==PADS){
        if(padMode==10)headAction(x,y);
        else if(padMode==9)droneAction(x,y);
        else if(padMode==8)gravityAction(x,y);
        else if(padMode==7)inkAction(x,y);
        else if(padMode==6)grooveAction(x,y);
        else if(padMode==5)natureAction(x,y);
        else if(padMode==4&&y>=50)airAction(x,y);else padAction(x,y);
    }else if(page==PATTERN&&y>=117&&y<138){
        padWrite=0;page=PADS;
        if(x>=268){padMode=5;tell("Pick weather / rub the bowl to play");}
        else if(x>=216){padMode=4;tell("Tap Air to start / Catch saves two bars");}
        else if(x>=164){padMode=7;inkBar=inkErase=0;tell("Draw notes / Reply writes the next bar");}
        else if(x>=108){padMode=6;grooveBar=0;tell("Choose a rhythm / Undo takes it back");}
        else if(x>=56)padMode=0;
        else{padMode=10;headShape=0;tell("Heads / choose a part / draw in key");}
    }else if(page==SONGS){
        if(y>=122&&y<152){checkpoint();launchPattern(&synth,&project,x/80);tell(synth.queuedPattern?"Pattern queued for next bar":"Pattern ready");}
        if(y>=156&&y<184&&x>=240){openStage();}
        else if(y>=156&&y<184){checkpoint();varySection(&synth,&project,x<80?0:x<160?1:2,++randomState);tell(synth.queuedPattern?"Edited queued pattern  /  Y undo":"Pattern edited  /  Y undo");}
        if(y>=186&&y<210)page=x<106?GRID:x<212?MIXER:ARRANGE;
    }else if(page==MIXER){
        if(y<46){
            if(mixEQ>=3&&x<256){
                mixEQ=x<56?0:x<117?3:x<195?4:5;
                tell(mixEQ==5?"Tap a drum name for help / Try adds motion":
                    mixEQ==4?"Tap name for help / drag depth":mixEQ==3?"Set fade depth and speed":"Drag volume or pan");
            }else if(x<56)page=SONGS;
            else if(x<202){
                mixEQ=x<100?0:x<143?1:2;
                tell(mixEQ==2?"Drag Echo or Room / zero keeps that lane dry":
                     mixEQ?"Low and High center is flat / Comp left is off":"Drag volume and pan / hold name for solo");
            }else if(x<256){
                mixEQ=3;tell("Tap Notes FX for pitch, filter and sends");
            }else if(mixEQ>=3){
                checkpoint();
                if(mixEQ==5&&!memcmp(project.rhythmDepth,(uint8_t[6]){0},6)){
                    tryRhythm(&project);
                    tell("Try / 8 bar fill / Undo goes back");
                }else{
                    memset(mixEQ==5?project.rhythmDepth:mixEQ==4?project.drift:project.swell,0,6);
                    tell("Page reset / Undo restores movement");
                }
                changed();
            }else if(mixEQ==2){
                checkpoint();project.byLane=!project.byLane;
                tell(project.byLane?"By lane / sends start at saved levels":"Full mix / saved sends kept");
            }else{checkpoint();project.ducking=(project.ducking+1)%3;}
        }else if(mixEQ==5&&y<208){
            int l=(y-46)/27;
            if(x<56)tell(((const char*[]){"Quiet pickup before a kick","Soft hats answer nearby hits","Rim taps in gaps halfway through","Open hat on a free offbeat","Double a late percussion hit","Fill the last beat / right adds more"})[l]);
            else if(x<138){
                checkpoint();project.rhythmPeriod[l]=(project.rhythmPeriod[l]+1)%5;changed();
                tell("Bars before this rhythm repeats");
            }else{checkpoint();mixDrag=l;mixMove(x);tell("Left off / right stronger / amber means hit");}
        }else if(mixEQ==4&&y<208){
            int l=(y-46)/27;
            if(x<56)tell(((const char*[]){"Bass follows scale / first step stays","Chord top note / pinned steps stay","Cutoff darkens from your setting","Resonance rises from your setting","Echo input dips / tails keep ringing","Room input dips / tails keep ringing"})[l]);
            else if(x<138){
                checkpoint();project.driftPeriod[l]=(project.driftPeriod[l]+1)%5;changed();
                tell("Bars for one cycle / each row independent");
            }else{checkpoint();mixDrag=l;mixMove(x);tell("Left off / right strongest movement");}
        }else if(mixEQ==3&&y<208){
            int l=(y-46)/27;
            if(x<56)tell("Depth zero keeps a steady level");
            else if(x<138){
                checkpoint();project.period[l]=(project.period[l]+1)%5;changed();
                tell("One full fade and return in this many bars");
            }else{checkpoint();mixDrag=l;mixMove(x);tell("Depth / left steady / right fades to silence");}
        }else if(mixEQ==2&&y<208){
            int l=(y-46)/27;
            if(x<56)tell(l==5?"Air includes Ink, Bowl, weather and drone":"Use Mix to mute or solo a lane");
            else if(l==4&&project.lastEcho)tell("Word echo owns Voice / switch it off first");
            else{
                mixDrag=l;mixPan=x>=188;checkpoint();mixMove(x);
                tell(mixPan?"Room by lane / R boosts selected sends":"Echo by lane / L boosts selected sends");
            }
        }else if(mixEQ<2&&y<201){
            int l=(y-46)/31;
            if(x>=56){
                mixDrag=l;mixPan=mixEQ?2+(x-56)/88:x>=195;checkpoint();mixMove(x);
            }
            if(x<56){checkpoint();project.mute^=1<<l;}
        }
    }else if(page==MUTE_GRID){
        selected=limit(selected,0,project.sectionCount-1);
        muteBar=limit(muteBar,0,project.sections[selected].bars-1);
        if(y<52){
            if(x<90)page=ARRANGE;
            else if(x<210){
                if(synth.loopPart){
                    if(synth.nextPart==synth.loopPart)synth.nextPart=0;
                    synth.loopPart=0;tell("Loop off / song continues");
                }else{
                    if(!synth.trackIndex){
                        startTrack(&synth,&project);synth.trackIndex=selected+1;
                        switchPattern(&project,project.sections[selected].pattern);
                    }
                    synth.loopPart=selected+1;
                    synth.nextPart=synth.trackIndex==synth.loopPart?0:synth.loopPart;
                    tell(synth.nextPart?"Loop queued for next bar":"Looping / drag steps to cut or restore");
                }
            }else{
                if(synth.trackIndex)stopTrack(&synth,&project);
                else{
                    startTrack(&synth,&project);synth.trackIndex=selected+1;
                    switchPattern(&project,project.sections[selected].pattern);
                    tell("Playing / drag steps to cut or restore");
                }
            }
        }else if(y<85)muteLane=x/64;
        else if(y>=108&&y<210){
            checkpoint();muteHistory[(oldest+histories-1)%12]=selected+1;
            muteDrag=x/40+8*((y-108)/51);
            muteOff=!(partMutes(&project,selected,muteBar,muteDrag)&(1<<muteLane));
            paintMute(&project,selected,muteBar,muteLane,muteDrag,muteDrag,muteOff);
            tell("Drag to paint / Y undoes one stroke");
        }
    }else if(page==ARRANGE){
        selected=limit(selected,0,project.sectionCount-1);
        Section *sec=&project.sections[selected];
        if(y>=23&&y<50){
            if(x<64)page=SONGS;
            else if(x>=154){
                muteBar=muteLane=0;page=MUTE_GRID;
                tell("Tap a lane then steps / amber is muted");
            }
            else if(synth.trackIndex)stopTrack(&synth,&project);
            else{if(synth.liveNext)tell("Arrangement replaces queued Live action");startTrack(&synth,&project);}
        }else if(y>=52&&y<100){
            int index=x/40+8*((y-52)/24);
            if(index<project.sectionCount)selected=index;
        }else if(y>=102&&y<210){
            if(synth.trackIndex&&y>=178){
                if(x<80)page=DJ_PAGE;
                else if(x<160)page=SWEEP_PAGE;
                else if(x<240)trackFXAction(0,0);
                else synth.nextPart=selected+1;
                if(x<160)tell("Song FX / tap Dub FX then perform");
            }else if(synth.trackIndex){tell("Stop track to edit sections");LightLock_Unlock(&lock);return;}
            else if(y<128){
                checkpoint();
                if(x<80){do{sec->pattern=(sec->pattern+1)%4;}while(!(project.patternMask&(1<<sec->pattern)));}
                else if(x<200)resizePart(&project,selected,sec->bars+(x<140?-1:1));
                else sec->harmony=(sec->harmony+1)%4;
            }else if(y>=147&&y<173){checkpoint();sec->mutes^=1<<(x/64);}
            else if(y>=178){
                if(x<80&&project.sectionCount<16){
                    checkpoint();memmove(project.songFX+selected+1,project.songFX+selected,(project.sectionCount-selected)*sizeof project.songFX[0]);memmove(project.muteSteps+selected+1,project.muteSteps+selected,(project.sectionCount-selected)*sizeof project.muteSteps[0]);memmove(project.energy+selected+1,project.energy+selected,project.sectionCount-selected);memmove(sec+1,sec,(project.sectionCount-selected)*sizeof(*sec));project.sectionCount++;selected++;
                }else if(x>=80&&x<160&&project.sectionCount>1){
                    checkpoint();memmove(project.songFX+selected,project.songFX+selected+1,(project.sectionCount-selected-1)*sizeof project.songFX[0]);memmove(project.muteSteps+selected,project.muteSteps+selected+1,(project.sectionCount-selected-1)*sizeof project.muteSteps[0]);memmove(project.energy+selected,project.energy+selected+1,project.sectionCount-selected-1);memmove(sec,sec+1,(project.sectionCount-selected-1)*sizeof(*sec));project.sectionCount--;selected=limit(selected,0,project.sectionCount-1);
                }else if(x>=160){
                    int to=selected+(x<240?-1:1);
                    if(to>=0&&to<project.sectionCount){checkpoint();
                        for(int t=0;t<512;t++){
                            SongPoint pt=project.songFX[to][t];
                            project.songFX[to][t]=project.songFX[selected][t];
                            project.songFX[selected][t]=pt;
                        }
                        for(int t=0;t<256;t++){
                            uint8_t hold=project.muteSteps[to][t];
                            project.muteSteps[to][t]=project.muteSteps[selected][t];
                            project.muteSteps[selected][t]=hold;
                        }
                        uint8_t level=project.energy[to];project.energy[to]=project.energy[selected];project.energy[selected]=level;Section other=project.sections[to];project.sections[to]=*sec;*sec=other;selected=to;}
                }
            }
        }
    }else if(page==GRID&&y>=23&&y<48){
        if(x>=261){page=SONGS;tell("Choose a section or open your Library");}
        else if(x>=226)toggleToneWrite();
        else if(x>=144){
            gridDialDrag=x>=185;dialStartX=x;dialStartY=y;
            dialStartValue=effectiveTone(gridDialDrag);dialTouched=0;
            tell(gridDialDrag?"Resonance / drag up or right":"Cutoff / drag up or right");
        }else{gridMode=limit(x/36,0,3);stamp=0;
            tell(((const char*[]){"Tap a square to switch a hit on or off","Pick a number then tap the bass row","Tap a square to make that note louder","Tap a square then set Hit or Echo below"})[gridMode]);}
    }else if(page==GRID && y>=60 && y<180){
        int l=(y-60)/30;
        if((y-60)%30<28 && (x<44||x>=47)){
            if(gridMode==3&&x>=47){
                ruleLane=l;ruleStep=limit((x-47)/17,0,15);LightLock_Unlock(&lock);return;
            }
            if(x>=47&&l==3&&project.moodOn&&gridMode==0&&!stamp&&project.rhythm[editBar]==DRAWN_RHYTHM){
                if(project.moodLocks&(1<<editBar))tell("Locked / unlock this bar in Harmony");
                else{
                    checkpoint();
                    project.strum[editBar]^=1u<<limit((x-47)/17,0,15);
                    tell("Edited this bar / Harmony then Draw for all 8");
                }
                LightLock_Unlock(&lock);return;
            }
            checkpoint();if(x<44){
                project.mute^=1<<l;
                snprintf(status,sizeof status,"%s %s / tap its name again to %s",lanes[l],
                    project.mute&(1<<l)?"off":"on",project.mute&(1<<l)?"hear it":"mute");
            }
            else{
                int step=limit((x-47)/17,0,15);
                if(gridMode==1&&l==2){
                    project.grid[editBar][l]|=1u<<step;project.bass[editBar*16+step]=bassDegree;
                }else if(gridMode==2){
                    project.grid[editBar][l]|=1u<<step;project.accent[editBar][l]^=1u<<step;
                }else if(stamp&&lane==l){project.grid[editBar][l]|=1u<<step;project.chop[l][editBar*16+step]=slice;if(l==3)project.keys[project.activePattern][editBar*16+step]=0;stamp=0;tell("Chop placed");}
                else if(!stamp){
                    if(l==3&&project.moodOn){
                        int bit=1<<step;
                        int on=chordHits(&project,editBar,editBar)&bit;
                        project.grid[editBar][3]=(project.grid[editBar][3]&~bit)|(on?bit:0);
                        for(int b=editBar;b<8;b+=project.bars)if(!(project.moodLocks&(1<<b))){
                            if(project.rhythm[b]==DRAWN_RHYTHM&&!on)project.strum[b]|=bit;
                            if(on)project.strum[b]&=~bit;
                        }
                    }
                    project.grid[editBar][l]^=1u<<step;project.chop[l][editBar*16+step]=0;}
                if(!stamp||lane==l)pinEdit(&project,editBar,l,step);
            }
        }
    }else if(page==GRID&&y>=182&&y<210){if(gridMode==3){
        uint8_t *rule=&project.rule[project.activePattern][ruleLane][16*editBar+ruleStep];
        if(x>=192){
            soundView=x<256;soundHigh=0;
            if(soundView)tell("Draw on hits / bottom resets / Rise spans bars");
            page=STEP_PAGE;LightLock_Unlock(&lock);return;}
        if(!(project.grid[editBar][ruleLane]&(1u<<ruleStep)))tell("Place a hit first in Hits mode");
        else{
            checkpoint();int hit=*rule&3,send=*rule>>2;
            if(x<96)hit=hit<=1?2:hit==2?3:0;else send=(send+1)%4;
            *rule=(send<<2)|hit;
        }
    }else if(gridMode==1)bassDegree=limit(x/40+1,1,8);else if(x>=240){page=MOOD_PAGE;tell("Tap a mood to change chords / Undo goes back");}
        else{checkpoint();project.moodOn=0;project.chordCycleOn=0;project.chord=limit(x/80,0,2);playLane(&synth,&project,3);}}
    else if(page==KIT){
        if(y>=23&&y<69){
            checkpoint();project.kit=limit(x/106,0,2)+3*((y-23)/23);
            editPatch(&project,0)->on=editPatch(&project,1)->on=0;memset(project.source,project.kit,4);memset(project.timbre,0,4);
            project.useFactory=0;
        }else if(y>=70&&y<182){
            int l=(y-70)/28;
            if(x>=45&&(x<83||x>=269)){
                int original=l==2?11:6,count=original+(l<2?19:12);
                int at=project.timbre[l]?original+project.timbre[l]-1:project.source[l];
                at=(at+(x<83?count-1:1))%count;checkpoint();
                if(l>=2)editPatch(&project,l-2)->on=0;
                project.timbre[l]=at<original?0:at-original+1;
                if(at<original)project.source[l]=at;
                project.useFactory|=1<<l;
            }
            playLane(&synth,&project,l);
        }else if(y>=184&&y<209){
            page=x<80?DRUMS:x<160?BASSLINE:LOOK;
            if(page==BASSLINE)tell("Bass too thick? Try One at a time");
        }
    }else if(page==LOOK){
        if(y>=23&&y<48){
            if(x<64)page=KIT;
            else padHit(&synth,&project,limit((x-64)*5/256,0,4),0);
        }else if(y>=51&&y<200){checkpoint();project.palette=x/160+2*((y-51)/78);}

    }else if(page==BASSLINE){
        if(y>=23&&y<51&&x<70)page=KIT;
        else if(y>=23&&y<51&&x>=70){
            checkpoint();
            if(x>=155&&x<229){
                project.bassSpan=(project.bassSpan+1)%8;
                tell(project.bassSpan?"Repeats first notes of bar 1 / tap for length":"Full bass pattern");
                LightLock_Unlock(&lock);return;
            }
            if(x>=229){
                editPatch(&project,0)->on=0;
                int acid=(project.timbre[2]==6||project.timbre[2]==11||(!project.timbre[2]&&project.source[2]>=9))&&(project.useFactory&4||!project.file[2][0]);
                if(acid)project.squelch=(project.squelch+1)%4;
                else{project.timbre[2]=6;project.useFactory|=4;project.squelch=2;tell("Acid on / tap Squelch for more bite");}
            }
            else {editPatch(&project,0)->on=0;project.timbre[2]=0;project.source[2]=(project.source[2]+1)%11;project.useFactory|=4;}
            playLane(&synth,&project,2);
        }
        else if(y>=54&&y<82)bassDegree=x/40+1;
        else if(y>=83&&y<110){
            int mode=x*3/320+1;
            if(project.bassMode!=mode){checkpoint();project.bassMode=mode;}
            tell(mode==BASS_SHORT?"Short hits leave space for the kick":
                 mode==BASS_SINGLE?"Each note ends the one before it":"Bass notes overlap for a fuller sound");
        }
        else if(y>=111&&y<138)bassBrush=x/80;
        else if(y>=140&&y<210){
            int step=x/40+8*((y-140)/35),at=16*editBar+step;
            checkpoint();project.bassStyle[project.activePattern][at]=bassBrush==3?0:bassBrush;
            if(bassBrush==3)project.grid[editBar][2]&=~(1u<<step);
            else {project.grid[editBar][2]|=1u<<step;project.bass[at]=bassDegree;}
            pinEdit(&project,editBar,2,step);
        }
    }else if(page==DRUMS){
        if(y>=23&&y<51&&x<70)page=KIT;
        else if(y>=23&&y<51&&x>=204)openGravity(editBar+1);
        else if(y>=23&&y<51){checkpoint();project.handKit^=1;tell("Switches all six percussion pads / Y undo");}
        else if(y>=54&&y<110){
            brush=x/80+4*((y-54)/28);
            if(brush==0)playLane(&synth,&project,1);
            else if(brush<7)preview(&synth,project.handKit?hands[2*(brush-1)]:factory[brush-1][1]);
        }else if(y>=121&&y<205){
            int step=x/40+8*((y-121)/42);checkpoint();
            project.percHit[project.activePattern][16*editBar+step]=brush==7?0:brush;
            if(brush==7)project.grid[editBar][1]&=~(1u<<step);
            else project.grid[editBar][1]|=1u<<step;
            pinEdit(&project,editBar,1,step);
        }
    }
    else if(page==COMPOSE){
        Composer *g=&project.composer[project.activePattern];
        if(y>=23&&y<49&&x<90)page=GRID;
        else if(y>=23&&y<49&&x>=220){checkpoint();memset(g->pinned,0,sizeof(g->pinned));tell("Hand edits released for this pattern / Y undo");}
        else if(y>=51&&y<80){checkpoint();g->scope=x/80;}
        else if(y>=82&&y<112){checkpoint();g->feel=limit(x/106,0,2);}
        else if(y>=116&&y<149){checkpoint();project.lock^=1<<(x/80);}
        else if(y>=151&&y<180){checkpoint();g->follow=!g->follow;}
        else if(y>=182&&y<210){
            if(synth.trackIndex||synth.queuedPattern)tell("Finish section launch before composing");
            else if(x<160){
                checkpoint();g->seed=g->seed*1664525u+1013904223u+project.revision;
                compose(&project,0);tell("Idea ready / tap Grid to edit");
            }else{
                int slot=0;while(slot<4&&(project.patternMask&(1<<slot)))slot++;
                if(slot==4)tell("All four patterns used / use New idea or Undo");
                else{
                    checkpoint();int original=project.activePattern;switchPattern(&project,slot);
                    project.composer[slot].seed+=0x9e3779b9u+slot;
                    project.composer[slot].follow=0;compose(&project,1);
                    switchPattern(&project,original);launchPattern(&synth,&project,slot);
                    tell("Answer copied / original pattern kept");
                }
            }
        }
    }else if(page==PATTERN){
        if(y>=23&&y<53){checkpoint();if(x<160)project.snap=(project.snap+1)%3;else project.feel=(project.feel+1)%3;}
        if(y>=55&&y<84){checkpoint();if(x<160)project.bpm=limit(project.bpm+(x<80?-1:1),70,180);
            else project.swing=limit(project.swing+(x<240?-1:1),50,70);}
        if(y>=87&&y<116){checkpoint();synth.breathWrite=BREATH_IDLE;project.bars=1<<limit(x/106,0,2);editBar%=project.bars;}
        if(y>=139&&y<168){checkpoint();project.lock^=1<<(x/80);}
        if(y>=174&&y<204){if(x<155)page=COMPOSE;else{checkpoint();project.key=(project.key+1)%12;}}
    }else if(page==FX){
        if(y>=176&&y<210){
            if(!synth.callWrite&&project.siren!=x*6/320)checkpoint();
            project.siren=x*6/320;playCall(&synth,&project,project.siren,0);
        }
        if(y>=146&&y<175){
            SirenLoop *loop=&project.calls[project.activePattern];
            if(synth.callWrite){
                if(x>=80&&x<180){synth.callWrite=0;tell("Cancelled / previous siren loop kept");}
                else tell("Recording ends automatically / Cancel keeps old loop");
            }else if(x<80){
                callBars=callBars==16?1:callBars*2;tell("Length for next recording");
            }else if(x<180){
                if(armCalls(&synth,&project,callBars)){checkpoint();tell("Next bar / tap pads or flick C-stick");}
                else tell("Start playback first");
            }else if(x>=256&&loop->count){
                checkpoint();*loop=(SirenLoop){0};synth.callEnd=0;tell("Siren loop cleared / Y undoes");
            }else if(loop->count){checkpoint();loop->on^=1;tell(loop->on?"Sirens playing":"Sirens paused / echoes ring out");}
            else tell("Tap Rec sirens to make a loop");
        }
        if(y>=24&&y<50){checkpoint();project.morph=limit((x-8)/3,0,100);}
        if(y>=105&&y<131){checkpoint();project.ninth=(project.ninth+1)%3;playLane(&synth,&project,3);}
        if(y>=51&&y<77&&x<160){checkpoint();project.delay=(project.delay/10*10+10)%110;}
        if(y>=51&&y<77&&x>=160){checkpoint();project.room=(project.room/10*10+10)%110;}
        if(y>=78&&y<104){if(x<106)toggleToneWrite();
            else if(x>=212){page=THROWS_PAGE;tell("Hold Echo or Room / slide right for more");}
            else{checkpoint();project.motionOn=synth.writeMotion?1:!project.motionOn;synth.writeMotion=0;}}
    }else if(page==WORD_ECHO){
        const WordMap *map=synth.own[4].words;
        int count=map?map->count:0;
        if(y>=24&&y<51){
            if(x<100)page=VOICE;else{checkpoint();project.lastEcho=!project.lastEcho;}
        }else if(project.vocalFile[0]&&y>=67&&y<115){
            checkpoint();clipDrag=1;project.lastEcho=1;int value=limit((x-8)*1000/303,0,1000);
            if(!project.clipEchoEnd)project.clipEchoEnd=1000;
            if(clipEdge)project.clipEchoEnd=limit(value,project.clipEchoStart+1,1000);
            else project.clipEchoStart=limit(value,0,project.clipEchoEnd-1);
        }else if(project.vocalFile[0]&&y>=117&&y<145){
            if(x<160)clipEdge=x/80;
            else if(x<260){
                if(clipView.hasGap){checkpoint();project.clipEchoStart=clipView.lastStart;project.clipEchoEnd=clipView.lastEnd;project.lastEcho=1;}
                else tell("No clear pause / drag In and Out");
            }else{checkpoint();project.clipEchoStart=project.clipEchoEnd=0;project.lastEcho=1;}
        }else if(!project.vocalFile[0]&&y>=68&&y<120){
            int item=wordPage*6+3*((y-68)/26)+limit(x/106,0,2);
            if(item<count){checkpoint();project.echoWord=item;project.lastEcho=1;}
        }else if(y>=122&&y<145&&count>6){
            if(x<80)wordPage=limit(wordPage-1,0,(count-1)/6);
            if(x>=240)wordPage=limit(wordPage+1,0,(count-1)/6);
        }else if(y>=148&&y<189){
            checkpoint();project.feedback=limit((x-8)*85/300,0,85);
        }
    }else if(page==VOICE){
        if(y>=105&&y<137&&project.whisper==1&&!project.vocalFile[0]){
            if(synth.breathWrite==BREATH_IDLE){checkpoint();project.breathReplay=0;}
            project.breath=limit((x-8)/3,0,100);}
        if(y>=146&&y<174){checkpoint();project.vocalGrid[editBar]^=1u<<(x/20);}
        if(y>=178&&y<209){
            if(project.vocalFile[0]||project.whisper!=1||x>=212)padHit(&synth,&project,4,0);
            else if(x<106){
                if(synth.breathWrite==BREATH_IDLE){
                    checkpoint();synth.breathWrite=BREATH_ARMED;tell("Breath armed for next loop start");
                }else synth.breathWrite=BREATH_IDLE;
            }else{
                checkpoint();project.breathReplay=synth.breathWrite==BREATH_WRITING?1:!project.breathReplay;
                synth.breathWrite=BREATH_IDLE;
            }
        }
    }else if(page==SAMPLES&&y>=155&&y<183){slice=x/80+1;padHit(&synth,&project,lane,slice);
    }else if(page==SAMPLES&&y>=52&&y<82){
        if(x<106)lane=(lane+1)%5;else if(lane==4)page=VOICE;
        else if(lane<2){
            if(x<212)padHit(&synth,&project,lane,0);
            else if(lane==1)page=DRUMS;else{page=GRID;gridMode=0;}
        }else{checkpoint();project.root[lane]=limit(project.root[lane]+(x<212?-1:1),0,127);}
    }
    LightLock_Unlock(&lock);
}
static void fatal(const char *msg){
    consoleInit(GFX_TOP,NULL);printf("Dub Pocket\n\n%s\n\nSTART to exit",msg);
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
}
#include "guide.inc"
int main(void){
    gfxInitDefault();selectConsole();
    mkdir("sdmc:/3ds",0777);mkdir(BASE,0777);mkdir(PROJECTS,0777);mkdir(EXPORTS,0777);mkdir(SAMPLES_DIR,0777);mkdir(IMPORTS,0777);
    LightLock_Init(&lock);LightEvent_Init(&refill,RESET_ONESHOT);starter(&project);resetEngine(&synth);
    static Project prior,candidate;tell("New song picks a style / tap a square to edit");
    randomState^=(unsigned)osGetTime();
    readAlbums(PROJECTS,&albumBook);prior=project;
    int foundProject=0;
    int protectedSongs=0;
    for(int slot=0;slot<SONG_SLOTS;slot++){
        int state=projectStatus(songDir(slot),&candidate);
        if(state!=SONG_OK){
            if(state==SONG_NEWER||state==SONG_IO){
                protectedSongs++;
                snprintf(songNames[slot],20,"%s",state==SONG_NEWER?"Update required":"Check SD");
            }
            continue;
        }
        foundProject=1;songSeconds[slot]=songLength(&candidate);snprintf(songNames[slot],20,"%s",candidate.songName);
        if(candidate.revision>=revision){prior=candidate;revision=candidate.revision;songSlot=slot;}
    }
    if(!foundProject){
        struct stat st;char path[200];int occupied=0;
        for(int i=0;i<2;i++){
            snprintf(path,sizeof(path),"%s/session%d.dp",songDir(0),i);
            if(stat(path,&st)==0||errno!=ENOENT)occupied=1;
        }
        if(occupied){
            int available=nextEmptySong();
            if(available>=0){songSlot=available;mkdir(songDir(songSlot),0777);tell("Opened a free slot / check unreadable saves");}
            else tell("No writable slots / existing projects protected");
        }
    }
    if(foundProject||!songNames[songSlot][0]){songSeconds[songSlot]=songLength(&prior);snprintf(songNames[songSlot],20,"%s",prior.songName);}
    restore(prior);
    if(protectedSongs)tell("Protected songs / check Library before editing");
    else if(!foundProject){lesson=PAUSE_GUIDE;tell("First loop / follow the white outline below");}
    if(R_FAILED(ndspInit())){fatal("Audio DSP unavailable. Check\nsdmc:/3ds/dspfirm.cdc");gfxExit();return 1;}
    buffers=linearAlloc(slots*BLOCK*4);
    if(!buffers){fatal("Audio buffer allocation failed");ndspExit();gfxExit();return 1;}
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);ndspChnSetRate(0,NDSP_SAMPLE_RATE);
    ndspChnSetInterp(0,NDSP_INTERP_LINEAR);ndspChnSetFormat(0,NDSP_FORMAT_STEREO_PCM16);
    float mix[12]={1,1};ndspChnSetMix(0,mix);
    for(int i=0;i<slots;i++){waveBuf[i].data_vaddr=buffers+2*BLOCK*i;waveBuf[i].nsamples=BLOCK;}
    ndspSetCallback(audioWake,NULL);running=1;audioThread=threadCreate(stream,NULL,32768,0x24,-2,false);
    if(!audioThread){fatal("Could not start audio thread");goto cleanup;}
    int pendingGrid=0,gridX=0,gridY=0,soloLane=-1;uint64_t gridStart=0,soloStart=0;
    int frame=0,padActive=0,morphDrag=0,breathDrag=0,feedbackDrag=0;
    aptHookCookie hook;aptHook(&hook,liveHook,NULL);voc.level=75;
    while(aptMainLoop()){
        hidScanInput();u32 down=hidKeysDown(),held=hidKeysHeld();
        if((down&KEY_START)&&!panel.editingText&&panel.deleteMode!=2)break;
        reap(0);finishVoice(0);
        finishRecorder(0);finishCue(0);
        if(setMode){
            concertUI(down,held,frame);
            frame=(frame+1)%600;gspWaitForVBlank();continue;
        }
        if(!packLoader&&!listening&&page==PACKS&&!lesson&&!(down&KEY_TOUCH)){
            if(down&KEY_B){page=LIBRARY;tell("Your song library");}
            else if(down&KEY_X)beginPreview();
            else if(packCount&&(down&(KEY_DDOWN|KEY_DUP|KEY_DRIGHT|KEY_DLEFT))){
                int delta=down&KEY_DDOWN?1:down&KEY_DUP?-1:down&KEY_DRIGHT?4:-4;
                packSelected=limit(packSelected+delta,0,packCount-1);
                tell("X preview / left or right moves four songs");
            }
            down&=~(KEY_X|KEY_B|KEY_DDOWN|KEY_DUP|KEY_DRIGHT|KEY_DLEFT);
        }
        if(!packLoader&&!listening&&page==PACKS&&!lesson&&(down&KEY_TOUCH)){
            touchPosition pen;hidTouchRead(&pen);
            if(pen.py>=178&&pen.py<210&&pen.px<106){beginPreview();down=held=0;}
        }
        if(packLoader||listening){
            previewFrame(down,frame);
            frame=(frame+1)%600;gspWaitForVBlank();continue;
        }
        if(page!=LIBRARY)panel.deleteMode=0;
        if(panel.deleteMode==1&&(down&KEY_B)){
            panel.deleteMode=0;down=held=0;tell("Song kept");
        }
        if(panel.editingText||panel.deleteMode==2){
            touchPosition pos={0};
            if(down&KEY_TOUCH)hidTouchRead(&pos);
            if(panel.editingText){
                int action=down&KEY_B?EDIT_CANCEL:down&KEY_TOUCH?phraseTap(&panel.draft,pos.px,pos.py):EDIT_KEEP;
                if(action==EDIT_CANCEL){panel.editingText=0;tell("Phrase unchanged");}
                if(action==EDIT_APPLY)applyPhrase();
            }else if(down&KEY_B){panel.deleteMode=0;tell("Song kept");}
            else if((down&KEY_TOUCH)&&pos.py>=174&&pos.py<230){
                if(pos.px>=8&&pos.px<156){panel.deleteMode=0;tell("Song kept");}
                if(pos.px>=164&&pos.px<312)confirmDelete();
            }
            down=held=0;pendingGrid=0;
        }
        panel.voiceBusy=voiceWorker!=NULL;
        if(lesson){
            touchPosition pos={0};
            if(down&KEY_TOUCH)hidTouchRead(&pos);
            guideInput(down,held,pos.px,pos.py);
            down=0;held=lesson==RELEASE_GUIDE?(held&KEY_L):0;
            pendingGrid=0;
        }
        if(down&KEY_TOUCH){touchPosition t;hidTouchRead(&t);morphDrag=page==FX&&t.py>=24&&t.py<50;breathDrag=page==VOICE&&!project.vocalFile[0]&&project.whisper==1&&t.py>=105&&t.py<137;feedbackDrag=page==WORD_ECHO&&t.py>=148&&t.py<189;
            if(page==MIXER&&mixEQ<2&&t.px<56&&t.py>=46&&t.py<201){soloLane=(t.py-46)/31;soloStart=osGetTime();}
            else if(page==GRID&&gridMode==0&&!stamp&&t.px>=47&&t.py>=60&&t.py<180&&(t.py-60)%30<28){
                pendingGrid=1;gridX=t.px;gridY=t.py;gridStart=osGetTime();
            }else touch(t.px,t.py);
        }
        if(page!=MUTE_GRID||!(held&KEY_TOUCH))muteDrag=-1;
        else if(muteDrag>=0&&!(down&KEY_TOUCH)){
            touchPosition pen;hidTouchRead(&pen);
            if(pen.py<108||pen.py>=210||pen.px>=320)muteDrag=-1;
            else{
                int cell=pen.px/40+8*((pen.py-108)/51);
                if(cell!=muteDrag){
                    LightLock_Lock(&lock);
                    paintMute(&project,selected,muteBar,muteLane,muteDrag,cell,muteOff);
                    muteDrag=cell;changed();LightLock_Unlock(&lock);
                }
            }
        }
        if(droneDrag){
            if(page!=PADS||padMode!=9||!(held&KEY_TOUCH))droneDrag=0;
            else if(!(down&KEY_TOUCH)){
                touchPosition pen;hidTouchRead(&pen);LightLock_Lock(&lock);
                droneMove(pen.px);LightLock_Unlock(&lock);
            }
        }
        if(gravityDrag){
            if(page!=PADS||padMode!=8||!(held&KEY_TOUCH))gravityDrag=0;
            else if(!(down&KEY_TOUCH)){
                touchPosition pen;hidTouchRead(&pen);LightLock_Lock(&lock);
                gravityMove(pen.px);LightLock_Unlock(&lock);
            }
        }
        if(page!=VHS_PAGE||!(held&KEY_TOUCH))filmDrag=-1;
        if(filmDrag>=0){
            touchPosition pen;hidTouchRead(&pen);LightLock_Lock(&lock);
            filmMove(pen.px);LightLock_Unlock(&lock);
        }
        if(page!=THROWS_PAGE)throwArm=0;
        if(page!=SWEEP_PAGE)sweepArm=0;
        if(page!=SWEEP_PAGE&&page!=DJ_PAGE)slipArm=0;
        if(throwDrag){
            LightLock_Lock(&lock);
            if(page!=THROWS_PAGE||!(held&KEY_TOUCH)||!synth.toss.owner){
                if(synth.toss.writing)changed();
                synth.toss.owner=throwDrag=0;
            }else{
                touchPosition pen;hidTouchRead(&pen);
                synth.toss.amount=throwAmount(synth.toss.room,pen.px);
            }
            LightLock_Unlock(&lock);
        }
        if(page!=MASTER_PAGE||!(held&KEY_TOUCH)){
            if(masterDrag==0){
                LightLock_Lock(&lock);
                if(synth.shineWrite){
                    synth.shineWrite=shineArm=0;changed();tell("Sweep loops / Rec sweep to overdub");
                }
                LightLock_Unlock(&lock);
            }
            if(page!=MASTER_PAGE)shineArm=0;
            masterDrag=-1;
        }
        if(masterDrag>=0){
            touchPosition pen;hidTouchRead(&pen);LightLock_Lock(&lock);
            masterMove(masterDrag,pen.px);LightLock_Unlock(&lock);
        }
        if(headDrag){
            if(page!=PADS||padMode!=10||!(held&KEY_TOUCH))headDrag=0;
            else if(!(down&KEY_TOUCH)){
                touchPosition pen;hidTouchRead(&pen);LightLock_Lock(&lock);
                drawHead(pen.px,pen.py);LightLock_Unlock(&lock);
            }
        }
        if(inkDrag){
            if(page!=PADS||padMode!=7||!(held&KEY_TOUCH))inkDrag=0;
            else if(!(down&KEY_TOUCH)){
                touchPosition pen;hidTouchRead(&pen);LightLock_Lock(&lock);
                inkMove(pen.px,pen.py);LightLock_Unlock(&lock);
            }
        }
        if(bowlDrag){
            touchPosition finger={0};if(held&KEY_TOUCH)hidTouchRead(&finger);
            LightLock_Lock(&lock);
            if(page!=PADS||padMode!=5||!(held&KEY_TOUCH)){
                bowlDrag=0;synth.nature.input=0;
            }else if(!(down&KEY_TOUCH)){
                if(bowlDrag==1)moveBowl(finger.px,finger.py);
                else project.nature.volume=limit(((int)finger.px-8)*100/192,0,100);
            }
            LightLock_Unlock(&lock);
        }
        if(sweepDrag){
            LightLock_Lock(&lock);
            if(page!=SWEEP_PAGE||!(held&KEY_TOUCH)){
                if(synth.sweepWrite)changed();
                sweepDrag=synth.sweep.down=synth.sweepWrite=0;
            }
            else{touchPosition pen;hidTouchRead(&pen);sweepMove(pen.px,pen.py);}
            LightLock_Unlock(&lock);
        }
        if(page!=DJ_PAGE)echoArm=0;
        if(!(held&KEY_TOUCH)||page!=DJ_PAGE){
            if(deckFeedback){
                LightLock_Lock(&lock);
                if(synth.feedbackWrite)changed();
                synth.feedbackTouch=synth.feedbackWrite=0;
                LightLock_Unlock(&lock);
            }
            deckHold=deckFeedback=0;
        }
        if(deckFeedback){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            deckLevel(t.px);LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=GRID)gridDialDrag=-1;
        if(gridDialDrag>=0){
            touchPosition t;hidTouchRead(&t);
            int delta=(int)t.px-dialStartX+dialStartY-(int)t.py;
            if(delta||dialTouched){
                LightLock_Lock(&lock);
                int value=limit(dialStartValue+delta,0,100);
                if(value!=effectiveTone(gridDialDrag)){
                    if(!dialTouched){checkpoint();dialTouched=1;}
                    setTone(gridDialDrag,value);
                }
                LightLock_Unlock(&lock);
            }
        }
        if(!(held&KEY_TOUCH)||page!=STUDIO_PAGE)studioDrag=-1;
        if(!(held&KEY_TOUCH)||page!=XY_PAGE)xyDrag=0;
        if(studioDrag>=0||xyDrag){touchPosition pos;hidTouchRead(&pos);LightLock_Lock(&lock);studioMove(pos.px,pos.py);LightLock_Unlock(&lock);}
        if(soloLane>=0){
            if(page!=MIXER||!(held&KEY_TOUCH)){
                LightLock_Lock(&lock);int wasSolo=synth.soloMask!=0;synth.soloMask=0;LightLock_Unlock(&lock);
                if(page==MIXER&&!wasSolo)touch(20,48+31*soloLane);
                soloLane=-1;
            }else if(osGetTime()-soloStart>=320){
                LightLock_Lock(&lock);synth.soloMask=1u<<soloLane;LightLock_Unlock(&lock);
            }
        }
        if(pendingGrid){
            if(page!=GRID)pendingGrid=0;
            else if(!(held&KEY_TOUCH)){pendingGrid=0;touch(gridX,gridY);}
            else if(osGetTime()-gridStart>=350){
                pendingGrid=0;toolsOpen=1;gridMode=3;tell("Hit sets when it plays / Echo sets repeats");ruleLane=(gridY-60)/30;ruleStep=limit((gridX-47)/17,0,15);
                tell("Tap Sound to draw each hit or Edit for timing");
            }
        }
        if(page!=LIVE_VOX||!(held&KEY_TOUCH))formantDrag=0;
        if(formantDrag){
            touchPosition t;hidTouchRead(&t);
            LightLock_Lock(&lock);voc.formant=limit(((int)t.px+1)/19-8,-8,8);LightLock_Unlock(&lock);
        }
        if(page!=LIVE_VOX&&(micRing||voc.source))endLive();
        if(page!=MIC_PAGE&&micClip.recording)stopMicrophone(&micClip);
        if(page==MIC_PAGE&&updateMicrophone(&micClip))tell(micClip.frames?"Mic clip ready":"No microphone samples received");
        if(!(held&KEY_TOUCH)||page!=MIC_PAGE)micDrag=0;
        if(micDrag&&(held&KEY_TOUCH)){touchPosition t;hidTouchRead(&t);setMicTrim(t.px);}
        if(!(held&KEY_TOUCH)||page!=WORD_ECHO)clipDrag=0;
        if(clipDrag){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);int value=limit(((int)t.px-8)*1000/303,0,1000);
            if(clipEdge)project.clipEchoEnd=limit(value,project.clipEchoStart+1,1000);
            else project.clipEchoStart=limit(value,0,project.clipEchoEnd-1);
            changed();LightLock_Unlock(&lock);
        }
        if(page!=LIVE_PAGE)blendView=0;
        if(!(held&KEY_TOUCH)||!blendView||(down&KEY_Y))blendDrag=0;
        if(blendDrag){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            if(synth.rideDone)blendDrag=0;
            else if(project.blend[project.activePattern].target)handBlend(t.px);
            LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=STEP_PAGE||!soundView||(down&KEY_Y))soundDrag=0;
        if(soundDrag){
            touchPosition pos;hidTouchRead(&pos);LightLock_Lock(&lock);
            if(pos.py>=108&&pos.py<182&&!synth.trackIndex&&!synth.stage.mode&&!(project.lock&(1<<ruleLane)))
                drawSound(pos.px,pos.py);
            LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=STEP_PAGE)velocityDrag=0;
        if(velocityDrag){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            project.shape[project.activePattern][ruleLane][16*editBar+ruleStep].velocity=limit(1+((int)t.px-8)*126/303,1,127);
            changed();LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=SYNTH_PAGE)patchDrag=-1;
        if(patchDrag>=0){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            if(patchOwner==project.activePattern){patchMove(t.px);changed();}
            else patchDrag=-1;
            LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=PLAY_FX||fxTab!=1){
            grainDrag=-1;
            if(synth.grains.punch){LightLock_Lock(&lock);synth.grains.punch=0;LightLock_Unlock(&lock);}
        }
        if(grainDrag>=0){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            textureMove(t.px);changed();LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=PULSE_PAGE)pulseDrag=-1;
        if(pulseDrag>=0){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            pulseMove(t.px);changed();LightLock_Unlock(&lock);
        }
        if(!(held&KEY_TOUCH)||page!=MIXER)mixDrag=-1;
        if(mixDrag>=0&&(held&KEY_TOUCH)){
            touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            mixMove(t.px);
            changed();LightLock_Unlock(&lock);
        }
        if(morphDrag&&(held&KEY_TOUCH)){touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            project.morph=limit(((int)t.px-8)/3,0,100);LightLock_Unlock(&lock);changed();}
        else morphDrag=0;
        if(feedbackDrag&&(held&KEY_TOUCH)){touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            int value=limit(((int)t.px-8)*85/300,0,85);
            if(project.feedback!=value){project.feedback=value;changed();}
            LightLock_Unlock(&lock);
        }else feedbackDrag=0;
        if(breathDrag&&(held&KEY_TOUCH)){touchPosition t;hidTouchRead(&t);LightLock_Lock(&lock);
            int value=limit(((int)t.px-8)/3,0,100);
            if(project.breath!=value){project.breath=value;changed();}
            LightLock_Unlock(&lock);
        }else breathDrag=0;
        if(page==CUE_PAGE)down&=~(KEY_X|KEY_Y|KEY_ZL|KEY_ZR);
        if((down&KEY_Y)&&page!=STAGE_PAGE){padWrite=0;if(page==ALBUM_PAGE||page==ALBUM_PICK)undoAlbum();else undo();}
        if(down&KEY_SELECT)record();
        circlePosition cp={0};if(!lesson&&!panel.editingText&&panel.deleteMode!=2)hidCircleRead(&cp);
        LightLock_Lock(&lock);
        if(page!=PLAY_FX||fxTab!=2||!remixView||(down&KEY_Y)||!synth.playing){
            synth.remix.pad=0;remixDrag=0;
            if(page!=PLAY_FX||fxTab!=2||!remixView)remixView=remixWrite=0;
        }else if(!(held&KEY_TOUCH)){
            synth.remix.held=0;remixDrag=0;
        }else if(remixDrag&&remixView==1){
            touchPosition pos;hidTouchRead(&pos);
            if(pos.py>=86&&pos.py<210){
                int part=1+pos.px/80+4*((pos.py-86)/31);
                if(part!=cutPad){cutPad=part;remixPress(&synth,&project,part,remixRate,remixWrite);}
            }else synth.remix.held=0;
        }
        if(remixEdits!=synth.remix.edits){remixEdits=synth.remix.edits;changed();}
        if(page==CHORD_PADS){
            if(down&KEY_X)chordPadTouch(40,40);
            u32 dirs[]={KEY_DLEFT,KEY_DUP,KEY_DRIGHT,KEY_DDOWN};
            for(int j=0;j<4;j++)if(down&dirs[j]){
                chordPadTouch(40+80*j,held&KEY_B?145:85);break;
            }
            down&=~(KEY_X|KEY_DLEFT|KEY_DUP|KEY_DRIGHT|KEY_DDOWN|KEY_B);
        }
        if((down&KEY_A)&&!cue.armed)transport();
        if(down&KEY_X){if(page==LIVE_PAGE){
                if(synth.playing&&!synth.stage.mode&&synth.step>=0&&(synth.step&15)<15){
                    synth.liveNow=LIVE_FILL;
                    if(!((project.mute|project.lock|(synth.trackIndex?partMutes(&project,synth.trackIndex-1,synth.sectionBar,synth.step):0))&2)&&
                       !(project.composer[project.activePattern].pinned[synth.step/16][1]&(1u<<(synth.step&15))))
                        playLane(&synth,&project,1);
                    tell("Fill this bar / normal beat returns next bar");
                }else liveAction(120,91);
            }else if(page==STAGE_PAGE){if(synth.stage.mode!=STAGE_READY)armStage(&synth);}
            else if(page==PADS)padAccent=!padAccent;else vary();}
        static unsigned lastSongEdits;
        if(lastSongEdits!=synth.songEdits){lastSongEdits=synth.songEdits;changed();}
        if(page!=DJ_PAGE&&page!=SWEEP_PAGE&&page!=ARRANGE)synth.songWrite=0;
        if(synth.trackIndex)sweepArm=slipArm=echoArm=0;
        panel.songWrite=synth.songWrite;
        int repeatReady=(page==XY_PAGE||page==DJ_PAGE||page==SWEEP_PAGE)&&synth.playing;
        setRepeatMode(&synth,project.djSlip);
        setRepeatReady(&synth,repeatReady);
        int outHeld=page==DJ_PAGE&&(deckHold==6||(held&KEY_R));
        if(!!outHeld!=echoOutHeld){
            if(!outHeld&&synth.echoWrite)changed();
            if(!setEchoOut(&synth,&project,!!outHeld)&&outHeld)tell("Play a beat first / release and try again");
            else if(outHeld&&echoArm){
                checkpoint();synth.echoWrite=project.activePattern+1;
                project.echoes[project.activePattern].on=1;
                tell("Echo Out / move feedback or lift to loop");
            }
            echoOutHeld=!!outHeld;
        }
        if(!echoArm)synth.echoWrite=0;
        panel.echoArm=echoArm;
        panel.feedbackRead=synth.feedbackTouch?synth.feedbackTouch:synth.feedbackRead;
        panel.djOut=synth.echoOutActive;
        int division=repeatReady&&deckHold>=2&&deckHold<=5?deckHold-1:0;
        if(repeatReady){
            if(held&KEY_DDOWN)division=1;
            else if(held&KEY_DLEFT)division=2;
            else if(held&KEY_DRIGHT)division=3;
            else if(held&KEY_DUP)division=4;
        }
        if(division&&!slipHeld&&slipArm){
            checkpoint();synth.slipWrite=project.activePattern+1;
            project.slips[project.activePattern].on=1;
            tell("Recording slip / lift to loop");
        }
        if(!division||!slipArm){
            if(synth.slipWrite)changed();
            synth.slipWrite=0;
        }
        slipHeld=division;
        setBeatRepeat(&synth,division);
        panel.slipArm=slipArm;
        panel.slipReplay=division||!synth.repeatPlaying?0:synth.slipTarget;
        panel.repeatDivision=division?division:synth.repeatPlaying;
        synth.grains.holdOrder=0;
        if(page==PLAY_FX&&fxTab==2){
            synth.grains.holdOrder=(held&KEY_DLEFT)?2:(held&KEY_DRIGHT)?3:
                (held&KEY_DUP)?4:(held&KEY_DDOWN)?1:0;
            down&=~(KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT|KEY_DUP);
        }
        if(!perf.fast&&page==FX){
            if(down&KEY_DUP)down|=KEY_CSTICK_UP;
            if(down&KEY_DDOWN)down|=KEY_CSTICK_DOWN;
            if(down&KEY_DLEFT)down|=KEY_ZL;
            if(down&KEY_DRIGHT)down|=KEY_ZR;
            down&=~(KEY_DDOWN|KEY_DUP|KEY_DLEFT|KEY_DRIGHT);
        }
        const u32 pads[]={KEY_DDOWN,KEY_DLEFT,KEY_DRIGHT,KEY_DUP,KEY_B};
        for(int l=0;l<5;l++)if(down&pads[l]){
            if((page==XY_PAGE||page==DJ_PAGE||page==SWEEP_PAGE)&&l<4)continue;
            if(page==STAGE_PAGE&&l<4){if(synth.stage.mode!=STAGE_READY&&(project.patternMask&(1<<l)))synth.stage.next.pattern=l;}
            else if(page==PADS){tapPad((PadNote){.lane=l,.degree=l==2?1:0});}
            else if(page==SAMPLES&&l<4){slice=l+1;padHit(&synth,&project,lane,slice);}
            else padHit(&synth,&project,l,0);
        }
        if(down&(KEY_CSTICK_UP|KEY_CSTICK_DOWN)){
            int dir=(down&KEY_CSTICK_UP)?1:-1;
            playCall(&synth,&project,project.siren,dir);
            tell(dir>0?"Siren / pitch up":"Siren / pitch down");
        }
        if(page==STAGE_PAGE&&(down&(KEY_ZL|KEY_ZR)))synth.stage.next.harmony=(synth.stage.next.harmony+(down&KEY_ZL?3:1))%4;
        else if(down&(KEY_ZL|KEY_ZR)){checkpoint();project.moodOn=0;project.chordCycleOn=0;project.chord=(project.chord+(down&KEY_ZL?2:1))%3;playLane(&synth,&project,3);}
        if(synth.rideDone){blendDrag=0;blendPad=2;}
        if(blendPad==2&&abs(cp.dx)>30){ /* Release before overriding the new loop. */ }
        else if(page==LIVE_PAGE&&blendView&&abs(cp.dx)>30&&project.blend[project.activePattern].target){
            Blend *b=&project.blend[project.activePattern];
            if(!blendPad&&!synth.rideState)checkpoint();
            blendPad=1;
            int pos=synth.rideState?synth.hand.amount:(b->cycle||project.ride[project.activePattern].on)?synth.blendNow:b->amount;
            handBlend(8+3*(pos+(cp.dx>0?1:-1)*(abs(cp.dx)>100?3:1)));
        }else blendPad=0;
        if(page!=CUE_PAGE&&(abs(cp.dy)>22||(page==GRID&&abs(cp.dx)>22))){
            if(!padActive){checkpoint();padActive=1;}
            if(abs(cp.dy)>22)setTone(0,limit(effectiveTone(0)+(cp.dy>0?1:-1)*(abs(cp.dy)>95?3:1),0,100));
            if(page==GRID&&abs(cp.dx)>22)setTone(1,limit(effectiveTone(1)+(cp.dx>0?1:-1)*(abs(cp.dx)>95?3:1),0,100));
        }else padActive=0;
        synth.throwD=deckHold==1||!!(held&(KEY_L|KEY_CSTICK_LEFT));panel.djThrow=synth.throwD||!!(synth.songRead.slip&16);synth.throwR=!!(held&KEY_CSTICK_RIGHT)||(page!=DJ_PAGE&&!!(held&KEY_R));
        if(lastRecall!=synth.recallCount){
            lastRecall=synth.recallCount;
            if(lastRecall){changed();tell("Mix recalled / Undo brings the last mix back");}
        }
        if(voc.finished){voc.finished=0;changed();tell("Voice motion looping / tap Loop for manual");}
        panel.singWrite=voc.writing;panel.singLoop=project.vocalRide[project.activePattern].on;
        panel.singStack=voc.stack;panel.singFormant=voc.formant;
        panel.singOn=micRing||voc.source;panel.singSource=voc.source;panel.singLevel=voc.level;panel.singStyle=voc.style;
        panel.singBars=liveBars;panel.singPeak=panel.singOn?(int)fminf(100,voc.meter*240):0;
        panel.singReady=lastMix(&voc.past,liveBars).frames!=0;
        panel.liveReady=lastMix(&past,printBars).frames!=0;panel.printLive=printLive;
        panel.printFrom=printFrom;panel.printBars=printBars;panel.printReady=printed.pcm!=NULL;
        panel.vocStyle=vocStyle;panel.vocWet=vocWet;panel.vocPad=0;
        if(page==VOCODER_PAGE&&vocalBank.pcm){
            for(int i=0;i<24;i++){
                const Voice *hit=&synth.voice[i];
                if(hit->sample.pcm==vocalBank.pcm&&hit->pos<hit->sample.frames&&hit->fade>0&&hit->gateFrames>=0)
                    panel.vocPad=1+16*hit->pos/vocalBank.frames;
            }
        }
        panel.vocReady=vocalBank.pcm!=NULL;panel.vocMic=vocMic;panel.vocCount=vocPieces;
        panel.vocConfirm=vocConfirm;panel.vocMajor=vocMajor(&project);
        panel.printSource=printSource;panel.printLength=printLength;panel.printTempo=printTempo;
        memcpy(panel.printPeaks,printView.peak,sizeof panel.printPeaks);
        panel.remix=remixView;panel.remixWrite=remixWrite;panel.remixRate=remixRate;
        panel.remixPad=synth.remix.pad;panel.attacks=synth.own[3].attacks;
        if(remixView){
            Sample *source=&synth.own[3];
            int smart=project.texture.slices==3;
            panel.remixLit=0;
            for(int i=0;i<16;i++){
                int from=sliceFrame(source,i,smart),to=sliceFrame(source,i+1,smart);
                panel.cutLength[i]=source->frames?limit((to-from)*480/source->frames,2,62):0;
                for(int j=0;j<24;j++){
                    Voice *v=&synth.voice[j];
                    if(v->mixLane==3&&v->sample.pcm==source->pcm&&v->sample.frames==to&&
                       v->pos<to&&v->gateFrames>=0&&v->fade>0)panel.remixLit=i+1;
                }
            }
        }
        panel.fxTab=fxTab;panel.fxBar=fxBar%project.bars;panel.rootPad=rootPad;
        panel.qualityPad=qualityPad;panel.majorPad=majorPad;panel.cutPad=cutPad;panel.hitStep=hitStep;panel.punch=synth.grains.punch;
        for(int i=0;i<4;i++)panel.grainDots[i]=page==PLAY_FX&&fxTab==1?synth.grains.grain[i].age:0;
        if(synth.rideDone){synth.rideDone=0;changed();tell("Moves saved / replaying now");}
        if(synth.callDone){
            if(synth.callDone==1){changed();tell("Siren loop saved / Y undoes");}
            else tell("Previous siren loop kept");
            synth.callDone=0;
        }
        if(page==SWEEP_PAGE){
            SweepPoint pt=synth.sweepDisplay;
            panel.sweepArm=sweepArm;
            panel.sweepPlay=!synth.sweep.down&&pt.effect;
            panel.sweepMode=synth.sweep.mode;
            if(synth.sweep.down||panel.sweepPlay){
                memmove(panel.sweepX+1,panel.sweepX,11);memmove(panel.sweepY+1,panel.sweepY,11);
                panel.sweepX[0]=panel.sweepPlay?pt.x:synth.sweep.x;
                panel.sweepY[0]=panel.sweepPlay?pt.y:synth.sweep.y;
                panel.sweepEffect=panel.sweepPlay?pt.effect-1:panel.sweepMode;
                if(panel.sweepPoints<12)panel.sweepPoints++;
            }else panel.sweepPoints=0;
        }
        if(page!=CHORD_PADS||!synth.playing)chordWrite=0;
        if(page==CHORD_PADS){
            panel.keyCount=synth.keyCount;panel.keyCode=synth.keyCode;
            memcpy(panel.keyNotes,synth.keyNotes,sizeof panel.keyNotes);
            panel.chordShift=!!(held&KEY_B);
            panel.chordWrite=chordWrite;panel.chordSnap=chordSnap;panel.chordFresh=chordFresh;
            panel.chordMajor=chordMajor;panel.chordQuality=chordQuality;panel.chordLit=chordLight?chordLit+1:0;
            if(chordLight)chordLight--;
        }
        if(page==THROWS_PAGE){
            panel.throwArm=throwArm;panel.throwLane=throwLane;
            panel.throwPos=synth.step*2+synth.breathSub/2;
            memcpy(panel.throwValue,synth.toss.value,6);
        }
        panel.callWrite=synth.callWrite;panel.callStep=synth.callStep;panel.callBars=callBars;
        panel.callFlash=synth.callFlash>0;panel.callVoice=synth.callVoice;panel.callCount=synth.draft.count;
        panel.rideState=synth.rideState;panel.rideBars=rideBars;
        panel.rideAt=synth.rideAt;panel.rideTarget=synth.rideTarget;
        panel.hand=synth.hand;
        panel.blendView=blendView;panel.blendNow=synth.blendNow;
        panel.liveNext=synth.liveNext;panel.liveNow=synth.liveNow;panel.liveBeat=synth.step&15;panel.mixEQ=mixEQ;
        for(int i=0;i<6;i++)panel.reduction[i]=mixEQ==5?(synth.rhythmPulse[i]?100:0):(int)(100*(mixEQ==4?synth.driftNow[i]:synth.reduction[i])+.5f);
        if(panel.p.activePattern!=project.activePattern){editBar=0;if(!synth.trackIndex&&!panel.trackIndex&&!synth.stage.mode)changed();}
        editBar%=project.bars;
        if(page==PADS&&!synth.playing)padWrite=0;
        if(page==WORD_ECHO){panel.clipView=clipView;panel.clipEdge=clipEdge;}
        static unsigned lastAirTime;
        for(int k=0;k<4;k++){
            if(panel.airGlow[k])panel.airGlow[k]--;
            if(synth.air.time!=lastAirTime&&synth.air.lit[k]&&project.air.on&&project.air.level&&!synth.soloMask){
                panel.airGlow[k]=12;panel.airPitch[k]=synth.air.lit[k];
            }
        }
        lastAirTime=synth.air.time;
        if(page==PADS&&padMode==4){
            panel.airProgress=synth.air.time?((synth.air.time-1)/16)&63:0;panel.airAt=(synth.air.time-1)&31;panel.airCount=synth.air.count;panel.airBar=airBar;
            memcpy(panel.airGrid,project.air.caught?project.air.loop:synth.air.history,sizeof panel.airGrid);
        }
        if(!synth.playing&&synth.nature.writing){
            synth.nature.writing=0;project.nature.repeat=synth.nature.steps>0;changed();
        }
        panel.bowlWriting=synth.nature.writing;
        if(page==PADS&&padMode==5){
            panel.bowlForce=synth.nature.input?synth.nature.input:project.nature.repeat&&synth.playing?synth.nature.playing:0;
            panel.bowlWriting=synth.nature.writing;panel.bowlSteps=synth.nature.steps;panel.bowlPhase=bowlPhase;
        }
        if(!project.phraseInk.two)inkBar=0;
        panel.inkAt=(synth.air.time-1)&(project.phraseInk.two?31:15);
        if(page==PADS&&padMode==7){
            for(int i=0;i<32;i++)panel.inkHeard[i]=synth.inkRun.heard[(synth.air.time+i)&31];
        }
        panel.shineArm=shineArm;panel.shineWrite=synth.shineWrite;
        panel.shineInput=synth.shineInput;panel.shineSub=synth.breathSub;
        panel.masterMeter=page==MASTER_PAGE&&project.master.on?(int)(synth.output.reduction*100):0;
        panel.headShape=headShape;panel.headPick=headPick;panel.headErase=headErase;
        if(page==PADS&&padMode==10)for(int k=0;k<4;k++)panel.headAt[k]=synth.heads[k].cell;
        panel.inkBar=inkBar;panel.inkErase=inkErase;
        if(page!=PADS||padMode!=8||synth.gravity.slot!=project.activePattern||
           synth.trackIndex||synth.stage.mode||synth.liveNow||synth.gravity.bar>project.bars){
            synth.gravity.preview=0;
            if(padMode==8)padMode=6;
        }else{
            panel.gravity=synth.gravity;
            panel.gravityBar=synth.gravity.bar?synth.gravity.bar-1:synth.step<0?0:synth.step/16;
            double len=synth.breathQuarter*BREATH_POINTS;
            float frac=len>0?1-synth.remaining/len:0;
            panel.gravityPhase=synth.step<0||synth.step/16!=panel.gravityBar?0:(synth.step&15)+fminf(.999f,fmaxf(0,frac));
        }
        if(page==PADS&&padMode==9){
            DroneChord *chord=&synth.droneRun.chord[synth.droneRun.current];
            for(int i=0;i<3;i++){panel.droneNotes[i]=chord->note[i];panel.dronePhase[i]=(int)chord->phase[2*i];}
        }
        panel.grooveTarget=grooveTarget;panel.grooveBar=grooveBar;
        panel.padMode=padMode;panel.padWrite=padWrite;panel.padAccent=padAccent;panel.padEighth=padEighth;
        if(!synth.playing)synth.writeMotion=0;
        if(page!=XY_PAGE||!synth.playing)synth.padMotionWrite=0;
        panel.freshMode=freshMode;
        panel.soundingDegree=synth.step<0?project.chordPath[0]:synth.cycleDegree;
        panel.filterNow=effectiveTone(0);panel.resNow=effectiveTone(1);
        panel.filterNow-=(int)(panel.filterNow*.88f*synth.driftNow[2]);
        panel.resNow+=(int)((100-panel.resNow)*.75f*synth.driftNow[3]);
        if(page==MOOD_EDIT&&!project.mood)page=MOOD_PAGE;
        panel.chordBrush=chordBrush;panel.housePick=housePick;panel.moodEdit=moodEdit;panel.moodStep=moodStep;panel.moodBar=synth.step<0?0:synth.moodBar;
        panel.chordSlot=chordSlot;panel.chordBar=synth.chordBar;
        panel.xyWrite=synth.padMotionWrite;panel.studioLane=studioLane;
        int readXY=project.padMotionOn&&!synth.padMotionWrite&&synth.playing&&synth.step>=0;
        panel.xyMorph=readXY?project.padMorph[synth.step]:project.morph;panel.xyRoom=readXY?project.padRoom[synth.step]:project.room;
        panel.padLane=padLane;panel.padIndex=padIndex;panel.padLight=padLight;if(padLight)padLight--;
        panel.soloMask=synth.soloMask;panel.stage=synth.stage;panel.queued=synth.queuedPattern;panel.song=songSlot;panel.soundView=soundView;panel.soundHigh=soundHigh;panel.ruleLane=ruleLane;panel.ruleStep=ruleStep;panel.pass=synth.pass;panel.gridMode=gridMode;panel.degree=bassDegree;
        panel.cueSlot=cue.selected;panel.cueReady=cue.ready;panel.cueBpm=cue.ready?cue.next.bpm:0;
        panel.cueArmed=cue.armed;panel.cueEcho=cue.echo;
        panel.shelf=page==ALBUM_PICK?pickShelf:(page==LIBRARY||page==CUE_PAGE)?shelf:songSlot/8;memcpy(panel.songs,&songNames[8*panel.shelf],sizeof(panel.songs));panel.words=synth.own[4].words;
        if(panel.words&&panel.words->count)wordPage=limit(wordPage,0,(panel.words->count-1)/6);
        panel.planStyle=planStyle;panel.planMin=planMin;panel.synthLane=synthLane;panel.nextPart=synth.nextPart;
        if(page!=MUTE_GRID&&synth.loopPart){
            if(synth.nextPart==synth.loopPart)synth.nextPart=0;
            synth.loopPart=0;
        }
        panel.loopPart=synth.loopPart;
        panel.muteBar=muteBar;panel.muteLane=muteLane;
        panel.selected=limit(selected,0,project.sectionCount-1);panel.trackIndex=synth.trackIndex;panel.sectionBar=synth.sectionBar;static unsigned lastHit[5];
        for(int l=0;l<5;l++){
            panel.flash[l]=lastHit[l]!=synth.hitSerial[l]?10:limit(panel.flash[l]-1,0,10);
            lastHit[l]=synth.hitSerial[l];
        }
        panel.perf=perf;
        int paint=!(frame%drawPeriod(&perf,held&KEY_TOUCH))||!!(hidKeysDown()&KEY_TOUCH);
        if(paint){
            const Voice *bass=&synth.voice[synth.bassVoice];
            memmove(panel.pitch,panel.pitch+1,63);
            int sounding=synth.bassTargetRate>0&&bass->mixLane==2&&bass->pos<bass->sample.frames&&bass->fade>.01f&&project.level[2];
            float note=sounding?synth.bassNote+12.f*log2f(bass->delta/synth.bassTargetRate):0;
            panel.pitch[63]=sounding?limit((int)(2*(note-35)),1,64):0;
        }
        panel.bassBrush=bassBrush;panel.brush=brush;panel.wordPage=wordPage;panel.breathWrite=synth.breathWrite;panel.airValue=effectiveBreath(&synth,&project);
        if(paint){
        panel.p=project;
        if(blendView&&synth.rideState)panel.p.ride[project.activePattern]=synth.scratch;
        if(page==LIVE_PAGE&&synth.playing&&synth.blending&&synth.blended.activePattern==project.activePattern){
            memcpy(panel.p.grid,synth.blended.grid,sizeof panel.p.grid);
            memcpy(panel.p.bass,synth.blended.bass,sizeof panel.p.bass);
            memcpy(panel.p.accent,synth.blended.accent,sizeof panel.p.accent);
        }
        if(synth.grains.holdOrder)panel.p.texture.order=synth.grains.holdOrder-1;
        }else panel.p.activePattern=project.activePattern;
        panel.step=synth.step;panel.playing=synth.playing;panel.motionWrite=synth.writeMotion;
        if(checkConfirm>0)checkConfirm--;
        if(page!=HEALTH)checkConfirm=0;
        panel.checkConfirm=checkConfirm>0;
        if(page==HEALTH){
            panel.mixPct=mixPct;panel.mixPeak=mixPeak;panel.queueEmpty=queueEmpty;panel.maxVoices=maxVoices;
            int lag=atomic_load(&tape.produced)-atomic_load(&tape.consumed);
            panel.bufferMs=(int)(1000LL*lag/SR);panel.bufferPeak=(int)(1000LL*report.peakBuffered/SR);
        }
        panel.recording=capturing||takePending;panel.seconds=atomic_load(&tape.produced)/SR;panel.takeState=atomic_load(&tape.state);
        memcpy(panel.peak,synth.peak,sizeof(panel.peak));
        panel.tools=toolsOpen;
        if(paint){
            memcpy(panel.scope,scope,sizeof scope);
            if(page==VHS_PAGE)memcpy(panel.stereo,stereo,sizeof stereo);
            float peaks[5]={0};
            for(int j=0;j<24;j++){
                Voice *voice=&synth.voice[j];int l=voice->mixLane;
                if(l>=0&&l<5&&voice->meter>peaks[l])peaks[l]=voice->meter;
                voice->meter=0;
            }
            for(int l=0;l<5;l++){
                int bars=(int)(sqrtf(peaks[l])*22);
                panel.meters[l]=limit(bars,panel.meters[l]?panel.meters[l]-1:0,18);
            }
        }
        if(paint){memmove(panel.echo,panel.echo+1,63*sizeof(float));panel.echo[63]=synth.echo;}
        LightLock_Unlock(&lock);
        if(page==MIC_PAGE){
            panel.micTexture=micTexture;panel.micLane=micLane;panel.micRecording=micClip.recording;panel.micFrames=micClip.frames;
            panel.micFirst=micClip.first;panel.micLast=micClip.last;panel.micEdge=micEdge;panel.micLevel=micClip.level;
            memcpy(panel.micPeaks,micClip.peaks,sizeof(panel.micPeaks));
        }
        if(page==PACKS){
            panel.packOrder=packOrder;panel.packCount=packCount;panel.packSelected=packSelected;panel.packPage=packSelected/4;
            for(int i=0;i<4;i++){
                int at=panel.packPage*4+i;
                panel.packBpm[i]=at<packCount?packList[at].bpm:0;
                panel.packTime[i]=at<packCount?packList[at].seconds:0;
                snprintf(panel.packNames[i],20,"%s",at<packCount?packList[at].title:"");
            }
        }
        panel.albumJob=writer&&jobType==4;panel.jobPercent=writer?atomic_load(&jobPercent):0;
        if(page==ALBUM_PAGE||page==ALBUM_PICK){
            panel.albumSlot=albumBook.active;panel.album=albumBook.plan[albumBook.active];
            panel.albumPage=albumPage;panel.albumSelected=albumSelected;panel.albumSeconds=0;
            for(int i=0;i<panel.album.count;i++)panel.albumSeconds+=songSeconds[panel.album.slots[i]];
            for(int i=0;i<8;i++){
                int at=albumPage*8+i;
                snprintf(panel.albumNames[i],20,"%s",at<panel.album.count?songNames[panel.album.slots[at]]:"");
            }
            panel.jobTrack=atomic_load(&jobTrack);panel.jobTracks=jobAlbum.count;
        }
        panel.lesson=lesson;panel.slice=slice;panel.stamp=stamp;panel.page=page;panel.bar=editBar;panel.lane=lane;panel.writing=writer?jobType:0;
        snprintf(panel.file,sizeof(panel.file),"%s",fileCount?files[fileIndex]:"No WAV files");
        snprintf(panel.status,sizeof(panel.status),"%s",status);
        if(paint){
            static Panel lastLower;

            static Panel lower;lower=panel;
            if(panel.editingText){
                memset(&lower,0,sizeof lower);
                lower.editingText=1;lower.draft=panel.draft;
            }
            if(lower.page!=LIVE_PAGE)lower.liveBeat=lower.liveNext=lower.liveNow=0;
            if(lower.page!=MOOD_PAGE&&lower.page!=DRAW_PAGE)lower.moodBar=0;
            if(lower.page!=HARMONY_PAGE)lower.chordBar=0;
            if(lower.page!=XY_PAGE)lower.xyMorph=lower.xyRoom=0;
            if(lower.page!=GRID)lower.filterNow=lower.resNow=0;
            lower.soundingDegree=0;
            if(lower.page==LOOK){
                for(int i=0;i<5;i++)lower.flash[i]=lower.flash[i]>5;
            }else memset(lower.flash,0,sizeof(lower.flash));
            if(lower.page!=HEALTH){
                lower.perf.cool=lower.perf.hot=lower.perf.stage=0;
            }else lower.perf.cool=lower.perf.hot=0;
            memset(lower.stereo,0,sizeof lower.stereo);
            if(lower.page!=MASTER_PAGE)lower.shineSub=0;
            if(lower.page!=PADS||lower.padMode!=10)memset(lower.headAt,0,sizeof lower.headAt);
            memset(lower.scope,0,sizeof lower.scope);memset(lower.meters,0,sizeof lower.meters);
            memset(lower.pitch,0,sizeof(lower.pitch));if(lower.page!=STAGE_PAGE&&lower.page!=ARRANGE&&lower.page!=MUTE_GRID&&!(lower.page==STEP_PAGE&&lower.soundView)&&(lower.page!=PLAY_FX||lower.fxTab!=2))lower.step=0;lower.peak[0]=lower.peak[1]=0;memset(lower.echo,0,sizeof(lower.echo));
            memset(lower.status,0,sizeof(lower.status));if(lower.page!=REC)lower.seconds=0;
            if(memcmp(&lastLower,&lower,sizeof(lower))){lastLower=lower;repaint=2;}
            drawTop(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),&panel);
            if(repaint){drawBottom(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),&panel);repaint--;}
            gfxFlushBuffers();gfxSwapBuffers();
        }
        if(!panel.singWrite&&!panel.callWrite&&!panel.rideState&&!panel.bowlWriting&&panel.deleteMode!=2&&!panel.editingText&&dirty&&!panel.recording&&page!=CUE_PAGE&&!panel.xyWrite&&!panel.motionWrite&&!panel.breathWrite&&!writer&&++framesSinceEdit>100)save();
        frame=(frame+1)%600;gspWaitForVBlank();
    }
    endPreview();aptUnhook(&hook);endLive();closeMicrophone(&micClip);
    LightLock_Lock(&lock);running=0;LightLock_Unlock(&lock);LightEvent_Signal(&refill);
    threadJoin(audioThread,U64_MAX);threadFree(audioThread);reap(1);
    if(capturing)stopRecorder(&tape,setActive?&concert.engine:&synth,setActive?&concert.song:&project);
    finishRecorder(1);
    if(atomic_load(&tape.state)==TAKE_RETRY&&retryRecorder(&tape))finishRecorder(1);
    freeRecorder(&tape);
    if(setMode)closeConcert();
    finishCue(1);freeCueSamples(cue.incoming);
    finishVoice(1);save();free((void*)printed.pcm);free((void*)vocalBank.pcm);
cleanup:
    ndspSetCallback(NULL,NULL);ndspChnWaveBufClear(0);ndspExit();linearFree(buffers);gfxExit();return 0;
}

