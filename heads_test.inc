static void checkHeads(void){
    Project p,q;starter(&p);startHeads(&p);p.bpm=120;p.swing=50;p.mute=31;
    assert(hasAir(&p)&&patternPasses(&p)*p.bars>=32);
    p.heads[3].direction=3;
    assert(saveProject(".",&p)&&readProject(".",&q));
    assert(!memcmp(q.heads,p.heads,sizeof p.heads));
    remove("session0.dp");remove("session1.dp");
    resetEngine(&a);resetEngine(&b);
    int moving=0,stereo=0;
    for(int i=0;i<112;i++){
        int frames=((i+1)*SR+7)/8-(i*SR+7)/8;
        while(frames){
            int n=frames>256?256:frames;
            render(&a,&p,block,n);render(&b,&q,other,n);
            assert(!memcmp(block,other,n*4));
            for(int j=0;j<n;j++)stereo+=block[2*j]!=block[2*j+1];
            frames-=n;
        }
        int t=(i/8)%16;
        assert(a.heads[0].cell==(t<=8?t:16-t));
        assert(a.heads[1].cell==(i/2)%13);
        assert(a.heads[2].cell==6-(i/16)%7);
        assert(a.heads[3].cell>=0&&a.heads[3].cell<11);
        if(a.heads[3].cell)moving++;
    }
    assert(stereo>10000&&moving);
    for(int i=0;i<4;i++){
        Playhead *h=&p.heads[i];
        h->length=1;h->speed=0;h->notes[0]=8;h->level=100;
        h->tone=4+i;
    }
    run(&a,&p,SR*2);
    for(int k=0;k<4;k++){
        assert(a.heads[k].pair[0].decay>0&&a.heads[k].pair[1].decay>0);
        p.heads[k].patterns=2;
    }
    run(&a,&p,SR);render(&a,&p,block,512);
    for(int i=0;i<4;i++)assert(!a.heads[i].gain);
    puts("PASS independent playheads, bounce, reverse, wander, save, stereo, eight voices and pattern masks");
}