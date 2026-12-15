// Offline only. The renderer hands the sampler one ordinary mono WAV.
enum { VOC_BANDS=20, VOC_LEN=SR/2 };
typedef struct {float b,a1,a2,x1,x2,y1,y2;} VocFilter;
static VocFilter vocFilter(float hz){
    float w=6.2831853f*hz/SR,a=sinf(w)*.112f;
    return (VocFilter){.b=a/(1+a),.a1=2*cosf(w)/(1+a),.a2=(a-1)/(1+a)};
}
static inline float bandSample(VocFilter *f,float x){
    float y=f->b*(x-f->x2)+f->a1*f->y1+f->a2*f->y2;
    f->x2=f->x1;f->x1=x;f->y2=f->y1;f->y1=y;
    return y;
}
static inline float vocInput(const Sample *s,int i){
    const int16_t *x=s->pcm+i*s->channels;
    // Speech channel two holds breath noise, not a stereo microphone.
    return s->channels==1||s->words?x[0]/32768.f:(x[0]+x[1])/65536.f;
}
typedef struct {int a,b;} VocRange;
static int vocRanges(const Sample *s,VocRange *r){
    int count=0;
    if(s->words&&s->words->count){
        for(int j=0;j<s->words->count;j++){
            WordSpan w=s->words->span[j];
            if(w.start<0||w.end>s->frames||w.start>=w.end)return 0;
            // Keep adjacent words together when there are more than 16.
            int k=s->words->count>16?j*16/s->words->count:j;
            if(k==count){r[count++]=(VocRange){w.start,w.end};}
            else r[k].b=w.end;
        }
        return count;
    }
    // Find syllable breaks near the energy floor in 5 ms windows.
    int hop=s->rate/200,windows=(s->frames+hop-1)/hop;
    if(windows>1700)return 0;
    float energy[1700]={0},peak=0;
    for(int i=0;i<s->frames;i++)energy[i/hop]+=fabsf(vocInput(s,i));
    for(int i=0;i<windows;i++)peak=fmaxf(peak,energy[i]);
    if(peak<.001f*hop)return 0;
    int first=-1,last=0;
    for(int i=0;i<=windows;i++){
        if(i<windows&&energy[i]>.067f*peak){
            if(first<0)first=i;
            last=i;
        }
        if(first<0||(i<windows&&i-last<9&&i-first<92))continue;
        if(last-first>=3){
            int a=(first>3?first-3:0)*hop,b=(last+5)*hop;
            if(b>s->frames)b=s->frames;
            if(count<16)r[count++]=(VocRange){a,b};
            else r[15].b=b;
        }
        first=-1;
    }
    return count;
}
static inline float vocSaw(float *phase,float step){
    *phase+=step;if(*phase>=1)*phase-=1;
    float t=*phase,x=2*t-1;
    if(t<step){float u=t/step-1;x+=u*u;}
    else if(t>1-step){float u=(t-1)/step+1;x-=u*u;}
    return x;
}
static void vocPad(const Sample *s,VocRange r,int note,int style,int wet,float *out){
    VocFilter analysis[VOC_BANDS],synthBand[VOC_BANDS];
    float env[VOC_BANDS]={0},boost[VOC_BANDS];
    for(int i=0;i<VOC_BANDS;i++){
        float hz=110*powf(1.25f,i);
        analysis[i]=synthBand[i]=vocFilter(hz);
        boost[i]=powf(hz/380.f,.70f);
    }
    float base=440*exp2f((note-69)/12.f)/SR;
    float speed=fmaxf((float)s->rate/SR,(float)(r.b-r.a)/(VOC_LEN-400));
    float phase=.1f,second=.39f,third=.8f,low=0,old=0,glide=.055f;
    unsigned seed=97;
    float mix=wet*.01f;
    for(int i=0;i<VOC_LEN;i++){
        float pos=i*speed;
        int at=r.a+(int)pos;
        float x=0;
        if(at<r.b){
            x=vocInput(s,at);
            if(at+1<r.b)x+=(pos-(int)pos)*(vocInput(s,at+1)-x);
        }else if(at-r.b>speed*2500){memset(out+i,0,(VOC_LEN-i)*sizeof(float));break;}
        float bright=x-.72f*old;old=x;low+=.51f*(x-low);
        glide*=.9981f;
        float delta=base*(1-glide);
        float carrier=vocSaw(&phase,delta)+.44f*vocSaw(&second,delta*1.009f);
        carrier+=.53f*vocSaw(&third,delta*(style==2?1.4983f:.5f));
        seed=1664525u*seed+1013904223u;
        carrier+=.10f*((int)(seed>>16)-32768)/32768.f;
        float y=0;
        for(int h=0;h<VOC_BANDS;h++){
            float a=fabsf(bandSample(&analysis[h],bright));
            env[h]+=(a-env[h])*(a>env[h]?.018f:.00155f);
            y+=bandSample(&synthBand[h],carrier)*env[h]*boost[h];
        }
        float v=(1-.86f*mix)*x+mix*(2.25f*y+.53f*(x-low));
        out[i]=v*fminf(1,fminf(i/72.f,(VOC_LEN-i-1)/380.f));
    }
}
int vocode(const Sample *s,int key,int major,int style,int wet,Sample *out,int *pieces){
    if(!out||out->pcm||!s||!s->pcm||!pieces||s->rate<4000||s->rate>96000||
       s->frames<32||(s->channels!=1&&s->channels!=2)||(!s->words&&s->frames>8*s->rate)||
       (unsigned)key>11||(unsigned)wet>100||(unsigned)style>2)return 0;
    VocRange r[16];int count=vocRanges(s,r);
    if(!count)return 0;
    int16_t *pcm=malloc(16*VOC_LEN*sizeof(*pcm));
    float *pad=malloc(VOC_LEN*sizeof(float));
    if(!pad||!pcm){free(pad);free(pcm);return 0;}
    static const int contour[16]={2,1,0,6,0,4,2,4,2,0,6,0,4,3,2,0};
    static const int scales[2][7]={{0,2,3,5,7,8,10},{0,2,4,5,7,9,11}};
    int audible=0;
    for(int j=0;j<16;j++){
        int d=contour[j],n=60+key+scales[!!major][d]-(key>6?12:0)-(d==6||j==5?12:0);
        if(style==1)n-=12;
        vocPad(s,r[j%count],n,style,wet,pad);
        float peak=0;
        for(int i=0;i<VOC_LEN;i++)peak=fmaxf(peak,fabsf(pad[i]));
        if(peak>.001f)audible++;
        float gain=fminf(55,.99f/fmaxf(.0001f,peak));
        for(int i=0;i<VOC_LEN;i++)pcm[j*VOC_LEN+i]=(int16_t)(29600*tanhf(pad[i]*gain*1.44f));
    }
    free(pad);
    if(!audible){free(pcm);return 0;}
    *pieces=count;*out=(Sample){.pcm=pcm,.frames=16*VOC_LEN,.rate=SR,.channels=1};
    findAttacks(out);return 1;
}
int saveVocoder(const char *dir,const Sample *s,char name[48]){
    return s&&s->pcm&&s->frames==16*VOC_LEN&&s->channels==1&&s->rate==SR&&
        wav(dir,"Vocode",NULL,0,s->pcm,s->frames,1,name);
}
void useVocoder(Project *p,const char *name){
    int k=p->activePattern;
    uint32_t edits[4][STEPS];
    memcpy(edits,p->stepFX,sizeof edits);
    usePrint(p,name,0,PRINT_CHORD,2);
    for(int i=0;i<4;i++)if(i!=k)memcpy(p->stepFX[i],edits[i],sizeof edits[i]);
    p->printBpm=0;
    p->mute|=16; // Leave the original voice available without doubling the chops.
    for(int b=0;b<p->bars;b++){
        static const int steps[]={0,3,6,10,12};
        p->grid[b][3]=0;
        memset(p->cuts[k]+16*b,0,16);
        for(int i=0;i<5;i++){
            int t=steps[i],j=16*b+t;
            p->grid[b][3]|=1u<<t;
            p->cuts[k][j]=1+(b*5+i)%16;
        }
    }
}
