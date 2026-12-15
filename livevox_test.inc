#include "livevox.h"
static void checkLiveVox(void){
    static LiveVox v;
    static int16_t ring[16384],mic[256];
    VoxReader r={0};
    for(int j=0;j<16384;j++)ring[j]=1234;
    for(int j=0;j<45000;j++){
        int end=(512+j*256+j/64)%16384;
        readVoxRing(&r,ring,16384,end,mic,256);
        assert(mic[255]==1234&&r.ready);
        assert((end-r.pos+16384)%16384<512);
    }
    readVoxRing(&r,ring,16384,r.pos,mic,256);
    assert(!r.ready&&!mic[255]);
    Project p;starter(&p);p.bpm=136;p.bars=4;
    resetEngine(&a);initLiveVox(&v);a.liveVox=&v;
    int audible=0;
    for(int j=0;j<960;j++){
        if(j==256)p.key=(p.key+3)%12;
        if(j==480)v.style=1;
        if(j==700)v.style=2;
        int before=v.tag;
        for(int i=0;i<256;i++)mic[i]=j<240?0:(int16_t)(29000*sin((j*256+i)*.12));
        v.input=mic;v.left=256;render(&a,&p,block,256);
        assert(!v.left);
        if(j==256||j==480||j==700)assert(v.tag!=before);
        for(int i=0;i<256;i++){
            int x=v.past.pcm[(j*256+i)*2];
            if(j<240){assert(!x);audible|=block[2*i];}
            assert(abs(x)<20000);
        }
    }
    LiveRange range=lastMix(&v.past,4);
    assert(audible&&range.frames&&lastMix(&v.past,2).frames);
    assert(copyMix(&v.past,range,100000,256,other));
    int peak=0;
    for(int i=0;i<512;i++)if(abs(other[i])>peak)peak=abs(other[i]);
    assert(peak>50);
    resetEngine(&a);initLiveVox(&v);a.liveVox=&v;
    starter(&p);p.bpm=120;p.moodOn=p.chordCycleOn=p.ninth=p.key=0;
    p.chord=0;v.stack=1;
    int stereo=0;
    for(int j=0;j<360;j++){
        if(j==90)v.stack=2;
        if(j==180)v.stack=3;
        v.formant=j<180?-8:8;
        for(int i=0;i<256;i++)mic[i]=(int16_t)(12500*sin((j*256+i)*6.2831853*269/SR));
        v.left=256;v.input=mic;render(&a,&p,block,256);
        if(j==80||j==170||j==340){
            assert(fabsf(v.pitch*SR/2-269)<6);
            assert(fabsf(v.lead*SR/2-261.63f)<2);
            assert(fabsf(v.shift-v.formant*.25f)<.01f);
        }
        for(int i=0;i<256;i++){
            int t=2*(256*j+i);
            if(v.past.pcm[t]!=v.past.pcm[t+1]){assert(j>=180);stereo++;}
        }
    }
    assert(stereo>20000&&lastMix(&v.past,1).frames);
    puts("PASS lead pitch tracking, chord snap, trio, stereo choir and formant sweep");
    WordMap *map=calloc(1,sizeof(WordMap)+2*sizeof(WordSpan));assert(map);
    map->count=2;map->span[0].end=256;map->span[1].start=23;map->span[1].end=187;
    for(int src=1;src<=2;src++){
        initLiveVox(&v);resetEngine(&a);a.liveVox=&v;v.stack=3;
        v.speech=(Sample){.pcm=mic,.frames=256,.channels=1,.rate=16000,.words=map};
        v.source=src;
        for(int j=0;j<270;j++)render(&a,&p,block,256);
        assert(v.bar==2&&lastMix(&v.past,1).frames==SR*2);
        int hits=0;
        for(int i=0;i<SR*2;i++)hits+=abs(v.past.pcm[2*i])>20;
        assert(hits>(src==1?500:30000));
        a.playing=0;render(&a,&p,block,256);assert(!v.bar);
    }
    free(map);v.speech=(Sample){0};
    puts("PASS typed Words and held vowels aligned to transport");
    starter(&p);p.bars=1;p.bpm=120;p.swing=50;
    resetEngine(&a);initLiveVox(&v);a.liveVox=&v;
    armVocalRide(&v,&p);
    for(int i=0;i<64;i++){
        v.stack=i/16;v.formant=i%17-8;
        render(&a,&p,block,((i+1)*SR*2+63)/64-(i*SR*2+63)/64);
    }
    assert(v.finished&&!v.writing&&p.vocalRide[0].on);
    Project saved;assert(saveProject(".",&p)&&readProject(".",&saved));
    assert(!memcmp(saved.vocalRide,p.vocalRide,sizeof p.vocalRide));
    remove("session0.dp");remove("session1.dp");
    for(int i=0;i<128;i++){
        v.formant=0;v.stack=0;
        render(&a,&saved,block,((i+1)*SR*2+63)/64-(i*SR*2+63)/64);
        assert(v.stack==(i%64)/16&&v.formant==(i%64)%17-8);
    }
    armVocalRide(&v,&p);render(&a,&p,block,512);
    p.activePattern=1;render(&a,&p,block,512);
    assert(!v.writing&&!memcmp(saved.vocalRide,p.vocalRide,sizeof p.vocalRide));
    puts("PASS vocal motion writes, reopens, replays twice and cancels on pattern change");
    a.liveVox=NULL;
    puts("PASS live vocoder / elastic mic wrap, dropouts, isolated four bars, pitch and timbre");
}
