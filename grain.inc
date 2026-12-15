// Four overlapping windows read a half-second mono history of the chord strip.
// No allocation or trigonometry in the audio loop. Delay bounds include the
// largest octave-up read advance and the slowest half-rate read.
static void grains(Engine *e,const Project *p,int frames){
    struct GrainBus *b=&e->grains;
    struct Texture t=p->texture;
    float target=b->punch?1.f:t.wet*.01f;
    int length=1024+40*t.size;
    if(!b->gain&&!target)return;
    for(int i=0;i<frames;i++){
        float *out=e->laneBuf[3][i];
        if(b->valid<16384)b->valid++;
        b->ring[b->head]=.5f*(out[0]+out[1]);
        b->gain+=.002f*(target-b->gain);
        if(--b->clock<=0){
            struct Grain *g=&b->grain[b->slot];
            b->seed=b->seed*1664525u+1013904223u;
            int age=5300+((b->seed>>16)%76)*t.scatter;
            g->pos=(float)((b->head-age)&16383);
            g->rate=((float[]){1,2,.5f,1.498307f})[b->punch?1:t.shift];
            g->rate+=((int)(b->seed&255)-128)*t.scatter*.000001f;
            g->pan=((b->seed>>9)&127)*.011f-.7f;
            g->length=length;g->inv=1.f/length;g->age=0;
            b->slot=(b->slot+1)&3;b->clock=length/3;
        }
        b->head=(b->head+1)&16383;
        float sumL=0,sumR=0;
        for(int k=0;k<4;k++){
            struct Grain *g=&b->grain[k];
            if(g->age>=g->length)continue;
            int at=(int)g->pos;
            float f=g->pos-at;
            float x=((b->head-at)&16383)<b->valid?
                b->ring[at]+f*(b->ring[(at+1)&16383]-b->ring[at]):0;
            g->pos+=g->rate;if(g->pos>=16384)g->pos-=16384;
            float a=g->age++*g->inv;
            float w=4*a*(1-a);x*=w*w;
            sumL+=x*(1-g->pan);sumR+=x*(1+g->pan);
        }
        float dry=1-.58f*b->gain;
        out[0]=out[0]*dry+sumL*.67f*b->gain;
        out[1]=out[1]*dry+sumR*.67f*b->gain;
    }
    if(!target&&b->gain<.0001f){b->gain=0;b->valid=0;b->clock=0;}
}

void buildAnswer(Project *p,int root,int quality,int major,int variant){
    if(p->moodLocks==255||root<0||root>6||quality<0||quality>4)return;
    // Four contours. The second half answers the first with a new cadence.
    static const int move[4][8]={{0,0,3,3,0,5,1,4},{0,5,3,4,2,5,1,4},
       {0,2,1,3,0,6,5,3},{0,3,6,2,5,1,4,0}};
    int style=variant&3;
    unsigned seed=(unsigned)variant*2246822519u+root*131u+quality;
    p->mood=major?6:1;p->moodOn=1;
    for(int b=0;b<8;b++)if(!(p->moodLocks&(1<<b))){
        int d=(root+move[style][b])%7;
        if(variant>=8&&b>0&&b<7){
            seed=seed*1664525u+1013904223u;
            if(seed&0x40000000u){
                int last=(p->changes[(b-1)*16]-1)%7;
                d=(last+((int[]){2,3,4,5})[seed>>30])%7;
            }
        }
        int q=b==0?quality:b==7&&style!=3?3:b==4?2:quality;
        memset(p->changes+16*b,0,16);
        p->changes[16*b]=moodCode(d,q,!!major);
        if((variant&4)&&(b==3||b==7))p->changes[16*b+12]=moodCode((d+3)%7,1,!!major);
    }
}

static void cutVoice(Engine *e,const Project *p,int part,int step,float gain){
    Sample s=e->own[3];
    if(part<1||part>16)return;
    int j=part-1;
    int order=e->grains.holdOrder?e->grains.holdOrder-1:p->texture.order;
    if(step>=0)j=orderedPad(j,order);
    if(e->noteEvent){e->noteEvent(e->noteContext,3,60+j,96);return;}
    if(s.frames<256)return;
    for(int i=0;i<24;i++)if(e->voice[i].mixLane==3&&e->voice[i].sample.pcm==s.pcm)
        e->voice[i].gateFrames=-1;
    int from=sliceFrame(&s,j,p->texture.slices==3);
    s.frames=sliceFrame(&s,j+1,p->texture.slices==3);
    // Internal prints follow tempo like a pitched record. Imported WAVs stay native.
    float speed=p->printBpm?(float)p->bpm/p->printBpm:1.f;
    SliceFX f=p->sliceFX[j];
    if(step>=0)f=hitFX(f,p->stepFX[p->activePattern][step]);
    if(f.pitch)speed*=exp2f(f.pitch/12.f);
    Voice *v=start(e,step<0?5:3,s,speed,gain);
    if(step>=0){
        int send=p->rule[p->activePattern][3][step]>>2;
        v->stepEcho=send&&due(send,e->pass);
    }
    v->cutFirst=from;v->backwards=f.reverse;
    v->sliceSend=((float[]){0,.38f,.78f,1.28f})[f.echo];
    if(f.filter){
        float a=((float[]){0,.42f,.19f,.075f,.026f})[abs(f.filter)];
        v->sliceLow=f.filter<0?a:-((float[]){0,.025f,.07f,.16f,.36f})[f.filter];
    }
    float length=(s.frames-from)*SR/(speed*s.rate);
    if(f.gate)v->gateFrames=1+(int)(length*((float[]){1,.75f,.50f,.25f,.125f})[f.gate]);
    v->pos=from;v->mixLane=3;v->attackStep=1.f/48;
    if(f.attack)v->attackStep=1.f/fmaxf(1.f,fminf(length*.8f,SR*.001f*((int[]){0,8,20,45,90})[f.attack]));
    if(step<0)e->hitSerial[3]++;
}
// Short taps survive until the next division. A held pad retriggers.
// Only the sequencer commits notes, at exactly the same tick it plays them.
void remixPress(Engine *e,const Project *p,int pad,int stride,int write){
    if(pad<1||pad>16||e->own[3].frames<256)return;
    if(!e->playing){playCut(e,p,pad);return;}
    e->remix.pad=pad;e->remix.held=e->remix.pending=1;e->remix.pattern=p->activePattern;
    e->remix.stride=stride==2?2:1;e->remix.write=write;
}
static int remixTick(Engine *e,Project *p,int mask){
    int part=e->remix.pad;
    if(!part||e->step%e->remix.stride)return 0;
    if(!e->remix.held&&!e->remix.pending){e->remix.pad=0;return 0;}
    e->remix.pending=0;
    if(!e->remix.held)e->remix.pad=0;
    int k=p->activePattern,at=e->step,b=at/16,bit=1<<(at&15);
    if((mask&8)||e->remix.pattern!=k||e->own[3].frames<256||
       (p->texture.slices!=1&&p->texture.slices!=3)||(p->useFactory&8))return 0;
    if(e->remix.write){
        if(e->trackIndex||e->stage.mode||(p->lock&8)||(p->composer[k].pinned[b][3]&bit))return 0;
        p->grid[b][3]|=bit;p->accent[b][3]&=~bit;
        p->stepFX[k][at]=0;p->cuts[k][at]=part;p->chop[3][at]=0;
        p->shape[k][3][at]=(StepShape){0};p->rule[k][3][at]=0;
        e->remix.edits++;
    }
    e->remix.last=part;
    cutVoice(e,p,part,at,.24f*3.1f);
    e->hitSerial[3]++;
    return 1;
}
void hearStep(Engine *e,const Project *p,int at){
    if(at<0||at>=16*p->bars||hitPad(p,at)<0)return;
    cutVoice(e,p,p->cuts[p->activePattern][at],at,.744f);
    e->hitSerial[3]++;
}
void playCut(Engine *e,const Project *p,int cut){cutVoice(e,p,cut,-1,.7f);}

static void acidReply(Engine *e,const Project *p,int overlay){
    int j=e->step&15,mode=p->texture.acid;
    if(!(((unsigned[]){0,0x4444,0x9292,0x5a4a})[mode]&(1u<<j)))return;
    int code=overlay?moodAt(p,e->moodBar,j):1;
    int degree=(code?code-1:0)%7+(j>=12?4:j>=7?2:0);
    int note=48+p->key+moodTone(degree,code>35);
    while(note>68)note-=12;
    if(e->noteEvent){e->noteEvent(e->noteContext,2,note,64);return;}
    Voice *v=start(e,2,studioBank[10][2],exp2f((note-36)/12.f),.21f);
    v->mixLane=2;v->acid=1;v->acidEnv=(j&2)?1.28f:.82f;
    v->gateFrames=SR*10/p->bpm;e->hitSerial[2]++;
}
