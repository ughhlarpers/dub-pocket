// Keep immutable speech and microphone data alive independently of the UI.
static Sample copySpeech(Sample s){
    if(!s.pcm||s.frames<=0)return (Sample){0};
    size_t n=(size_t)s.frames*s.channels*2;
    size_t offset=(n+_Alignof(WordMap)-1)&~(size_t)(_Alignof(WordMap)-1);
    size_t words=s.words?sizeof(WordMap)+s.words->count*sizeof(WordSpan):0;
    unsigned char *mem=malloc(offset+words);
    if(!mem)return (Sample){0};
    memcpy(mem,s.pcm,n);s.pcm=(int16_t*)mem;
    if(words){memcpy(mem+offset,s.words,words);s.words=(WordMap*)(mem+offset);}
    return s;
}
static void vocoderTouch(int x,int y){
    int confirm=vocConfirm;vocConfirm=0;
    if(writer&&jobType==10){tell("Vocoding / wait for pads");return;}
    if(y<51){
        if(x>=224){micLane=4;page=MIC_PAGE;tell("Record, trim, then tap Vocoder");}
        else if(x<82)page=VOICE;
        else{vocMic=0;tell("Using the current Voice lane");}
        return;
    }
    if(y<81){vocStyle=x*3/320;tell("Tap Make WAV to hear the new sound");return;}
    if(y<110){
        if(x<184){vocWet=(vocWet+10)%110;tell("Blend / higher gives more synth");return;}
        if(writer||voiceWorker||takePending||capturing||synth.nature.writing){tell("Finish recording or rendering first");return;}
        vocInputCopy=vocMic?trimmedMic(&micClip):copySpeech(synth.own[4]);
        if(!vocInputCopy.pcm){tell("Record a clip or make a phrase first");return;}
        renderStyle=vocStyle;renderWet=vocWet;renderMajor=vocMajor(&project);
        startJob(10);
        if(!writer){free((void*)vocInputCopy.pcm);vocInputCopy=(Sample){0};}
        return;
    }
    if(!vocalBank.pcm){tell("Choose a sound and tap Make WAV");return;}
    if(y<178){
        int index=(y<144?0:8)+x/40;
        // Keep just one audition alive, using the start of the bank for retirement.
        LightLock_Lock(&lock);
        previewVocoder(&synth,vocalBank,index);
        LightLock_Unlock(&lock);return;
    }
    if(x<158){
        LightLock_Lock(&lock);previewVocoder(&synth,vocalBank,-1);LightLock_Unlock(&lock);return;
    }
    if(writer||takePending||voiceWorker||synth.trackIndex||capturing){tell("Finish track or audio job before applying");return;}
    if(project.lock&8){tell("Unlock the Chord lane first");return;}
    if(!confirm){vocConfirm=1;tell("Replace shared Chord sound + steps? Mute Voice?");return;}
    Sample next=copySpeech(vocalBank);
    if(!next.pcm){tell("Not enough RAM for chops");return;}
    LightLock_Lock(&lock);
    if(takePending||synth.trackIndex||synth.queuedPattern){
        LightLock_Unlock(&lock);free((void*)next.pcm);tell("Wait for pattern or recording to finish");return;
    }
    checkpoint();discard(&synth.own[3]);synth.own[3]=next;
    for(int i=0;i<24;i++)if(synth.voice[i].sample.pcm==vocalBank.pcm)synth.voice[i].gateFrames=-1;
    useVocoder(&project,vocName);
    LightLock_Unlock(&lock);
    fxTab=2;fxBar=remixView=0;cutPad=1;page=PLAY_FX;
    tell("Chops on Chord / Voice muted / Y undoes");
}
