/* Host regression checks for the studio voices and performance pad. */
static double studioEnergy(Project p,int lane){
    resetEngine(&a);a.playing=0;playLane(&a,&p,lane);
    double sum=0;
    for(int j=0;j<10;j++){
        render(&a,&p,block,1024);
        for(int i=0;i<2048;i++)sum+=(double)block[i]*block[i];
    }
    return sum;
}
static void checkStudioSounds(void){
    Project p;starter(&p);
    const int16_t *seen[16]={0};
    for(int bank=1;bank<=4;bank++)for(int lane=0;lane<4;lane++){
        p.timbre[lane]=bank;resetEngine(&a);a.playing=0;playLane(&a,&p,lane);
        Sample s=a.voice[0].sample;
        assert(s.frames>SR/10&&s.rate==SR&&s.channels==(lane==3?2:1));
        assert(s.pcm!=factory[0][lane].pcm&&strcmp(timbreName(bank,lane),"Original"));
        int index=(bank-1)*4+lane;
        for(int i=0;i<index;i++)assert(s.pcm!=seen[i]);
        seen[index]=s.pcm;
        if(lane==3){
            int stereo=0;
            for(int f=1;f<s.frames;f+=32)stereo+=s.pcm[f*2]!=s.pcm[f*2+1];
            assert(stereo>100);
        }
        assert(studioEnergy(p,lane)>1.e9);
    }
    p.timbre[2]=1;
    double dry=studioEnergy(p,2);
    p.softness[2]=100;assert(studioEnergy(p,2)<dry*.70);p.softness[2]=0;
    p.shortening[2]=100;assert(studioEnergy(p,2)<dry*.65);p.shortening[2]=0;
    p.damping[2]=100;assert(studioEnergy(p,2)<dry*.96);
    resetEngine(&a);a.own[2]=factory[2][2];playLane(&a,&p,2);
    assert(a.voice[0].sample.pcm==factory[2][2].pcm);
    p.useFactory=1<<2;playLane(&a,&p,2);assert(a.voice[1].sample.pcm!=factory[2][2].pcm);
    puts("PASS sixteen independent kit instruments, stereo keys, custom WAV priority and three envelope/tone controls");
}
static void checkLivePadMotion(void){
    Project p,q;starter(&p);p.bars=1;p.bpm=137;p.swing=61;p.padMotionOn=1;
    for(int i=0;i<16;i++){p.padMorph[i]=i*6;p.padRoom[i]=100-i*5;}
    q=p;q.padMotionOn=0;
    resetEngine(&a);resetEngine(&b);b.padMotionWrite=1;
    memset(q.padMorph,0,sizeof(q.padMorph));memset(q.padRoom,0,sizeof(q.padRoom));
    double pair=SR*30./p.bpm;
    for(int i=0;i<32;i++){
        int step=i%16;
        q.morph=p.padMorph[step];q.room=p.padRoom[step];
        int n=(int)ceil(pair*((i+1)/2+((i+1)%2)*p.swing*.01))-(int)ceil(pair*(i/2+(i%2)*p.swing*.01));
        while(n){int len=n>512?512:n;render(&a,&p,block,len);render(&b,&q,other,len);assert(!memcmp(block,other,len*4));n-=len;}
        assert(q.padMorph[step]==q.morph&&q.padRoom[step]==q.room);
    }
    puts("PASS both live-pad axes write on swung boundaries and replay sample-for-sample for two complete passes");
}

static void checkChordPath(void){
    Project p;starter(&p);p.bars=1;p.bpm=120;p.swing=50;p.key=0;p.chordCycleOn=1;
    const uint8_t path[4]={0,5,2,6};
    const int bass[4]={36,44,39,46};
    memcpy(p.chordPath,path,4);
    memset(p.grid,0,sizeof p.grid);p.grid[0][2]=1;p.grid[0][3]=1;
    memset(p.bass,0,sizeof p.bass);
    resetEngine(&a);
    for(int bar=0;bar<8;bar++){
        render(&a,&p,block,1);
        assert(a.chordBar==(bar&3)&&a.cycleDegree==path[bar&3]);
        assert(a.bassNote==bass[bar&3]);
        if(bar!=7)run(&a,&p,SR*2-1);
    }
    a.step=-1;a.remaining=0;render(&a,&p,block,1);assert(a.chordBar==0&&a.bassNote==36);
    // Check the pitch set of each original voicing, including the diminished ii.
    static const int minor[]={0,2,3,5,7,8,10};
    p.ninth=1;
    for(int degree=0;degree<7;degree++){
        resetEngine(&a);a.step=7;a.chordBar=2;
        auditionDegree(&a,&p,degree);
        assert(a.step==7&&a.chordBar==2&&a.alloc==5);
        for(int n=0;n<5;n++){
            int semitones=(int)lround(12*log2(a.voice[n].delta));
            assert(semitones>=0&&semitones<=16);
            assert(semitones%12==minor[(degree+2*n)%7]);
        }
    }
    // Follow, explicit Lift, explicit Tension, Follow; section changes keep the bar clock.
    p.sectionCount=4;
    for(int k=0;k<4;k++)p.sections[k]=(Section){0,1,(uint8_t[]){0,2,3,0}[k],0};
    resetEngine(&a);startTrack(&a,&p);
    for(int k=0;k<4;k++){
        render(&a,&p,block,1);
        assert(a.chordBar==k&&a.bassNote==((int[]){36,41,43,46})[k]);
        if(k<3)run(&a,&p,SR*2-1);
    }
    resetEngine(&a);enterStage(&a,&p);a.stage.current.harmony=a.stage.next.harmony=3;
    render(&a,&p,block,1);assert(a.bassNote==43);
    a.stage.next.harmony=0;run(&a,&p,SR*2);assert(a.chordBar==1&&a.bassNote==44);
    puts("PASS four-bar harmony across one-bar repeats, all seven diatonic ninths, transport restart, arranger and Stage overrides");
}

static void checkBeatRepeat(void){
    Project p;starter(&p);
    const int warm=REPEAT_HISTORY+711;
    int16_t *history=malloc((size_t)warm*4);assert(history);
    for(int index=1;index<=4;index++){
        p.bpm=(int[]){0,70,180,138,123}[index];
        const int unit=p.bpm*((int[]){0,1,2,4,3})[index];
        const int period=(SR*60+unit/2)/unit;
        resetEngine(&a);resetEngine(&b);setRepeatReady(&a,1);
        for(int at=0;at<warm;){
            int n=warm-at;if(n>1001)n=1001;
            render(&a,&p,history+2*at,n);render(&b,&p,block,n);
            assert(!memcmp(block,history+2*at,n*4));at+=n;
        }
        setBeatRepeat(&a,index);
        for(int at=0;at<period*2;){
            int n=period*2-at;if(n>977)n=977;
            render(&a,&p,block,n);render(&b,&p,other,n);
            for(int j=0;j<n;j++){
                int sent=at+j,phase=sent%period;
                if(sent+1>=REPEAT_EDGE&&phase<period-REPEAT_EDGE){
                    int ref=warm-period+phase;
                    assert(block[2*j]==history[2*ref]&&block[2*j+1]==history[2*ref+1]);
                }
            }
            at+=n;
        }
        assert(a.repeatPlaying==index&&a.repeatPhase==0&&a.repeatWet==REPEAT_EDGE);
        if(index%2)setRepeatReady(&a,0);else setBeatRepeat(&a,0);
        render(&a,&p,block,512);render(&b,&p,other,512);
        assert(!a.repeatLength&&!memcmp(block+2*REPEAT_EDGE,other+2*REPEAT_EDGE,(512-REPEAT_EDGE)*4));
    }
    free(history);
    puts("PASS all four postmix repeat windows including triplets, capture over ring wrap, dry bypass and crossfaded release");
}
