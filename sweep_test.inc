static void sweepLoad(Engine *e,Project *p,int tick){
    for(int l=0;l<4;l++)padHit(e,p,l,0);
    for(int j=0;j<4;j++)auditionDegree(e,p,(tick+2*j)%7);
}
static void checkSweep(void){
    Project base,p,q;
    starter(&base);base.bpm=160;base.swing=62;base.bars=4;base.mute=0;
    for(int l=0;l<4;l++)for(int w=0;w<4;w++)
        base.grid[l][w]=base.accent[l][w]=0xffff;
    for(int mode=0;mode<4;mode++){
        p=q=base;resetEngine(&a);resetEngine(&b);
        assert(!b.sweep.down&&!b.sweep.wet&&!b.sweep.mode);
        b.sweep.mode=mode;b.sweep.x=83;b.sweep.y=74;b.sweep.down=1;
        double sig=0,diff=0;
        for(int tick=0;tick<128;tick++){
            if(tick%4==0){sweepLoad(&a,&p,tick);sweepLoad(&b,&q,tick);}
            render(&a,&p,other,256);render(&b,&q,block,256);
            for(int i=0;i<512;i++){
                double s=other[i],d=block[i]-s;
                sig+=s*s;diff+=d*d;
            }
        }
        assert(sig>0&&diff>sig*4e-4&&b.sweep.wet>.99f);
        b.sweep.down=0;
        run(&a,&p,SR);run(&b,&q,SR);
        assert(!b.sweep.wet&&a.step==b.step&&a.remaining==b.remaining);
        render(&a,&p,other,1024);render(&b,&q,block,1024);
        assert(!memcmp(block,other,sizeof block)&&!memcmp(&p,&q,sizeof p));
        p=q=base;resetEngine(&a);resetEngine(&b);
        a.sweep=(Sweep){.mode=mode,.x=83,.y=74,.down=1};b.sweep=a.sweep;
        for(int tick=0;tick<16;tick++){
            sweepLoad(&a,&p,tick);sweepLoad(&b,&q,tick);
            render(&a,&p,other,256);render(&b,&q,block,256);
            assert(!memcmp(other,block,512*sizeof(int16_t)));
        }
        assert(!memcmp(&p,&base,sizeof p));
        // Rapid pad change lands within two hardware blocks.
        a.sweep.mode=(mode+1)%4;
        run(&a,&p,512);
        assert(a.sweep.active==a.sweep.mode&&a.sweep.down&&a.sweep.wet>.4f);
    }
    starter(&p);p.bars=1;p.bpm=120;p.swing=50;
    p.rides[0].on=1;
    resetEngine(&a);a.sweepWrite=a.sweep.down=1;
    for(int m=0;m<4;m++){
        a.sweep.mode=m;a.sweep.x=m*20+7;a.sweep.y=70;
        run(&a,&p,SR/4);
        assert(p.rides[0].point[m*8+2].effect==m+1);
    }
    a.sweepWrite=a.sweep.down=0;run(&a,&p,SR);
    assert(!a.sweep.wet);
    run(&a,&p,256);assert(a.sweepDisplay.effect==1);
    q=p;a.sweep.down=1;a.sweep.mode=3;run(&a,&p,512);
    assert(a.sweepDisplay.effect==4&&!memcmp(&p,&q,sizeof p));
    a.sweep.down=0;run(&a,&p,512);assert(a.sweepDisplay.effect==1);
    switchPattern(&p,1);run(&a,&p,2600);assert(!a.sweep.wet);
    assert(saveProject(".",&q)&&readProject(".",&p)&&!memcmp(p.rides,q.rides,sizeof p.rides));
    resetEngine(&a);resetEngine(&b);
    for(int i=0;i<620;i++){
        render(&a,&p,block,256);render(&b,&q,other,256);
        assert(!memcmp(block,other,512*sizeof(int16_t)));
    }
    // The same timed gestures performed by hand and by a saved loop
    // must produce identical samples, including dry gaps between passes.
    resetEngine(&a);resetEngine(&b);starter(&p);
    p.bars=1;p.bpm=120;p.swing=50;p.rides[0].on=1;
    for(int j=0;j<4;j++)for(int i=0;i<8;i++)
        p.rides[0].point[j*8+i]=(SweepPoint){j+1,23+j*18,68};
    q=p;memset(&q.rides[0],0,sizeof q.rides[0]);
    // Keep transport subdivision equal for both paths.
    q.rides[0].on=1;
    for(int loop=0;loop<2;loop++)for(int quarter=0;quarter<8;quarter++){
        b.sweep.down=quarter<4;
        if(b.sweep.down){b.sweep.mode=quarter;b.sweep.x=23+quarter*18;b.sweep.y=68;}
        for(int left=SR/4;left;){
            int n=left>256?256:left;
            render(&a,&p,block,n);render(&b,&q,other,n);
            assert(!memcmp(block,other,2*n*sizeof(int16_t)));left-=n;
        }
    }
    puts("PASS two loops of sample-identical sweep playback and manual gestures");
    // Compare live holds and automatic replay on the same swung-clock grid.
    starter(&p);p.bars=1;p.bpm=120;p.swing=50;
    p.slips[0].on=p.rides[0].on=1;
    for(int i=0;i<64;i++)p.rides[0].point[i]=(SweepPoint){1,20+i/2,65};
    resetEngine(&a);setRepeatReady(&a,1);a.slipWrite=1;
    int hits[]={0,0,2,3,0,6,0,4};
    for(int i=0;i<8;i++){
        setRepeatMode(&a,hits[i]>4);setBeatRepeat(&a,hits[i]-(hits[i]>4?4:0));
        run(&a,&p,SR/4);
        assert(p.slips[0].point[i*8+3]==hits[i]);
    }
    assert(saveProject(".",&p)&&readProject(".",&q));
    assert(!memcmp(p.slips,q.slips,sizeof p.slips));
    memset(p.slips[0].point,0,sizeof p.slips[0].point);
    resetEngine(&a);resetEngine(&b);setRepeatReady(&a,1);
    for(int i=0;i<16;i++){
        int hit=hits[i%8];
        setRepeatMode(&a,hit>4);setBeatRepeat(&a,hit-(hit>4?4:0));
        for(int left=SR/4;left;){
            int n=left>256?256:left;
            render(&a,&p,block,n);render(&b,&q,other,n);
            assert(!memcmp(block,other,4*n));left-=n;
        }
        if(hit)assert(b.slipTarget==hit);
        assert(a.step==b.step&&a.remaining==b.remaining);
    }
    run(&b,&q,256);assert(!b.repeatLength);
    setRepeatReady(&b,1);setRepeatMode(&b,1);setBeatRepeat(&b,3);
    run(&b,&q,256);assert(b.slipTarget==7&&!q.slips[0].point[0]);
    setRepeatReady(&b,0);run(&b,&q,SR/2);
    assert(b.slipTarget==2);
    switchPattern(&q,1);run(&b,&q,1024);assert(!b.slipTarget&&!b.repeatLength);
    switchPattern(&q,0);q.slips[0].on=0;
    run(&b,&q,SR);assert(!b.slipTarget&&!b.repeatLength);
    memset(q.slips[0].point,3,sizeof q.slips[0].point);q.slips[0].on=1;
    run(&b,&q,1024);assert(b.repeatLength&&b.repeatWet==REPEAT_EDGE);
    b.playing=0;run(&b,&q,256);
    assert(!b.repeatLength&&!b.repeatValid&&!b.slipTarget);
    starter(&p);p.bars=1;p.bpm=120;p.swing=50;p.djEchoMode=2;p.djBeat=2;
    p.slips[0].on=p.rides[0].on=p.echoes[0].on=1;
    for(int i=0;i<64;i++){
        p.slips[0].point[i]=(i>=20&&i<26)?2:(i>=48&&i<56)?6:0;
        p.rides[0].point[i]=(SweepPoint){1,17+i/2,40};
    }
    resetEngine(&a);setRepeatReady(&a,1);
    for(int i=0;i<8;i++){
        if(i==3){assert(setEchoOut(&a,&p,1));a.echoWrite=1;}
        if(i==6)setEchoOut(&a,&p,0);
        run(&a,&p,SR/4);
    }
    a.feedbackWrite=1;
    for(int i=0;i<8;i++){
        a.feedbackTouch=1+i*12;run(&a,&p,SR/4);
        assert(p.echoes[0].point[8*i+3]==(1+i*12+(i>=3&&i<6?128:0)));
    }
    assert(saveProject(".",&p)&&readProject(".",&q));
    assert(!memcmp(p.echoes,q.echoes,sizeof p.echoes));
    memset(p.echoes[0].point,0,sizeof p.echoes[0].point);
    for(int style=0;style<4;style++){
        p.djEchoMode=q.djEchoMode=style;
        resetEngine(&a);resetEngine(&b);setRepeatReady(&a,1);
        for(int j=0;j<16;j++){
            int i=j%8;
            if(i==3)assert(setEchoOut(&a,&p,1));
            if(i==6)setEchoOut(&a,&p,0);
            a.feedbackTouch=1+i*12;
            for(int left=SR/4;left;){
                int n=left>256?256:left;
                render(&a,&p,block,n);render(&b,&q,other,n);
                assert(!memcmp(block,other,n*4));left-=n;
            }
            assert(b.feedbackRead==1+i*12&&b.echoOutActive==(i>=3&&i<6));
        }
    }
    b.feedbackTouch=86;run(&b,&q,256);
    assert(b.feedbackRead==86&&q.echoes[0].point[0]==1);
    b.feedbackTouch=0;run(&b,&q,SR);assert(b.echoOutActive);
    b.playing=0;run(&b,&q,256);
    assert(!b.echoOutWet&&!b.echoOutActive&&!b.feedbackRead);
    resetEngine(&b);setRepeatReady(&b,1);
    assert(!setEchoOut(&b,&q,1)&&!b.echoPressed);
    q.echoes[0].on=0;run(&b,&q,SR);
    assert(!b.echoOutActive&&!b.feedbackRead);
    q.echoes[0].on=1;run(&b,&q,512);
    assert(b.echoOutActive&&b.echoOwner==0);
    switchPattern(&q,1);q.echoes[1].on=1;
    memset(q.echoes[1].point,128+22,sizeof q.echoes[1].point);
    run(&b,&q,256);
    assert(b.echoOutActive&&b.echoOwner==1&&b.echoOutLeft==SR/2-256&&b.feedbackRead==22);
    q.echoes[1].on=0;run(&b,&q,256);
    assert(!b.echoOutWet&&!b.echoOutActive&&!b.feedbackRead);
    starter(&p);p.bpm=120;p.swing=50;p.bars=1;p.sectionCount=2;
    p.sections[0]=(Section){0,2,0,0};p.sections[1]=(Section){0,1,0,0};
    resetEngine(&a);startTrack(&a,&p);setRepeatReady(&a,1);
    a.songWrite=1;run(&a,&p,2*SR);
    a.sweep.down=1;a.sweep.x=12;a.sweep.y=83;
    a.throwD=1;a.feedbackTouch=61;setBeatRepeat(&a,2);assert(setEchoOut(&a,&p,1));
    run(&a,&p,SR/4);
    assert(a.songRead.sweep==1+12*101+83&&a.songRead.echo==189&&a.songRead.slip==18);
    a.sweep.down=a.throwD=a.feedbackTouch=0;setEchoOut(&a,&p,0);setBeatRepeat(&a,0);
    run(&a,&p,2*SR);
    assert(a.trackIndex==2&&!a.songRead.sweep&&!a.songRead.echo&&!a.songRead.slip);
    assert(!p.rides[0].on&&!p.echoes[0].on&&!p.slips[0].on);
    startTrack(&a,&p);setRepeatReady(&a,1);a.songWrite=1;
    run(&a,&p,2*SR);setRepeatMode(&a,1);setBeatRepeat(&a,3);run(&a,&p,256);
    assert(a.songRead.slip==23&&a.songRead.echo==189&&a.songRead.sweep);
    assert(saveProject(".",&p)&&readProject(".",&q)&&!memcmp(p.songFX,q.songFX,sizeof p.songFX));
    resetEngine(&b);startTrack(&b,&q);run(&b,&q,2*SR+256);
    assert(b.slipTarget==7&&b.echoOutActive&&b.feedbackRead==61&&b.sweepDisplay.x==12);
    run(&b,&q,2*SR);assert(!b.slipTarget&&!b.echoOutActive&&!b.feedbackRead&&!b.sweepDisplay.effect);
    puts("PASS arrangement FX on second bar only, separate passes, saved replay, no pattern leak");
    puts("PASS cold Echo Out, bypass, adjacent held patterns recapture the beat");
    puts("PASS layered Echo Out and feedback overdubs, four echo styles, saved stereo replay with Slip and Sweep, tail release");
    puts("PASS recorded slip rolls and reverse with concurrent Sweep, matching PCM, override, release and pattern changes");
    puts("PASS sweep write, wrap, live override, pattern isolation, saved replay");
    puts("PASS four live Sweep modes under dense attacks, exact dry return, no transport or project drift");
}
