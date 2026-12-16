// The editor stays parked throughout a set. Only the UI thread loads or frees audio.
static Thread setLoader;
static AlbumPlan setList;
static int setExit,setError;
static void loadSoundcheck(void *arg){
    (void)arg;
    char msg[80];
    cue.loaded=previewPack(cue.directory,&cue.next,cue.incoming,makeSpeech,msg);
}
static void loadNextSetSong(int at){
    if(at>=setList.count)return;
    cue.loaded=0;setError=0;
    if(setRecord==2)snprintf(cue.directory,sizeof cue.directory,IMPORTS "/Song-%s-00001",soundBank[at]);
    else snprintf(cue.directory,sizeof cue.directory,"%s",songDir(setList.slots[at]));
    setLoader=threadCreate(setRecord==2?loadSoundcheck:prepareCue,NULL,384*1024,0x34,-2,false);
    if(!setLoader){setError=1;tell("Cannot start loader / X to retry");}
}
static void closeConcert(void){
    LightLock_Lock(&lock);setActive=0;LightLock_Unlock(&lock);
    if(setLoader){threadJoin(setLoader,U64_MAX);threadFree(setLoader);setLoader=NULL;}
    freeCueSamples(cue.incoming);freeCueSamples(concert.engine.own);
    freeCueSamples(concert.incoming);freeCueSamples(concert.retired);
    setMode=setError=setExit=setRecord=0;
    tell("Set closed / editor restored");
}
static void startConcert(const AlbumPlan *plan,int recordSet){
    if(!plan->count){tell("Add songs in playback order first");return;}
    if(songBusy()||cue.loader||cue.selected>=0){tell("Finish audio jobs and clear the DJ cue");return;}
    if(recordSet==2){
        for(int i=0;i<SOUND_SONGS;i++){
            char path[180];struct stat st;
            snprintf(path,sizeof path,IMPORTS "/Song-%s-00001/session0.dp",soundBank[i]);
            if(stat(path,&st)){tell("Missing songs / merge full SD pack first");return;}
        }
    }
    if(!save())return;
    setList=*plan;setMode=1;setExit=0;setRecord=recordSet;
    tell("Loading first song / B to cancel");loadNextSetSong(0);
}
static void concertUI(u32 down,u32 held,int frame){
    static Panel v;
    LightLock_Lock(&lock);
    int paint=!(frame%drawPeriod(&perf,held&KEY_TOUCH))||!!(down&KEY_TOUCH);
    LightLock_Unlock(&lock);
    if(setLoader&&threadJoin(setLoader,0)==0){
        threadFree(setLoader);setLoader=NULL;
        if(!cue.loaded){
            freeCueSamples(cue.incoming);setError=1;tell("Load failed / X retry / B exit");
        }else if(!setActive){
            if(setRecord&&!prepareRecorder(&tape,EXPORTS,cue.next.songName,cue.next.bpm)){
                closeConcert();tell("Set not started / check SD space");return;
            }
            beginSet(&concert,&cue.next,cue.incoming,setList.count);
            memset(cue.incoming,0,sizeof cue.incoming);
            memset(&v,0,sizeof v);
            LightLock_Lock(&lock);
            stopTrack(&synth,&project);synth.playing=0;synth.throwD=synth.throwR=0;
            if(setRecord==2){
                report=(AudioReport){0};mixPeak=queueEmpty=maxVoices=0;
            }
            if(setRecord)startPreparedRecorder(&tape);
            setActive=1;
            LightLock_Unlock(&lock);
            tell(setRecord==2?"Side A / recording 30 minutes / Select stops":"Automatic / A holds this part / X next bar");
            loadNextSetSong(1);
        }else{
            LightLock_Lock(&lock);
            concert.next=cue.next;memcpy(concert.incoming,cue.incoming,sizeof cue.incoming);
            memset(cue.incoming,0,sizeof cue.incoming);concert.ready=1;
            LightLock_Unlock(&lock);
            tell("Next song ready / X to jump on the bar");
        }
    }
    touchPosition t={0};if(held&KEY_TOUCH)hidTouchRead(&t);
    int tap=!!(down&KEY_TOUCH);
    if(!setActive){
        if((down&KEY_B)||tap){closeConcert();return;}
        if(setError&&(down&KEY_X))loadNextSetSong(0);
        if(paint){
            static Panel wait;wait.p=project;wait.page=ALBUM_PAGE;wait.album=setList;
            snprintf(wait.status,sizeof wait.status,"%.51s",status);
            drawTop(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),&wait);
            drawBottom(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),&wait);
            gfxFlushBuffers();gfxSwapBuffers();
        }
        return;
    }
    if(tap&&t.py>=205)down|=t.px<160?KEY_B:KEY_SELECT;
    if(down&KEY_SELECT){
        LightLock_Lock(&lock);int playing=concert.engine.playing;LightLock_Unlock(&lock);
        if(playing||takePending||capturing)record();
    }
    if(down&KEY_B){
        if(capturing||takePending){tell("Finish the take before leaving");return;}
        if(setExit){closeConcert();return;}
        setExit=120;tell("B again to end this set");
    }
    if(setExit&&!--setExit)tell("Automatic / A holds this part / X next bar");
    int retry=0,load=-1;
    Sample old[5]={0};
    LightLock_Lock(&lock);
    Engine *e=&concert.engine;
    if(concert.landed&&!takePending){
        memcpy(old,concert.retired,sizeof old);memset(concert.retired,0,sizeof concert.retired);
        concert.landed=0;load=concert.index+1;
        tell(load<setList.count?"On air / loading next song":"Final song");
    }
    if(tap&&t.py>=108&&t.py<156){
        if(t.px<106)down|=KEY_A;
        else if(t.px>=214)down|=KEY_X;
        else concert.echo=!concert.echo;
    }
    if((down&KEY_A)&&e->playing){concert.hold=!concert.hold;concert.jump=0;}
    if(down&KEY_X){
        if(setError)retry=concert.index+1;
        else if(concert.ready)concert.jump=!concert.jump;
        else tell("No next song ready");
    }
    int pad=(held&KEY_TOUCH)&&t.py>=158&&t.py<203;
    e->throwD=!!(held&KEY_L)||(pad&&t.px<160);
    e->throwR=!!(held&KEY_R)||(pad&&t.px>=160);
    if(paint){
        v.p=concert.song;v.page=SET_PAGE;v.setIndex=concert.index;v.setCount=setList.count;
        v.setReady=concert.ready;v.setJump=concert.jump;v.setHold=concert.hold;v.setEcho=concert.echo;v.setEnd=setExit;
        v.step=e->step;v.bar=e->step<0?0:e->step/16;v.playing=e->playing;v.pass=e->pass;v.moodBar=e->moodBar;
        v.trackIndex=e->trackIndex;v.sectionBar=e->sectionBar;v.recording=capturing;
        v.takeState=atomic_load(&tape.state);
        int written=atomic_load(&tape.consumed),mixed=atomic_load(&tape.produced);
        v.seconds=mixed/SR;
        v.bufferMs=(int)(1000LL*(mixed-written)/SR);
        v.liveNext=e->throwD;v.liveNow=e->throwR;
        memcpy(v.scope,scope,sizeof scope);memcpy(v.peak,e->peak,sizeof v.peak);
        memmove(v.echo,v.echo+1,63*sizeof(float));v.echo[63]=e->echo;
        memset(v.meters,0,sizeof v.meters);
        for(int i=0;i<24;i++){
            Voice *voice=&e->voice[i];int l=voice->mixLane;
            int meter=(int)(sqrtf(voice->meter)*22);voice->meter=0;
            if(l>=0&&l<5&&meter>v.meters[l])v.meters[l]=meter>99?99:meter;
        }
    }
    LightLock_Unlock(&lock);
    freeCueSamples(old);
    if(load>=0)loadNextSetSong(load);
    else if(retry)loadNextSetSong(retry);
    if(paint){
        snprintf(v.setNext,sizeof v.setNext,"%.19s",v.setIndex+1<setList.count?(setRecord==2?soundBank[v.setIndex+1]:songNames[setList.slots[v.setIndex+1]]):"");
        snprintf(v.status,sizeof v.status,"%.51s",v.playing||setExit||takePending?status:"Set complete / B twice to exit");
        drawTop(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),&v);
        drawBottom(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),&v);
        gfxFlushBuffers();gfxSwapBuffers();
    }
}
