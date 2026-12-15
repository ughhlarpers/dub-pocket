static void checkVocoder(void){
    static int16_t pcm[8*SR];
    Sample source={.pcm=pcm,.frames=8*SR,.rate=SR,.channels=1},out={0};
    int n=0;char file[48];
    assert(!vocode(&source,0,0,0,70,&out,&n)&&!out.pcm);
    source.frames++;
    assert(!vocode(&source,0,0,0,70,&out,&n));source.frames--;
    for(int i=0;i<SR/4;i++){
        pcm[SR/3+i]=(int16_t)(11900*sin(i*.057));
        pcm[7*SR+i]=(int16_t)(10500*sin(i*.087));
    }
    assert(vocode(&source,11,0,1,80,&out,&n)&&n==2);
    assert(out.frames==8*SR&&out.channels==1&&out.rate==SR);
    for(int j=0;j<16;j++){
        int a0=out.frames*j/16,z=out.frames*(j+1)/16;
        assert(!out.pcm[a0]&&!out.pcm[z-1]);
        int loud=0;for(int i=a0;i<z;i++)if(abs(out.pcm[i])>500)loud++;
        assert(loud>100);
    }
    assert(saveVocoder("sendtest",&out,file));
    char path[120];snprintf(path,sizeof path,"sendtest/%s",file);
    Sample disk={0};assert(loadWav(path,&disk)&&disk.frames==out.frames&&!memcmp(disk.pcm,out.pcm,2*out.frames));
    Project x;starter(&x);x.bars=4;useVocoder(&x,file);
    assert(x.texture.slices==1&&(x.mute&16)&&!x.printBpm&&x.cuts[0][0]==1);
    assert(saveProject("sendtest",&x)&&readProject("sendtest",&x)&&!strcmp(x.file[3],file));
    resetEngine(&a);previewVocoder(&a,out,15);assert(a.voice[0].pos==15*SR/2);
    free((void*)disk.pcm);free((void*)out.pcm);out=(Sample){0};
    WordMap *m=calloc(1,sizeof(*m)+sizeof(WordSpan));assert(m);
    m->count=1;m->span[0]=(WordSpan){SR/3,SR/3+SR/4,"hold"};source.words=m;
    assert(vocode(&source,0,1,2,100,&out,&n)&&n==1);
    assert(memcmp(out.pcm,out.pcm+SR/2,SR));
    free((void*)out.pcm);out=(Sample){0};
    m->span[0].end=source.frames+1;assert(!vocode(&source,0,0,0,70,&out,&n));
    free(m);
    puts("PASS vocoder speech ranges, mic pauses, silence, eight-second pads, key contour and WAV recall");
}
