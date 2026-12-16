static uint32_t migration17Hash(const void *data,size_t bytes){
    const unsigned char *p=(const unsigned char *)data;
    uint32_t h=2166136261u;
    while(bytes--)h=(h^*p++)*16777619u;
    return h;
}

static int migration17Write(const char *path,const char magic[4],
                            uint32_t seq,const Project *p,size_t bytes){
    FILE *f=fopen(path,"wb");
    uint32_t sum=migration17Hash(p,bytes);
    int ok=f&&fwrite(magic,1,4,f)==4&&fwrite(&seq,4,1,f)==1&&
           fwrite(&sum,4,1,f)==1&&fwrite(p,1,bytes,f)==bytes;
    if(f&&!ok)fclose(f);
    else if(f)ok=!fclose(f);
    return ok;
}

static int migration17ReadBytes(const char *path,unsigned char *out,size_t cap,
                                 size_t *count){
    FILE *f=fopen(path,"rb");
    long length;
    if(!f)return 0;
    if(fseek(f,0,SEEK_END)){fclose(f);return 0;}
    length=ftell(f);
    if(length<0||(unsigned long)length>cap||fseek(f,0,SEEK_SET)){
        fclose(f);return 0;
    }
    *count=(size_t)length;
    if(fread(out,1,*count,f)!=*count){fclose(f);return 0;}
    return !fclose(f);
}

static void testMigration17(void){
    const char *dir="migration17";
    const size_t oldBytes=offsetof(Project,nature);
    const size_t dp21Bytes=12+oldBytes;
    unsigned char before[12+sizeof(Project)],after[12+sizeof(Project)];
    size_t beforeCount,afterCount;
    Project p,q,roundTrip;
    FILE *f;
    uint32_t sum;

    remove("migration17/session0.dp");
    remove("migration17/session1.dp");
    remove("migration17/pre15.dp");
    remove("migration17/pre15.tmp");
    assert(dpMkdir(dir)==0);

    quickStart(&p,3);
    p.bpm=137;p.swing=64;p.air.on=1;p.air.tone=2;p.air.chance=73;
    p.air.heads=3;p.air.loop[7][2]=64;
    p.nature.texture=3;p.nature.volume=91;p.nature.degree=6;p.nature.repeat=1;
    p.nature.curve[0]=4;p.nature.curve[31]=97;
    assert(migration17Write("migration17/session0.dp","DP21",41,&p,oldBytes));
    assert(migration17ReadBytes("migration17/session0.dp",before,sizeof before,
                                &beforeCount)&&beforeCount==dp21Bytes);

    assert(readProject(dir,&q));
    assert(!memcmp(&p,&q,oldBytes));
    assert(!q.nature.texture&&!q.nature.volume&&!q.nature.degree&&!q.nature.repeat);
    for(int i=0;i<32;i++)assert(!q.nature.curve[i]);

    f=fopen("migration17/session0.dp","r+b");assert(f);
    assert(fseek(f,8,SEEK_SET)==0&&fwrite("\0\0\0\0",1,4,f)==4);
    fclose(f);
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session0.dp","DP21",41,&p,oldBytes));

    q.nature.texture=3;q.nature.volume=100;q.nature.degree=7;q.nature.repeat=1;
    q.nature.curve[0]=100;q.nature.curve[31]=100;
    assert(saveProject(dir,&q));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    assert(readBackup(dir,&roundTrip)&&!memcmp(&p,&roundTrip,oldBytes));
    assert(migration17ReadBytes("migration17/pre15.dp",after,sizeof after,
                                &afterCount)&&afterCount==beforeCount);
    assert(!memcmp(before,after,beforeCount));

    assert(migration17ReadBytes("migration17/session1.dp",after,sizeof after,
                                &afterCount)&&afterCount==12+sizeof(Project));
    assert(!memcmp(after,"DP52",4));
    memcpy(&sum,after+8,4);
    assert(sum==migration17Hash(after+12,sizeof(Project)));

    remove("migration17/session0.dp");
    {
        Project bad=q;
        uint8_t *extremes[]={&bad.nature.texture,&bad.nature.volume,
                             &bad.nature.degree,&bad.nature.repeat,
                             &bad.nature.curve[0]};
        uint8_t values[]={4,101,8,2,101};
        for(int i=0;i<5;i++){
            bad=q;*extremes[i]=values[i];
            assert(migration17Write("migration17/session1.dp","DP52",42,
                                    &bad,sizeof bad));
            assert(!readProject(dir,&roundTrip));
        }
    }
    assert(migration17Write("migration17/session1.dp","DP40",42,&q,offsetof(Project,calls)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.calls[0].on);
    assert(migration17Write("migration17/session1.dp","DP41",42,&q,offsetof(Project,vocalRide)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.vocalRide[0].bars);
    assert(migration17Write("migration17/session1.dp","DP42",42,&q,offsetof(Project,heads)));
    assert(readProject(dir,&roundTrip)&&!headsOn(&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP43",42,&q,offsetof(Project,master)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.master.on);
    assert(migration17Write("migration17/session1.dp","DP44",42,&q,offsetof(Project,ambience)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.ambience.replay[0]);
    assert(migration17Write("migration17/session1.dp","DP45",42,&q,offsetof(Project,video)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.video[0].on);
    assert(migration17Write("migration17/session1.dp","DP46",42,&q,offsetof(Project,throws)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.throws[0].on);
    assert(migration17Write("migration17/session1.dp","DP47",42,&q,offsetof(Project,rides)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.rides[0].on);
    assert(migration17Write("migration17/session1.dp","DP48",42,&q,offsetof(Project,slips)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.slips[0].on);
    assert(migration17Write("migration17/session1.dp","DP49",42,&q,offsetof(Project,echoes)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.echoes[0].on);
    assert(migration17Write("migration17/session1.dp","DP50",42,&q,offsetof(Project,muteSteps)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.muteSteps[0][0]);
    assert(migration17Write("migration17/session1.dp","DP51",42,&q,offsetof(Project,songFX)));
    assert(readProject(dir,&roundTrip)&&!roundTrip.songFX[0][0].sweep);
    roundTrip.songFX[15][511].sweep=40805;
    assert(migration17Write("migration17/session1.dp","DP52",42,&roundTrip,sizeof roundTrip));
    assert(!readProject(dir,&roundTrip));
    Project badStage=q;badStage.muteSteps[15][255]=32;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badStage,sizeof badStage));
    assert(!readProject(dir,&roundTrip));
    Project badEcho=q;badEcho.echoes[3].point[255]=128+87;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badEcho,sizeof badEcho));
    assert(!readProject(dir,&roundTrip));
    Project badSlip=q;badSlip.slips[3].point[255]=9;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badSlip,sizeof badSlip));
    assert(!readProject(dir,&roundTrip));
    Project badRide=q;badRide.rides[3].point[255].effect=5;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badRide,sizeof badRide));
    assert(!readProject(dir,&roundTrip));
    Project badThrow=q;badThrow.throws[3].on=2;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badThrow,sizeof badThrow));
    assert(!readProject(dir,&roundTrip));
    Project badVideo=q;badVideo.video[3].amount[4]=101;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badVideo,sizeof badVideo));
    assert(!readProject(dir,&roundTrip));
    Project badSweep=q;badSweep.ambience.sweep[3][255]=101;
    assert(migration17Write("migration17/session1.dp","DP52",42,&badSweep,sizeof badSweep));
    assert(!readProject(dir,&roundTrip));
    Project malformed=q;malformed.heads[3].notes[15]=9;
    assert(migration17Write("migration17/session1.dp","DP52",42,&malformed,sizeof malformed));
    assert(!readProject(dir,&roundTrip));
    Project corrupt=q;corrupt.vocalRide[0]=(VocalRide){1,1,{68}};
    assert(migration17Write("migration17/session1.dp","DP52",42,&corrupt,sizeof corrupt));
    assert(!readProject(dir,&roundTrip));
    Project broken=q;broken.calls[0]=(SirenLoop){.bars=1,.count=1,.on=1,.hit={{0,0,18}}};
    assert(migration17Write("migration17/session1.dp","DP52",42,&broken,sizeof broken));
    assert(!readProject(dir,&roundTrip));
    Project invalid=q;
    invalid.sliceFX[15].pitch=13;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP33",42,&invalid,offsetof(Project,sliceFX)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    invalid=q;invalid.stepFX[3][63]=0xffffffff;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP34",42,&invalid,offsetof(Project,stepFX)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    invalid=q;invalid.chordFX=4;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP39",42,&invalid,offsetof(Project,handKit)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    invalid=q;invalid.ride[3].bars=49;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP38",42,&invalid,offsetof(Project,ride)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    invalid=q;invalid.blend[0].cycle=5;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP37",42,&invalid,offsetof(Project,blend)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    invalid=q;invalid.detail[3][2][63]=0xa000;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP36",42,&invalid,offsetof(Project,detail)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    invalid=q;invalid.sound[3][2][63]=0xfa;
    assert(migration17Write("migration17/session1.dp","DP52",42,&invalid,sizeof invalid));
    assert(!readProject(dir,&roundTrip));
    assert(migration17Write("migration17/session1.dp","DP35",42,&invalid,offsetof(Project,sound)));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));
    assert(migration17Write("migration17/session1.dp","DP52",42,&q,sizeof q));
    assert(readProject(dir,&roundTrip)&&!memcmp(&q,&roundTrip,sizeof q));

    // Both slot orders matter. A previous app may understand only one copy.
    for(int side=0;side<2;side++){
        const char *now=side?"migration17/session0.dp":"migration17/session1.dp";
        const char *future=side?"migration17/session1.dp":"migration17/session0.dp";
        assert(migration17Write(now,"DP52",49,&q,sizeof q));
        assert(migration17Write(future,"DP53",50,&q,sizeof q));
        assert(migration17ReadBytes(future,before,sizeof before,&beforeCount));
        assert(projectStatus(dir,&roundTrip)==SONG_NEWER);
        assert(!saveProject(dir,&q));
        assert(!readProject(dir,&roundTrip));
        assert(!deleteSongFiles(dir,q.revision));
        assert(migration17ReadBytes(future,after,sizeof after,&afterCount));
        assert(beforeCount==afterCount&&!memcmp(before,after,beforeCount));
        assert(migration17ReadBytes(now,after,sizeof after,&afterCount));
        assert(afterCount==sizeof after&&!memcmp(after+12,&q,sizeof q));
        // An interrupted compatible write must still fall back and be repairable.
        for(size_t cut=0;cut<sizeof before;cut=cut<12?cut+1:cut*2){
            f=fopen(future,"wb");assert(f);
            assert(fwrite(after,1,cut,f)==cut&&!fclose(f));
            assert(readProject(dir,&roundTrip)&&!memcmp(&roundTrip,&q,sizeof q));
        }
        assert(saveProject(dir,&q));
        assert(readProject(dir,&roundTrip)&&!memcmp(&roundTrip,&q,sizeof q));
    }
    assert(migration17Write("migration17/session0.dp","DP52",UINT32_MAX,&q,sizeof q));
    roundTrip=q;roundTrip.bpm=119;
    assert(migration17Write("migration17/session1.dp","DP52",0,&roundTrip,sizeof q));
    assert(readProject(dir,&roundTrip)&&roundTrip.bpm==119);
    f=fopen("migration17/session1.dp","ab");assert(f&&fputc(42,f)==42&&!fclose(f));
    assert(projectStatus(dir,&roundTrip)==SONG_IO&&!saveProject(dir,&q));
    puts("PASS sequence rollover and oversized file protection");
    puts("PASS both slot orders protect newer saves, recover interrupted writes and resume saving");
    remove("migration17/session0.dp");
    remove("migration17/session1.dp");
    remove("migration17/pre15.dp");
    remove("migration17/pre15.tmp");
    assert(dpRmdir(dir)==0);
    puts("PASS DP21 to DP52 natural migration, Nature extremes, hashes, legacy backup byte equality");
}
