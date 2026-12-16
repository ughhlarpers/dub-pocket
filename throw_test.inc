#include <time.h>

static void checkThrows(void){
    {
        Project v,v0;
        starter(&v);v.bpm=120;v.bars=1;v.swing=50;
        v0=v;
        resetEngine(&a);
        assert(!holdThrow(&a,&v,-1,0,5,1));
        assert(!holdThrow(&a,&v,6,0,5,1));
        assert(!holdThrow(&a,&v,1,-1,5,1));
        assert(!holdThrow(&a,&v,1,2,5,1));
        assert(!holdThrow(&a,&v,1,0,0,1));
        assert(!holdThrow(&a,&v,1,0,16,1));
        assert(!holdThrow(&a,&v,1,0,5,-1));
        assert(!holdThrow(&a,&v,1,0,5,2));
        assert(!memcmp(&v,&v0,sizeof v));
        assert(holdThrow(&a,&v,0,0,1,0));
        assert(holdThrow(&a,&v,5,1,15,0));
        assert(!memcmp(&v,&v0,sizeof v));
        a.toss.owner=0;
    }
    Project p,oldSends,q;
    starter(&p);
    p.delay=41;p.room=37;p.morph=22;p.feedback=64;p.byLane=1;
    for(int k=0;k<6;k++){
        p.echoSend[k]=(uint8_t)(8+k*7);
        p.roomSend[k]=(uint8_t)(13+k*6);
        p.sendMix[0].echo[k]=(uint8_t)(20+k*11);
        p.sendMix[0].room[k]=(uint8_t)(60-k*5);
        p.sendMix[1].echo[k]=(uint8_t)(30+k*8);
        p.sendMix[1].room[k]=(uint8_t)(40+k*7);
    }
    p.sendMix[0].saved=p.sendMix[0].byLane=p.sendMix[1].saved=1;
    oldSends=p;
    resetEngine(&a);
    assert(holdThrow(&a,&p,2,0,7,1));
    run(&a,&p,SR/2);
    a.toss.owner=0;
    assert(p.throws[0].on==1);
    int recorded=0;
    for(int s=0;s<p.bars*16;s++){
        int both=0;
        for(int k=0;k<2;k++){
            uint8_t pt=p.throws[0].points[2][s*2+k];
            assert(pt==0||pt==7);
            if(pt==7)both++;
        }
        if(both==2)recorded++;
    }
    assert(recorded>=2);
    for(int l=0;l<6;l++)if(l!=2)
        for(int i=0;i<STEPS*2;i++)assert(!p.throws[0].points[l][i]);
    for(int pat=1;pat<4;pat++){
        assert(!p.throws[pat].on);
        for(int l=0;l<6;l++)
            for(int i=0;i<STEPS*2;i++)assert(!p.throws[pat].points[l][i]);
    }
    ThrowLoop saved=p.throws[0];
    run(&a,&p,SR/4);
    assert(!memcmp(&saved,&p.throws[0],sizeof saved));
    uint8_t echo[STEPS*2];
    memcpy(echo,p.throws[0].points[2],sizeof echo);
    resetEngine(&a);
    assert(holdThrow(&a,&p,2,1,13,1));
    run(&a,&p,SR/2);
    a.toss.owner=0;
    int preserved=0,roomSteps=0;
    for(int s=0;s<p.bars*16;s++){
        int both=0;
        for(int k=0;k<2;k++){
            int idx=s*2+k;
            uint8_t pt=p.throws[0].points[2][idx];
            if(echo[idx]){assert(pt==0xd7);preserved++;}
            else assert(!pt);
            if((pt>>4)==13)both++;
        }
        if(both==2)roomSteps++;
    }
    assert(preserved>=4&&roomSteps>=2);
    assert(!memcmp(p.echoSend,oldSends.echoSend,sizeof p.echoSend));
    assert(!memcmp(p.roomSend,oldSends.roomSend,sizeof p.roomSend));
    assert(!memcmp(&p.sendMix,&oldSends.sendMix,sizeof p.sendMix));
    assert(p.delay==oldSends.delay&&p.room==oldSends.room&&p.morph==oldSends.morph&&
           p.feedback==oldSends.feedback&&p.lastEcho==oldSends.lastEcho&&
           p.echoWord==oldSends.echoWord&&p.byLane==oldSends.byLane);
    assert(!memcmp(p.rule,oldSends.rule,sizeof p.rule));
    assert(!memcmp(p.stepFX,oldSends.stepFX,sizeof p.stepFX));
    char dir[64],path[96];
    int made=-1;
    for(unsigned n=1;n<1000&&made;n++){
        snprintf(dir,sizeof dir,"throwtmp-%lx-%u",(unsigned long)time(NULL),n);
        made=dpMkdir(dir);
    }
    assert(made==0);
    assert(saveProject(dir,&p));
    char magic[4];
    snprintf(path,sizeof path,"%s/session0.dp",dir);
    FILE *f=fopen(path,"rb");
    assert(f&&fread(magic,1,4,f)==4);
    fclose(f);
    assert(!memcmp(magic,"DP51",4));
    assert(readProject(dir,&q));
    assert(!memcmp(&p,&q,sizeof p));
    assert(q.throws[0].on==1&&!memcmp(p.throws,q.throws,sizeof p.throws));
    remove(path);
    snprintf(path,sizeof path,"%s/session1.dp",dir);remove(path);
    snprintf(path,sizeof path,"%s/pre15.dp",dir);remove(path);
    snprintf(path,sizeof path,"%s/pre15.tmp",dir);remove(path);
    assert(dpRmdir(dir)==0);
    resetEngine(&a);resetEngine(&b);
    int same=1;
    for(int at=0;at<2*SR;at+=256){
        render(&a,&p,block,256);
        render(&b,&q,other,256);
        same&=!memcmp(block,other,1024);
    }
    assert(same);
    {
        Project base,off;
        starter(&base);
        off=base;
        off.throws[0].on=0;
        for(int l=0;l<6;l++)for(int i=0;i<STEPS*2;i++)
            off.throws[0].points[l][i]=(uint8_t)(((l+5)<<4)|((i%15)+1));
        resetEngine(&a);resetEngine(&b);
        int unchanged=1;
        for(int at=0;at<2*SR;at+=256){
            render(&a,&base,block,256);
            render(&b,&off,other,256);
            unchanged&=!memcmp(block,other,1024);
        }
        assert(unchanged);
    }
    {
        Project wet,dry;
        starter(&wet);
        wet.bpm=120;wet.swing=50;wet.bars=1;
        wet.delay=wet.room=wet.morph=0;
        wet.lastEcho=0;
        memset(wet.grid,0,sizeof wet.grid);
        wet.grid[0][0]=0x1111;
        wet.throws[0].on=1;
        for(int i=0;i<STEPS*2;i++)wet.throws[0].points[0][i]=15;
        dry=wet;dry.throws[0].on=0;
        int delay=(int)(SR*45./120+.5),audible=0;
        resetEngine(&a);resetEngine(&b);
        for(int at=0;at<2*SR;at+=256){
            render(&a,&wet,block,256);
            render(&b,&dry,other,256);
            for(int j=0;j<256;j++){
                if(at+j<delay)continue;
                int d=abs(block[2*j]-other[2*j]);
                if(d>audible)audible=d;
                d=abs(block[2*j+1]-other[2*j+1]);
                if(d>audible)audible=d;
            }
        }
        assert(audible>100);
    }
    {
        Project iso,dryIso;
        starter(&iso);
        iso.bpm=120;iso.swing=50;iso.bars=1;
        iso.delay=iso.room=iso.morph=0;
        iso.lastEcho=0;iso.byLane=0;
        memset(iso.grid,0,sizeof iso.grid);
        iso.grid[0][0]=0x1111;iso.grid[0][2]=0x1111;
        for(int s=0;s<STEPS;s++)iso.bass[s]=1;
        memset(iso.vocalGrid,0,sizeof iso.vocalGrid);
        memset(iso.chop,0,sizeof iso.chop);
        iso.throws[0].on=1;
        for(int i=0;i<STEPS*2;i++)
            iso.throws[0].points[4][i]=(uint8_t)((15<<4)|9);
        dryIso=iso;dryIso.throws[0].on=0;
        resetEngine(&a);resetEngine(&b);
        int unchanged=1,peak=0;
        for(int at=0;at<2*SR;at+=256){
            render(&a,&iso,block,256);
            render(&b,&dryIso,other,256);
            unchanged&=!memcmp(block,other,1024);
            for(int j=0;j<512;j++){
                int v=abs(other[j]);
                if(v>peak)peak=v;
            }
        }
        assert(unchanged&&peak>500);
    }
    puts("PASS throw loop live recording, room overdub, DP51 roundtrip, deterministic playback and lane isolation");
}
