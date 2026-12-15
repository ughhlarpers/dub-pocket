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
    const int16_t *seen[28]={0};
    for(int bank=1;bank<=7;bank++)for(int lane=0;lane<4;lane++){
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

static void checkResonance(void){
    // Four coherent FFT bins. Their amplitude ratios distinguish a resonant
    // band from a volume change or a uniform brightening of the master.
    enum {N=8192};
    static int16_t tone[N*3];
    const int bins[3]={31,600,1850};
    const double tau=6.283185307179586;
    for(int j=0;j<N*3;j++){
        double mix=0;
        for(int k=0;k<3;k++)mix+=sin(tau*bins[k]*(j%N)/N);
        tone[j]=(int16_t)(mix*1100);
    }
    Project p;starter(&p);p.filter=50;p.morph=0;p.room=p.delay=0;p.lastEcho=1;
    double measured[2][3]={0};
    for(int pass=0;pass<2;pass++){
        p.resonance=pass?100:10;
        resetEngine(&a);a.playing=0;
        a.own[2]=(Sample){tone,N*3,SR,1,0,0,NULL};playLane(&a,&p,2);
        run(&a,&p,N);
        double re[3]={0},im[3]={0};
        for(int at=0;at<N;at+=512){
            render(&a,&p,block,512);
            for(int i=0;i<512;i++)for(int k=0;k<3;k++){
                double phase=tau*bins[k]*(at+i)/N;
                re[k]+=block[i*2]*cos(phase);im[k]+=block[i*2]*sin(phase);
            }
        }
        for(int k=0;k<3;k++)measured[pass][k]=hypot(re[k],im[k])/(N*.5);
        assert(isfinite(a.resLow[0])&&isfinite(a.resBand[0]));
    }
    double low=measured[1][0]/measured[0][0],near=measured[1][1]/measured[0][1];
    assert(near>low*3.2&&measured[1][2]<measured[1][1]*.12);
    // After settling, a dry drum follows the identical path at either end of the sweep.
    Project q=p;p.filter=1;q.filter=100;resetEngine(&a);resetEngine(&b);a.playing=b.playing=0;
    run(&a,&p,SR/2);run(&b,&q,SR/2);playLane(&a,&p,0);playLane(&b,&q,0);
    for(int j=0;j<8;j++){
        render(&a,&p,block,512);render(&b,&q,other,512);
        assert(!memcmp(block,other,512*4));
    }
    // Step changes at extreme settings remain stable, including after bypass.
    quickStart(&p,7);p.bpm=160;
    resetEngine(&a);
    for(int j=0;j<600;j++){
        p.filter=j&1?0:100;p.resonance=j%3?100:0;
        render(&a,&p,block,257);
        for(int ch=0;ch<2;ch++)assert(isfinite(a.resLow[ch])&&isfinite(a.resBand[ch])&&fabs(a.resLow[ch])<16&&fabs(a.resBand[ch])<16);
    }
    p.resonance=0;render(&a,&p,block,1);assert(a.resWet>0&&a.resWet<1);
    run(&a,&p,6000);assert(a.resWet==0);
    // Record and replay both axes with the release/re-engagement inside the phrase.
    starter(&p);p.bpm=132;p.swing=60;p.bars=1;p.motionOn=p.resMotionOn=1;q=p;
    for(int i=0;i<16;i++){p.motion[i]=10+(i*17)%90;p.motionRes[i]=i<4?0:(17*i)%101;}
    resetEngine(&a);resetEngine(&b);b.writeMotion=1;
    for(int i=0;i<32;i++){
        int step=i%16;
        q.filter=p.motion[step];q.resonance=p.motionRes[step];double pair=SR*30./p.bpm;
        int n=(int)ceil(pair*((i+1)/2+((i+1)%2)*p.swing*.01))-(int)ceil(pair*(i/2+(i%2)*p.swing*.01));
        while(n){int count=n>493?493:n;render(&a,&p,block,count);render(&b,&q,other,count);assert(!memcmp(block,other,count*4));n-=count;}
        assert(q.motion[step]==q.filter&&q.resMotionOn&&q.motionRes[step]==q.resonance);
    }
    printf("PASS resonant frequency selectivity (%.2fx peak/bass change), dry drums, extreme sweeps, smooth bypass and sample-accurate dual motion\n",near/low);
}

static void checkReverseSlip(void){
    Project p;starter(&p);p.bpm=120;
    const int warm=REPEAT_HISTORY+711;
    int16_t *history=malloc((size_t)warm*4);assert(history);
    for(int index=1;index<=4;index++){
        int unit=p.bpm*((int[]){0,1,2,4,3})[index];
        int period=(SR*60+unit/2)/unit;
        resetEngine(&a);resetEngine(&b);setRepeatReady(&a,1);setRepeatMode(&a,1);
        for(int at=0;at<warm;){
            int n=warm-at;if(n>998)n=998;
            render(&a,&p,history+2*at,n);render(&b,&p,block,n);at+=n;
        }
        setBeatRepeat(&a,index);
        int end=period*2;
        for(int at=0;at<end;){
            int n=end-at;if(n>955)n=955;
            render(&a,&p,block,n);render(&b,&p,other,n);
            for(int j=0;j<n;j++){
                int sent=at+j;
                if(sent>=REPEAT_EDGE&&sent<period-REPEAT_EDGE){
                    int ref=warm-1-sent;
                    assert(block[2*j]==history[2*ref]&&block[2*j+1]==history[2*ref+1]);
                }
                if(sent>=period)assert(block[2*j]==other[2*j]&&block[2*j+1]==other[2*j+1]);
            }
            at+=n;
        }
        assert(!a.repeatLength&&a.repeatSpent&&a.repeatDivision==index);
        setBeatRepeat(&a,0);setBeatRepeat(&a,index);render(&a,&p,block,512);render(&b,&p,other,512);
        assert(a.repeatLength==period);
        setBeatRepeat(&a,0);render(&a,&p,block,512);render(&b,&p,other,512);
        assert(!memcmp(block+2*REPEAT_EDGE,other+2*REPEAT_EDGE,(512-REPEAT_EDGE)*4));
    }
    free(history);
    puts("PASS reverse slip follows exact captured stereo frames at all four divisions, returns once while held and releases early into the advancing song");
}

static double echoWindow(const int16_t *sound,int start,int length){
    double energy=0;
    for(int i=0;i<2*length;i++){double v=sound[start*2+i];energy+=v*v;}
    return energy;
}
static void checkDJEcho(void){
    Project p;starter(&p);p.bpm=126;p.morph=p.room=p.delay=0;p.filter=100;p.lastEcho=1;p.feedback=100;
    static const int16_t hit[]={20000,-5000,0,0,0,0};
    const Sample click={hit,3,SR,2,0,0,NULL};
    int length=8*SR;int16_t *record=malloc((size_t)length*4);assert(record);
    double purity[3]={0};
    for(int mode=1;mode<=3;mode++)for(int beat=0;beat<4;beat++){
        p.djEchoMode=mode;p.djBeat=beat;
        int period=(int)(SR*((float[]){45,60,30,20})[beat]/p.bpm+.5f);
        resetEngine(&a);a.playing=0;a.throwD=1;run(&a,&p,512);preview(&a,click);
        int total=period*8+128;
        render(&a,&p,record,16);a.throwD=0;
        render(&a,&p,record+32,total-16);
        double first=echoWindow(record,period,96);
        assert(first>1000);
        if(mode!=3){
            assert(echoWindow(record,period-150,140)<1);
            assert(echoWindow(record,period/2,100)<1);
        }else{
            assert(echoWindow(record,period/2,95)>1000);
            assert(echoWindow(record,period*3/4,95)>1000);
        }
        assert(echoWindow(record,period*8,96)<first*.22);
        if(!beat){int peak=0;
            for(int i=period*2;i<period*2+192;i++)if(abs(record[i])>peak)peak=abs(record[i]);
            purity[mode-1]=peak*peak/first;
        }
        // With the shoulder up, a drum misses the delay even in word-only mode.
        resetEngine(&a);a.playing=0;run(&a,&p,512);a.own[0]=click;playLane(&a,&p,0);
        render(&a,&p,record,period+150);assert(!echoWindow(record,period-5,120));
    }
    assert(purity[0]>purity[1]*1.9);
    // Change a running tap from a positive impulse train to a negative one.
    p.djEchoMode=1;p.djBeat=1;resetEngine(&a);a.playing=0;run(&a,&p,512);
    int old=a.echoDelay, newer=(int)(SR*30.f/p.bpm+.5f);
    for(int j=0;j<200;j++)for(int ch=0;ch<2;ch++){
        a.delay[ch][(a.dp+SR-old+j)%SR]=.40f;
        a.delay[ch][(a.dp+SR-newer+j)%SR]=-.40f;
    }
    p.djBeat=2;render(&a,&p,block,1);assert(a.echoRetime&&a.dark[0]>.39f);
    run(&a,&p,180);assert(!a.echoRetime&&a.dark[0]<-.39f);
    // Echo Out takes one actual stereo beat, then silences dry while the
    // underlying sequence advances; releasing it joins the same song position.
    p.bpm=120;p.djBeat=1;p.feedback=0;
    resetEngine(&a);resetEngine(&b);setRepeatReady(&a,1);assert(!setEchoOut(&a,&p,1));
    run(&a,&p,SR);run(&b,&p,SR);
    assert(setEchoOut(&a,&p,1)&&a.echoOutLeft==SR/2);
    double heard=0;int end=SR*2;
    for(int at=0;at<end;){
        int n=end-at;if(n>512)n=512;
        render(&a,&p,block,n);render(&b,&p,other,n);
        if(at<SR/2)heard+=echoWindow(block,0,n);
        if(at>SR*3/2)assert(echoWindow(block,0,n)==0);
        at+=n;
    }
    assert(heard>1.e7&&a.step==b.step&&a.echoOutActive&&a.echoOutWet==64&&!a.echoOutLeft);
    setEchoOut(&a,&p,0);render(&a,&p,block,1024);render(&b,&p,other,1024);
    assert(!a.echoOutWet&&!memcmp(block+400,other+400,(1024-200)*4));
    free(record);
    puts("PASS all twelve DJ echo impulse responses, bounded decay, multihead timing, tape damping, musical retime, isolated drums, full-beat Echo Out and dry return");
}
