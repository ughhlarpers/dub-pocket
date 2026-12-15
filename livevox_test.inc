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
    a.liveVox=NULL;
    puts("PASS live vocoder / elastic mic wrap, dropouts, isolated four bars, pitch and timbre");
}
