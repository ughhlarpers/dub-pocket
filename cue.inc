/* The loader owns incoming assets until it joins. Only the mixer commits a cue.
   Retired samples survive a recorder tail snapshot and are freed on the UI thread. */
static struct {
    Thread loader;
    Project next;
    Sample incoming[5],retired[5];
    char directory[160];
    int selected,ready,loaded,armed,landed,echo;
    int fade;
} cue={.selected=-1,.echo=1};

static void freeCueSamples(Sample *samples){
    for(int i=0;i<5;i++){
        free((void*)samples[i].pcm);
        samples[i]=(Sample){0};
    }
}
static void prepareCue(void *arg){
    (void)arg;
    Project *p=&cue.next;
    if(!readProject(cue.directory,p))return;
    for(int i=0;i<4;i++){
        if(!loadFile(p->file[i],&cue.incoming[i]))return;
    }
    Sample *voice=&cue.incoming[4];
    if(p->vocalFile[0]){
        if(!loadFile(p->vocalFile,voice))return;
        voice->wordEnd=voice->frames;
    }else if(p->phrase[0]&&!makeSpeech(p->phrase,p->speaker,p->whisper,voice))return;
    cue.loaded=1;
}
static void finishCue(int wait){
    if(cue.loader&&threadJoin(cue.loader,wait?U64_MAX:0)==0){
        threadFree(cue.loader);cue.loader=NULL;
        cue.ready=cue.loaded;
        if(!cue.ready){
            freeCueSamples(cue.incoming);cue.selected=-1;
            tell("Cue failed / check song and samples");
        }else tell("Ready / tap Launch to switch on the bar");
    }
    Sample retired[5]={0};
    LightLock_Lock(&lock);
    int landed=cue.landed;
    if(landed){
        songSlot=cue.selected;shelf=songSlot/8;
        cue.selected=-1;cue.landed=cue.ready=0;
        editBar=histories=stamp=gridMode=selected=0;changed();
    }
    if(!takePending){
        memcpy(retired,cue.retired,sizeof retired);
        memset(cue.retired,0,sizeof cue.retired);
    }
    LightLock_Unlock(&lock);
    if(landed)tell("On air / choose another song or return to FX");
    freeCueSamples(retired);
}
static void cueTouch(int x,int y){
    if(cue.loader){tell("Loading next song / groove keeps playing");return;}
    LightLock_Lock(&lock);
    if(cue.landed){LightLock_Unlock(&lock);return;}
    if(cue.armed){
        if(y>=169&&y<211){cue.armed=0;tell("Launch cancelled / cue kept");}
        LightLock_Unlock(&lock);return;
    }
    if(y>=169&&y<211&&x>=120){
        if(cue.ready&&synth.playing&&!takePending){
            cue.armed=1;tell("Next downbeat / tap Cancel to stay");
        }else tell("Play a loop and cue a saved song first");
        LightLock_Unlock(&lock);return;
    }
    LightLock_Unlock(&lock);
    if(y<22||(y<50&&x<85)){
        freeCueSamples(cue.incoming);cue.selected=-1;cue.ready=0;
        page=y<22?((x+1)*6-1)/320:DJ_PAGE;return;
    }
    if(y<50){if(x>=180)shelf=(shelf+(x<250?3:1))%4;return;}
    if(y>=52&&y<160){
        int slot=shelf*8+2*((y-52)/27)+x/160;
        if(slot==songSlot||!songNames[slot][0]){tell("Choose another saved song");return;}
        if(takePending){tell("Finishing the take");return;}
        freeCueSamples(cue.incoming);cue.selected=slot;cue.ready=cue.loaded=0;
        snprintf(cue.directory,sizeof cue.directory,"%s",songDir(slot));
        cue.loader=threadCreate(prepareCue,NULL,131072,0x34,-2,false);
        if(!cue.loader){cue.selected=-1;tell("Cannot start cue loader");}
        else tell("Preloading samples and voice");
    }else if(y>=169&&y<211)cue.echo=!cue.echo;
    else if(y>=212&&x<80){LightLock_Lock(&lock);transport();LightLock_Unlock(&lock);}
    else if(y>=212)record();
}
/* A block is shorter than the shortest supported swung sixteenth. Split
   precisely at the last step's fractional boundary and carry its timing error. */
static void mixCueBlock(int16_t *out,int count){
    if(cue.armed&&synth.step>=0&&(synth.step&15)==15&&synth.remaining<=count){
        int end=synth.remaining>0?(int)ceil(synth.remaining):0;
        if(end){
            int manual=synth.throwD;
            if(cue.echo)synth.throwD=1;
            render(&synth,&project,out,end);
            synth.throwD=manual;
            for(int i=end>64?end-64:0;i<end;i++)
                for(int ch=0;ch<2;ch++)out[2*i+ch]=out[2*i+ch]*(end-i)/64;
        }
        count-=end;out+=end*2;
        memcpy(cue.retired,synth.own,sizeof cue.retired);
        memcpy(synth.own,cue.incoming,sizeof synth.own);
        memset(cue.incoming,0,sizeof cue.incoming);
        memset(&synth.nature,0,sizeof synth.nature);memset(&synth.air,0,sizeof synth.air);memset(&synth.inkRun,0,sizeof synth.inkRun);memset(synth.heads,0,sizeof synth.heads);memset(&synth.droneRun,0,sizeof synth.droneRun);memset(synth.sendGain,0,sizeof synth.sendGain);
        memset(synth.voice,0,sizeof synth.voice);
        memset(synth.skipPad,0,sizeof synth.skipPad);
        past.marks=0;synth.remix.pad=0;
        synth.barEdge=-1;
        project=cue.next;
        synth.pending=synth.queuedPattern=synth.previousBass=synth.rolling=synth.stealLeft=0;
        synth.step=-1;synth.pass=1;synth.bassTargetRate=0;
        synth.breathWrite=BREATH_IDLE;synth.padMotionWrite=synth.writeMotion=0;
        cue.armed=0;cue.landed=1;cue.fade=64;
    }
    if(!count)return;
    int prefix=BLOCK-count;
    int manual=synth.throwD;
    if(cue.armed&&cue.echo&&synth.step>=0&&(synth.step&15)>=12)synth.throwD=1;
    int distance=cue.armed&&synth.step>=0&&(synth.step&15)==15?(int)ceil(synth.remaining):0;
    render(&synth,&project,out,count);
    if(synth.barEdge>=0)synth.barEdge+=prefix;
    synth.throwD=manual;
    if(distance&&distance<count+64){
        for(int i=0;i<count;i++)if(distance-i<64)
            for(int ch=0;ch<2;ch++)out[2*i+ch]=out[2*i+ch]*(distance-i)/64;
    }
    for(int i=0;i<count&&cue.fade;i++,cue.fade--)
        for(int ch=0;ch<2;ch++)out[2*i+ch]=out[2*i+ch]*(64-cue.fade)/64;
}
