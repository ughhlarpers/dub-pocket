static int stemAudio(const char *path,long pcmBytes,int expect){
    FILE *f=fopen(path,"rb");assert(f);
    assert(!fseek(f,0,SEEK_END));assert(ftell(f)==44+pcmBytes);
    assert(!fseek(f,44,SEEK_SET));
    int16_t pcm[512];int sound=0;size_t count;
    while((count=fread(pcm,2,512,f))!=0)
        for(size_t i=0;i<count;i++)if(pcm[i])sound=1;
    assert(!ferror(f));fclose(f);
    return expect<0||(expect?sound:!sound);
}
static int stemSame(const char *a,const char *b){
    FILE *x=fopen(a,"rb"),*y=fopen(b,"rb");assert(x&&y);
    unsigned char ax[4096],by[4096];int same=1;
    for(;;){
        size_t nx=fread(ax,1,sizeof(ax),x),ny=fread(by,1,sizeof(by),y);
        if(nx!=ny||memcmp(ax,by,nx)){same=0;break;}
        if(!nx){same=!ferror(x)&&!ferror(y);break;}
    }
    fclose(x);fclose(y);return same;
}
static void checkStemExports(void){
    static const char *const files[5]={
        "01-Kick-00001.wav","02-Percussion-00001.wav","03-Bass-00001.wav",
        "04-Chords-00001.wav","05-Voice-00001.wav"
    };
    Project p,before;Sample silent[5]={{0}};char first[48],second[48];
    starter(&p);p.bpm=137;p.swing=63;p.feel=2;p.bars=1;
    p.sectionCount=1;p.sections[0]=(Section){0,1,0,4}; // section-muted bass
    p.mute=2;before=p;                                  // project-muted percussion
    assert(exportStems(".",p,silent,first,NULL,NULL));
    assert(!memcmp(&p,&before,sizeof(p)));              // caller state untouched
    assert(exportStems(".",p,silent,second,NULL,NULL));
    assert(strcmp(first,second));                       // no overwritten folder
    long frames=(long)lround(SR*240.0*trackBars(&p)/p.bpm)+TAIL;
    for(int lane=0;lane<5;lane++){
        char a[320],b[320];
        snprintf(a,sizeof(a),"%s/%s",first,files[lane]);
        snprintf(b,sizeof(b),"%s/%s",second,files[lane]);
        int expect=lane==1||lane==2?0:lane==0||lane==3?1:-1;
        assert(stemAudio(a,frames*4L,expect));           // exact length and mutes
        assert(stemSame(a,b));                           // deterministic feel/alignment
    }
    for(int lane=0;lane<5;lane++){
        char path[320];
        snprintf(path,sizeof(path),"%s/%s",first,files[lane]);remove(path);
        snprintf(path,sizeof(path),"%s/%s",second,files[lane]);remove(path);
    }
    assert(!dpRmdir(first)&&!dpRmdir(second));
    puts("PASS five aligned deterministic stems, mutes, isolation and unique folders");
}
