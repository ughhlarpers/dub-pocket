static void checkVideo(void){
    Project p,q;starter(&p);startHeads(&p);switchPattern(&p,2);
    p.bpm=120;p.swing=50;p.room=100;
    for(int k=0;k<4;k++){
        p.video[k]=(Video){.on=k==2};
        for(int j=0;j<5;j++)p.video[k].amount[j]=k==2?11+j*21:(k*17+j*9)%101;
    }
    remove("session0.dp");remove("session1.dp");
    assert(saveProject(".",&p)&&readProject(".",&q));
    assert(q.activePattern==2&&!memcmp(p.video,q.video,sizeof p.video));
    char magic[4];FILE *f=fopen("session0.dp","rb");
    assert(f&&fread(magic,1,4,f)==4&&!memcmp(magic,"DP52",4));fclose(f);
    remove("session0.dp");remove("session1.dp");
    resetEngine(&a);resetEngine(&b);
    int same=1;
    for(int at=0;at<SR*3;at+=256){
        render(&a,&p,block,256);render(&b,&q,other,256);
        same&=!memcmp(block,other,1024);
    }
    assert(same);
    q=p;q.video[q.activePattern].on=0;
    resetEngine(&a);resetEngine(&b);
    int diff=0;
    for(int at=0;at<SR*3;at+=256){
        render(&a,&p,block,256);render(&b,&q,other,256);
        diff|=memcmp(block,other,1024)!=0;
    }
    assert(diff);
    for(int i=0;i<5;i++){
        p.video[p.activePattern]=(Video){.on=1};
        p.video[p.activePattern].amount[i]=100;
        resetEngine(&a);resetEngine(&b);
        int effect=0;
        for(int at=0;at<SR*3;at+=256){
            render(&a,&p,block,256);render(&b,&q,other,256);
            effect|=memcmp(block,other,1024)!=0;
        }
        assert(effect);
    }
    resetEngine(&a);
    p.video[2]=(Video){{100,100,100,100,100},1};
    p.master.on=0;
    for(int i=0;i<4;i++)p.heads[i].level=100;
    for(int j=0;j<5;j++)p.level[j]=100;
    for(int n=0;n<1400;n++){
        render(&a,&p,block,255);
        for(int j=0;j<510;j++)assert(abs(block[j])<31000);
    }
    assert(a.film.age==32768);
    a.film.guard=1;
    run(&a,&p,SR/4);assert(a.film.thinning==1);
    a.film.guard=0;
    run(&a,&p,SR/4);assert(!a.film.thinning);
    puts("PASS live cloud guard fades in and restores full overlap");
    p.video[2].on=0;run(&a,&p,SR);
    assert(!a.film.age&&!a.film.active&&!a.film.smooth[0]&&!a.film.grain[2].speed);
    puts("PASS VHS full drive, odd buffers and ring wrap, clean bypass");
    puts("PASS VHS loopback DP52, bypass, active-pattern indexing, five sliders and deterministic engines");
}
