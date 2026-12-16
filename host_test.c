#include "audio.h"
#include "audio_report.h"
#include "phrase_edit.h"
#include "album.h"
#include "takefile.h"
#include "clipview.h"
#include "pack.h"
#include "folders.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static Engine a,b;
static int16_t block[2048],other[2048];
static void driftLog(void *ctx,int lane,int key,int velocity){
    (void)velocity;
    if(lane==2||lane==3)((int*)ctx)[lane]=key;
}
static void run(Engine *e,Project *p,int frames){
    while(frames){int n=frames>1024?1024:frames;render(e,p,block,n);frames-=n;}
}
#include "siren_test.inc"
#include "vocoder_test.inc"
#include "livevox_test.inc"
#include "heads_test.inc"
#include "master_test.inc"
#include "video_test.inc"
#include "split_test.inc"
#include "audition_test.inc"
#include "throw_test.inc"
#include "chord_pad_test.inc"
#include "sweep_test.inc"
#include "performance_test.inc"
#include "arp17.h"
#include "ink.h"
#include "gravity.h"
#include "grain.h"
#include "arpcheck.inc"
#include "nature_stress.inc"
static void checkSoundBank(void){
    Project p,q;starter(&p);resetEngine(&a);a.playing=0;
    for(int l=0;l<4;l++)for(int k=0;k<(l==2?11:6);k++){
        resetEngine(&a);p.source[l]=k;int index=a.alloc;playLane(&a,&p,l);
        Voice *v=&a.voice[index];assert(v->sample.frames>SR/10);
        if(k<6)assert(v->sample.pcm==factory[k][l].pcm);
        if(l==2)assert(v->acid==(k>=9));
    }
    memset(p.grid,0,sizeof(p.grid));p.grid[0][1]=1;p.percHit[0][0]=5;
    resetEngine(&a);a.own[1]=factory[0][0];run(&a,&p,1);
    assert(a.voice[0].sample.pcm==factory[4][1].pcm);
    playLane(&a,&p,1);assert(a.voice[1].sample.pcm==a.own[1].pcm);
    p.useFactory=2;playLane(&a,&p,1);assert(a.voice[2].sample.pcm==factory[5][1].pcm);
    p.grid[0][1]=0;p.grid[0][2]=3;p.bass[0]=1;p.bass[1]=8;
    p.bassStyle[0][0]=1;p.bassStyle[0][1]=2;p.source[2]=9;p.bpm=120;p.swing=50;
    resetEngine(&a);run(&a,&p,SR/8);
    assert(a.voice[0].fade==0&&a.voice[0].acid);
    run(&a,&p,2);Voice *slide=&a.voice[1];
    assert(a.slideSerial==1&&slide->glideFrames>0&&slide->delta<slide->targetDelta);
    run(&a,&p,SR/12);assert(slide->glideFrames==0&&slide->delta==slide->targetDelta);
    switchPattern(&p,2);assert(p.percHit[2][0]==5&&p.bassStyle[2][1]==2);
    p.bassStyle[2][1]=0;switchPattern(&p,0);assert(p.bassStyle[0][1]==2);
    q=p;q.squelch=0;p.squelch=3;resetEngine(&a);resetEngine(&b);
    render(&a,&p,block,1024);render(&b,&q,other,1024);assert(memcmp(block,other,sizeof(block)));
    puts("PASS mixed kit and WAV routing, step drums, pluck release, bass slide, acid resonance and pattern copies");
}
static void checkLongForm(void){
    assert(dpMkdir("long-form")==0);Project p;quickStart(&p,1);
    p.bpm=70;p.bars=4;p.sectionCount=16;strcpy(p.songName,"Long Form");
    for(int i=0;i<16;i++)p.sections[i]=(Section){i%4,16,i%4,(i%4==1)?1:0};
    char name[48],msg[80];Sample silent[5]={0};
    assert(trackBars(&p)==256&&exportTrack("long-form",p,silent,name));
    AlbumBook book;initAlbums(&book);AlbumPlan *plan=&book.plan[0];strcpy(plan->title,"Full Shelf");
    Project *songs=calloc(32,sizeof(*songs));assert(songs);
    for(int i=0;i<32;i++){
        quickStart(&songs[i],i%4);snprintf(songs[i].songName,20,"Edition %02d",i+1);
        songs[i].sectionCount=1;songs[i].sections[0]=(Section){0,1,0,0};
        assert(addAlbumTrack(plan,31-i)==i);
    }
    assert(saveAlbums("long-form",&book)&&renderAlbum("long-form",".",plan,songs,NULL,NULL,NULL,name,msg));
    free(songs);puts("PASS maximum 256-bar stereo track and 32-song album");
}
static void checkFamilyForm(void){
    Project p;starter(&p);p.bars=1;makeFamily(&p);
    for(int i=0;i<4;i++)assert(p.sections[i].pattern==i&&p.sections[i].bars==1);
    starter(&p);p.sections[0].mutes=15;Section before[16];memcpy(before,p.sections,sizeof(before));
    makeFamily(&p);assert(!memcmp(before,p.sections,sizeof(before)));
    puts("PASS one-tap family arrangement and preservation of an edited form");
}
static void checkPacks(void){
    Project p,q;starter(&p);strcpy(p.songName,"Portable");
    strcpy(p.file[0],"tone.wav");strcpy(p.file[3],"tone.wav");strcpy(p.vocalFile,"odd.wav");
    char name[48],msg[80];assert(writeSongPack(".",".",&p,name,msg));
    assert(!strcmp(name,"Song-Portable-00001"));PackImport files;assert(dpMkdir("received")==0);
    assert(loadSongPack(name,"received",&q,&files,msg)&&files.count==2);
    assert(!strcmp(q.file[0],q.file[3])&&strcmp(q.file[0],q.vocalFile));
    PackImport again;assert(loadSongPack(name,"received",&q,&again,msg)&&!again.count);
    char collision[320],key[PATHLEN];strcpy(key,q.file[0]);
    undoPackImport("received",&files);snprintf(collision,sizeof(collision),"received/%s",key);
    FILE *occupied=fopen(collision,"wb");assert(occupied);fwrite("mine",1,4,occupied);fclose(occupied);
    assert(loadSongPack(name,"received",&q,&files,msg)&&strcmp(key,q.file[0]));
    occupied=fopen(collision,"rb");char original[4];assert(occupied&&fread(original,1,4,occupied)==4&&!memcmp(original,"mine",4));fclose(occupied);
    undoPackImport("received",&files);remove(collision);p.file[3][0]=0;strcpy(p.file[0],"missing.wav");
    assert(!writeSongPack(".",".",&p,name,msg)&&strstr(msg,"missing.wav"));
    remove("Song-Portable-00001/samples/Voice.wav");
    assert(!loadSongPack("Song-Portable-00001","received",&q,&files,msg)&&!files.count);
    assert(dpRmdir("received")==0);
    puts("PASS portable song pack, shared sample reuse, repeat import, missing sample rollback");
}
static void checkDuckAndSolo(void){
    Project p,q;starter(&p);p.bars=1;p.bpm=120;memset(p.grid,0,sizeof(p.grid));
    p.grid[0][0]=p.grid[0][2]=1;q=p;q.ducking=2;
    resetEngine(&a);resetEngine(&b);render(&a,&p,block,1024);render(&b,&q,other,1024);
    assert(b.duckLevel>.5f&&memcmp(block,other,4096));
    p.grid[0][2]=q.grid[0][2]=0;resetEngine(&a);resetEngine(&b);
    render(&a,&p,block,1024);render(&b,&q,other,1024);assert(!memcmp(block,other,4096));
    starter(&p);q=p;p.mute=1;q.mute=30;resetEngine(&a);resetEngine(&b);a.soloMask=1;
    render(&a,&p,block,1024);render(&b,&q,other,1024);assert(!memcmp(block,other,4096)&&p.mute==1);
    puts("PASS kick duck acts on tonal lanes only; momentary solo restores original mutes");
}
static void checkPadWriting(void){
    Project p;starter(&p);p.bars=1;p.bpm=120;p.swing=64;memset(p.grid,0,sizeof(p.grid));resetEngine(&a);
    PadNote hit={.lane=1,.drum=5,.accent=1},note={.lane=2,.degree=6};
    assert(playPad(&a,&p,hit,1,0)==0&&a.hitSerial[1]==1);assert(p.grid[0][1]==1&&p.percHit[0][0]==5&&p.accent[0][1]==1);
    run(&a,&p,1);assert(a.hitSerial[1]==1&&a.skipPad[1]==0);
    run(&a,&p,4000);assert(playPad(&a,&p,note,1,0)==1);assert(p.bass[1]==6&&p.grid[0][2]==2&&a.bassNote==44);
    while(a.step!=1)run(&a,&p,1);assert(a.hitSerial[2]==1);
    assert(playPad(&a,&p,(PadNote){.lane=0,.slice=3},1,1)==2);
    assert(p.chop[0][2]==3&&(p.composer[0].pinned[0][0]&4));
    while(a.step!=2)run(&a,&p,1);
    assert(a.hitSerial[0]==1);run(&a,&p,loopFrames(&p));assert(a.hitSerial[0]==2&&a.hitSerial[1]==2&&a.hitSerial[2]==2);
    resetEngine(&a);a.playing=0;PadNote lead={.lane=3,.degree=7};
    int atKey=playPad(&a,&p,lead,1,0);
    assert(p.keys[0][atKey]==7);
    playPad(&a,&p,(PadNote){.lane=3},1,0);assert(!p.keys[0][atKey]);
    Project before=p;playPad(&a,&p,note,0,0);assert(!memcmp(&before,&p,sizeof(p)));
    puts("PASS swung live pad overdub, in-key degree and chop recall, no second attack on early taps, pins preserved");
}
static void checkRepeats(void){
    Project p;starter(&p);p.bpm=137;p.swing=64;p.bars=1;memset(p.grid,0,sizeof(p.grid));
    p.grid[0][1]=1;p.shape[0][1][0]=(StepShape){47,3};p.rule[0][1][0]=12;
    double duration=SR*30./137*.64;
    resetEngine(&a);int elapsed=0;
    for(int j=0;j<4;j++){
        int boundary=(int)ceil(j*duration/4);
        if(boundary>elapsed){run(&a,&p,boundary-elapsed);elapsed=boundary;}
        assert(a.hitSerial[1]==(unsigned)j);run(&a,&p,1);elapsed++;
        assert(a.hitSerial[1]==(unsigned)j+1&&!a.voice[j].stepEcho);
    }
    assert(fabsf(a.voice[0].gain-.43f*.47f)<1.e-5f&&a.voice[3].gain<a.voice[0].gain*.61f);
    switchPattern(&p,1);assert(p.shape[1][1][0].repeats==3&&p.shape[1][1][0].velocity==47);
    assert(saveProject(".",&p));Project saved;assert(readProject(".",&saved)&&!memcmp(p.shape,saved.shape,sizeof(p.shape)));
    remove("session0.dp");remove("session1.dp");
    puts("PASS 4 retriggers at exact swung sample offsets, ghost velocity, decay, conditional sends and pattern copies");
}
static void checkClipEcho(void){
    static int16_t raw[SR];for(int i=0;i<SR;i++)raw[i]=(i<6500||(i>=16500&&i<27500))?(int16_t)(13000*sin(i*.04)):0;
    Sample voice={raw,SR,SR,1,0,SR,NULL};ClipView view;analyzeClip(&voice,&view);
    assert(view.hasGap&&view.lastStart>=470&&view.lastStart<=510&&view.lastEnd>=830&&view.lastEnd<=875);
    Project p;starter(&p);strcpy(p.vocalFile,"Clip.wav");p.bpm=120;p.lastEcho=1;p.room=0;
    p.clipEchoStart=view.lastStart;p.clipEchoEnd=view.lastEnd;memset(p.grid,0,sizeof(p.grid));p.vocalGrid[0]=1;
    resetEngine(&a);a.own[4]=voice;run(&a,&p,16000);
    for(int i=0;i<16000;i++)assert(a.delay[0][i]==0);
    run(&a,&p,12000);int nonzero=0;for(int i=17000;i<27000;i++)nonzero+=fabsf(a.delay[0][i])>.001f;
    assert(nonzero>9000);memset(raw,0,sizeof(raw));analyzeClip(&voice,&view);assert(!view.hasGap);
    puts("PASS recorded phrase analysis, last-gap selection, dry first phrase and isolated final phrase echo");
}
static void checkLegacy11(void){
    Project p,q;quickStart(&p,0);strcpy(p.vocalFile,"Old.wav");
    size_t size=offsetof(Project,shape);uint32_t h=2166136261u;
    for(size_t i=0;i<size;i++)h=(h^((uint8_t*)&p)[i])*16777619u;
    FILE *f=fopen("session0.dp","wb");uint32_t seq=9;assert(f);fwrite("DP11",1,4,f);
    fwrite(&seq,4,1,f);fwrite(&h,4,1,f);fwrite(&p,size,1,f);fclose(f);
    assert(readProject(".",&q)&&!strcmp(q.vocalFile,"Old.wav")&&!q.clipEchoEnd&&!q.shape[0][0][0].velocity);
    assert(saveProject(".",&q)&&readProject(".",&q));remove("session0.dp");remove("session1.dp");
    f=fopen("session1.dp","wb");fwrite("bad",1,3,f);fclose(f);
    assert(!saveProject(".",&q));remove("session1.dp");
    puts("PASS prior mic projects migrate, unreadable slots protected against write");
}
static void checkStudioProjects(void){
    Project initial,first,second,reopened;
    quickStart(&initial,5);
    first=initial;second=initial;
    freshPressing(&first,1951);freshPressing(&second,1951);
    assert(!memcmp(&first,&second,sizeof(first)));
    freshPressing(&second,1946);
    assert(memcmp(first.shape,second.shape,sizeof(first.shape)));
    assert(!memcmp(first.sections,initial.sections,sizeof(first.sections)));
    for(int pat=0;pat<4;pat++){
        switchPattern(&first,pat);switchPattern(&initial,pat);
        for(int bar=0;bar<first.bars;bar++)assert(first.grid[bar][0]==initial.grid[bar][0]);
    }
    /* DP14 ended just before the aligned resonance extension. */
    size_t old=offsetof(Project,resonance);
    uint32_t checksum=2166136261u,seq=11;
    for(size_t i=0;i<old;i++)checksum=(checksum^((const uint8_t*)&first)[i])*16777619u;
    FILE *file=fopen("session0.dp","wb");assert(file);
    assert(fwrite("DP14",1,4,file)==4&&fwrite(&seq,4,1,file)==1&&fwrite(&checksum,4,1,file)==1);
    assert(fwrite(&first,1,old,file)==old);fclose(file);
    assert(readProject(".",&reopened)&&!memcmp(&reopened,&first,old));
    assert(!reopened.resonance&&!reopened.resMotionOn&&!reopened.djEchoMode&&!reopened.djSlip);
    reopened.resonance=83;reopened.resMotionOn=1;reopened.motionRes[7]=45;
    reopened.djEchoMode=3;reopened.djBeat=2;reopened.djSlip=1;
    assert(saveProject(".",&reopened)&&readProject(".",&second)&&!memcmp(&reopened,&second,sizeof(second)));
    assert(readBackup(".",&second)&&!memcmp(&first,&second,old));
    // Simulate restoring a different, valid older version into this directory.
    remove("session1.dp");
    first.bpm=first.bpm==120?121:120;
    checksum=2166136261u;
    for(size_t i=0;i<old;i++)checksum=(checksum^((const uint8_t*)&first)[i])*16777619u;
    file=fopen("session0.dp","wb");assert(file);
    assert(fwrite("DP14",1,4,file)==4&&fwrite(&seq,4,1,file)==1&&fwrite(&checksum,4,1,file)==1);
    assert(fwrite(&first,1,old,file)==old);fclose(file);
    assert(saveProject(".",&first)&&readBackup(".",&second)&&first.bpm==second.bpm);
    assert(!remove("pre15.dp")&&!rename("pre15-001.dp","pre15.dp"));
    assert(readBackup(".",&second)&&first.bpm!=second.bpm);
    remove("pre15.dp");remove("session0.dp");remove("session1.dp");
    puts("PASS pre-upgrade backup archives stale copies and preserves both versions");
    puts("PASS repeatable fresh mixes preserve kicks and form; DP14 migration and DJ deck settings round trip");
}
static void checkCaptureStorage(void){
    TakeFile t;char saved[48];
    for(int i=0;i<2048;i++)block[i]=(int16_t)(i*11);
    assert(openTakeFile(&t,".","Bench",133)&&appendTakeFile(&t,block,1024));closeTakeFile(&t);
    assert(resumeTakeFile(&t)&&appendTakeFile(&t,block,1024)&&commitTakeFile(&t));
    FILE *f=fopen(t.wav.final,"rb");assert(f);fseek(f,44,SEEK_SET);
    for(int i=0;i<2;i++){assert(fread(other,4,1024,f)==1024&&!memcmp(block,other,4096));}
    assert(fgetc(f)==EOF);fclose(f);remove(t.wav.final);
    assert(openTakeFile(&t,".","Interrupted",110)&&appendTakeFile(&t,block,1024));closeTakeFile(&t);
    assert(recoverTakeFile(".",strrchr(t.wav.partial,'/')+1,saved)&&!strcmp(saved,t.name));
    assert(!recoverTakeFile(".","../other.wav.part",saved));remove(t.wav.final);
    puts("PASS take spool reopen, exact PCM continuity, interrupted take header recovery");
}
static void checkCycles(void){
    Project p;starter(&p);p.bpm=137;p.bars=4;resetEngine(&a);char name[48];
    assert(patternPasses(&p)==1);
    p.rule[0][3][3]=8;assert(patternPasses(&p)==2);
    p.rule[0][3][3]=12;assert(patternPasses(&p)==4&&exportPattern(".",p,a.own,1,name,NULL,NULL));
    puts("PASS four-bar, four-pass export in constant memory");
}
static void checkStage(void){
    Project p,original,q;starter(&p);p.bpm=120;p.bars=2;p.swing=63;makeFamily(&p);original=p;
    resetEngine(&a);enterStage(&a,&p);armStage(&a);
    int bar=SR*2,total=bar*5;
    int16_t *live=malloc(total*4),*arranged=malloc(total*4);assert(live&&arranged);
    int at=0;
    for(int i=0;i<5;i++){
        int n=bar/2;render(&a,&p,live+at*2,n);at+=n;
        if(i==0){a.stage.next.pattern=1;a.stage.next.mutes=4;}
        if(i==2){a.stage.next.pattern=2;a.stage.next.harmony=3;a.stage.next.mutes=0;}
        if(i==3){a.stage.next.pattern=3;a.stage.next.harmony=0;}
        if(i==4)armStage(&a);
        render(&a,&p,live+at*2,bar-n);at+=bar-n;
    }
    run(&a,&p,1);assert(a.stage.mode==STAGE_READY&&a.stage.bars==5&&a.stage.count==4);
    assert(a.stage.form[1].bars==2&&a.stage.form[2].harmony==3);
    assert(keepStage(&a,&p)&&p.activePattern==original.activePattern&&trackBars(&p)==5);
    resetEngine(&b);startTrack(&b,&p);render(&b,&p,arranged,total);assert(!memcmp(live,arranged,total*4));
    // Punch five independent mute lanes without restarting a four-bar phrase.
    p=original;p.swing=50;p.mute=16;
    resetEngine(&a);enterStage(&a,&p);a.stage.quick=1;armStage(&a);
    for(int t=0;t<80;t++){
        if(t==11)a.stage.next.pattern=1;
        if(t==60)a.stage.next.pattern=2;
        if(t==75)armStage(&a);
        a.stage.next.mutes=t<16?16|(1<<(t%4)):t<64?1<<(t%5):0;
        render(&a,&p,live+2*t*(bar/16),bar/16);
        if(t==32)assert(a.step==16);
    }
    run(&a,&p,1);
    assert(a.stage.mode==STAGE_READY&&a.stage.count==3&&a.stage.bars==5);
    assert(keepStage(&a,&p)&&!p.mute&&p.sections[0].mutes==16&&p.sections[1].bars==3);
    assert(saveProject(".",&p)&&readProject(".",&original));
    assert(partMutes(&original,1,1,0)==4&&partMutes(&original,0,0,3)==24);
    startTrack(&b,&original);render(&b,&original,arranged,total);
    assert(!memcmp(live,arranged,total*4));
    free(live);free(arranged);
    startTrack(&b,&original);run(&b,&original,1);b.nextPart=3;run(&b,&original,bar);
    assert(b.trackIndex==3&&b.sectionBar==0&&b.step==0);
    editMuteStep(&original,0,0,4,6);
    for(int i=0;i<16;i++)assert(!!(partMutes(&original,0,0,i)&16)==(i!=6));
    assert(partMutes(&original,1,1,0)==4);
    editMuteStep(&original,1,1,2,0);
    assert(!partMutes(&original,1,1,0)&&partMutes(&original,1,0,0)==2);
    puts("PASS single step mute repair across section-wide and variable lanes");
    b.loopPart=3;
    run(&b,&original,bar*2);
    assert(b.trackIndex==3&&b.sectionBar==0&&b.step==0);
    paintMute(&original,2,0,0,7,2,1);
    paintMute(&original,2,0,0,2,6,1);
    paintMute(&original,2,0,0,3,4,0);
    paintMute(&original,2,0,0,6,14,1);
    for(int i=0;i<16;i++)assert((partMutes(&original,2,0,i)&1)==(i==2||i==5||i==6||i==7||i==14));
    assert(saveProject(".",&original)&&readProject(".",&q));
    assert(!memcmp(q.muteSteps,original.muteSteps,sizeof q.muteSteps));
    run(&b,&original,bar);assert(b.trackIndex==3&&b.step==0);
    b.loopPart=0;run(&b,&original,bar);assert(!b.trackIndex&&!b.playing);
    startTrack(&b,&original);b.loopPart=b.nextPart=2;run(&b,&original,4*bar+1);
    assert(b.trackIndex==2&&b.sectionBar==0&&b.step==0&&!b.nextPart);
    assert(b.moodBar==0&&b.chordBar==0&&b.detailClock==0);
    resizePart(&q,1,1);resizePart(&q,1,3);
    for(int j=0;j<16;j++)assert(partMutes(&q,1,2,j)==partMutes(&q,1,0,j));
    assert(!memcmp(q.muteSteps[2],original.muteSteps[2],256));
    b.loopPart=0;run(&b,&original,3*bar);assert(b.trackIndex==3);
    b.loopPart=3;stopTrack(&b,&original);assert(!b.loopPart);
    puts("PASS loop last and middle parts, live mute brush, save, release and stop");
    buildForm(&original,3,4,1);
    for(int i=0;i<16;i++)for(int j=0;j<256;j++)assert(!original.muteSteps[i][j]);
    puts("PASS Stage step mutes, preserved phrase, fixed lane extraction, saved PCM, jump and build reset");
    resetEngine(&a);enterStage(&a,&p);run(&a,&p,bar/2);armStage(&a);run(&a,&p,bar/2+1);
    assert(a.stage.mode==STAGE_WRITE&&a.stage.bars==0&&a.step==0);
    for(int i=0;i<16;i++){a.stage.next.pattern=(a.stage.current.pattern+1)%4;run(&a,&p,bar);}
    assert(a.stage.mode==STAGE_READY&&a.stage.count==16&&a.stage.bars==16);leaveStage(&a,&p);
    puts("PASS Stage captured complete bars, queued scenes and chord/mute changes, sample-identical arrangement, 16-section limit");
}
static int stopAlbum(void *unused,int track,int percent){(void)unused;return track==0||percent<15;}
static void checkAlbums(void){
    AlbumBook book,loaded;initAlbums(&book);AlbumPlan *list=&book.plan[0];
    assert(addAlbumTrack(list,31)==0&&addAlbumTrack(list,3)==1&&addAlbumTrack(list,31)==0);
    assert(moveAlbumTrack(list,1,0)&&list->slots[0]==3&&removeAlbumTrack(list,1)&&list->count==1);
    assert(addAlbumTrack(list,1)==1&&saveAlbums(".",&book));strcpy(list->title,"Mix Test");
    assert(saveAlbums(".",&book)&&readAlbums(".",&loaded)&&!memcmp(&book,&loaded,sizeof(book)));
    FILE *bad=fopen("albums1.dpb","wb");assert(bad);fputs("bad",bad);fclose(bad);
    assert(readAlbums(".",&loaded)&&loaded.revision==1&&!strcmp(loaded.plan[0].title,"Album 1"));
    Project songs[2];for(int i=0;i<2;i++){quickStart(&songs[i],i);songs[i].sections[0]=(Section){0,1,0,0};songs[i].sectionCount=1;}
    char name[48],error[80];
    assert(!renderAlbum(".",".",list,songs,NULL,stopAlbum,NULL,name,error));
    strcpy(songs[1].file[0],"absent.wav");songs[1].useFactory&=~1;
    assert(!renderAlbum(".",".",list,songs,NULL,NULL,NULL,name,error)&&strstr(error,"absent.wav"));
    songs[1].file[0][0]=0;assert(renderAlbum(".",".",list,songs,NULL,NULL,NULL,name,error)&&strstr(name,"00001"));
    assert(renderAlbum(".",".",list,songs,NULL,NULL,NULL,name,error)&&strstr(name,"00002"));
    puts("PASS album ordering, corrupt draft recovery, cancel and missing sample rollback, repeat exports preserve earlier masters");
}
#include "studio_checks.h"
#include "stem_checks.h"
#include "presets.h"
#include "migration17.inc"
#include "groove_patterns.h"
#include "bass_patterns.h"
int main(int argc,char **argv){
    {
        AudioReport r={0};Performance perf=detectProfile(4,1);
        for(int i=0;i<128;i++)countAudioBlock(&r,1,1,i?80:101,i<8,i==1?SR:0);
        assert(r.blocks==128&&r.heavy==1&&r.guard==8&&r.peakBuffered==SR);
        char name[32],text[1024]={0};
        assert(writeAudioReport(".",name,r,perf,101,2,19,256,SR));
        assert(!strcmp(name,"Audio-check-0001.txt"));
        assert(writeAudioReport(".",name,r,perf,105,3,20,256,SR));
        assert(!strcmp(name,"Audio-check-0002.txt"));
        FILE *check=fopen("Audio-check-0001.txt","r");assert(check);
        assert(fread(text,1,sizeof text-1,check)>0);fclose(check);
        assert(strstr(text,"New 3DS XL")&&strstr(text,"Empty queue events = 2")&&
            strstr(text,"Seconds recording = 1")&&strstr(text,"SD buffer peak (ms) = 1000"));
        puts("PASS audio report counters, duration, device and separate filenames");
    }
    int firstPack=argc>1&&!strcmp(argv[1],"--stress")?2:1;
    if(argc>firstPack){
        assert(!dpMkdir("bundle-import"));
        for(int i=firstPack;i<argc;i++){
            Project bundled;PackImport files;char message[80];
            if(!loadSongPack(argv[i],"bundle-import",&bundled,&files,message)){
                fprintf(stderr,"FAIL %s: %s\n",argv[i],message);return 1;
            }
        }
        printf("PASS imported all %d bundled song packs through the player\n",argc-firstPack);
    }
    testMigration17();
    {
        Project p,q;starter(&p);p.bars=4;p.bpm=120;
        for(int pick=0;pick<12;pick++)for(int bar=0;bar<4;bar++){
            p.lock=7;q=p;groovePattern(&p,pick,bar);bassPattern(&p,pick,bar);
            assert(!memcmp(&p,&q,sizeof p));p.lock=0;
            for(int k=0;k<3;k++)p.composer[0].pinned[bar][k]=1;
            groovePattern(&p,pick,bar);bassPattern(&p,pick,bar);
            for(int k=0;k<3;k++)assert(!((p.grid[bar][k]^q.grid[bar][k])&1));
            assert(p.grid[bar][3]==q.grid[bar][3]);
        }
        puts("PASS 12 rhythm sets, 4 bars, preserved locks and pins");
        resetEngine(&a);a.nature.input=87;a.nature.writing=1;a.stemOnly=6;
        run(&a,&p,4*SR);
        assert(!a.nature.writing&&p.nature.repeat&&a.nature.steps==32);
        for(int i=0;i<32;i++)assert(p.nature.curve[i]==87);
        p.bars=1;assert(patternPasses(&p)>=2);
        resetEngine(&a);a.stemOnly=6;run(&a,&p,SR);double energy=0;
        for(int j=0;j<800;j++)energy+=(double)block[j]*block[j];
        assert(energy>1e6);
        puts("PASS singing bowl motion, replay and two-bar cycle");
        for(int i=1;i<=3;i++){
            Weather w={0},z={0};float left[1024][2]={0},right[1024][2]={0};
            weatherMix(&w,left,1024,i,1);weatherMix(&z,right,126,i,1);weatherMix(&z,right+126,898,i,1);
            assert(!memcmp(left,right,sizeof left));double sum=0;
            for(int j=0;j<1024;j++)sum+=fabsf(left[j][0]);assert(sum>1);
        }
        puts("PASS rain, wind and shore block-size independence");
    }
    {
        PhraseEdit e={0};
        assert(phraseTap(&e,240,215)==EDIT_KEEP);
        phraseTap(&e,0,58);phraseTap(&e,70,168);phraseTap(&e,319,159);
        assert(!strcmp(e.text,"q ?"));
        phraseTap(&e,27,24);phraseTap(&e,32,60);assert(!strcmp(e.text,"qw ?"));
        phraseTap(&e,300,170);assert(!strcmp(e.text,"q ?"));
        assert(phraseTap(&e,240,215)==EDIT_APPLY&&phraseTap(&e,1,215)==EDIT_CANCEL);
        phraseTap(&e,100,212);assert(!e.pos&&!e.text[0]);
        phraseTap(&e,10,167);for(int i=0;i<96;i++)phraseTap(&e,0,58);
        assert(e.pos==80&&strlen(e.text)==80&&e.text[79]=='1');
        phraseTap(&e,319,42);phraseTap(&e,300,170);assert(e.pos==79);
        strcpy(e.text,"a\xc3\xa9");e.pos=3;phraseTap(&e,300,170);assert(!strcmp(e.text,"a"));
        puts("PASS voice draft insertion, cancel, apply, erase, UTF-8 and length limit");
        Project song,otherSong;starter(&song);song.revision=3;
        assert(!dpMkdir("library")&&!dpMkdir("library/song2"));
        assert(saveProject("library",&song)&&saveProject("library/song2",&song));
        FILE *f=fopen("library/album.dp","wb");assert(f);fputs("untouched",f);fclose(f);
        song.revision=4;assert(saveProject("library",&song));
        assert(!deleteSongFiles("library",3)&&readProject("library",&otherSong)&&otherSong.revision==4);
        assert(deleteSongFiles("library",4)&&!readProject("library",&otherSong));
        assert(readProject("library/song2",&otherSong)&&otherSong.revision==3);
        f=fopen("library/album.dp","rb");assert(f&&fgetc(f)=='u');fclose(f);
        assert(saveProject("library",&song)&&deleteSongFiles("library/song2",3));
        assert(readProject("library",&otherSong)&&otherSong.revision==4);
        puts("PASS slot deletion, stale selection, sibling isolation, album file and slot reuse");
    }
    {
        Project p,q;starter(&p);p.bpm=120;p.bars=1;p.swing=63;
        airDefaults(&p.air);p.air.heads=4;p.air.chance=100;
        resetEngine(&a);a.stemOnly=6;
        run(&a,&p,2*SR);
        assert(!airCatch(&a,&p)&&a.air.count==16);
        run(&a,&p,2*SR);assert(a.air.count==32&&airCatch(&a,&p));
        assert(!airCatch(&a,&p)&&patternPasses(&p)>=2);
        uint8_t heard[32][4];memcpy(heard,a.air.history,sizeof heard);
        assert(heard[0][0]&&heard[0][1]&&heard[0][2]&&heard[0][3]);
        run(&a,&p,4*SR);assert(!memcmp(a.air.history,heard,sizeof heard));
        assert(!dpMkdir("airtest")&&saveProject("airtest",&p)&&readProject("airtest",&q));
        assert(!memcmp(&q.air,&p.air,sizeof p.air));
        resetEngine(&a);run(&a,&q,4*SR);assert(!memcmp(a.air.history,heard,sizeof heard));
        puts("PASS Air two-bar catch, repeat under swing and project reopen");
        for(int tone=0;tone<3;tone++){
            p.air.tone=tone;resetEngine(&a);a.stemOnly=6;double sum=0;
            for(int i=0;i<80;i++){
                render(&a,&p,block,512);
                for(int j=0;j<1024;j++)sum+=(double)block[j]*block[j];
            }
            assert(sum>1.e8);
        }
        resetEngine(&a);resetEngine(&b);a.stemOnly=b.stemOnly=1;
        q=p;q.air.on=0;
        for(int i=0;i<170;i++){
            render(&a,&p,block,512);render(&b,&q,other,512);
            assert(!memcmp(block,other,2048));
        }
        puts("PASS three Air voices and bit-identical kick stem with Air enabled");
        p.air.caught=0;resetEngine(&a);resetEngine(&b);q=p;
        for(int i=0;i<300;i++){
            render(&a,&p,block,512);render(&b,&q,other,512);
            assert(!memcmp(block,other,2048));
        }
        puts("PASS Air seeded playback repeatability");
        p.sectionCount=1;p.sections[0]=(Section){0,2,0,0};
        char airName[48];Sample silence[5]={0};
        assert(exportStems("airtest",p,silence,airName,NULL,NULL));
        char path[256];snprintf(path,sizeof path,"airtest/%s/06-Air-00001.wav",airName);
        Sample rendered={0};assert(loadWav(path,&rendered));
        assert(rendered.frames==6*SR);free((void *)rendered.pcm);
        FILE *midi=fopen("airtest/notes.mid","wb");assert(midi&&writeMidi(midi,&p));fclose(midi);
        puts("PASS six-stem Air export and MIDI");
        size_t oldSize=offsetof(Project,air);
        assert(oldSize==7676);
        uint32_t hash=2166136261u,seq=1;
        for(size_t i=0;i<oldSize;i++)hash=(hash^((const uint8_t*)&p)[i])*16777619u;
        assert(!dpMkdir("dp20"));FILE *old=fopen("dp20/session0.dp","wb");assert(old);
        assert(fwrite("DP20",1,4,old)==4&&fwrite(&seq,4,1,old)==1&&fwrite(&hash,4,1,old)==1);
        assert(fwrite(&p,1,oldSize,old)==oldSize);fclose(old);
        assert(readProject("dp20",&q)&&!memcmp(&p,&q,oldSize)&&!q.air.on);
        assert(saveProject("dp20",&q)&&readBackup("dp20",&q)&&!q.air.on);
        puts("PASS DP20 migration, silent Air default and legacy backup");
    }
    checkStudioProjects();
    for(int style=0;style<8;style++){
        Project song;styleStart(&song,style);assert(song.patternMask==15&&song.bars==(style==7?4:2));
        if(style==7){
            Project loaded;
            assert(song.keys[0][2]==5&&song.keys[0][55]==2);
            assert(dpMkdir("keyboard")==0&&saveProject("keyboard",&song)&&readProject("keyboard",&loaded));
            assert(!memcmp(&song,&loaded,sizeof song));
            resetEngine(&a);run(&a,&loaded,SR*10);
            assert(a.hitSerial[3]>=24);
            puts("PASS four bars of keyboard playback and project reload");
        }
        assert(song.bpm>=70&&song.bpm<=180);
        assert(studioEnergy(song,2)>1.e8);
        song.composer[0].pinned[0][1]=65535;
        int perc=song.grid[0][1],kick=song.grid[0][0];
        variation(&song,143);
        assert(song.grid[0][1]==perc&&((song.grid[0][0]^kick)&0x1111)==0);
        if(style==4)assert(!song.grid[0][0]&&!song.grid[1][1]);
    }
    for(int mode=0;mode<3;mode++){
        Project siren;starter(&siren);siren.lastEcho=1;siren.room=0;siren.delay=0;
        resetEngine(&a);a.playing=0;fireSiren(&a,mode);run(&a,&siren,SR*2);
        render(&a,&siren,block,1024);
        double power=0;
        for(int j=0;j<2048;j++)power+=(double)block[j]*block[j];
        assert(power>1.e6);run(&a,&siren,SR*9);assert(!a.sirenLeft&&!a.sirenTime);
    }
    {
        Project mono;starter(&mono);mono.timbre[2]=12;mono.feel=0;
        resetEngine(&a);a.playing=0;
        playLane(&a,&mono,2);run(&a,&mono,SR/8);int first=a.bassVoice;
        assert(a.voice[first].fade>0);
        playLane(&a,&mono,2);run(&a,&mono,48);
        assert(a.voice[first].fade>0&&a.voice[first].fade<1);
        run(&a,&mono,96);assert(a.voice[first].fade==0&&a.voice[a.bassVoice].fade>0);
        puts("PASS Round analog single-note retrigger and soft release");
    }
    {
        Project p,q;starter(&p);p.timbre[2]=12;p.feel=0;
        assert(p.bassMode==BASS_SINGLE);
        assert(!dpMkdir("bassmodes"));
        assert(migration17Write("bassmodes/session0.dp","DP22",1,&p,offsetof(Project,bassMode)));
        assert(readProject("bassmodes",&q)&&q.bassMode==BASS_LEGACY&&bassPlayback(&q)==BASS_SINGLE);
        q.timbre[2]=5;assert(bassPlayback(&q)==BASS_RING);
        for(int mode=1;mode<=3;mode++){
            p.bassMode=mode;
            assert(saveProject("bassmodes",&p)&&readProject("bassmodes",&q)&&q.bassMode==mode);
            for(int patch=5;patch<=12;patch+=7){
                q.timbre[2]=patch;resetEngine(&a);a.playing=0;
                playLane(&a,&q,2);int prev=a.bassVoice;
                run(&a,&q,SR/8);
                assert((a.voice[prev].fade==0)==(mode==BASS_SHORT));
                playLane(&a,&q,2);run(&a,&q,160);
                assert((a.voice[prev].fade>0)==(mode==BASS_RING));
            }
        }
        puts("PASS bass note lengths, overlap, DP22 compatibility and saved modes");
    }
    {
        Project p,q;starter(&p);p.bpm=120;p.bars=1;p.swing=59;
        Ink *d=&p.phraseInk;d->level=77;d->on=1;
        inkLine(d->notes,15,8,0,1);
        assert(inkCount(d->notes)==16&&d->notes[0]==1&&d->notes[15]==8);
        inkLine(d->notes,4,0,9,0);assert(inkCount(d->notes)==10);
        for(int n=1;n<=16;n++){
            inkSpread(d->notes,n);assert(inkCount(d->notes)==n);
            int prev=0;
            for(int i=1;i<=16;i++)if(i==16||d->notes[i]){
                assert(i-prev>=16/n&&i-prev<=(16+n-1)/n);prev=i;
            }
        }
        memset(d->notes,0,32);inkSpread(d->notes,5);inkAnswer(d,0);
        assert(d->two&&d->notes[28]==1&&inkCount(d->notes+16)==5);
        inkTurn(d->notes+16);assert(d->notes[17]&&d->notes[29]==1);
        assert(patternPasses(&p)>=2&&hasAir(&p));
        puts("PASS Ink strokes, erase, even spacing, shift and reply");
        assert(!dpMkdir("inktest"));
        assert(migration17Write("inktest/session0.dp","DP23",1,&p,offsetof(Project,phraseInk)));
        assert(readProject("inktest",&q)&&!q.phraseInk.on);
        assert(saveProject("inktest",&p)&&readProject("inktest",&q)&&!memcmp(d,&q.phraseInk,sizeof *d));
        puts("PASS DP23 migration and Ink project round trip");
        resetEngine(&a);a.stemOnly=6;run(&a,&q,4*SR);
        for(int i=0;i<32;i++)assert(!!a.inkRun.heard[i]==!!d->notes[i]);
        int home=a.inkRun.heard[0];assert(home>0);
        q.chord=1;run(&a,&q,4*SR);assert(a.inkRun.heard[0]!=home);
        for(int i=0;i<32;i++)assert(!!a.inkRun.heard[i]==!!d->notes[i]);
        puts("PASS Ink follows harmony without shifting attacks");
        p.sectionCount=1;p.sections[0]=(Section){0,2,0,0};
        char name[48],path[256];Sample empty[5]={0},wav={0};
        assert(exportStems("inktest",p,empty,name,NULL,NULL));
        snprintf(path,sizeof path,"inktest/%s/06-Air-00001.wav",name);
        assert(loadWav(path,&wav)&&wav.frames==6*SR);
        int peak=0;
        for(int i=0;i<wav.frames;i++)if(abs(wav.pcm[i])>peak)peak=abs(wav.pcm[i]);
        assert(peak>50);free((void*)wav.pcm);
        FILE *fp=fopen("inktest/notes.mid","wb");assert(fp&&writeMidi(fp,&p));fclose(fp);
        puts("PASS Ink sixth stem signal, exact duration and MIDI render");
    }
    {
        Project p,q,original;starter(&p);p.swing=65;p.bpm=120;p.feel=2;
        Gravity g=gravityStart(&p,0);
        for(int n=1;n<=8;n++)for(int phase=0;phase<16;phase++){
            g.offset[0]=phase;g.count[0]=n;
            int total=0;for(int i=0;i<16;i++)total+=gravityLands(&g,0,i);
            assert(total==n&&gravityLands(&g,0,phase));
        }
        puts("PASS Gravity all 128 rate and phase combinations");
        p.grid[0][1]=1<<4;p.grid[1][1]=0;
        p.composer[0].pinned[0][1]=1<<2;p.rule[0][1][15]=1;
        g=gravityStart(&p,1);p.lock=2;original=p;
        assert(!gravityCommit(&g,&p,1)&&!memcmp(&p,&original,sizeof p));
        p.lock=0;original=p;
        int n=gravityCommit(&g,&p,0);assert(n>0&&!memcmp(&p,&original,sizeof p));
        assert(gravityCommit(&g,&p,1)==n&&!gravityCommit(&g,&p,0));
        assert(!(p.grid[0][1]&((1<<2)|(1<<15)))&&!p.grid[1][1]&&!p.percHit[0][4]);
        puts("PASS Gravity preview isolation, lane lock, pinned rests, old hits and bar limits");
        p=original;g=gravityStart(&p,0);q=p;assert(gravityCommit(&g,&q,1)>0);
        resetEngine(&a);resetEngine(&b);a.gravity=g;
        for(int i=0;i<310;i++){
            render(&a,&p,block,512);render(&b,&q,other,512);
            assert(!memcmp(block,other,2048));
        }
        assert(!memcmp(&original,&p,sizeof p));
        assert(!dpMkdir("gravity")&&saveProject("gravity",&q)&&readProject("gravity",&p));
        assert(!memcmp(&q,&p,sizeof p));
        puts("PASS Gravity preview equals committed stereo under swing and survives reopen");
    }
    {
        static int16_t source[8*SR];
        for(int i=0;i<8*SR;i++)source[i]=(int16_t)(17000*sin(.0422*i)+5400*sin(.087*i));
        Sample src={source,SR/2,SR,1,0,0,NULL};
        uint32_t before=migration17Hash(source,sizeof source);
        assert(!dpMkdir("grains"));
        for(int mode=1;mode<=3;mode++){
            Sample a1=grainBake(src,mode),a2=grainBake(src,mode);
            assert(a1.pcm&&a2.pcm&&a1.frames==(mode==1?SR:mode==2?2*SR:4*SR));
            assert(!a1.pcm[0]&&!a1.pcm[a1.frames-1]);
            int peak=0;
            for(int n=0;n<a1.frames;n++){
                assert(a1.pcm[n]==a2.pcm[n]);
                if(abs(a1.pcm[n])>peak)peak=abs(a1.pcm[n]);
            }
            assert(peak>2000&&peak<=22400);
            char name[48],path[120];assert(writeMicClip("grains",a1.pcm,a1.frames,name));
            snprintf(path,sizeof path,"grains/%s",name);
            Sample read={0};assert(loadWav(path,&read)&&read.frames==a1.frames);
            assert(!memcmp(a1.pcm,read.pcm,a1.frames*sizeof(int16_t)));
            free((void*)read.pcm);free((void*)a1.pcm);free((void*)a2.pcm);
        }
        assert(before==migration17Hash(source,sizeof source));
        puts("PASS mic textures, repeatable preview, source integrity and exact WAV reload");
        src.frames=127;assert(!grainBake(src,1).pcm);
        src.frames=128;Sample tiny=grainBake(src,1);assert(tiny.frames==256);free((void*)tiny.pcm);
        src.frames=8*SR;Sample full=grainBake(src,2);assert(full.frames==8*SR);free((void*)full.pcm);
        puts("PASS grain trim boundaries and eight second cap");
        src.frames=SR/2;
        for(int i=0;i<src.frames;i++)source[i]=i%2?100:-100;
        Sample quiet=grainBake(src,3);assert(quiet.pcm);
        for(int i=0;i<quiet.frames;i++)assert(abs(quiet.pcm[i])<=100);
        free((void*)quiet.pcm);
        for(int i=0;i<src.frames;i++)source[i]=1500;
        Sample soft=grainBake(src,3);assert(soft.pcm&&soft.pcm[SR]==4500);
        free((void*)soft.pcm);
        puts("PASS grain gain cap and low noise protection");
    }
    {
        Project p,q;starter(&p);p.bpm=120;p.swing=61;p.bars=1;
        airDefaults(&p.air);p.air.caught=1;p.air.heads=4;
        for(int i=0;i<32;i++)for(int k=0;k<4;k++)
            p.air.loop[i][k]=(i+k)%3?0:60+2*k+(i%8);
        uint8_t source[32][4],heard[32][4];
        memcpy(source,p.air.loop,sizeof source);
        resetEngine(&a);a.stemOnly=6;
        run(&a,&p,4*SR);assert(!memcmp(source,a.air.history,sizeof source));
        p.airLink=1;p.chord=1;run(&a,&p,4*SR);
        assert(memcmp(source,a.air.history,sizeof source));
        for(int i=0;i<32;i++)for(int k=0;k<4;k++){
            int note=a.air.history[i][k];
            assert(!!note==!!source[i][k]);
            if(note)assert(note>=36&&note<=96);
        }
        p.airLink=0;run(&a,&p,4*SR);
        assert(!memcmp(source,a.air.history,sizeof source)&&!memcmp(source,p.air.loop,sizeof source));
        puts("PASS Air Fixed and Follow switch preserves captured pitches and swung timing");
        Project sweep=p;sweep.moodOn=sweep.airLink=1;sweep.airMove=4;
        for(int i=0;i<32;i++)for(int k=0;k<4;k++)sweep.air.loop[i][k]=((i+k)&1)?36:96;
        resetEngine(&a);a.stemOnly=6;
        for(int code=1;code<=70;code++){
            sweep.key=code%12;
            memset(sweep.changes,code,sizeof sweep.changes);
            int root=(code-1)%7,quality=((code-1)/7)%5;
            int members=quality==2?5:quality==1||quality==4?4:3;
            int chord=0;
            for(int slot=0;slot<members;slot++)chord|=1<<((sweep.key+arp17Tone(code,root,slot))%12);
            run(&a,&sweep,SR/4);
            for(int h=0;h<4;h++){
                int note=a.air.lit[h];
                assert(note>=36&&note<=96&&(chord&(1<<(note%12))));
            }
        }
        puts("PASS Follow pitch bounds and chord membership across 70 harmony codes");
        p.airLink=1;p.airMove=1;resetEngine(&a);a.stemOnly=6;
        run(&a,&p,SR);assert(!airKeep(&a,&p));run(&a,&p,3*SR);
        memcpy(heard,a.air.history,sizeof heard);
        run(&a,&p,4*SR);assert(memcmp(heard,a.air.history,sizeof heard));
        run(&a,&p,12*SR);assert(!memcmp(heard,a.air.history,sizeof heard));
        assert(!memcmp(p.air.loop,source,sizeof source));
        for(int i=1;i<=4;i++){
            p.airMove=i;assert(airSpan(&p)==(4<<i)&&patternPasses(&p)==(4<<i));
        }
        assert(!dpMkdir("airlink")&&saveProject("airlink",&p)&&readProject("airlink",&q));
        assert(q.airLink&&q.airMove==4&&!memcmp(q.air.loop,source,sizeof source));
        assert(airKeep(&a,&p)&&!p.airLink&&!p.airMove);
        assert(!memcmp(p.air.loop,heard,sizeof heard));
        run(&a,&p,4*SR);assert(!memcmp(a.air.history,heard,sizeof heard));
        puts("PASS Air movement return, 8 to 64 bar cycle lengths, save and freeze");
        q.airMove=1;char filename[48],path[128];Sample empty[5]={0};
        assert(exportPattern("airlink",q,empty,1,filename,NULL,NULL));
        snprintf(path,sizeof path,"airlink/%s",filename);
        FILE *fp=fopen(path,"rb");assert(fp);fseek(fp,0,SEEK_END);
        assert(ftell(fp)==44+16*SR*4);fclose(fp);
        puts("PASS Air eight-bar movement renders exact cycle duration");
    }
    {
        Project p,q;starter(&p);p.byLane=1;p.delay=p.room=100;p.morph=50;
        p.echoSend[3]=87;p.roomSend[3]=68;
        for(int mode=0;mode<4;mode++)for(int lane=0;lane<=2;lane++){
            p.djEchoMode=mode;q=p;memset(q.echoSend,0,6);memset(q.roomSend,0,6);
            resetEngine(&a);resetEngine(&b);a.stemOnly=b.stemOnly=lane+1;
            a.throwD=a.throwR=1;
            for(int chunk=0;chunk<180;chunk++){
                render(&a,&p,block,512);render(&b,&q,other,512);
                assert(!memcmp(block,other,2048));
            }
        }
        puts("PASS kick, percussion and bass bit-identical under chord sends and L/R in four delay modes");
        for(int mode=0;mode<4;mode++)for(int room=0;room<2;room++){
            p.djEchoMode=mode;p.echoSend[3]=room?0:92;p.roomSend[3]=room?95:0;
            resetEngine(&a);a.playing=0;playLane(&a,&p,3);run(&a,&p,SR/2);
            float echo=0,space=0;
            for(int i=0;i<SR;i++)echo+=fabsf(a.delay[0][i]);
            for(int i=0;i<1949;i++)space+=fabsf(a.roomA[i]);
            assert(room?(echo==0&&space>.01f):(echo>.01f&&space==0));
        }
        puts("PASS independent chord echo and room excitation in four delay modes");
        assert(!dpMkdir("sendtest")&&migration17Write("sendtest/session0.dp","DP24",1,&p,offsetof(Project,byLane)));
        assert(readProject("sendtest",&q)&&!q.byLane&&!q.drone);
        p.echoSend[3]=81;storeMix(&p,0);p.byLane=0;p.echoSend[3]=23;storeMix(&p,1);
        assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
        resetEngine(&a);a.playing=0;queueLive(&a,&q,LIVE_A);
        assert(q.byLane&&q.echoSend[3]==81&&q.roomSend[3]==95);
        queueLive(&a,&q,LIVE_B);assert(!q.byLane&&q.echoSend[3]==23);
        puts("PASS DP24 migration defaults and send recall from both saved mixes");
        starter(&p);p.bpm=120;p.droneLevel=75;p.droneColor=50;p.byLane=1;p.echoSend[5]=80;
        for(int voice=1;voice<=3;voice++){
            resetEngine(&a);a.stemOnly=6;p.drone=voice;p.chord=0;
            run(&a,&p,2*SR);assert(a.peak[0]>.001f&&hasAir(&p));
            int n=a.droneRun.chord[a.droneRun.current].note[0];
            p.chord=1;run(&a,&p,SR);
            assert(a.droneRun.chord[a.droneRun.current].note[0]!=n);
            assert(a.echo>0);
            a.playing=0;run(&a,&p,SR*3);
            assert(!a.droneRun.chord[0].mode&&!a.droneRun.chord[1].mode);
        }
        puts("PASS three drone timbres, harmony changes, sixth stem sends and release");
        starter(&p);p.bpm=120;p.bars=4;p.swell[0]=100;p.swell[3]=80;p.period[3]=1;p.swell[5]=50;p.period[5]=4;
        assert(patternPasses(&p)==16);
        assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
        assert(q.swell[3]==80&&q.period[5]==4);
        resetEngine(&a);run(&a,&q,4*SR);
        assert(a.reduction[0]>.97f&&a.reduction[3]<.15f&&a.reduction[5]>.4f);
        run(&a,&q,4*SR);
        assert(a.reduction[0]<.02f&&a.reduction[3]>.61f&&a.reduction[5]>.45f);
        memset(q.swell,0,6);run(&a,&q,SR);
        assert(!a.reduction[0]&&!a.reduction[3]&&!a.reduction[5]);
        puts("PASS independent mixer periods, 64-bar Cycle, save and reset");
        starter(&p);p.bpm=120;p.bars=1;p.key=0;p.chord=0;p.lock=0;
        p.grid[0][2]=p.grid[0][3]=0x1111;
        memset(p.bass,1,sizeof p.bass);
        int log[4]={0},first[4]={0};
        for(int k=0;k<6;k++){p.drift[k]=100;p.driftPeriod[k]=k%5;}
        assert(patternPasses(&p)==64&&saveProject("sendtest",&p)&&readProject("sendtest",&q));
        assert(q.drift[4]==100&&q.driftPeriod[5]==0);
        resetEngine(&a);a.noteEvent=driftLog;a.noteContext=log;run(&a,&q,SR/8);
        memcpy(first,log,sizeof first);
        assert(log[2]==36&&log[3]>0);
        run(&a,&q,11*SR/2);
        assert(first[3]==75&&log[2]==43&&log[3]==79);
        assert(log[2]!=first[2]&&log[3]!=first[3]&&a.echoDip>0&&a.roomDip>0);
        q.lock=4;run(&a,&q,SR);
        assert(log[2]==36);
        memset(q.drift,0,6);run(&a,&q,SR);
        assert(a.echoDip<.00001f&&a.roomDip<.00001f);
        assert(log[2]==36&&log[3]==67);
        q=p;q.composer[q.activePattern].pinned[0][2]=0xffff;
        q.composer[q.activePattern].pinned[0][3]=0xffff;
        resetEngine(&a);a.noteEvent=driftLog;a.noteContext=log;run(&a,&q,45*SR/8);
        assert(log[2]==36&&log[3]==67);
        puts("PASS evolving notes, lane locks, independent FX clocks, DP27 and reset");
        starter(&p);p.bpm=120;p.bars=1;p.swing=54;p.grid[0][0]=0x1111;p.grid[0][1]=0x4040;
        p.accent[0][1]=0;p.lock=0;
        for(int k=0;k<6;k++){
            memset(p.rhythmDepth,0,6);p.rhythmDepth[k]=90;
            resetEngine(&a);run(&a,&p,4*SR);
            assert(a.hitSerial[0]>=(k?8:9)&&a.hitSerial[1]>=(k?5:4));
            assert(p.grid[0][0]==0x1111&&p.grid[0][1]==0x4040);
        }
        memset(p.rhythmDepth,90,6);p.rhythmPeriod[5]=4;
        assert(patternPasses(&p)==32&&saveProject("sendtest",&p)&&readProject("sendtest",&q));
        assert(q.rhythmDepth[2]==90&&q.rhythmPeriod[5]==4);
        p.lock=3;resetEngine(&a);run(&a,&p,4*SR);assert(a.hitSerial[0]==8&&a.hitSerial[1]==4);
        p.lock=0;p.composer[0].pinned[0][0]=p.composer[0].pinned[0][1]=0xffff;
        resetEngine(&a);run(&a,&p,4*SR);assert(a.hitSerial[0]==8&&a.hitSerial[1]==4);
        p=q;p.grid[0][0]=p.grid[0][1]=0;
        resetEngine(&a);run(&a,&p,4*SR);assert(!a.hitSerial[0]&&!a.hitSerial[1]);
        p=q;memset(p.rhythmDepth,0,6);p.rhythmDepth[5]=99;p.rhythmPeriod[5]=0;
        p.grid[0][1]=0x8000;p.shape[0][1][15].repeats=1;
        p.rule[0][1][13]=1;p.chop[1][14]=1;
        resetEngine(&a);run(&a,&p,4*SR);assert(a.hitSerial[1]==4);
        puts("PASS six rhythm clocks, empty bars, pinned and locked drums, rolls, rules, slices and DP28");
        for(int genre=0;genre<10;genre++){
            styleStart(&p,genre);q=p;tryRhythm(&p);
            assert(!memcmp(q.grid,p.grid,sizeof p.grid));
            if(genre==7||genre==9)assert(!p.rhythmDepth[0]);
            resetEngine(&a);run(&a,&p,(int)(SR*240.*8/p.bpm));
            if(genre==4)assert(!a.hitSerial[0]&&!a.hitSerial[1]);
            else assert(a.hitSerial[0]&&a.hitSerial[1]);
        }
        puts("PASS adaptive movement across all ten styles, cumbia and garage kick anchors, silent ambient drums");
    }
    checkSirenTails();
    checkArps();puts("PASS eight arp styles and chord membership");
    natureStress();puts("PASS weather and bowl transitions and peak bounds");
    puts("PASS eight styles, protected edits and isolated siren returns");
    {
        Project base,song,reopened;starter(&base);base.bpm=120;base.bars=1;
        base.grid[0][3]=0x1001;base.grid[0][2]=1;
        for(int m=1;m<=8;m++){
            song=base;generateMood(&song,m,0);assert(patternPasses(&song)==8);
            assert(!memcmp(base.grid,song.grid,sizeof base.grid));
            resetEngine(&a);render(&a,&song,block,3);
            for(int bar=0;bar<8;bar++){
                assert(a.moodBar==bar&&a.ledCount>=3&&a.ledCount<=5);
                int code=moodAt(&song,bar,0);
                assert(a.bassNote==36+moodTone((code-1)%7,code>35));
                for(int n=0;n<a.ledCount;n++){
                    assert(a.led[n]>=50&&a.led[n]<=84);
                    if(n)assert(a.led[n]>a.led[n-1]);
                }
                run(&a,&song,SR*2);
            }
            assert(!a.moodBar&&song.changes[60]);
            song.moodLocks=1;
            setRhythm(&song,1);assert(chordHits(&song,0,1)==0x4444&&chordHits(&song,0,0)==0x1001);
            assert(!memcmp(base.grid,song.grid,sizeof base.grid));
            setRhythm(&song,0);assert(chordHits(&song,0,1)==0x1001);
            Project first=song;
            generateMood(&song,m,1);
            assert(!memcmp(song.changes,first.changes,16)&&memcmp(song.changes,first.changes,128));
            generateMood(&song,1+m%8,0);assert(!memcmp(song.changes,first.changes,16));
        }
        song.changes[7]=moodCode(3,1,1);song.strum[0]=128;
        assert(saveProject(".",&song)&&readProject(".",&reopened)&&!memcmp(&song,&reopened,sizeof song));
        remove("session0.dp");remove("session1.dp");
        assert(offsetof(Project,mood)==7132);
        resetEngine(&a);run(&a,&song,SR);assert(a.hitSerial[3]==2&&a.ledCount==4);
        char name[48];song.rule[0][0][0]=3;assert(patternPasses(&song)==8);
        assert(exportPattern(".",song,a.own,1,name,NULL,NULL));
        FILE *f=fopen(name,"rb");assert(f);fseek(f,0,SEEK_END);assert(ftell(f)==44+SR*16*4);fclose(f);remove(name);
        puts("PASS eight moods, inversions, protected bars, step changes, adaptive bass, save and cycle export");
    }
    {
        Project base,song,reopened;starter(&base);
        uint16_t masks[8];
        for(int i=0;i<8;i++){
            song=base;housePattern(&song,i);
            assert(!memcmp(song.grid,base.grid,sizeof base.grid));
            assert(strlen(house[i].steps[0])==16&&strlen(house[i].steps[1])==16);
            masks[i]=chordHits(&song,0,0);
            for(int j=0;j<i;j++)assert(masks[j]!=masks[i]);
            for(int j=0;j<128;j++)assert(moodAt(&song,j/16,j)>0&&moodAt(&song,j/16,j)<=70);
            drawBar(&song,0);song.moodLocks=1;
            Project old=song;housePattern(&song,(i+1)%8);
            assert(old.strum[0]==song.strum[0]&&!memcmp(song.changes,old.changes,16));
            drawBar(&song,1);song.strum[1]=0;
            generateMood(&song,1,1);assert(!chordHits(&song,1,1));
            assert(saveProject(".",&song)&&readProject(".",&reopened)&&!memcmp(&song,&reopened,sizeof song));
            setRhythm(&song,1);assert(chordHits(&song,1,1)==0x4444);
        }
        remove("session0.dp");remove("session1.dp");
        song=base;housePattern(&song,1);song.strum[3]=0x1100;
        generateMood(&song,1,0);
        assert(!song.changes[56]&&song.changes[60]);
        song.strum[3]=0x1000;generateMood(&song,1,0);assert(!song.changes[60]);
        puts("PASS house patterns, draw, rests, locks and reopen");
    }
    {
        Project song;starter(&song);song.bars=1;
        memset(song.rule,0,sizeof song.rule);
        housePattern(&song,0);song.rule[song.activePattern][3][2]=12;
        for(int grid=0;grid<2;grid++)for(int drawn=0;drawn<2;drawn++){
            song.grid[0][3]=grid*4;song.strum[0]=drawn*4;
            resetEngine(&a);render(&a,&song,block,128);
            assert(a.selectiveDelay==drawn);
            song.moodOn=0;resetEngine(&a);render(&a,&song,block,128);
            assert(a.selectiveDelay==grid);song.moodOn=1;
        }
        song.bars=2;song.bpm=120;song.strum[0]=0;song.strum[1]=4;
        song.strum[2]=song.strum[3]=0;song.rule[song.activePattern][3][18]=12;
        resetEngine(&a);render(&a,&song,block,128);assert(a.selectiveDelay);
        run(&a,&song,SR*2);assert(a.selectiveDelay);
        run(&a,&song,SR*2);assert(!a.selectiveDelay);
        // A four-bar launch at harmony bar 6 crosses the eight-bar boundary.
        song.bars=4;memset(song.strum,0,sizeof song.strum);
        memset(song.rule,0,sizeof song.rule);song.strum[0]=4;
        song.rule[song.activePattern][3][34]=12;
        resetEngine(&a);a.step=63;a.moodBar=5;render(&a,&song,block,128);
        for(int bar=0;bar<4;bar++){
            assert(a.moodBar==((6+bar)&7)&&a.selectiveDelay);
            run(&a,&song,SR*2);
        }
        assert(a.moodBar==2&&!a.selectiveDelay);
        puts("PASS selective delay follows drawn attacks and rests across pattern passes");
    }
    {
        Project p,old;starter(&p);p.bpm=120;p.bars=4;
        resetEngine(&a);run(&a,&p,1024);old=p;
        queueLive(&a,&p,LIVE_BREAK);run(&a,&p,2*SR-1024);
        assert(!a.liveNow&&a.liveNext==LIVE_BREAK);
        unsigned kick=a.hitSerial[0],bass=a.hitSerial[2];
        run(&a,&p,2*SR);assert(a.liveNow==LIVE_BREAK&&kick==a.hitSerial[0]&&bass==a.hitSerial[2]);
        run(&a,&p,1);assert(!a.liveNow&&a.hitSerial[0]>kick);
        queueLive(&a,&p,LIVE_FILL);run(&a,&p,2*SR);assert(a.liveNow==LIVE_FILL);
        unsigned hats=a.hitSerial[1];run(&a,&p,2*SR);
        assert(a.hitSerial[1]>=hats+6&&!a.liveNow&&!memcmp(&old,&p,sizeof p));
        assert(liveHits(&p,LIVE_ANSWER,2,0,0,0)==0x9200);
        p.composer[0].pinned[0][2]=0x8000;
        assert(liveHits(&p,LIVE_ANSWER,2,0,0,0)==0x1200);
        p.lock=2;assert(liveHits(&p,LIVE_FILL,1,0,0,2)==2);
        p.strip[0]=(Strip){-7,4,77};p.pan[1]=62;storeMix(&p,0);
        p.pan[1]=50;p.mute=3;storeMix(&p,1);
        queueLive(&a,&p,LIVE_A);assert(p.mute==3);run(&a,&p,2*SR);
        assert(!p.mute&&p.pan[1]==62&&a.recallCount==1);
        queueLive(&a,&p,LIVE_B);queueLive(&a,&p,LIVE_NONE);
        run(&a,&p,2*SR);assert(!p.mute&&a.recallCount==1);
        queueLive(&a,&p,LIVE_B);enterStage(&a,&p);
        assert(!a.liveNext&&!a.liveNow);leaveStage(&a,&p);
        assert(offsetof(Project,strip)==7304);
        assert(saveProject(".",&p)&&readProject(".",&old)&&!memcmp(&old,&p,sizeof p));
        remove("session0.dp");remove("session1.dp");
        puts("PASS single bar Live boundaries, protected notes, snapshot cancel and DP17 reopen");
        starter(&p);housePattern(&p,1);p.moodLocks=1;p.lock=1;
        p.composer[0].pinned[0][2]=0x10;p.grid[0][2]|=16;p.bass[4]=7;
        old=p;for(int i=1;i<=3;i++)accompany(&p,i,52,0);
        assert(p.strum[0]==old.strum[0]&&p.grid[0][0]==old.grid[0][0]);
        assert(p.bass[4]==7&&(p.grid[0][2]&16));
        assert(memcmp(p.grid,old.grid,sizeof p.grid)&&p.strum[1]!=old.strum[1]);
        puts("PASS accompanying parts keep kicks, pinned bass and locked harmony");
        starter(&p);p.timbre[0]=8;
        double dry=studioEnergy(p,0);
        p.strip[0].squeeze=100;assert(studioEnergy(p,0)<.8*dry);
        p.strip[0]=(Strip){-10,0,0};assert(studioEnergy(p,0)<.75*dry);
        p.strip[0]=(Strip){0};p.strip[1]=(Strip){9,7,80};
        assert(studioEnergy(p,0)==dry);
        p.pan[0]=0;p.delay=p.room=p.morph=0;
        resetEngine(&a);a.playing=0;playLane(&a,&p,0);render(&a,&p,block,1024);
        double l=0,r=0;
        for(int i=0;i<2048;i+=2){l+=fabs(block[i]);r+=fabs(block[i+1]);}
        assert(l>4*r);
        puts("PASS per-lane EQ, compressor attenuation, isolated bypass and hard-left pan");
    }
    {
        Project p,q;starter(&p);p.bpm=120;
        assert(offsetof(Project,synth)==7384);
        initPatch(&p.synth[1],3,2);
        buildForm(&p,1,4,32);assert(trackBars(&p)==120);
        assert(dpMkdir("four-min")==0);
        assert(saveProject("four-min",&p)&&readProject("four-min",&q));
        assert(!memcmp(&p,&q,sizeof p));
        resetEngine(&a);startTrack(&a,&p);run(&a,&p,SR);
        a.nextPart=10;run(&a,&p,SR-8);assert(a.trackIndex==1);
        run(&a,&p,32);assert(a.trackIndex==10&&!a.nextPart);
        char path[48],next[48];
        assert(exportMidi("four-min",q,path)&&exportMidi("four-min",q,next)&&strcmp(path,next));
        puts("PASS synth recall, four-minute form, next-bar jump and unique MIDI exports");
    }
    {
        Project p,q;starter(&p);p.bpm=120;buildForm(&p,0,4,912);
        p.sections[0].bars=2;p.energy[0]=4;p.energy[1]=5;
        resetEngine(&a);startTrack(&a,&p);run(&a,&p,SR);
        queueLive(&a,&p,LIVE_BREAK);assert(!a.liveNow);
        run(&a,&p,SR+4);assert(a.liveNow==LIVE_BREAK);
        run(&a,&p,2*SR);assert(a.trackIndex==2&&!a.liveNow);
        a.nextPart=10;queueLive(&a,&p,LIVE_ANSWER);run(&a,&p,2*SR);
        assert(a.trackIndex==10&&a.liveNow==LIVE_ANSWER);
        queueLive(&a,&p,LIVE_NONE);assert(!a.liveNow);
        queueLive(&a,&p,LIVE_FILL);stopTrack(&a,&p);assert(!a.liveNow&&!a.liveNext);
        puts("PASS bar gestures override automatic moves and follow a section jump");
        for(int genre=0;genre<10;genre++){
            styleStart(&p,genre);switchPattern(&p,1);Project base=p;
            for(int minutes=3;minutes<=6;minutes++){
                buildForm(&p,3,minutes,genre*41+minutes);
                int roles=0;
                assert(p.sectionCount==16&&trackBars(&p)==(minutes*p.bpm+1)/4);
                for(int i=0;i<16;i++){
                    assert(p.sections[i].pattern==1&&p.sections[i].bars>0&&p.sections[i].bars<=16);
                    roles|=1<<p.energy[i];
                    if(p.energy[i]==5)assert(p.sections[i].mutes==0);
                }
                assert(roles==62&&p.patternMask==base.patternMask);
                assert(!memcmp(p.grid,base.grid,sizeof p.grid)&&!memcmp(p.patterns,base.patterns,sizeof p.patterns));
            }
        }
        starter(&p);p.bpm=120;buildForm(&p,3,4,122);
        assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
        assert(q.formStyle==3&&trackBars(&q)==120&&!memcmp(q.sections,p.sections,sizeof p.sections));
        startTrack(&a,&q);run(&a,&q,SR);
        assert(a.formGain<.6f);
        int drop=0;while(q.energy[drop]!=5)drop++;
        a.nextPart=drop+1;run(&a,&q,2*SR);
        assert(a.trackIndex==drop+1&&a.formGain>.99f);
        stopTrack(&a,&q);
        puts("PASS Auto form over ten styles and four lengths, source protection, recall and drop jump");
        static SetRun gig; Sample own[5]={0};
        starter(&p);p.bpm=123;p.bars=1;p.sectionCount=1;p.sections[0]=(Section){0,1,0,0};
        initPatch(&p.synth[1],3,8);q=p;q.bpm=97;initPatch(&q.synth[1],3,11);
        assert(saveProject("sendtest",&q)&&readProject("sendtest",&q)&&q.synth[1].wave==11);
        beginSet(&gig,&p,own,2);gig.next=q;gig.ready=1;
        startHeads(&gig.song);startHeads(&gig.next);
        gig.song.heads[0].tone=8;gig.next.heads[0].tone=9;
        gig.song.ambience.held[0]=gig.next.ambience.held[0]=1;
        gig.song.video[0]=(Video){{80,76,60,92,71},1};
        int end=(int)ceil(SR*240./123),left=end-1;
        while(left){int n=left>777?777:left;renderSet(&gig,block,n);left-=n;}
        assert(gig.index==0&&gig.engine.trackIndex==1);
        assert(gig.engine.heads[0].frozen&&gig.engine.film.age>0);
        renderSet(&gig,block,1);
        assert(gig.landed&&gig.index==1&&gig.song.bpm==97&&gig.engine.remaining<=0);
        assert(gig.engine.remaining> -1&&gig.engine.trackIndex==1);
        assert(!gig.engine.heads[0].frozen&&gig.engine.film.age>0);
        renderSet(&gig,block,256);assert(gig.engine.step==0&&gig.engine.playing);
        assert(gig.engine.heads[0].frozen&&gig.engine.heads[0].pair[1].tone==9);
        puts("PASS live set holds the incoming instrument and retains the VHS tail");
        beginSet(&gig,&p,own,2);
        for(int i=0;i<end+256;i+=256)renderSet(&gig,block,256);
        assert(!gig.index&&gig.engine.playing&&gig.engine.trackIndex==1);
        gig.next=q;gig.ready=1;gig.hold=1;
        for(int i=0;i<end+256;i+=256)renderSet(&gig,block,256);
        assert(!gig.index&&gig.engine.playing);
        gig.jump=1;
        for(int i=0;i<end+256;i+=256)renderSet(&gig,block,256);
        assert(gig.index==1&&gig.engine.playing);
        for(int w=8;w<12;w++){
            initPatch(&p.synth[1],3,w);resetEngine(&a);a.stemOnly=4;p.grid[0][3]=1;
            run(&a,&p,SR/3);assert(a.peak[0]>.0001f&&a.peak[1]>.0001f);
        }
        puts("PASS live set fractional handoff, delayed loader, hold, jump and four layered synth voices");
        for(int w=12;w<24;w++){
            starter(&p);p.bars=1;p.grid[0][3]=1;p.grid[0][2]=1;p.bpm=120;
            initPatch(&p.synth[1],3,w);initPatch(&p.synth[0],2,w);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.synth[1].wave==w);
            resetEngine(&a);a.stemOnly=4;run(&a,&q,SR/3);
            int stereo=0;
            render(&a,&q,block,512);
            for(int i=0;i<512;i++)stereo+=abs(block[2*i]-block[2*i+1]);
            assert(stereo>500);
            resetEngine(&a);a.stemOnly=3;q.byLane=1;q.morph=0;q.delay=q.room=0;
            render(&a,&q,block,512);assert(a.peak[0]>.001f);
            for(int i=0;i<512;i++)assert(block[2*i]==block[2*i+1]);
        }
        puts("PASS expressive synth presets, DP52, stereo chord layers and centered bass");
        starter(&p);
        int16_t reference[1024];
        resetEngine(&a);a.stemOnly=1;render(&a,&p,reference,512);
        for(int i=0;i<3;i++){
            starter(&p);(i==0?p.crush:i==1?p.lowCut:p.highCut)[0]=i?4:1;
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
            resetEngine(&a);a.stemOnly=1;render(&a,&q,block,512);
            assert(memcmp(reference,block,sizeof reference));
        }
        puts("PASS per-lane bit reduction and high/low pass through save and render");
        starter(&p);p.thinning=100;p.strumMode=3;p.grid[0][1]=p.grid[0][3]=1;
        assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.thinning==100&&q.strumMode==3);
        resetEngine(&a);render(&a,&q,block,64);
        assert(!a.hitSerial[1]&&a.hitSerial[3]);int waiting=0;
        for(int i=0;i<24;i++)waiting+=a.voice[i].wait>500;
        assert(waiting>=2);
        q.lock|=2;resetEngine(&a);render(&a,&q,block,64);assert(a.hitSerial[1]);
        puts("PASS Pulse preserves locked percussion and chord strums stagger voices");
        starter(&p);p.bpm=120;p.bars=1;p.grid[0][3]=1;
        buildAnswer(&p,0,2,0,6);
        p.moodLocks=1;int firstChord=p.changes[0];
        buildAnswer(&p,4,1,1,1);assert(p.changes[0]==firstChord);
        for(int i=0;i<8;i++)assert(p.changes[16*i]>0&&p.changes[16*i]<=70);
        p.texture=(struct Texture){90,100,100,1,0,0,0,0};
        p.snapshots[1]=p.texture;p.stored=2;p.cuts[0][0]=16;
        assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.cuts[0][0]==16&&q.snapshots[1].wet==90);
        resetEngine(&a);a.stemOnly=1;run(&a,&p,SR/2);render(&a,&p,reference,512);
        resetEngine(&a);a.stemOnly=1;q.texture.wet=0;run(&a,&q,SR/2);render(&a,&q,block,512);
        assert(!memcmp(reference,block,sizeof reference));
        resetEngine(&a);a.stemOnly=4;p.byLane=1;p.echoSend[3]=p.roomSend[3]=0;
        initPatch(&p.synth[1],3,15);run(&a,&p,SR/3);render(&a,&p,block,512);
        int wide=0;for(int i=0;i<512;i++)wide+=abs(block[2*i]-block[2*i+1]);
        assert(wide>50&&a.grains.valid>10000);
        for(int i=0;i<4;i++){p.texture.shift=i;p.texture.size=i%2?0:100;run(&a,&p,SR/2);}
        p.texture.wet=0;run(&a,&p,SR/2);assert(!a.grains.valid);
        puts("PASS generated chords keep locked bars, grain window extremes, dry kick and DP52 recall");
        {
            static int16_t beats[SR*8*2];
            Sample s={beats,8*SR,SR,2,0,0,NULL};
            findAttacks(&s);assert(!s.attacks);
            for(int j=0;j<16;j++){
                int start=1100+j*15671+(j%3)*347;
                for(int n=0;n<320;n++)beats[2*(start+n)+1]=(n&1?18000:-18000);
            }
            findAttacks(&s);assert(s.attacks==65535);
            for(int j=0;j<16;j++){
                int start=1100+j*15671+(j%3)*347;
                assert(abs(sliceFrame(&s,j,1)-start)<100);
                assert(sliceFrame(&s,j,0)==s.frames*j/16);
            }
            starter(&p);p.bars=1;p.bpm=120;p.grid[0][3]=0;p.useFactory=0;p.mute=23;
            p.texture.slices=3;resetEngine(&a);a.own[3]=s;
            remixPress(&a,&p,16,2,0);a.remix.held=0;
            render(&a,&p,block,64);
            assert(a.voice[0].pos==sliceFrame(&s,15,1)+64&&!p.grid[0][3]);
            remixPress(&a,&p,5,2,1);a.remix.held=0;
            run(&a,&p,SR/8);assert(!a.remix.edits);
            run(&a,&p,SR/8);assert(a.remix.edits==1&&p.cuts[0][2]==5&&p.grid[0][3]==4);
            remixPress(&a,&p,9,1,1);run(&a,&p,SR/4);a.remix.held=0;
            assert(a.remix.edits==3&&p.cuts[0][3]==9&&p.cuts[0][4]==9);
            run(&a,&p,SR/8);assert(a.remix.edits==3);
            p.lock=8;remixPress(&a,&p,2,1,1);run(&a,&p,SR/8);assert(a.remix.edits==3);
            p.lock=0;p.composer[0].pinned[0][3]=1<<7;
            run(&a,&p,SR/8);assert(a.remix.edits==3);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.texture.slices==3&&q.cuts[0][4]==9);
            puts("PASS stereo transient timing, long files, silence, quantized Jam, Write, release, locks, pins and reload");
        }
        {
            static int16_t ramp[16384];
            for(int j=0;j<16384;j++)ramp[j]=4000+(j%1024)*12;
            Sample sample={ramp,16384,SR,1,0,0,NULL,{0},0};
            starter(&p);p.bars=1;p.mute=23;p.useFactory=0;p.texture.slices=1;p.grid[0][3]=1;
            p.cuts[0][0]=2;
            p.sliceFX[1]=(SliceFX){-12,-2,1,2,2,0};
            p.sliceFX[7].echo=3;
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
            assert(!memcmp(q.sliceFX,p.sliceFX,sizeof p.sliceFX));
            resetEngine(&a);a.own[3]=sample;render(&a,&p,block,128);
            Voice *v=&a.voice[0];
            assert(v->backwards&&v->cutFirst==1024&&v->pos==1088&&v->delta==.5f);
            assert(v->sliceLow>0&&v->attackGain<.25f&&v->gateFrames>0&&!v->sliceSend);
            p.texture.order=2;p.sliceFX[5].filter=3;
            resetEngine(&a);a.own[3]=sample;render(&a,&p,block,128);
            assert(!a.voice[0].backwards&&a.voice[0].sliceLow<0&&a.voice[0].pos==5248);
            p.texture.order=0;p.delay=80;p.mute=20;p.grid[0][0]=1;p.echoSend[0]=p.echoSend[3]=80;
            for(int mode=0;mode<4;mode++)for(int route=0;route<2;route++){
                p.djEchoMode=mode;p.byLane=route;
                for(int marked=0;marked<2;marked++){
                    p.cuts[0][0]=marked?8:2;
                    resetEngine(&a);a.own[3]=sample;render(&a,&p,block,512);
                    float sum=0;for(int i=0;i<512;i++)sum+=fabsf(a.delay[0][i]);
                    assert(marked?sum>.01f:sum==0);
                }
            }
            // Fractional playback of a reversed pad must match a separately
            // reversed reference, including both edges, without neighbour bleed.
            static int16_t inverted[16384];
            for(int j=0;j<1024;j++)inverted[1024+j]=ramp[2047-j];
            p.mute=23;p.cuts[0][0]=2;p.sliceFX[1].gate=0;
            q=p;q.sliceFX[1].reverse=0;
            resetEngine(&a);resetEngine(&b);a.own[3]=b.own[3]=sample;b.own[3].pcm=inverted;
            for(int j=0;j<2;j++){
                render(&a,&p,block,1024);render(&b,&q,other,1024);
                assert(!memcmp(block,other,4096));
            }
            puts("PASS slice FX recall, reverse and pitch, filters, attack, gate, order and isolated sends in all four echoes");
        }
        {
            static int16_t tone35[16384];
            for(int j=0;j<16384;j++)tone35[j]=13000;
            Sample sample={tone35,16384,SR,1,0,0,NULL,{0},0};
            starter(&p);p.bars=1;p.mute=23;p.useFactory=0;p.texture.slices=1;
            p.grid[0][3]=0x1111;
            SliceFX pad={0,-1,0,1,0,0};
            p.sliceFX[2]=pad;
            for(int i=0;i<4;i++)p.cuts[0][4*i]=3;
            SliceFX rev=pad,down=pad,send=pad;
            rev.reverse=1;down.pitch=-12;send.echo=3;
            p.stepFX[0][4]=changeHit(0,pad,pad,rev);
            p.stepFX[0][8]=changeHit(0,pad,pad,down);
            p.stepFX[0][12]=changeHit(0,pad,pad,send);
            p.sliceFX[2].filter=2;
            for(int i=0;i<4;i++){
                resetEngine(&a);a.own[3]=sample;hearStep(&a,&p,4*i);
                Voice *v=&a.voice[0];
                assert(v->backwards==(i==1)&&v->delta==(i==2?.5f:1.f));
                assert((v->sliceSend>0)==(i==3)&&v->sliceLow<0);
            }
            assert(changeHit(p.stepFX[0][4],pad,rev,pad)==0);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&!memcmp(q.stepFX,p.stepFX,sizeof p.stepFX));
            switchPattern(&q,1);assert(q.stepFX[1][8]==q.stepFX[0][8]);
            q.stepFX[1][8]=0;assert(q.stepFX[0][8]);
            resetEngine(&a);a.own[3]=sample;
            remixPress(&a,&p,5,1,1);p.stepFX[0][0]=p.stepFX[0][8];render(&a,&p,block,128);
            assert(!p.stepFX[0][0]&&p.cuts[0][0]==5);
            puts("PASS single-pad hit overrides, inherited controls, cleared hits, independent patterns and reload");
        }
        {
            starter(&p);p.bars=4;p.bpm=120;p.feel=0;p.swing=50;
            for(int bar=0;bar<4;bar++){
                p.grid[bar][1]=0x4444;
                for(int j=2;j<16;j+=4)p.percHit[0][bar*16+j]=1;
            }
            p.percHit[0][6]=4;p.composer[0].pinned[1][1]=4;
            assert(soundRamp(&p,1,0,0)==14&&p.sound[0][1][2]==1&&p.sound[0][1][62]==9);
            assert(!p.sound[0][1][6]&&!p.sound[0][1][18]);
            p.lock=2;assert(!soundRamp(&p,1,0,1));p.lock=0;
            p.grid[0][1]=3;p.percHit[0][0]=p.percHit[0][1]=1;
            p.mute=29;p.sound[0][1][0]=9;p.sound[0][1][1]=1;
            resetEngine(&a);run(&a,&p,SR/8+128);
            assert(a.voice[0].openHat&&a.voice[0].gateFrames<0&&a.voice[1].releaseMultiplier>0);
            p.mute=30;p.grid[0][0]=1;p.sound[0][0][0]=0x51;
            resetEngine(&a);render(&a,&p,block,512);float shortKick=a.voice[0].releaseGain;
            p.sound[0][0][0]=0x98;resetEngine(&a);render(&a,&p,block,512);
            assert(a.voice[0].releaseGain>shortKick&&a.voice[0].delta>1);
            initPatch(&p.synth[0],2,5);p.mute=27;p.grid[0][2]=3;p.sound[0][2][0]=0x91;p.sound[0][2][1]=0x99;
            resetEngine(&a);run(&a,&p,SR/8+32);
            assert(a.voice[0].noteDamp>1&&a.voice[1].noteDamp<.2f);
            p.sound[0][2][1]=1;render(&a,&p,block,64);assert(a.voice[1].noteDamp<.2f);
            initPatch(&p.synth[1],3,8);p.mute=23;p.grid[0][3]=1;p.sound[0][3][0]=0x99;
            resetEngine(&a);run(&a,&p,2048);
            assert(isfinite(a.voice[0].noteLow[0])&&a.voice[0].noteLow[0]!=a.voice[0].noteLow[1]);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&!memcmp(q.sound,p.sound,sizeof p.sound));
            switchPattern(&q,1);assert(q.sound[1][0][0]==0x98);
            starter(&p);p.bars=1;p.grid[0][2]=1;p.mute=27;p.feel=0;p.bpm=120;p.swing=50;
            initPatch(&p.synth[0],2,5);
            for(int h=2;h<=6;h++)setSoundValue(&p,2,0,h,h==4?0:9);
            resetEngine(&a);render(&a,&p,block,32);
            assert(a.voice[0].oscillator==16&&a.voice[0].hitDrive>4&&a.rollLeft[2]==3);
            assert(a.voice[0].noteDamp>0&&patternPasses(&p)==32);
            int count=0;
            for(int i=0;i<512;i++)count+=hitDue(i*16,2,0,5);
            assert(count>200&&count<310&&hitMotion(0,2)<hitMotion(224,2));
            setSoundValue(&p,2,0,4,5);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
            switchPattern(&q,1);assert(q.detail[1][2][0]==0x9599);
            puts("PASS evolving tone, oscillator, drive, chance, four attacks and reload");
            starter(&p);p.bars=1;p.bpm=120;p.swing=50;p.mute=30;
            p.grid[0][0]=0x1111;p.sound[0][0][0]=1;
            switchPattern(&p,1);p.grid[0][0]=0x1113;p.sound[1][0][0]=9;
            p.shape[1][0][0].repeats=2;
            switchPattern(&p,0);p.blend[0]=(Blend){.target=2,.amount=100};
            resetEngine(&a);render(&a,&p,block,32);
            assert(a.blended.grid[0][0]==0x1113&&p.grid[0][0]==0x1111&&a.rollLeft[0]==2);
            p.blend[0].amount=0;run(&a,&p,SR/8-64);assert(a.hitSerial[0]==3);
            p.blend[0].amount=50;resetEngine(&a);render(&a,&p,block,32);
            assert(a.blended.sound[0][0][0]==5&&p.sound[0][0][0]==1);
            p.lock=1;resetEngine(&a);render(&a,&p,block,32);assert(a.blended.sound[0][0][0]==1);
            p.lock=0;p.blend[0].cycle=1;
            resetEngine(&a);run(&a,&p,16*SR+64);assert(a.blendNow==100);
            run(&a,&p,16*SR);assert(a.blendNow==0);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.blend[0].target==2);
            puts("PASS pattern morph, rolls, locked lanes, round trip and reload");
            for(int kind=0;kind<3;kind++){
                starter(&p);p.bars=1;p.bpm=((int[]){76,95,128})[kind];p.swing=kind?56:50;
                for(int i=1;i<4;i++)switchPattern(&p,i);
                switchPattern(&p,0);p.blend[0]=(Blend){.target=2};
                resetEngine(&a);assert(armRide(&a,&p,4));
                for(int i=0;i<64;i++){
                    a.hand=(RidePoint){i*100/63,2+i/22};
                    do{render(&a,&p,block,64);}while(a.rideCount<=i);
                    if(i<63)assert(!p.ride[0].on);
                }
                assert(a.rideDone&&p.ride[0].on&&patternPasses(&p)==4);
                assert(saveProject("sendtest",&p)&&readProject("sendtest",&q));
                resetEngine(&a);
                for(int i=0;i<128;i++){
                    int prev=a.step;
                    do{render(&a,&q,block,64);}while(a.step==prev);
                    assert(a.blendNow==i%64*100/63&&a.rideTarget==2+(i%64)/22);
                }
                assert(armRide(&a,&q,4));run(&a,&q,2*SR);a.rideState=0;
                assert(!memcmp(p.ride,q.ride,sizeof q.ride));
            }
            starter(&p);p.handKit=1;p.bassSpan=2;p.chordFX=3;p.leading=1;p.siren=5;
            p.bars=1;p.bpm=120;p.swing=50;p.mute=27;p.grid[0][2]=1;
            resetEngine(&a);run(&a,&p,SR*2);
            assert(a.hitSerial[2]==4&&a.phMix==1&&a.wowMix==1);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.chordFX==3&&q.handKit&&q.siren==5&&q.bassSpan==2&&q.leading);
            for(int mode=0;mode<6;mode++){
                resetEngine(&a);fireSiren(&a,mode);
                assert(a.voice[0].sirenVoice&&a.voice[0].sample.frames>SR/2);
                bendSiren(&a,mode,1);bendSiren(&a,mode,-1);
                Sample up=a.voice[1].sample,dn=a.voice[2].sample;
                assert(up.frames==dn.frames&&dn.frames==a.voice[0].sample.frames);
                assert(memcmp(up.pcm,dn.pcm,up.frames*sizeof(int16_t)));
            }
            starter(&p);p.bars=1;p.bpm=120;p.swing=61;p.mute=31;
            resetEngine(&a);assert(!armCalls(&a,&p,3)&&armCalls(&a,&p,2));
            run(&a,&p,1200);playCall(&a,&p,3,1);
            run(&a,&p,900);playCall(&a,&p,4,-1);
            run(&a,&p,2*SR);playCall(&a,&p,5,0);
            run(&a,&p,2*SR-2100+1);
            assert(a.callDone==1&&p.calls[0].count==3&&patternPasses(&p)==2);
            assert(p.calls[0].hit[2].step==16&&p.calls[0].hit[2].voice==5);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&!memcmp(p.calls,q.calls,sizeof p.calls));
            resetEngine(&a);run(&a,&q,1170);assert(!a.sirenLeft);
            run(&a,&q,60);assert(a.callVoice==9&&a.sirenLeft);
            run(&a,&q,900);assert(a.callVoice==16);
            run(&a,&q,2*SR);assert(a.callVoice==5);
            run(&a,&q,2*SR-900);assert(a.callVoice==9);
            resetEngine(&a);q.calls[0].on=0;run(&a,&q,SR);assert(!a.sirenLeft);
            q.calls[0].on=1;assert(armCalls(&a,&q,1));run(&a,&q,SR+100);assert(a.callWrite==2);
            switchPattern(&q,1);run(&a,&q,SR);assert(!a.callWrite&&!q.calls[1].count);
            assert(!memcmp(&p.calls[0],&q.calls[0],sizeof(SirenLoop)));
            resetEngine(&a);assert(armCalls(&a,&p,1));run(&a,&p,2*SR+1);
            assert(a.callDone==2&&p.calls[0].count==3);
            resetEngine(&a);assert(armCalls(&a,&p,1));run(&a,&p,1);
            for(int k=0;k<67;k++)playCall(&a,&p,k%6,1);
            run(&a,&p,2*SR);assert(p.calls[0].count==SIREN_HITS);
            resetEngine(&a);resetEngine(&b);p.bpm=132;
            for(int i=0;i<90;i++){
                render(&a,&p,block,1024);
                render(&b,&p,other,417);render(&b,&p,other+834,607);
                assert(!memcmp(block,other,sizeof block));
            }
            checkVocoder();checkLiveVox();checkHeads();checkMaster();checkVideo();checkSplit();checkAudition();checkThrows();checkChordPads();checkSweep();checkPerformance();
            puts("PASS 64 siren hit cap, tempo change and split audio buffers");
            puts("PASS siren loop timing, double hit, directions, save, repeat, pause, cancellation and empty pass");
            puts("PASS hand kit, five-step bass, keyboard effects and six directional sirens");
            puts("PASS morph capture and target replay, cancelled overwrite and two cycles at 76, 95 and 128 BPM");
            puts("PASS held note resonance, stereo filter, drum tuning, kick decay, hat choke, protected rises and DP52");
        }
        static int16_t cuts30[16384];starter(&p);p.bars=1;p.grid[0][3]=1;p.cuts[0][0]=3;p.useFactory=0;
        p.texture.slices=1;p.mute=23;
        for(int i=0;i<4;i++){
            p.texture.order=i;resetEngine(&a);a.own[3]=(Sample){cuts30,16384,SR,1,0,0,NULL};
            render(&a,&p,block,64);
            int at=((int[]){2,13,6,0})[i];
            assert(a.voice[0].pos==at*1024+64&&a.voice[0].sample.frames==(at+1)*1024);
        }
        resetEngine(&a);a.own[3]=(Sample){cuts30,16384,SR,1,0,0,NULL};
        a.grains.holdOrder=2;render(&a,&p,block,64);
        assert(a.voice[0].pos==13*1024+64&&p.texture.order==3);
        puts("PASS sixteen slice addressing, reverse, rotate, pair swap and temporary override");
        starter(&p);p.bpm=120;p.bars=1;p.grid[0][3]=1;p.grid[0][2]=0;
        buildAnswer(&p,1,2,0,1);p.texture.arp=3;p.texture.acid=1;
        resetEngine(&a);run(&a,&p,2*SR-1);
        assert(a.hitSerial[3]==8&&a.hitSerial[2]==4);
        puts("PASS eight arpeggio attacks and independent four acid replies");
        {
            static MixHistory live;
            static int16_t reference[2*SR*19];
            starter(&p);p.bpm=127;p.swing=58;p.bars=2;
            resetEngine(&a);
            assert(!lastMix(&live,1).frames);
            for(int at=0;at<18*SR;at+=256){
                p.filter=20+at/2048%80;
                a.throwD=(at/SR)%2;a.throwR=(at/SR)%3==2;
                render(&a,&p,reference+2*at,256);
                rememberMix(&live,reference+2*at,256,a.barEdge,p.bpm);
            }
            for(int bars=1;bars<=4;bars*=2){
                LiveRange r=lastMix(&live,bars);
                assert(r.first==(uint64_t)ceil((9-bars)*SR*240.0/127));
                assert(r.first+r.frames==(uint64_t)ceil(9*SR*240.0/127));
                int16_t *buf=malloc(4*r.frames);
                for(int j=0;j<r.frames;j+=1024)
                    assert(copyMix(&live,r,j,r.frames-j<1024?r.frames-j:1024,buf+2*j));
                assert(!memcmp(buf,reference+2*r.first,4*r.frames));
                Sample saved={0},loaded={0};char filename[48],path[120];
                assert(saveMix("sendtest",r,buf,&saved,filename));
                snprintf(path,sizeof path,"sendtest/%s",filename);
                assert(loadWav(path,&loaded)&&loaded.frames==r.frames&&!memcmp(buf,loaded.pcm,4*r.frames));
                assert(saved.attacks&&saved.attacks==loaded.attacks&&!memcmp(saved.start8,loaded.start8,sizeof saved.start8));
                free((void*)loaded.pcm);free(buf);
            }
            LiveRange stale=lastMix(&live,4);
            rememberMix(&live,reference,256,0,100);
            assert(!lastMix(&live,1).frames);
            live.head+=HISTORY_FRAMES;
            assert(!copyMix(&live,stale,0,32,reference));
            puts("PASS live master, swung fractional bar edges, ring wrap, stale reads, tempo reset and stereo recall");
        }
        {
            Sample none[5]={0},take={0},reopened={0},again={0};
            char clip[48],second[48],sourcePath[128];
            starter(&p);p.bpm=120;p.bars=2;p.grid[0][3]=1;
            initPatch(&p.synth[1],3,12);
            q=p;
            assert(printLoop("sendtest",p,none,PRINT_CHORD,2,&take,clip,NULL,NULL));
            resetEngine(&a);q.mute=31;preview(&a,take);run(&a,&q,SR/6);
            assert(a.peak[0]>.0001f||a.peak[1]>.0001f);q=p;
            assert(take.frames==4*SR&&take.channels==2&&!memcmp(&p,&q,sizeof p));
            snprintf(sourcePath,sizeof sourcePath,"sendtest/%s",clip);
            assert(loadWav(sourcePath,&reopened)&&take.frames==reopened.frames);
            assert(!memcmp(take.pcm,reopened.pcm,4*take.frames));
            assert(printLoop("sendtest",p,none,PRINT_DRUMS,1,&again,second,NULL,NULL));
            assert(strcmp(clip,second)&&again.frames==2*SR);
            free((void*)again.pcm);again=(Sample){0};
            q.bpm=119;assert(!printLoop("sendtest",q,none,PRINT_DRUMS,4,&again,second,NULL,NULL));
            q.mute=31;assert(!printLoop("sendtest",q,none,PRINT_MIX,1,&again,second,NULL,NULL));
            puts("PASS isolated stereo resampling, no source edits, unique backing WAV, silence and length guards");
            usePrint(&p,clip,0,PRINT_CHORD,2);p.bpm=135;
            assert(p.cuts[0][30]==16&&p.grid[0][3]==0x5555&&p.grid[1][3]==0x5555);
            resetEngine(&a);a.own[3]=take;render(&a,&p,block,64);
            int found=0;
            for(int i=0;i<24;i++)if(a.voice[i].sample.pcm==take.pcm){
                assert(a.voice[i].delta==1.125f);found++;
            }
            assert(found==1);
            layerPrint(&p,second,120,1);p.printColor=2;
            assert(p.vocalGrid[0]==1&&p.vocalGrid[1]==1&&p.layerBpm==120);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.printColor==2&&q.printBpm==120);
            puts("PASS 16 cuts, tempo-linked sample playback and second-layer recall");
            usePrint(&p,clip,1,PRINT_CHORD,2);
            p.texture.size=100;p.texture.scatter=100;p.printColor=0;p.mute=23;
            resetEngine(&a);a.own[3]=take;run(&a,&p,SR*2);render(&a,&p,reference,512);
            int loud=0;for(int j=0;j<1024;j++)loud+=abs(reference[j]);assert(loud>1000);
            assert(saveProject("sendtest",&p)&&readProject("sendtest",&q)&&q.texture.slices==2);
            resetEngine(&a);a.own[3]=reopened;run(&a,&q,SR*2);render(&a,&q,block,512);
            assert(!memcmp(reference,block,sizeof reference));
            none[3]=take;
            assert(printLoop("sendtest",p,none,PRINT_CHORD,1,&again,second,NULL,NULL));
            free((void*)again.pcm);resetEngine(&a);free((void*)reopened.pcm);free((void*)take.pcm);
            puts("PASS grain pad replay after reopen and resampling a resample");
        }
        static uint8_t phrases[64][128];int unique=0;
        starter(&p);generateMood(&p,1,0);p.moodLocks=1;memcpy(phrases[0],p.changes,128);
        for(int i=0;i<64;i++){
            generateMood(&p,1,1);assert(!memcmp(phrases[0],p.changes,16));
            int j=0;while(j<unique&&memcmp(phrases[j],p.changes,128))j++;
            if(j==unique)memcpy(phrases[unique++],p.changes,128);
        }
        assert(unique>48);
        printf("PASS %d distinct phrases in 64 Another taps with first bar locked\n",unique);
    }
    {
        Project p;starter(&p);resetEngine(&a);a.playing=0;
        padHit(&a,&p,0,3);assert(a.voice[0].attackStep==1.f/32);
        run(&a,&p,128);p.bpm++;run(&a,&p,1);assert(a.echoRetime>0);
        puts("PASS chop fade-in and default delay tempo crossfade");
    }
    checkStemExports();
    {
        Project p,q;starter(&p);
        assert(dpMkdir("new-tones")==0);
        for(int i=0;i<12;i++){
            for(int lane=0;lane<2;lane++){
                p.timbre[lane]=12+i%4;
                assert(studioEnergy(p,lane)>1e6);
                p.synth[lane]=tonePatch[lane][i];
                assert(toneIndex(lane,&p.synth[lane])==i);
                assert(studioEnergy(p,lane+2)>1e6);
            }
            assert(saveProject("new-tones",&p)&&readProject("new-tones",&q));
            assert(!memcmp(p.synth,q.synth,sizeof p.synth));
        }
        puts("PASS 24 presets, 8 drums and project recall");
    }
    checkStudioSounds();checkLivePadMotion();checkChordPath();checkBeatRepeat();checkResonance();checkReverseSlip();checkDJEcho();
    if(argc>1&&!strcmp(argv[1],"--stress"))checkLongForm();
    checkFamilyForm();
    checkPacks();checkDuckAndSolo();checkPadWriting();checkRepeats();checkClipEcho();checkLegacy11();
    checkStage();checkAlbums();checkCaptureStorage();checkCycles();
    checkSoundBank();
    {
        Project p;starter(&p);p.bars=1;p.bpm=120;p.swing=50;p.grid[0][3]=1<<4;
        p.grid[0][1]=1;p.rule[0][3][4]=12;p.rule[0][1][0]=3;p.room=p.delay=p.morph=0;
        p.composer[0].pinned[0][2]=1;p.lock=1;Project dry=p;
        makeFamily(&p);assert(p.patternMask==15&&p.familyMade&&p.activePattern==0);
        for(int l=0;l<4;l++)assert(p.grid[0][l]==dry.grid[0][l]);
        for(int i=1;i<4;i++){switchPattern(&p,i);assert(p.grid[0][0]==dry.grid[0][0]&&p.rule[i][3][4]==12);}
        switchPattern(&p,0);dry=p;dry.rule[0][3][4]=0;resetEngine(&a);resetEngine(&b);
        int changed=0;
        for(int at=0;at<8*SR;){
            int n=8*SR-at;if(n>512)n=512;
            render(&a,&p,block,n);render(&b,&dry,other,n);
            if(at+n<6*SR)assert(!memcmp(block,other,4*n));
            else if(memcmp(block,other,4*n))changed=1;
            at+=n;
        }
        assert(changed&&a.pass==4&&a.hitSerial[1]==1&&a.hitSerial[3]==4);
        assert(saveProject(".",&p)&&readProject(".",&dry)&&!memcmp(p.rule,dry.rule,sizeof(p.rule)));
        remove("session0.dp");remove("session1.dp");
        puts("PASS family copies, fourth-pass hit and independent echo, dry first three passes, save/reopen");
    }
    {
        Project p,q;starter(&p);p.bars=4;p.lock=1;
        p.composer[0].seed=241;p.composer[0].feel=1;
        p.grid[0][0]=0x2241;p.grid[0][2]|=8;p.bass[3]=7;pinEdit(&p,0,2,3);
        p.grid[1][3]&=~4;pinEdit(&p,1,3,2);compose(&p,0);
        assert(p.grid[0][0]==0x2241&&p.bass[3]==7&&(p.grid[0][2]&8)&&!(p.grid[1][3]&4));
        q=p;compose(&p,0);assert(!memcmp(&q,&p,sizeof(p)));
        p.composer[0].follow=1;p.grid[0][0]=0xffff^p.grid[0][0];pinEdit(&p,0,0,1);
        assert(memcmp(p.grid[0]+1,q.grid[0]+1,3*sizeof(uint16_t)));
        q=p;switchPattern(&p,1);p.composer[1].seed++;compose(&p,1);
        for(int b=0;b<4;b++)for(int l=0;l<4;l++)assert(!((p.grid[b][l]^q.grid[b][l])&0xfff));
        switchPattern(&p,0);assert(!memcmp(p.grid,q.grid,sizeof(p.grid)));
        puts("PASS adaptive composition, deterministic follow, pinned rests and notes, related answer and original recall");
    }
    {
        Project p,q;starter(&p);resetEngine(&a);a.playing=0;launchPattern(&a,&p,1);
        p.bpm=120;p.sectionCount=2;
        p.sections[0]=(Section){0,1,1,31};p.sections[1]=(Section){1,1,3,0};
        p.pan[0]=0;p.level[3]=48;
        assert(saveProject(".",&p)&&readProject(".",&q));
        assert(!memcmp(q.sections,p.sections,sizeof(p.sections))&&q.level[3]==48&&q.pan[0]==0);
        remove("session0.dp");remove("session1.dp");
        startTrack(&a,&p);run(&a,&p,SR*2);assert(a.alloc==0&&a.trackIndex==1);
        run(&a,&p,2);assert(a.trackIndex==2&&a.step==0&&a.bassChord==2&&a.alloc>0);
        run(&a,&p,SR*2);assert(!a.playing&&!a.trackIndex&&p.activePattern==1);
        resetEngine(&a);p.mute=14;p.room=p.delay=p.morph=0;
        render(&a,&p,block,1024);int peak=0;
        for(int i=0;i<1024;i++){assert(block[2*i+1]==0);if(block[2*i])peak=1;}assert(peak);
        starter(&p);p.bpm=120;p.sections[0].bars=p.sections[1].bars=p.sections[2].bars=16;
        char name[48];assert(exportTrack(".",p,a.own,name));
        puts("PASS arrangement boundaries, section masks, chord, mixer, reopen and long track export");
    }
    {
        Project song;starter(&song);resetEngine(&a);render(&a,&song,block,1);
        int oldKick=song.grid[0][0];song.lock=2;launchPattern(&a,&song,1);
        varySection(&a,&song,1,7);assert(song.activePattern==0&&song.grid[0][0]==oldKick);
        run(&a,&song,(int)floor(SR*240./song.bpm)-1);assert(song.activePattern==0);
        run(&a,&song,2);assert(song.activePattern==1&&a.step==0&&song.grid[0][0]==0x101);
        assert(song.grid[0][1]==song.patterns[0].grid[0][1]);
        song.bass[0]=8;song.accent[0][2]=1;
        resetEngine(&a);a.step=0;render(&a,&song,block,1);
        a.playing=0;launchPattern(&a,&song,0);
        assert(song.bass[0]==0&&song.grid[0][0]==oldKick);
        launchPattern(&a,&song,1);assert(song.bass[0]==8&&song.accent[0][2]==1);
        memset(song.grid,0,sizeof(song.grid));song.grid[0][2]=1;song.key=song.chord=0;resetEngine(&a);
        render(&a,&song,block,1);assert(a.voice[0].delta==2.f&&a.voice[0].gain>.60f);
        puts("PASS queued section editing, bar launch, lock preservation, bass pitch and accents");
    }
    {
        // With last-word routing, even a held full-strength throw sends zero drum samples.
        Project wet,dry;starter(&wet);wet.lastEcho=1;dry=wet;dry.lastEcho=0;dry.delay=dry.room=0;
        resetEngine(&a);resetEngine(&b);a.throwD=a.throwR=1;
        for(int i=0;i<140;i++){
            render(&a,&wet,block,1024);render(&b,&dry,other,1024);
            assert(!memcmp(block,other,sizeof(block)));
        }
        static int16_t words[8192];for(int i=0;i<8192;i++)words[i]=5000;
        resetEngine(&a);a.playing=0;a.own[4]=(Sample){words,8192,SR,1,6000,7500};
        playLane(&a,&wet,4);run(&a,&wet,8192);
        for(int i=0;i<8192;i++){
            if(i<=6000||i>=7500)assert(a.delay[0][i]==0);
            else assert(a.delay[0][i]>0);
        }
        run(&a,&wet,(int)(SR*45./wet.bpm));assert(a.echo>0);
        WordMap *map=calloc(1,sizeof(*map)+3*sizeof(WordSpan));assert(map);
        map->count=3;map->span[0]=(WordSpan){200,1700,"stay"};
        map->span[1]=(WordSpan){2200,3600,"stay"};map->span[2]=(WordSpan){6000,7500,"here"};
        wet.echoWord=1;wet.feedback=0;wet.room=0;
        resetEngine(&a);a.playing=0;a.own[4]=(Sample){words,8192,SR,1,6000,7500,map};
        playLane(&a,&wet,4);b=a;Project longer=wet;longer.feedback=85;
        run(&a,&wet,8192);run(&b,&longer,8192);
        for(int i=0;i<8192;i++)assert((a.delay[0][i]>0)==(i>2200&&i<3600));
        int tap=(int)(SR*45./wet.bpm+.5);
        run(&a,&wet,4*tap-8192+3000);run(&b,&longer,4*tap-8192+3000);
        assert(fabsf(a.dark[1])<.0001f && fabsf(b.dark[1])>.001f);
        free(map);puts("PASS distinct duplicated word positions, single repeat and extended decay");
        puts("PASS dry instrument mix, exact last-word send window and audible repeat");
    }
    {
        // Changing breath must affect an already sounding phrase and preserve the words at zero.
        static int16_t layers[4096];
        for(int i=0;i<2048;i++){layers[2*i]=2400;layers[2*i+1]=750;}
        Project low,high;starter(&low);low.whisper=1;low.breath=0;high=low;
        resetEngine(&a);resetEngine(&b);a.playing=b.playing=0;
        a.own[4]=b.own[4]=(Sample){layers,2048,SR,2};
        playLane(&a,&low,4);playLane(&b,&high,4);
        render(&a,&low,block,128);render(&b,&high,other,128);
        assert(memcmp(block,other,512)==0 && block[250]>0);
        high.breath=100;render(&a,&low,block,1024);render(&b,&high,other,1024);
        assert(a.voice[0].pos==b.voice[0].pos && b.voice[0].pos==1152);
        assert(abs(other[0]-block[0])<25 && other[2046]>block[2046]*1.5f);
        puts("PASS live mid-phrase breath sweep, smooth onset and retained speech");
    }
    for(int bars=1;bars<=4;bars*=2){
        Project motion;starter(&motion);motion.bars=bars;motion.bpm=137;motion.swing=63;
        resetEngine(&a);a.breathWrite=BREATH_ARMED;a.writeMotion=1;
        double elapsed=0;int cursor=0;
        for(int step=0;step<16*bars;step++)for(int sub=0;sub<BREATH_POINTS;sub++){
            motion.breath=(step%16<12)?15:35+(step%4)*15+sub*2;
            motion.filter=20+step;
            elapsed+=SR*30./motion.bpm*(step%2?37:63)/400.;
            int end=(int)ceil(elapsed-1e-8);
            run(&a,&motion,end-cursor);cursor=end;
            assert(motion.breathCurve[step*BREATH_POINTS+sub]==motion.breath);
            assert(motion.motion[step]==motion.filter);
        }
        run(&a,&motion,2);
        assert(a.breathWrite==BREATH_IDLE&&motion.breathReplay&&a.step==0);
        motion.motionOn=1;motion.breath=2;
        resetEngine(&a);resetEngine(&b);
        Project manual=motion;manual.breathReplay=manual.motionOn=0;
        static int16_t bed[SR*2];for(int j=0;j<SR;j++){bed[2*j]=2400;bed[2*j+1]=750;}
        motion.whisper=manual.whisper=1;motion.vocalGrid[0]=manual.vocalGrid[0]=0x1111;
        a.own[4]=b.own[4]=(Sample){bed,SR,SR,2};
        elapsed=0;cursor=0;
        for(int step=0;step<32*bars;step++)for(int sub=0;sub<BREATH_POINTS;sub++){
            int at=step%(16*bars);
            manual.breath=motion.breathCurve[at*BREATH_POINTS+sub];manual.filter=motion.motion[at];
            elapsed+=SR*30./motion.bpm*(step%2?37:63)/400.;
            int end=(int)ceil(elapsed-1e-8);
            while(cursor<end){int len=end-cursor;if(len>1024)len=1024;
                render(&a,&motion,block,len);render(&b,&manual,other,len);
                assert(!memcmp(block,other,len*4));cursor+=len;}
        }
    }
    puts("PASS breath capture and two cycles of sample-identical replay with filter motion, 1/2/4 bars");
    Project p,q;starter(&p);assert(!readProject(".",&q));
    strcpy(p.phrase,"Wait for the echo");p.vocalGrid[1]=0x800;p.whisper=1;p.lock=5;p.lastEcho=1;p.echoWord=1;p.feedback=75;p.breath=73;p.breathReplay=1;p.breathCurve[63]=90;
    p.motionOn=1;p.motion[9]=15;strcpy(p.file[2],"tone.wav");p.root[2]=49;
    assert(saveProject(".",&p));assert(readProject(".",&q)&&!memcmp(&p,&q,sizeof p));
    q.bpm=133;assert(saveProject(".",&q));Project again;assert(readProject(".",&again)&&again.bpm==133);
    FILE *broken=fopen("session1.dp","wb");fputs("bad",broken);fclose(broken);
    assert(readProject(".",&q)&&q.bpm==p.bpm);
    variation(&q,25);for(int bar=0;bar<p.bars;bar++){assert(q.grid[bar][0]==p.grid[bar][0]);assert(q.grid[bar][2]==p.grid[bar][2]);assert(q.grid[bar][3]!=p.grid[bar][3]);}
    puts("PASS editable project round-trip, recovery, locked variation");
    starter(&p);p.bpm=137;p.swing=63;resetEngine(&a);
    int frames=0;
    for(int s=0;s<640;s++){
        int step=a.step;
        while(step==a.step){render(&a,&p,block,1);frames++;}
        double expected=(s/2+(s%2)*p.swing*.01)*SR*30./p.bpm;
        assert(fabs((frames-1)-expected)<1.01);
    }
    int chord=a.bassChord;p.chord=2;assert(chord==0);
    while(a.step%16!=15)render(&a,&p,block,1);
    while(a.step%16==15){assert(a.bassChord==0);render(&a,&p,block,1);}
    assert(a.bassChord==2);puts("PASS 640 swung step boundaries and bar-quantized bass");
    p.bpm=120;p.bars=1;resetEngine(&a);a.writeMotion=1;
    for(int i=0;i<16;i++){p.filter=10+5*i;while(a.step!=i)render(&a,&p,block,1);}
    for(int i=0;i<16;i++)assert(p.motion[i]==10+5*i);
    resetEngine(&a);resetEngine(&b);p.motionOn=1;p.filter=95;q=p;q.motionOn=0;
    for(int i=0;i<16;i++){
        q.filter=q.motion[i];
        double pair=SR*30./p.bpm;
        int n=(int)ceil(pair*((i+1)/2+((i+1)%2)*p.swing*.01))-(int)ceil(pair*(i/2+(i%2)*p.swing*.01));
        while(n){int len=n>1024?1024:n;render(&a,&p,block,len);render(&b,&q,other,len);
            assert(!memcmp(block,other,len*4));n-=len;}
    }
    puts("PASS recorded motion replay matches manual filter sample-for-sample");
    Sample imported={0},mono={0};assert(loadWav("tone.wav",&imported));assert(imported.rate==SR&&imported.channels==2&&imported.frames==(int)lround(700.*SR/44100));
    assert(imported.pcm[0]==12345&&imported.pcm[1]==-10000);
    assert(loadWav("odd.wav",&mono)&&mono.channels==1&&mono.pcm[1]==0);
    assert(!loadWav("broken.wav",&mono));resetEngine(&a);a.own[0]=imported;playLane(&a,&p,0);
    assert(fabs(a.voice[0].delta-1.0)<.0001);
    a.own[2]=imported;p.key=0;p.root[2]=24;playLane(&a,&p,2);
    assert(fabs(a.voice[1].delta-2*1.0)<.0001);
    puts("PASS stereo PCM and odd-chunk mono import, native drum rate and pitched root");
    starter(&p);p.snap=2;resetEngine(&a);memset(p.grid,0,sizeof p.grid);
    run(&a,&p,27);padHit(&a,&p,1,3);assert(a.pending==2&&a.alloc==0);
    while(a.step!=1)run(&a,&p,1);assert(a.alloc==0);
    while(a.step!=2)run(&a,&p,1);
    assert(!a.pending&&a.alloc==1);
    assert(a.voice[0].sample.frames==factory[0][1].frames*3/4);
    assert(a.voice[0].pos>factory[0][1].frames/2-1 && a.voice[0].pos<factory[0][1].frames/2+3);
    p.snap=1;padHit(&a,&p,2,0);while(a.step!=3)run(&a,&p,1);assert(a.alloc==2);
    p.snap=0;padHit(&a,&p,0,0);assert(a.alloc==3);
    for(int mode=0;mode<3;mode++){fireSiren(&a,mode);assert(a.voice[a.alloc-1].sample.frames>SR);}
    resetEngine(&a);p.feel=2;p.grid[0][0]=1;p.grid[0][1]=1;run(&a,&p,1);
    assert(a.voice[0].wait==0&&a.voice[0].gain==.70f);
    assert(a.voice[1].wait>0&&a.voice[1].wait<=216);
    starter(&q);q.ninth=1;q.chord=2;resetEngine(&b);playLane(&b,&q,3);
    assert(b.alloc==5&&fabsf(b.voice[4].delta-exp2f(20.f/12.f))<.0001);
    q.morph=100;b.throwD=1;run(&b,&q,SR);assert(b.peak[0]>.01f);
    puts("PASS diatonic ninth voicing and driven mix");
    puts("PASS live 1/8 and 1/16 quantization, manual chop bounds, sirens and human feel");
    starter(&p);resetEngine(&a);char name[48];
    for(int bars=1;bars<=4;bars*=2){p.bars=bars;p.bpm=137;assert(exportLoop(".",p,a.own,name));}
    assert(exportLoop(".",p,a.own,name));assert(strstr(name,"00004"));
    int live=SR*3,n=live+TAIL;int16_t *take=calloc(n,4);
    run(&a,&p,100);render(&a,&p,take,SR);p.mute=3;a.throwD=1;p.filter=20;
    render(&a,&p,take+SR*2,SR);a.throwD=0;p.mute=0;
    render(&a,&p,take+SR*4,SR);a.playing=0;render(&a,&p,take+live*2,TAIL);
    assert(writeTake(".",p.bpm,take,n,name));free(take);
    free((void*)imported.pcm);free((void*)mono.pcm);
    puts("PASS rendered three lengths and live performance plus two-second tail");
    return 0;
}


