// The loader finishes off the audio thread. Only the UI transfers ownership,
// under the mixer lock. No storage access, allocation or freeing in stream().
static Thread packLoader;
static atomic_int packCancel;
static int cancelRequested(void){return atomic_load(&packCancel);}
static char auditionPath[180],auditionError[80];
static Audition *prepared;
static Panel listenPanel;

static void loadPreview(void *arg){
    (void)arg;prepared=openAuditionCancellable(auditionPath,makeSpeech,cancelRequested,auditionError);
}
static void beginPreview(void){
    if(!packCount){tell("Add song folders to /3ds/dub-pocket/imports");return;}
    if(songBusy())return;
    if(micClip.recording||micRing||wordOn||cue.loader||cue.armed||setMode){
        tell("End mic, live voice or queued mix first");return;
    }
    LightLock_Lock(&lock);
    int busy=synth.stage.mode||synth.callWrite||synth.breathWrite||synth.writeMotion||
        synth.rideState||synth.shineWrite||synth.padMotionWrite;
    LightLock_Unlock(&lock);
    if(busy){tell("End Stage or motion recording first");return;}
    atomic_store(&packCancel,0);prepared=NULL;auditionError[0]=0;
    snprintf(auditionPath,sizeof auditionPath,"%s/%.63s",IMPORTS,packList[packSelected].dir);
    memset(&listenPanel,0,sizeof listenPanel);
    listenPanel.p=panel.p;listenPanel.step=-1;listenPanel.page=PACKS;listenPanel.packListen=1;
    strcpy(listenPanel.status,"Loading preview / B cancels");
    packLoader=threadCreate(loadPreview,NULL,160*1024,0x34,-2,false);
    if(!packLoader)tell("Preview worker unavailable");
}
static void endPreview(void){
    if(packLoader){
        atomic_store(&packCancel,1);
        threadJoin(packLoader,U64_MAX);threadFree(packLoader);packLoader=NULL;
        closeAudition(prepared);prepared=NULL;
    }
    LightLock_Lock(&lock);
    Audition *old=listening;
    if(old){listening=NULL;edge.switching=1;}
    LightLock_Unlock(&lock);
    closeAudition(old);repaint=2;
}
static void previewFrame(u32 down,int frame){
    Panel *v=&listenPanel;
    touchPosition t={0};
    int touchDown=down&KEY_TOUCH;
    if(touchDown)hidTouchRead(&t);
    int back=(down&KEY_B)||(touchDown&&t.py>=198&&t.px<106);
    if(packLoader){
        if(back&&!atomic_load(&packCancel)){atomic_store(&packCancel,1);strcpy(v->status,"Cancelling preview");}
        if(R_SUCCEEDED(threadJoin(packLoader,0))){
            threadFree(packLoader);packLoader=NULL;
            if(atomic_load(&packCancel)||!prepared){
                closeAudition(prepared);prepared=NULL;repaint=2;
                tell(atomic_load(&packCancel)?"Preview cancelled":auditionError);return;
            }
            LightLock_Lock(&lock);
            listening=prepared;prepared=NULL;edge.switching=1;
            LightLock_Unlock(&lock);
            v->packListen=2;touchDown=0;down=0;
        }
    }
    if(listening){
        if(back){endPreview();tell("Preview ended / back to your song");return;}
        if(down&(KEY_DLEFT|KEY_DRIGHT)){
            endPreview();
            packSelected=(packSelected+packCount+(down&KEY_DLEFT?-1:1))%packCount;
            beginPreview();return;
        }
        if(touchDown&&t.py>=198&&t.px>=106){
            endPreview();
            if(t.px<213)packsTouch(160,190);
            else{packSelected=(packSelected+1)%packCount;beginPreview();}
            return;
        }
        LightLock_Lock(&lock);
        Engine *e=&listening->engine;
        if(touchDown&&t.py>=46&&t.py<190){
            int at=(t.py-46)/36*4+t.px/80;
            if(at<listening->song.sectionCount)e->nextPart=at+1;
        }
        if(!e->playing){
            LightLock_Unlock(&lock);endPreview();tell("Preview finished / Import keeps a copy");return;
        }
        if(frame%3==0){
            v->p=listening->song;v->step=e->step;v->playing=e->playing;v->pass=e->pass;
            v->sectionBar=e->sectionBar;v->trackIndex=e->trackIndex;v->nextPart=e->nextPart;
            v->moodBar=e->moodBar;v->liveNow=e->liveNow;
            memcpy(v->scope,scope,sizeof v->scope);
            memmove(v->echo,v->echo+1,63*sizeof(float));v->echo[63]=e->echo;
            for(int l=0;l<5;l++){
                float peak=0;
                for(int i=0;i<24;i++)if(e->voice[i].mixLane==l){
                    if(peak<e->voice[i].meter)peak=e->voice[i].meter;
                    e->voice[i].meter=0;
                }
                v->meters[l]=limit((int)(sqrtf(peak)*22),0,18);
                v->flash[l]=v->meters[l]/2;
            }
        }
        LightLock_Unlock(&lock);
        strcpy(v->status,v->nextPart?"Queued / lands on the next bar":"D-pad left/right changes song / B returns");
    }
    if(frame%3==0){
        drawTop(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),v);
        drawBottom(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),v);
        gfxFlushBuffers();gfxSwapBuffers();
    }
}
