static void checkChordPads(void){
    // Harmony pad layout uses the modal degree table, with alternate home colour on the final pad.
    static const int degree[8]={0,3,4,5,2,6,1,0};
    for(int cell=0;cell<8;cell++)for(int q=0;q<=4;q++)for(int major=0;major<=1;major++)
        assert(padHarmony(cell,q,major)==moodCode(degree[cell],cell==7?(q==3?2:3):q,major));

    // Swing snaps early/late eighths and the eighth-of-a-bar past bar 8 wraps to bar 1.
    Project p;starter(&p);p.bars=1;p.bpm=120;p.swing=70;
    double pair=SR*30.0/p.bpm,even=pair*p.swing*.01;
    resetEngine(&a);a.playing=1;a.step=0;a.moodBar=0;
    int early=1;
    a.remaining=even*.8;
    assert(chordPadSpot(&a,&p,0,&early)==0&&!early);
    a.remaining=even*.4;
    assert(chordPadSpot(&a,&p,0,&early)==1&&early);
    a.remaining=even*.1;
    assert(chordPadSpot(&a,&p,1,&early)==2&&early);
    p.swing=50;double half=(SR*30.0/p.bpm)*.5;
    a.remaining=half*.1;
    assert(chordPadSpot(&a,&p,1,&early)==0&&!early);
    p.swing=70;even=pair*.7;a.moodBar=7;a.step=14;a.remaining=even*.1;
    assert(chordPadSpot(&a,&p,1,&early)==0&&early);
    p.swing=50;a.step=15;a.remaining=0;
    assert(chordPadSpot(&a,&p,0,&early)==0&&early);

    // Early chord tap across bar 8 -> 1 skips only that first sequencer attack;
    // a later hit in the same bar still sounds.
    Project s;starter(&s);s.bars=1;s.bpm=120;s.swing=50;
    memset(s.grid,0,sizeof s.grid);
    int code=padHarmony(0,1,0);
    resetEngine(&a);a.playing=1;a.step=15;a.moodBar=7;a.remaining=0;
    assert(stampChord(&a,&s,code,0,1)==0);
    assert(s.changes[0]==code&&(s.strum[0]&1)&&s.rhythm[0]==DRAWN_RHYTHM);
    assert(a.skipPad[3]==1&&a.skipPattern[3]==s.activePattern);
    unsigned hits=a.hitSerial[3];
    run(&a,&s,1);
    assert(a.step==0&&a.skipPad[3]==0&&a.hitSerial[3]==hits);
    s.strum[0]|=1u<<2;
    unsigned later=a.hitSerial[3];
    for(int frames=0;frames<SR&&a.step!=2;frames+=64)run(&a,&s,64);
    assert(a.step==2&&a.keyCode==code&&a.keyCount==4);
    assert(a.hitSerial[3]==later+1);

    // Locked harmony bars reject chord stamps and stay byte-for-byte unchanged.
    Project lock;starter(&lock);lock.bars=1;lock.bpm=120;lock.swing=50;
    lock.mood=1;lock.moodOn=1;
    for(int b=0;b<8;b++){
        lock.changes[16*b]=moodCode(b%7,b&1,0);
        lock.rhythm[b]=DRAWN_RHYTHM;lock.strum[b]=0x0101;
    }
    lock.moodLocks=1<<3;
    Project snap=lock;
    resetEngine(&a);a.playing=1;a.step=0;a.moodBar=3;a.remaining=1e9;
    assert(chordPadCheck(&a,&lock,48)==2);
    assert(stampChord(&a,&lock,padHarmony(2,1,0),0,0)==-1);
    assert(!memcmp(&lock,&snap,sizeof lock));
    a.moodBar=4;
    assert(stampChord(&a,&lock,padHarmony(3,2,0),0,0)==64);
    assert(!memcmp(lock.changes+16*3,snap.changes+16*3,16));
    assert(lock.strum[3]==snap.strum[3]&&lock.rhythm[3]==snap.rhythm[3]);

    // Fresh mask clears only the stamped bar on its first hit, not other bars
    // or later hits added to the same bar.
    Project m;starter(&m);m.bars=1;m.bpm=120;m.swing=50;
    m.mood=1;m.moodOn=1;
    for(int b=0;b<8;b++){
        m.changes[16*b]=moodCode(b%7,1,0);
        for(int j=1;j<16;j++)m.changes[16*b+j]=(uint8_t)(1+(b+j)%7);
        m.rhythm[b]=DRAWN_RHYTHM;m.strum[b]=0x8001;
    }
    Project before=m;
    int c1=padHarmony(1,3,1);
    resetEngine(&a);a.playing=1;a.step=4;a.moodBar=2;a.remaining=1e9;
    assert(stampChord(&a,&m,c1,0,(1<<2)|(1<<5))==36);
    assert(m.changes[32]==before.changes[32]);
    for(int j=1;j<16;j++)assert(m.changes[32+j]==(j==4?c1:0));
    assert(m.strum[2]==(1u<<4)&&m.rhythm[2]==DRAWN_RHYTHM);
    for(int b=0;b<8;b++)if(b!=2){
        assert(!memcmp(m.changes+16*b,before.changes+16*b,16));
        assert(m.strum[b]==before.strum[b]&&m.rhythm[b]==before.rhythm[b]);
    }
    int c2=padHarmony(4,2,0);
    a.step=0;
    assert(stampChord(&a,&m,c2,0,0)==32);
    assert(m.changes[32]==c2&&m.changes[36]==c1);
    assert(m.strum[2]==((1u<<0)|(1u<<4)));
    for(int b=0;b<8;b++)if(b!=2)assert(!memcmp(m.changes+16*b,before.changes+16*b,16));

    // Synth scope follows the active pattern: local copies swap per pattern,
    // while untoggled rows and untoggled patterns share the global synth.
    Project v;starter(&v);v.patternMask=1;
    v.synth[0]=(Patch){1,3,40,10,20,30};
    v.synth[1]=(Patch){1,7,60,15,25,35};
    memset(v.localMask,0,sizeof v.localMask);
    assert(currentPatch(&v,0)==&v.synth[0]);
    assert(currentPatch(&v,1)==&v.synth[1]);
    togglePatchScope(&v,0);
    assert(v.localMask[0]==1&&currentPatch(&v,0)==&v.localTone[0][0]);
    assert(!memcmp(&v.localTone[0][0],&v.synth[0],sizeof(Patch)));
    editPatch(&v,0)->color=77;
    assert(v.synth[0].color==40&&currentPatch(&v,0)->color==77);
    switchPattern(&v,1);
    assert(v.activePattern==1&&v.localMask[1]==0);
    assert(currentPatch(&v,0)==&v.synth[0]&&currentPatch(&v,0)->color==40);
    editPatch(&v,0)->wave=9;
    assert(v.synth[0].wave==9&&v.localTone[0][0].color==77);
    togglePatchScope(&v,0);
    assert(v.localMask[1]==1&&v.localTone[1][0].wave==9);
    togglePatchScope(&v,1);
    assert(v.localMask[1]==3&&currentPatch(&v,1)->wave==7);
    editPatch(&v,1)->wave=22;
    editPatch(&v,0)->decay=88;
    switchPattern(&v,0);
    assert(currentPatch(&v,0)==&v.localTone[0][0]);
    assert(currentPatch(&v,0)->color==77&&currentPatch(&v,0)->wave!=9&&currentPatch(&v,0)->decay==20);
    assert(currentPatch(&v,1)==&v.synth[1]);
    switchPattern(&v,1);
    assert(currentPatch(&v,0)==&v.localTone[1][0]);
    assert(currentPatch(&v,0)->wave==9&&currentPatch(&v,0)->decay==88);
    assert(currentPatch(&v,1)->wave==22);
    switchPattern(&v,0);
    togglePatchScope(&v,0);
    assert(v.localMask[0]==4&&!localPatch(&v,0)&&currentPatch(&v,0)==&v.synth[0]);
    assert(currentPatch(&v,0)->wave==9);
    switchPattern(&v,1);
    assert(currentPatch(&v,0)==&v.localTone[1][0]);

    // DP52 round-trip keeps local pattern synth scopes and mood chord edits.
    Project saved;starter(&saved);
    saved.synth[0]=(Patch){1,4,45,12,22,32};
    saved.synth[1]=(Patch){1,8,55,14,24,34};
    togglePatchScope(&saved,0);
    editPatch(&saved,0)->wave=5;editPatch(&saved,0)->color=66;
    saved.mood=1;saved.moodOn=1;saved.moodLocks=1<<3;
    for(int b=0;b<8;b++)saved.changes[16*b]=moodCode(b%7,1,0);
    saved.changes[32+3]=padHarmony(1,2,0);
    saved.strum[2]|=1u<<3;saved.rhythm[2]=DRAWN_RHYTHM;
    assert(dpMkdir("chordpads-dp47")==0);
    assert(saveProject("chordpads-dp47",&saved));
    FILE *f=fopen("chordpads-dp47/session0.dp","rb");
    char magic[4];assert(f&&fread(magic,1,4,f)==4&&!memcmp(magic,"DP52",4));fclose(f);
    Project loaded;memset(&loaded,0,sizeof loaded);
    assert(readProject("chordpads-dp47",&loaded));
    assert(!memcmp(&saved,&loaded,sizeof saved));
    assert(loaded.localMask[0]==1&&loaded.localTone[0][0].wave==5&&
           loaded.localTone[0][0].color==66&&loaded.synth[0].wave==4);

    togglePatchScope(&saved,0);
    assert(!localPatch(&saved,0));
    assert(saveProject("chordpads-dp47",&saved)&&readProject("chordpads-dp47",&loaded));
    editPatch(&loaded,0)->color=17;
    togglePatchScope(&loaded,0);
    assert(localPatch(&loaded,0)&&currentPatch(&loaded,0)->color==66);
    togglePatchScope(&loaded,0);
    assert(currentPatch(&loaded,0)->color==17);
    puts("PASS chord pads snap/swing/wrap, early skip and retained later hit, locked bars, fresh bar clears, per-pattern synth scopes and DP52 reload");
}
