static void checkSirenTails(void){
    Project p;starter(&p);p.morph=0;p.delay=p.room=0;
    resetEngine(&a);a.playing=0;fireSiren(&a,0);
    run(&a,&p,SR*10-SR/2);
    int peak=0;
    for(int i=0;i<SR/2;){
        int n=SR/2-i;if(n>128)n=128;
        render(&a,&p,block,n);
        if(i+n>SR/2-128){
            int first=SR/2-128-i;
            if(first<0)first=0; // The last block can be shorter than 128 frames.
            for(int j=2*first;j<2*n;j++){
                int sample=block[j],level=sample<0?-sample:sample;
                if(level>peak)peak=level;
            }
        }
        i+=n;
    }
    assert(!a.sirenLeft&&!a.sirenTime);
    assert(peak<8);
    puts("PASS siren private feedback fades before lifetime cutoff");
}
