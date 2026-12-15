// Render a snapshot, never the live engine. The returned PCM goes directly
// into the sampler. The WAV is its backing store for save, undo and packs.
int printLoop(const char *dir,Project p,const Sample own[5],int source,int bars,
              Sample *out,char name[48],RenderProgress progress,void *context){
    if(!p.bpm||!out||out->pcm||source<0||source>PRINT_MIX||
       (bars!=1&&bars!=2&&bars!=4)||240*bars>8*p.bpm)return 0;
    int frames=(int)lround(SR*240.0*bars/p.bpm);
    if(source!=PRINT_MIX){
        p.mute=source==PRINT_CHORD?23:source==PRINT_DRUMS?28:19;
        p.air.on=p.drone=p.phraseInk.on=0;
        memset(&p.nature,0,sizeof p.nature);
    }
    Engine *e=calloc(1,sizeof *e);
    int16_t *pcm=malloc((size_t)frames*4);
    if(!e||!pcm){free(e);free(pcm);return 0;}
    resetEngine(e);memcpy(e->own,own,sizeof e->own);
    int peak=0;
    for(int at=0;at<frames;){
        int n=frames-at;if(n>1024)n=1024;
        if(progress&&!progress(context,at,frames)){free(e);free(pcm);return 0;}
        render(e,&p,pcm+2*at,n);
        for(int i=2*at;i<2*(at+n);i++)if(abs(pcm[i])>peak)peak=abs(pcm[i]);
        at+=n;
    }
    free(e);
    if(peak<8){free(pcm);return 0;}
    for(int i=0;i<64;i++)for(int c=0;c<2;c++){
        pcm[i*2+c]=(int16_t)(pcm[i*2+c]*i/64);
        int end=(frames-i-1)*2+c;pcm[end]=(int16_t)(pcm[end]*i/64);
    }
    if(!wav(dir,"Print",NULL,p.bpm,pcm,frames,2,name)){free(pcm);return 0;}
    *out=(Sample){pcm,frames,SR,2,0,0,NULL};
    return 1;
}

void layerPrint(Project *p,const char *name,int tempo,int bars){
    snprintf(p->vocalFile,PATHLEN,"%s",name);
    p->layerBpm=tempo;p->lastEcho=p->clipEchoStart=p->clipEchoEnd=0;
    p->mute&=~16;
    for(int b=0;b<4;b++)p->vocalGrid[b]=b%bars==0?1:0;
}

void usePrint(Project *p,const char *name,int pad,int source,int bars){
    int k=p->activePattern;
    snprintf(p->file[3],PATHLEN,"%s",name);
    p->printBpm=p->bpm;
    p->useFactory&=~8;p->synth[1].on=0;p->mute&=~8;
    if(source==PRINT_MIX||source==PRINT_DRUMS)p->mute|=3;
    if(source==PRINT_MIX||source==PRINT_MUSIC)p->mute|=4;
    if(source==PRINT_MIX){
        p->mute|=16;p->air.on=p->drone=p->phraseInk.on=0;
        p->nature.texture=p->nature.repeat=0;
    }
    p->texture.slices=pad?2:1;p->texture.order=p->texture.arp=0;
    p->texture.wet=pad?46:0;p->texture.shift=0;
    p->texture.size=76;p->texture.scatter=54;
    memset(p->cuts[k],0,sizeof p->cuts[k]);
    memset(p->keys[k],0,sizeof p->keys[k]);
    memset(p->chop[3],0,sizeof p->chop[3]);
    memset(p->shape[k][3],0,sizeof p->shape[k][3]);
    memset(p->rule[k][3],0,sizeof p->rule[k][3]);
    for(int b=0;b<p->bars;b++){
        p->grid[b][3]=p->accent[b][3]=0;
        int stride=pad?16:bars;
        for(int j=0;j<16;j+=stride){
            int at=b*16+j;
            p->grid[b][3]|=1u<<j;
            p->cuts[k][at]=1+(at/bars)%16;
        }
    }
}
