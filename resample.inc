// Caller serializes producer and short reader copies. Never rewind head:
// even if transport restarts, a pending writer can detect overwritten audio.
void rememberMix(MixHistory *h,const int16_t *out,int frames,int edge,int bpm){
    if(!bpm||h->bpm!=bpm)h->marks=0;
    h->bpm=bpm;
    if(!bpm)return;
    if(edge>=0&&edge<frames){
        memmove(h->edge+1,h->edge,4*sizeof *h->edge);
        h->edge[0]=h->head+edge;
        if(h->marks<5)h->marks++;
    }
    int pos=h->head%HISTORY_FRAMES,n=HISTORY_FRAMES-pos;
    if(n>frames)n=frames;
    memcpy(h->pcm+2*pos,out,4*n);
    if(n<frames)memcpy(h->pcm,out+2*n,4*(frames-n));
    h->head+=frames;
}
LiveRange lastMix(const MixHistory *h,int bars){
    if((bars==1||bars==2||bars==4)&&h->marks>bars&&h->bpm){
        uint64_t len=h->edge[0]-h->edge[bars];
        double exact=SR*240.0*bars/h->bpm;
        if(len<=8*SR&&len+1>=exact&&len<=exact+1&&h->head-h->edge[bars]<=HISTORY_FRAMES)
            return (LiveRange){h->edge[bars],(int)len,h->bpm};
    }
    return (LiveRange){0};
}
int copyMix(const MixHistory *h,LiveRange r,int offset,int count,int16_t *dst){
    if(offset<0||count<=0||offset>r.frames-count||r.first+r.frames>h->head||
       h->head-(r.first+offset)>HISTORY_FRAMES)return 0;
    int pos=(r.first+offset)%HISTORY_FRAMES,n=HISTORY_FRAMES-pos;
    if(n>count)n=count;
    memcpy(dst,h->pcm+2*pos,4*n);
    if(n<count)memcpy(dst+2*n,h->pcm,4*(count-n));
    return 1;
}
int saveMix(const char *dir,LiveRange r,int16_t *pcm,Sample *out,char name[48]){
    if(!pcm||out->pcm||r.frames<128||r.frames>8*SR)return 0;
    int i=0;
    while(i<2*r.frames&&abs(pcm[i])<8)i++;
    if(i==2*r.frames||!wav(dir,"Live",NULL,r.bpm,pcm,r.frames,2,name))return 0;
    *out=(Sample){pcm,r.frames,SR,2,0,0,NULL,{0},0};findAttacks(out);
    return 1;
}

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
        for(int k=0;k<4;k++)p.heads[k].on=0;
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
    *out=(Sample){pcm,frames,SR,2,0,0,NULL,{0},0};findAttacks(out);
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
    p->printBpm=p->bpm;memset(p->sliceFX,0,sizeof p->sliceFX);memset(p->stepFX,0,sizeof p->stepFX);
    p->useFactory&=~8;editPatch(p,1)->on=0;p->mute&=~8;
    if(source==PRINT_MIX||source==PRINT_DRUMS)p->mute|=3;
    if(source==PRINT_MIX||source==PRINT_MUSIC)p->mute|=4;
    if(source==PRINT_MIX){
        p->mute|=16;p->air.on=p->drone=p->phraseInk.on=0;
        for(int k=0;k<4;k++)p->heads[k].on=0;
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
