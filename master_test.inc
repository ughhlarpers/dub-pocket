static double roomEnergy(const Engine *e){
    double sum=0;
    for(int i=0;i<1949;i++)sum+=e->roomA[i]*e->roomA[i];
    for(int i=0;i<2659;i++)sum+=e->roomB[i]*e->roomB[i];
    for(int i=0;i<3163;i++)sum+=e->roomC[i]*e->roomC[i];
    for(int i=0;i<1151;i++)sum+=e->output.tank[i]*e->output.tank[i];
    return sum;
}
static void checkMaster(void){
    Project p,q;starter(&p);startHeads(&p);
    for(int i=0;i<4;i++)p.heads[i].tone=8+i;
    p.master=(Master){.on=1,.shimmer=90,.glue=75,.eq={2,-2,3},.width=37,.trim=4};
    assert(saveProject(".",&p)&&readProject(".",&q)&&!memcmp(&p,&q,sizeof p));
    remove("session0.dp");remove("session1.dp");
    resetEngine(&a);resetEngine(&b);q.master.on=0;
    run(&a,&p,SR*3);run(&b,&q,SR*3);
    render(&a,&p,block,256);render(&b,&q,other,256);
    assert(memcmp(block,other,1024)&&!memcmp(a.roomA,b.roomA,sizeof a.roomA));
    assert(a.output.shine>.89f&&a.output.reduction>0);
    p.master.freeze=1;run(&a,&p,4096);
    double before=roomEnergy(&a);
    assert(a.output.hold==1&&before>.00001);
    p.mute=31;
    for(int i=0;i<4;i++)p.heads[i].on=0;
    run(&a,&p,SR*32);
    double after=roomEnergy(&a);
    assert(fabs(after-before)<before*.001);
    p.master.freeze=0;run(&a,&p,SR*4);
    assert(!a.output.hold&&roomEnergy(&a)<before*.001);
    p.master=(Master){.on=1,.glue=100,.eq={6,6,6},.width=50,.trim=9};
    p.mute=0;run(&a,&p,SR);
    for(int i=0;i<256;i++){
        render(&a,&p,block,256);
        for(int j=0;j<512;j++)assert(abs(block[j])<26200);
    }
    starter(&p);startHeads(&p);
    resetEngine(&a);
    p.ambience.held[0]=1;
    p.heads[0].tone=8;p.heads[0].speed=0;
    memset(p.heads[0].notes,3,16);p.heads[0].notes[0]=0;
    p.ambience.replay[0]=1;a.shineWrite=1;a.shineInput=78;
    run(&a,&p,SR/3);
    assert(a.heads[0].frozen&&a.heads[0].slot==1);
    float level=a.heads[0].pair[1].decay;
    for(int j=0;j<8;j++)assert(p.ambience.sweep[0][j]==78);
    a.shineWrite=0;
    run(&a,&p,SR*3);
    assert(a.heads[0].pair[1].decay==level&&a.heads[0].slot==1);
    assert(a.heads[1].pair[1].decay>0);
    p.ambience.held[0]=0;run(&a,&p,SR/12);
    assert(!a.heads[0].frozen&&a.heads[0].pair[1].decay<level);
    p.ambience.held[0]=15;p.ambience.tape=13;p.swing=61;
    for(int j=0;j<256;j++)p.ambience.sweep[0][j]=j%101;
    assert(saveProject(".",&p)&&readProject(".",&q)&&!memcmp(&p,&q,sizeof p));
    remove("session0.dp");remove("session1.dp");
    resetEngine(&a);resetEngine(&b);
    run(&a,&p,SR*5);run(&b,&q,SR*5);
    render(&a,&p,block,256);render(&b,&q,other,256);
    assert(!memcmp(block,other,1024)&&a.output.shine>.001f);
    switchPattern(&p,1);run(&a,&p,SR);
    assert(!a.heads[0].frozen&&a.output.shine<.001f);
    puts("PASS per-part freeze, silent start, independent shimmer punch and saved replay");
    puts("PASS four acoustic patches, master bypass and ceiling, lossless room hold and release");
}
