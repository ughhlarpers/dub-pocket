#include "audio.h"
#include "livevox.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "bank.inc"
#include "mood.inc"
#include "waves.h"
#include "oscillator.inc"

const char *timbreName(int bank,int lane){
    static const char *const names[11][4]={
        {"Club thud","Palm clap","Drawbar sub","Loft organ"},
        {"Two-step kick","Wood rim","Reed bass","Glass mallet"},
        {"Tape kick","Gated snare","Chorus bass","Cassette EP"},
        {"Pillow kick","Rain metal","Slow tide","Fog strings"},
        {"Deep 08","Tight hat","Round sub","Velvet keys"},
        {"Punch 09","Open hat","Acid drive","Warehouse stab"},
        {"Skin drum","Scraper","Plucked wood","Reed organ"},
        {"Piston kick","Chrome hat","Stack sub","Gospel organ"},
        {"Felt kick","Studio clap","FM rubber","Suitcase EP"},
        {"Cloud kick","Silk wash","Slow chorus","Aurora pad"},
        {"Clip kick","Tick rim","Square acid","Switch stab"}
    };
    static const char *const drums[2][8]={
        {"House punch","Tech rumble","Trance snap","Garage sub","Warehouse","Deep sub","House drive","UK punch"},
        {"Closed hat","Open metal","Shaker","Ride ping","Steel tick","Air hat","House hat","UK shuffle"}};
    if(bank>=12&&bank<=19&&lane>=0&&lane<2)return drums[lane][bank-12];
    if(bank==12&&lane>=2&&lane<=3)return lane==2?"Round analog":"Warm tine";
    return bank>=1&&bank<=11&&lane>=0&&lane<4?names[bank-1][lane]:"Original";
}
static const uint8_t starterMutes[]={28,0,5,0};
void arrangeDefaults(Project *p){
    memset(p->muteSteps,0,sizeof p->muteSteps);memset(p->songFX,0,sizeof p->songFX);
    p->sectionCount=4;
    for(int i=0;i<4;i++)p->sections[i]=(Section){p->activePattern,2,i==2?2:0,starterMutes[i]};
    memset(p->level,100,5);memset(p->pan,50,5);
}
int trackBars(const Project *p){
    int bars=0;
    for(int i=0;i<p->sectionCount;i++)bars+=p->sections[i].bars;
    return bars;
}
void starter(Project *p){
    memset(p,0,sizeof(*p));
    arrangeDefaults(p);p->bassMode=BASS_SINGLE;p->squelch=2;p->patternMask=1;strcpy(p->songName,"Deep Press");
    memset(p->breathCurve,25,sizeof(p->breathCurve));p->echoWord=LAST_WORD;p->feedback=53;p->breath=25;p->bars=2; p->bpm=126; p->swing=55; p->filter=82; p->delay=32; p->room=30;
    for(int b=0;b<4;b++){
        p->grid[b][0]=0x1111; p->grid[b][1]=b%2?0xc444:0x4444;
        p->grid[b][2]=b%2?0x4921:0x4125; p->grid[b][3]=b%2?0x2040:0x0408;
    }
    strcpy(p->phrase,"Under the surface.");p->root[2]=36; p->root[3]=60; memset(p->motion,82,STEPS);
}
static void storePattern(const Project *p,Pattern *out){
    memcpy(out->grid,p->grid,sizeof(out->grid));memcpy(out->accent,p->accent,sizeof(out->accent));
    memcpy(out->chop,p->chop,sizeof(out->chop));memcpy(out->bass,p->bass,sizeof(out->bass));
    memcpy(out->vocalGrid,p->vocalGrid,sizeof(out->vocalGrid));out->bars=p->bars;out->chord=p->chord;
}
void switchPattern(Project *p,int target){
    if(target==p->activePattern)return;
    storePattern(p,&p->patterns[p->activePattern]);
    Pattern *from=&p->patterns[target];
    if(!(p->patternMask&(1<<target))){memcpy(p->detail[target],p->detail[p->activePattern],sizeof p->detail[0]);memcpy(p->sound[target],p->sound[p->activePattern],sizeof p->sound[0]);memcpy(p->stepFX[target],p->stepFX[p->activePattern],sizeof p->stepFX[0]);memcpy(p->cuts[target],p->cuts[p->activePattern],STEPS);memcpy(p->shape[target],p->shape[p->activePattern],sizeof(p->shape[0]));memcpy(p->rule[target],p->rule[p->activePattern],sizeof(p->rule[0]));p->composer[target]=p->composer[p->activePattern];memcpy(p->keys[target],p->keys[p->activePattern],STEPS);memcpy(p->bassStyle[target],p->bassStyle[p->activePattern],STEPS);memcpy(p->percHit[target],p->percHit[p->activePattern],STEPS);*from=p->patterns[p->activePattern];p->patternMask|=1<<target;}
    memcpy(p->grid,from->grid,sizeof(from->grid));memcpy(p->accent,from->accent,sizeof(from->accent));
    memcpy(p->chop,from->chop,sizeof(from->chop));memcpy(p->bass,from->bass,sizeof(from->bass));
    memcpy(p->vocalGrid,from->vocalGrid,sizeof(from->vocalGrid));p->bars=from->bars;p->chord=from->chord;p->activePattern=target;
}
void stopTrack(Engine *e,Project *p){
    if(!e->trackIndex)return;
    switchPattern(p,e->homePattern);
    e->liveNow=e->liveNext=0;
    e->callWrite=0;e->callOwner=0;
    e->songWrite=0;e->loopPart=e->nextPart=0;e->trackIndex=0;e->playing=0;e->pending=0;e->step=-1;e->remaining=0;
}
void startTrack(Engine *e,Project *p){
    stopTrack(e,p);
    Sample own[5];memcpy(own,e->own,sizeof(own));
    resetEngine(e);memcpy(e->own,own,sizeof(own));
    e->homePattern=p->activePattern;e->trackIndex=1;
    switchPattern(p,p->sections[0].pattern);
}
void enterStage(Engine *e,Project *p){
    if(e->stage.mode)return;
    queueLive(e,p,0);
    stopTrack(e,p);
    Stage *s=&e->stage;*s=(Stage){0};s->origin=p->activePattern;
    s->current.pattern=s->next.pattern=p->activePattern;s->mode=STAGE_JAM;
    s->current.mutes=s->next.mutes=p->mute;
    e->queuedPattern=0;
}
void leaveStage(Engine *e,Project *p){
    if(!e->stage.mode)return;
    switchPattern(p,e->stage.origin);
    e->callWrite=e->callOwner=e->callEnd=0;
    e->stage=(Stage){0};e->playing=0;e->pending=0;e->step=-1;e->remaining=0;
}
void armStage(Engine *e){
    Stage *s=&e->stage;
    if(s->mode==STAGE_JAM||s->mode==STAGE_READY){
        s->mode=STAGE_ARMED;s->count=s->bars=0;
        memset(e->stageMutes,0,sizeof e->stageMutes);
        if(!e->playing){e->step=-1;e->remaining=0;e->playing=1;}
    }else if(s->mode==STAGE_WRITE)s->mode=STAGE_FINISH;
    else if(s->mode==STAGE_ARMED)s->mode=STAGE_JAM;
}
int keepStage(Engine *e,Project *p){
    Stage *s=&e->stage;
    if(s->mode!=STAGE_READY||!s->count)return 0;
    memset(p->energy,0,sizeof p->energy);p->formMinutes=0;p->sectionCount=s->count;memcpy(p->sections,s->form,s->count*sizeof(Section));
    // Fully muted lanes remain ordinary Arrange buttons. Only varying
    // lanes need per-step data, so section mute/unmute still works.
    p->mute=0;
    memset(p->muteSteps,0,sizeof p->muteSteps);memset(p->songFX,0,sizeof p->songFX);
    for(int i=0;i<s->count;i++){
        int fixed=31,n=s->form[i].bars*16;
        for(int j=0;j<n;j++)fixed&=e->stageMutes[i][j];
        p->sections[i].mutes=fixed;
        for(int j=0;j<n;j++)p->muteSteps[i][j]=e->stageMutes[i][j]&~fixed;
    }
    leaveStage(e,p);return 1;
}
static int sameScene(Section a,Section b){
    return a.pattern==b.pattern&&a.harmony==b.harmony&&a.mutes==b.mutes;
}
static void stageBoundary(Engine *e,Project *p){
    Stage *s=&e->stage;
    if(s->mode==STAGE_READY)return;
    int writing=s->mode==STAGE_WRITE||s->mode==STAGE_FINISH;
    if(writing){
        Section *last=&s->form[s->count-1];
        last->bars++;s->bars++;
        if(s->mode==STAGE_FINISH||(s->count==16&&(last->bars==16||!sameScene(s->next,s->current)))){
            e->callWrite=e->callOwner=e->callEnd=0;
            s->mode=STAGE_READY;e->playing=0;e->pending=0;e->step=-1;e->remaining=0;return;
        }
    }
    int changed=!sameScene(s->current,s->next);
    int newSection=s->mode==STAGE_ARMED||changed||(writing&&s->form[s->count-1].bars==16);
    if(newSection){
        s->current=s->next;switchPattern(p,s->current.pattern);e->step=-1;
        if(s->mode==STAGE_ARMED)s->mode=STAGE_WRITE;
        if(s->mode==STAGE_WRITE){s->form[s->count]=s->current;s->form[s->count++].bars=0;}
    }
}
#include "throws.inc"
#include "performance.inc"
#include "form.inc"
#include "set.inc"
static int layerMutes(const Engine *e,const Project *p){
    if(e->soloMask)return 31&~e->soloMask;
    if(e->stage.mode)return e->stage.current.mutes;
    return p->mute|(e->liveNow==LIVE_BREAK?5:0)|(e->trackIndex?partMutes(p,e->trackIndex-1,e->sectionBar,e->step):0);
}
static int sceneHarmony(const Engine *e,const Project *p){
    return e->stage.mode?e->stage.current.harmony:e->trackIndex?p->sections[e->trackIndex-1].harmony:0;
}
static int harmony(const Engine *e,const Project *p){
    int override=sceneHarmony(e,p);
    return override?override-1:p->chord;
}
void launchPattern(Engine *e,Project *p,int target){
    if(target<0||target>=4)return;
    if(e->trackIndex){stopTrack(e,p);e->playing=1;}
    e->queuedPattern=0;
    if(e->playing&&target!=p->activePattern)e->queuedPattern=target+1;
    else switchPattern(p,target);
}
void shapePattern(Project *p,int fill){
    for(int b=0;b<p->bars;b++){
        if(fill&&b!=p->bars-1)continue;
        if(!(p->lock&1)){if(fill)p->grid[b][0]|=0x4000;else p->grid[b][0]&=0x0101;}
        if(!(p->lock&2)){if(fill){p->grid[b][1]|=0xe800;p->accent[b][1]|=0x8800;}else p->grid[b][1]&=0x4444;}
        if(!(p->lock&4)){
            if(fill){p->grid[b][2]|=0x9000;p->bass[16*b+12]=5;p->bass[16*b+15]=7;}
            else p->grid[b][2]&=0x0501;
        }
        if(!(p->lock&8)){if(fill){p->grid[b][3]|=0x4000;p->accent[b][3]|=0x4000;}else p->grid[b][3]&=0x0408;}
    }
}
static unsigned next(unsigned *s){return *s=*s*1664525u+1013904223u;}
static unsigned beatHash(unsigned value){
    value^=value>>16;value*=0x7feb352du;value^=value>>15;value*=0x846ca68bu;
    return value^(value>>16);
}
void compose(Project *p,int answer){
    Composer *g=&p->composer[p->activePattern];
    const int scope[]={15,4,3,8};
    const int counts[3][4]={{3,4,3,1},{4,6,5,2},{4,9,7,3}};
    for(int bar=0;bar<p->bars;bar++){
        for(int order=0;order<4;order++){
            int lane=(int[]){0,1,3,2}[order];
            if(!(scope[g->scope]&(1<<lane))||(p->lock&(1<<lane)))continue;
            uint16_t keep=g->pinned[bar][lane];
            if(answer)keep|=0x0fff;
            uint16_t hits=p->grid[bar][lane]&keep;
            unsigned scores[16];
            for(int i=0;i<16;i++){
                // The same two-beat motif returns with a different phrase ending.
                unsigned pulse=beatHash(g->seed+211*lane+17*(i%8));
                unsigned detail=beatHash(pulse+31*bar+7*i);
                int kick=(p->grid[bar][0]>>i)&1;
                int chord=(p->grid[bar][3]>>i)&1;
                int fixedBass=(p->lock&4)||!(scope[g->scope]&4)||(g->pinned[bar][2]&(1u<<i));
                int bass=fixedBass&&((p->grid[bar][2]>>i)&1);
                int base;
                if(lane==0)base=i%4==0?115:12;
                else if(lane==1)base=40*(i%4==2)+29*!kick+14*(i%2==0);
                else if(lane==2)base=56*(i==0)+35*!kick+24*!chord+15*(i%2==0);
                else base=25*!kick+35*!bass+20*(i%4==3);
                scores[i]=base+(pulse%43)+(detail%(i>=12?39:13))+1;
            }
            int wanted=counts[g->feel][lane],placed=0;
            if(answer)wanted=0;
            if(answer){
                for(int i=0;i<12;i++)wanted+=(hits>>i)&1;
                wanted+=lane==1&&g->feel==2?2:1;
            }
            for(int i=0;i<16;i++)placed+=(hits>>i)&1;
            while(placed<wanted){
                int best=-1;
                for(int i=0;i<16;i++)if(!((hits|keep)&(1u<<i))&&(best<0||scores[i]>scores[best]))best=i;
                if(best<0)break;
                hits|=1u<<best;placed++;
            }
            p->grid[bar][lane]=hits;p->accent[bar][lane]&=keep;
            for(int i=0;i<16;i++)if(!(keep&(1u<<i))){
                int at=16*bar+i;unsigned motif=beatHash(g->seed+i%8);
                p->detail[p->activePattern][lane][at]=0;
                p->chop[lane][at]=0;
                if(lane==1)p->percHit[p->activePattern][at]=0;
                if(lane==2){
                    int degree=i%4==0?1:(int[]){1,3,5,5,8}[motif%5];
                    if(i>=12&&bar%2)degree=(int[]){3,5,7,8}[motif%4];
                    p->bass[at]=degree;
                    p->bassStyle[p->activePattern][at]=i%4==3&&degree>1?2:(i%2==0?1:0);
                }
                if((hits&(1u<<i))&&((i%4==0&&lane==0)||(i%8==2&&lane==1)||(i==0&&lane==2)))
                    p->accent[bar][lane]|=1u<<i;
            }
        }
    }
}
// Leave every other lane and hand-entered note alone. Score the answer
// against the actual harmony attacks across the repeating pattern.
void accompany(Project *p,int lane,unsigned seed,int firstBar){
    if(lane<1||lane>3||(p->lock&(1<<lane)))return;
    Composer *g=&p->composer[p->activePattern];
    for(int offset=0;offset<(lane==3&&p->moodOn?8:p->bars);offset++){
        int b=offset%p->bars;
        int path=(firstBar+offset)&7;
        if(lane==3&&p->moodOn&&(p->moodLocks&(1<<path)))continue;
        int chord=p->moodOn?chordHits(p,b,path):p->grid[b][3];
        int keep=g->pinned[b][lane],hits=keep&(lane==3?chord:p->grid[b][lane]);
        int wanted=lane==1?6:lane==2?4:3;
        for(int j=0;j<16;j++)if(hits&(1<<j))wanted--;
        while(wanted-->0){
            int best=-1,score=-1;
            for(int j=0;j<16;j++){
                int bit=1<<j;if(bit&(keep|hits))continue;
                int s=beatHash(seed+j+43*b+7*(offset/p->bars))%34;
                if(p->grid[b][0]&bit)s-=18;
                if(lane==1)s+=32*(j%4==2)+14*!(p->grid[b][2]&bit);
                if(lane==2)s+=58*(j==0)+24*!(chord&bit)+14*(j%2==0);
                if(lane==1)s+=10*!(chord&bit);
                if(lane==3)s+=28*!(p->grid[b][2]&bit)+26*(j%4==2);
                if((bit>>1|bit<<1)&hits)s-=26;
                if(s>score){score=s;best=j;}
            }
            if(best<0)break;
            hits|=1<<best;
        }
        if(lane==3&&p->moodOn){
            // Keep the harmony map intact while writing the new attacks.
            p->rhythm[path]=DRAWN_RHYTHM;p->strum[path]=hits;
        }else p->grid[b][lane]=hits;
        if(lane==2)for(int j=0;j<16;j++)if((hits&~keep)&(1<<j)){
            int at=b*16+j;
            p->bass[at]=j==0?1:(int[]){1,3,5,8}[beatHash(seed+j+b)%4];
            p->bassStyle[p->activePattern][at]=j%4==3?2:1;
        }
    }
}
void pinEdit(Project *p,int bar,int lane,int step){
    Composer *g=&p->composer[p->activePattern];
    g->pinned[bar][lane]|=1u<<step;
    if(g->follow)compose(p,0);
}
// Start each relative from the original so a fill never inherits the breakdown.
void makeFamily(Project *p){
    int starterForm=p->patternMask==1&&p->sectionCount==4;
    for(int i=0;i<4&&starterForm;i++){
        Section s=p->sections[i];
        starterForm=s.pattern==0&&s.bars==2&&s.harmony==(i==2?2:0)&&s.mutes==starterMutes[i];
    }
    p->familyMade=1;
    int original=p->activePattern;
    for(int kind=1;kind<4;kind++){
        int slot=(original+kind)%4;
        switchPattern(p,slot);
        for(int b=0;b<p->bars;b++)for(int l=0;l<4;l++){
            if(p->lock&(1<<l))continue;
            uint16_t keep=p->composer[slot].pinned[b][l];
            for(int i=0;i<16;i++){
                StepShape sh=p->shape[slot][l][16*b+i];
                if(p->rule[slot][l][16*b+i]||sh.velocity||sh.repeats)keep|=1u<<i;
            }
            uint16_t old=p->grid[b][l],next=old;
            if(kind==1){
                // Keep the space around the surviving stabs and backbeat.
                next&=(uint16_t[]){0x0101,0x4444,0x0101,0xffff}[l];
                if(l==1)next&=0x0404;
            }else if(kind==2&&l>0&&old){
                // Reply to the last motif hit one or two sixteenths away.
                int replied=0;
                for(int i=14;i>=4;i--)if((old&(1<<i))&&!(keep&(1<<i))){
                    int j=i+1;
                    if((old|keep)&(1<<j))continue;
                    next=(next&~(1<<i))|(1<<j);
                    int from=16*b+i,to=16*b+j;
                    p->detail[slot][l][to]=p->detail[slot][l][from];
                    p->detail[slot][l][from]=0;
                    p->chop[l][to]=p->chop[l][from];
                    if(l==3)p->keys[slot][to]=p->keys[slot][from];
                    if(l==2){p->bass[to]=p->bass[from];p->bassStyle[slot][to]=p->bassStyle[slot][from];}
                    if(l==1)p->percHit[slot][to]=p->percHit[slot][from];
                    if(p->accent[b][l]&(1<<i))p->accent[b][l]|=1<<j;
                    replied=1;break;
                }
                if(!replied){
                    for(int i=15;i>=0;i--)if(old&(1<<i)){
                        int j=(i+2)%16;
                        if((old|keep)&(1<<j))continue;
                        p->detail[slot][l][16*b+j]=p->detail[slot][l][16*b+i];
                        next|=1<<j;p->chop[l][16*b+j]=p->chop[l][16*b+i];
                        if(l==3)p->keys[slot][16*b+j]=p->keys[slot][16*b+i];
                    if(l==2){p->bass[16*b+j]=p->bass[16*b+i];p->bassStyle[slot][16*b+j]=p->bassStyle[slot][16*b+i];}
                        if(l==1)p->percHit[slot][16*b+j]=p->percHit[slot][16*b+i];
                        break;
                    }
                }
            }else if(kind==3&&b==p->bars-1){
                next|=(uint16_t[]){0x4000,0xe000,0x8000,0}[l];
                if(l==2&&!(keep&0x8000)&&!(old&0x8000))p->bass[16*b+15]=5;
                if(l==1&&!(keep&0x8000)&&!(old&0x8000))p->shape[slot][1][16*b+15]=(StepShape){76,1};
            }
            p->grid[b][l]=(next&~keep)|(old&keep);
        }
        switchPattern(p,original);
    }
    if(starterForm){memset(p->muteSteps,0,sizeof p->muteSteps);memset(p->songFX,0,sizeof p->songFX);}
    if(starterForm)for(int i=0;i<4;i++)p->sections[i]=(Section){i,p->bars,0,0};
}
static int due(int code,int pass){
    return code==0||code==1||(code==2?pass%2==0:pass%4==0);
}
void variation(Project *p,unsigned seed){
    for(int b=0;b<p->bars;b++) for(int l=0;l<4;l++) if(!(p->lock&(1<<l))){
        // Protect rests in drumless material, downbeats, hand edits and conditional steps.
        uint16_t notes=p->grid[b][l];
        if(!notes)continue;
        int start=beatHash(next(&seed))>>28;
        for(int k=0;k<16;k++){
            int step=(start+5*k)&15,at=b*16+step;
            if((p->composer[p->activePattern].pinned[b][l]>>step)&1)continue;
            if(p->rule[p->activePattern][l][at]||notes==(1u<<step))continue;
            if(l==0&&(step%4==0||step<10))continue;
            if(l==3&&(step&1)&&k<8)continue;
            p->grid[b][l]^=1u<<step;
            break;
        }
    }
}
void varySection(Engine *e,Project *p,int kind,unsigned seed){
    int original=p->activePattern;
    if(e->queuedPattern)switchPattern(p,e->queuedPattern-1);
    if(kind==2)variation(p,seed);else shapePattern(p,kind==0);
    if(p->activePattern!=original)switchPattern(p,original);
}
int loopFrames(const Project *p){return (int)(SR*240.0*p->bars/p->bpm+.5);}
void resetEngine(Engine *e){prepareWaves();memset(e,0,sizeof(*e));e->step=-1;e->playing=1;e->formGain=1;e->cut=.5f;}
static Voice *start(Engine *e,int lane,Sample s,float delta,float gain){
    int slot=e->alloc;float cheapest=1000;
    for(int i=0;i<24;i++){
        int j=(e->alloc+i)%24;Voice *old=&e->voice[j];
        if(old->pos>=old->sample.frames||old->fade<=0){slot=j;break;}
        // Prefer a quiet, nearly spent voice under load; keep kick and bass weight.
        float left=1.f-(float)old->pos/old->sample.frames;
        float cost=(.15f+left)*old->fade*old->gain*(old->mixLane==0||old->mixLane==2?2.f:1.f);
        if(cost<cheapest){cheapest=cost;slot=j;}
    }
    Voice *v=&e->voice[slot];e->alloc=(slot+1)%24;
    if(v->pos<v->sample.frames&&v->fade>0&&(v->lastLeft||v->lastRight)){
        for(int i=0;i<32;i++){
            float weight=(31-i)/31.f;int at=(e->stealPos+i)&31;
            e->steal[v->drum][at][0]+=v->lastLeft*weight;
            e->steal[v->drum][at][1]+=v->lastRight*weight;
        }
        e->stealLeft=32;
    }
    *v=(Voice){.sample=s,.delta=delta*s.rate/SR,.gain=gain,.fade=1,.lane=lane,.mixLane=-1,.mixL=-1,.mixR=-1};
    return v;
}
void previewVocoder(Engine *e,Sample s,int pad){
    if(!s.pcm||s.frames<16||pad>=16)return;
    for(int i=0;i<24;i++)if(e->voice[i].sample.pcm==s.pcm)e->voice[i].gateFrames=-1;
    int from=0;
    if(pad>=0){from=pad*s.frames/16;s.frames=(pad+1)*s.frames/16;}
    Voice *v=start(e,5,s,1,.57f);v->cutFirst=v->pos=from;
}
void preview(Engine *e,Sample s){if(s.frames)start(e,5,s,1,.60f);}
int effectiveBreath(const Engine *e,const Project *p){
    if(!e->playing||e->step<0||!p->breathReplay||e->breathWrite==BREATH_WRITING)return p->breath;
    return p->breathCurve[e->step*BREATH_POINTS+e->breathSub];
}
static void sampleBreath(Engine *e,Project *p){
    if(e->shineWrite==p->activePattern+1&&e->step>=0&&e->step<STEPS)
        p->ambience.sweep[p->activePattern][e->step*BREATH_POINTS+e->breathSub]=e->shineInput;
    if(e->breathWrite==BREATH_WRITING)p->breathCurve[e->step*BREATH_POINTS+e->breathSub]=p->breath;
}
static int scaleSemitone(int degree){
    static const int minor[7]={0,2,3,5,7,8,10};
    return 12*(degree/7)+minor[degree%7];
}
#include "grain.inc"
#include "padreader.inc"
static void triggerAt(Engine *e,const Project *p,int lane,int slice,int sequence,int step,const PadNote *pad,float retrigGain,int audition){
    if(lane==4){
        if(e->own[4].frames){
            if(p->level[4])e->hitSerial[4]++;
            int layer=p->layerBpm&&p->vocalFile[0];
            if(layer)for(int j=0;j<24;j++)
                if(e->voice[j].mixLane==4)e->voice[j].gateFrames=-1;
            Voice *v=start(e,4,e->own[4],layer?(float)p->bpm/p->layerBpm:1.f,.78f);
            v->mixLane=4;v->whisperLayers=!p->vocalFile[0]&&p->whisper==1&&v->sample.channels==2;
            v->airMix=effectiveBreath(e,p)*.01f;
        }
        return;
    }
    static const int roots[]={0,5,7};
    static const int intervals[][5]={{0,3,7,10,14},{0,3,7,10,14},{0,3,7,10,13}};
    unsigned groove=(unsigned)(step+1)*2654435761u+lane*374761393u;
    groove=(groove^(groove>>13))*1274126177u;
    int feel=sequence&&lane!=0?p->feel:0;
    int hit=pad?pad->drum:(sequence&&lane==1)?p->percHit[p->activePattern][step]:0;
    int custom=!hit&&!(p->useFactory&(1<<lane))&&e->own[lane].frames>0;
    int sound=sequence&&!pad&&step>=0&&step<STEPS?p->sound[p->activePattern][lane][step]:0;
    int shape=sound&15,tune=sound>>4;
    int detail=sequence&&!pad&&step>=0&&step<STEPS?p->detail[p->activePattern][lane][step]:0;
    int wave=detail>>12,depth=(detail>>4)&15;
    if(depth&&(lane!=1||hit<=2)){
        float change=hitMotion(e->detailClock,lane)*depth;
        int a=(shape?shape:5)+(int)(change*(lane<2?.65f:.39f));
        shape=a<1?1:a>9?9:a;
        if(lane>=2){
            int b=(tune?tune:5)+(int)(change*.72f);
            tune=b<1?1:b>9?9:b;
            sound=1;
        }
    }
    int hand=lane==1&&hit&&p->handKit;
    int hat=!hand&&lane==1&&!custom&&!slice&&hit<=2;
    int patch=hit?hit-1:p->source[lane];
    int bank=!hit&&!custom?p->timbre[lane]:0;
    if(bank>(lane<2?19:12))bank=0;
    Sample s;
    if(lane==3&&p->texture.slices==2&&!slice&&
       (custom||(e->noteEvent&&p->file[3][0]&&!(p->useFactory&8)))){
        int key=pad?pad->degree:sequence?p->keys[p->activePattern][step]:0;
        int vel=sequence&&!pad?p->shape[p->activePattern][3][step].velocity:0;
        padStart(e,p,sequence?step:-1,key,1.12f*retrigGain*(vel?vel*.01f:1.f));
        if(p->level[3])e->hitSerial[3]++;
        return;
    }
    if(lane==3&&p->texture.slices&&(!sequence||pad)&&!slice)custom=0;
    if(custom)s=e->own[lane];
    else if(bank==12&&lane>=2)s=houseBank[lane-2];
    else if(bank>=12)s=drum15Bank[lane][bank-12];
    else if(bank)s=studioBank[bank-1][lane];
    else if(lane==2&&patch>=6&&patch<=10)s=extraBass[patch-6];
    else s=factory[patch<6?patch:0][lane];
    if(hand){
        int take=e->handCounter[hit-1]++&1;
        if(hit==2&&sequence&&!pad){
            int strength=p->shape[p->activePattern][lane][step].velocity;
            if(strength)take=strength<80;
        }
        s=hands[(hit-1)*2+take];
    }
    if(hat&&shape)s=drum15Bank[1][1];
    if(p->level[lane])e->hitSerial[lane]++;
    float g=(float[]){.70,.43,.44,.24}[lane];
    if(lane==1 && (step%4==3))g*=.64f;
    int chord=lane==2?e->bassChord:harmony(e,p);
    int code=audition>=7?audition-7:
        (lane>=2&&audition<0&&p->moodOn&&!sceneHarmony(e,p)?moodAt(p,e->step<0?0:e->moodBar,e->step<0?0:e->step):0);
    int cycle=code?(code-1)%7:audition;
    if(cycle<0&&p->chordCycleOn&&!sceneHarmony(e,p))cycle=e->step<0?p->chordPath[0]:e->cycleDegree;
    if(cycle>6)cycle=0;
    int note=(lane==2?36:60)+p->key+(cycle>=0?scaleSemitone(cycle):roots[chord]);
    int accented=pad?pad->accent:sequence&&!!(p->accent[step/16][lane]&(1u<<(step%16)));
    if(accented)g*=1.42f;
    if(sequence){
        int velocity=pad?0:p->shape[p->activePattern][lane][step].velocity;
        g*=retrigGain*(velocity?velocity*.01f:1.f);
    }
    if(lane==0&&p->ducking&&p->level[0]&&(!e->soloMask||(e->soloMask&1)))e->duckTrigger=fminf(1,g/.70f)*p->level[0]*.01f;
    if(lane==2){
        int pitch=pad?pad->degree:sequence?p->bass[step]:0;
        if(sequence&&e->trackIndex&&p->energy[e->trackIndex-1]>=3&&e->liveNow==LIVE_ANSWER&&
           (step&15)>=8&&!(p->lock&4)&&!(p->composer[p->activePattern].pinned[step/16][2]&(1<<(step&15))))
            pitch=(step&15)==9?5:8;
        if(pitch){
            int degree=(cycle>=0?cycle:(int[]){0,3,4}[chord])+pitch-1;
            note=36+p->key+scaleSemitone(degree);
        }else if(step%16==14)note+=cycle>=0?scaleSemitone(cycle+4)-scaleSemitone(cycle):7;
    }
    if(code&&lane==2){
        int pitch=pad?pad->degree:sequence?p->bass[step]:0;
        if(sequence&&e->trackIndex&&p->energy[e->trackIndex-1]>=3&&e->liveNow==LIVE_ANSWER&&
           (step&15)>=8&&!(p->lock&4)&&!(p->composer[p->activePattern].pinned[step/16][2]&(1<<(step&15))))
            pitch=(step&15)==9?5:8;
        int degree=cycle+(pitch?pitch-1:0);
        note=36+p->key+moodTone(degree,code>35);
        while(note>51)note-=12;
    }
    int evolve=sequence&&!pad&&!slice&&audition<0&&lane>=2&&lane<=3&&step>=0&&step<64;
    int degreeRoot=cycle>=0?cycle:((int[]){0,3,4})[chord];
    if(evolve&&lane==2)note=driftPitch(e,p,lane,step,degreeRoot,code,note);
    int root=custom?p->root[lane]:(lane==2?36:60);
    int voices=lane==3?(p->ninth==1?5:3):1;
    int led[5];
    int keyPad=lane==3&&!slice?(pad?pad->degree:sequence?p->keys[p->activePattern][step]:0):0;
    if(p->texture.arp&&sequence&&!pad&&code&&!(p->lock&8))keyPad=0;
    if(keyPad){note=60+p->key+scaleSemitone(keyPad-1)+(p->leading&&keyPad==7)-(p->key>6?12:0);code=0;cycle=-1;voices=1;g*=1.72f;}
    if(code&&lane==3)voices=leadChord(e,p->key,code,led);
    if(lane==3&&sequence&&!pad&&p->texture.slices&&(custom||(e->noteEvent&&p->file[3][0]&&!(p->useFactory&8)))){
        int part=p->cuts[p->activePattern][step];
        if(part){cutVoice(e,p,part,step,g*3.1f);return;}
        if(!slice)return;
    }
    if(lane==3&&sequence&&code&&!slice&&!pad&&p->texture.arp&&voices>1&&!(p->lock&8)){
        int index=(step%16+16*e->moodBar)/2;
        if(p->texture.arp==2)index=voices-1-index%voices;
        if(p->texture.arp==3){index%=2*voices-2;if(index>=voices)index=2*voices-2-index;}
        led[0]=led[index%voices];voices=1;g*=1.8f;
    }
    if(voices==5)g*=.72f;
    else if(voices==4)g*=.84f;
    for(int n=0;n<voices;n++){
        int interval=intervals[chord][n];
        if(lane==3&&code)interval=led[n]-note;
        else if(lane==3&&cycle>=0){
            // Fold high chord tones into the same keyboard range across all seven roots.
            int tone=scaleSemitone(cycle+2*n);
            if(tone>16)tone-=12;
            if(p->ninth==2&&n==1&&tone<9)tone+=12;
            interval=tone-scaleSemitone(cycle)-(p->key>6?12:0);
        }else if(lane==3&&p->ninth==2&&n==1)interval+=12;
        if(evolve&&lane==3&&n==voices-1)
            interval=driftPitch(e,p,lane,step,degreeRoot,code,note+interval)-note;
        if(lane==3){
            e->keyCount=(uint8_t)voices;
            e->keyCode=(uint8_t)(voices>1?code:0);
            e->keyNotes[n]=(uint8_t)(note+interval);
        }
        if(e->noteEvent&&sequence){
            int key=lane==0?36:lane==1?(hit?(hand?(int[]){70,74,60,64,62,75}[hit-1]:(int[]){42,46,37,39,38,51}[hit-1]):42):note+interval;
            int velocity=(int)(g*(lane==3?385:lane==2?210:lane==1?203:137));
            e->noteEvent(e->noteContext,lane,key,velocity<1?1:velocity>127?127:velocity);
            continue;
        }
        int osc=lane>=2&&currentPatch(p,lane-2)->on&&!slice;
        float pitch=lane<2?1:exp2f((note+interval-root)/12.f);
        if(lane<2&&tune)pitch=exp2f((tune-5)/12.f);
        Voice *v=start(e,sequence?lane:5,s,pitch,g*(1+feel*((int)(groove%17)-8)*.008f));
        v->hitDrive=(detail&15)*.54f;
        if(osc){
            int vel=sequence&&!pad?p->shape[p->activePattern][lane][step].velocity:0;
            float touch=(vel?vel*.01f:1.f)*(accented?1.28f:1.f)*retrigGain;
            Patch patchNote=*currentPatch(p,lane-2);
            if(wave)patchNote.wave=((int[]){0,4,1,3,5,2,0,9,14,15})[wave];
            oscStart(v,&patchNote,lane,note+interval,touch);
        }
        // End the previous note at the new attack, after human timing.
        int mode=lane==2?bassPlayback(p):BASS_RING;
        if(mode!=BASS_RING&&(p->bassMode||!slice)){
            int delay=feel*((groove>>8)%109);
            for(int k=0;k<24;k++){
                Voice *old=&e->voice[k];
                if(old==v||old->mixLane!=2||(!p->bassMode&&old->sample.pcm!=s.pcm)||
                   old->fade<=0||old->pos>=old->sample.frames||old->gateFrames<0)continue;
                int gate=delay+1;
                if(!old->gateFrames||old->gateFrames>gate)old->gateFrames=gate;
            }
        }
        if(lane==2){e->bassNote=note;e->bassVoice=(int)(v-e->voice);e->bassTargetRate=v->delta;}
        if(lane==2&&!osc&&!custom&&(bank==6||bank==11||(!bank&&patch>=9&&patch<=10))){
            v->acid=1;
            v->acidEnv=accented?1.6f:1.f;
        }
        if(lane==2&&sequence){
            int style=p->bassStyle[p->activePattern][step];
            if(style==1)v->gateFrames=SR*6/p->bpm;
            if(style==2&&e->previousBass&&e->previousBass!=note){
                v->targetDelta=v->delta;v->delta*=exp2f((e->previousBass-note)/12.f);
                v->glideFrames=SR*9/p->bpm;v->glideStep=(v->targetDelta-v->delta)/v->glideFrames;
                if(p->level[2])e->slideSerial++;
            }
            e->previousBass=note;
        }
        if(mode==BASS_SHORT&&!v->gateFrames)v->gateFrames=SR*12/p->bpm;
        if(keyPad||(!slice&&lane==3&&voices==1&&p->texture.arp))v->gateFrames=SR*22/p->bpm;
        if(sequence){
            int send=p->rule[p->activePattern][lane][step]>>2;
            v->stepEcho=send&&due(send,e->pass);
        }
        v->mixLane=lane;v->drum=lane<2;
        if(!osc&&p->softness[lane]){
            float x=fminf(1,p->softness[lane]*.01f);
            v->attackStep=1.f/(1.f+SR*x*x*(lane<2?.045f:.34f));
        }
        if(!osc&&p->shortening[lane]){
            float x=fminf(1,p->shortening[lane]*.01f);
            v->releaseGain=1.f;
            v->releaseMultiplier=expf(-x*x*(lane<2?160.f:68.f)/SR);
        }
        if(lane<2&&!hand&&shape&&(lane==0||hit<=2)){
            // Additional decay leaves the source transient and pitch intact.
            // At level nine play the complete original tail.
            static const float kickRate[]={0,66,48,34,24,16,10,6,3,0};
            static const float hatRate[]={0,168,115,80,54,34,21,12,6,0};
            float rate=(lane?hatRate:kickRate)[shape];
            v->releaseGain=1;
            v->releaseMultiplier=rate?expf(-rate/SR):0;
            v->openHat=hat;
        }
        if(hat){
            for(int z=0;z<24;z++){
                Voice *old=&e->voice[z];
                if(old!=v&&old->openHat&&old->pos<old->sample.frames&&old->gateFrames==0)
                    old->gateFrames=1+feel*((groove>>8)%109);
            }
        }
        if(lane>=2&&sound){
            // Resonance and brightness ride the note, including a slide.
            // Bound both coefficients independently at extreme accents.
            float brightness=tune?(tune-1)*.125f:.48f;
            v->noteDamp=shape?1.14f-.12f*(shape-1):.95f-.18f*p->squelch;
            v->noteCut=.013f+.102f*brightness*brightness;
            v->noteSweep=.044f+.39f*brightness;
            v->acidEnv=accented?1.32f:1;
        }
        v->wait=feel*((groove>>8)%109);
        if(lane==3&&p->strumMode&&voices>1&&!slice){
            int order=p->strumMode==2?voices-1-n:n;
            v->wait+=order*(p->strumMode==3?SR/34:SR/80);
        }
        if(slice>=1&&slice<=4){
            v->pos=s.frames*(slice-1)/4;v->sample.frames=s.frames*slice/4;
            if(v->pos&&(!v->attackStep||v->attackStep>1.f/32))v->attackStep=1.f/32;
        }
    }
}
static void trigger(Engine *e,const Project *p,int lane,int slice,int sequence){
    triggerAt(e,p,lane,slice,sequence,e->step,NULL,1,-1);
}
static int nearestPad(const Engine *e,const Project *p,int eighth,int *early){
    int at=e->step<0?0:e->step,future=e->step<0;
    if(e->playing&&e->step>=0){
        double pair=SR*30.0/p->bpm,even=pair*p->swing*.01;
        double duration=at%2?pair-even:even;
        if(eighth){
            double elapsed=(at%2?pair:even)-e->remaining;
            int base=at&~1;
            future=elapsed>=pair*.5;at=base+(future?2:0);
        }else{
            future=e->remaining<=duration*.5;if(future)at++;
        }

    }
    *early=future;
    return at;
}
#include "chord_pads.inc"
// Monitor the tap immediately. During overdub the stored hit uses the nearest swung
// subdivision; an early finger hit replaces its first sequencer attack only.
int playPad(Engine *e,Project *p,PadNote pad,int writing,int eighth){
    if(pad.lane>4||pad.degree>8||pad.drum>6||pad.slice>4)return -1;
    int future=0;
    int at=writing?nearestPad(e,p,eighth,&future)%(p->bars*16):e->step<0?0:e->step;
    if(writing){
        int bar=at/16,bit=1<<(at%16),l=pad.lane;
        if(l<4){
            p->grid[bar][l]|=bit;
            if(pad.accent)p->accent[bar][l]|=bit;else p->accent[bar][l]&=~bit;
            p->chop[l][at]=pad.slice;p->composer[p->activePattern].pinned[bar][l]|=bit;
            if(l==1)p->percHit[p->activePattern][at]=pad.drum;
            if(l==3){
                p->keys[p->activePattern][at]=pad.slice?0:pad.degree;
                if(p->moodOn)for(int b=bar;b<8;b+=p->bars)
                    if(p->rhythm[b]==DRAWN_RHYTHM&&!(p->moodLocks&(1<<b)))p->strum[b]|=bit;
            }
            if(l==2){p->bass[at]=pad.degree;p->bassStyle[p->activePattern][at]=0;}
        }else p->vocalGrid[bar]|=bit;
        if(future&&e->playing){e->skipPad[l]=at+1;e->skipPattern[l]=p->activePattern;}
    }
    triggerAt(e,p,pad.lane,pad.slice,0,at,&pad,1,-1);return at;
}
void previewMood(Engine *e,const Project *p,int code){
    if(code>0&&code<=70)triggerAt(e,p,3,0,0,e->step,NULL,1,7+code);
}
void auditionDegree(Engine *e,const Project *p,int degree){
    if(degree<0||degree>6)return;
    triggerAt(e,p,3,0,0,e->step,NULL,1,degree);
}
void playLane(Engine *e,const Project *p,int lane){trigger(e,p,lane,0,0);}
void padHit(Engine *e,const Project *p,int lane,int slice){
    if(!e->playing||!p->snap){trigger(e,p,lane,slice,0);return;}
    e->pending|=1u<<lane;e->queuedSlice[lane]=slice;
}
void fireSiren(Engine *e,int mode){bendSiren(e,mode,0);}
void bendSiren(Engine *e,int mode,int direction){
    int bank=direction>0?6:direction<0?12:0;
    Voice *v=start(e,5,sirens[bank+(unsigned)mode%6],1,.48f);
    v->sirenVoice=1;
    e->sirenLeft=SR*10;
    e->callFlash=SR/5;e->callVoice=bank+(unsigned)mode%6;
}
#include "siren_loop.inc"
#include "air.inc"
#include "drone.inc"
#include "ink.h"
#include "heads.inc"
#include "gravity.h"
// Match the starting amounts to the actual pattern, including user-made beats.
void tryRhythm(Project *p){
    int count=0,straight=0;
    for(int b=0;b<p->bars;b++){
        straight+=(p->grid[b][0]&0x1111)==0x1111;
        for(int i=0;i<16;i++)count+=(p->grid[b][1]>>i)&1;
    }
    int sparse=count<3*p->bars,dense=count>=8*p->bars;
    int soft=p->bpm<90||sparse;
    memcpy(p->rhythmDepth,(uint8_t[]){
        straight==p->bars?36:0,soft?16:dense?23:52,soft?12:dense?28:50,
        soft||dense?0:44,soft?0:42,soft?25:dense?50:76},6);
    memcpy(p->rhythmPeriod,(uint8_t[]){2,1,soft?2:1,2,dense?2:1,2},6);
}
// One phrase per row. Search relative to existing hits, never move the beat.
static int rhythmChoice(const Project *p,const Engine *e,int lane,unsigned bits){
    int step=e->step,j=step&15,slot=p->activePattern;
    if(!bits||e->liveNow||e->gravity.preview||p->rule[slot][lane][step]||
       p->chop[lane][step]||p->shape[slot][lane][step].repeats)return -1;
    int occupied=!!(bits&(1u<<j));
    unsigned next=p->grid[(step/16+1)%p->bars][lane];
    unsigned ahead=(bits|(next<<16))>>j;
    for(int k=lane?5:0;k>=(lane?1:0);k--){
        int strength=p->rhythmDepth[k];
        if(!strength)continue;
        unsigned span=2u<<p->rhythmPeriod[k],bar=(e->swellStep>>4)&(span-1);
        int end=bar==span-1;
        switch(k){
        case 0: // quiet pickup into an existing beat, with a clear step before it
            if(end&&!occupied&&j>=8&&(ahead&4)&&!(ahead&2)&&!(bits&(1u<<(j-1)))&&
               (j==14||(j==10&&strength>=70)))return k;
            break;
        case 1: // answer the local hat pattern, including swung or broken grids
            if(!occupied&&bar%2==0&&j>0&&(bits&(1u<<(j-1)))&&
               (j/4==(int)((bar/2+1)%4)||(strength>=75&&j/4==(int)((bar/2+3)%4))))return k;
            break;
        case 2:
            if(!occupied&&bar==span/2-1&&(j==7||(strength>=60&&j==13)))return k;
            break;
        case 3:
            if(!occupied&&end&&(j==2||(strength>=60&&j==10)||((bits&0x404)==0x404&&j==6)))return k;
            break;
        case 4: // double an existing offbeat, leaving accents untouched
            if(occupied&&bar==span/2&&j>=8&&j%4&&!(p->accent[step/16][lane]&(1u<<j))&&
               !(bits&(0xff00u&((1u<<j)-1)&0xeeeeu)))return k;
            break;
        case 5:
            if(end&&j>=12&&(j==15||(j==13&&strength>=35)||(j==14&&strength>=70)))return k;
            break;
        }
    }
    return -1;
}
// Stable thresholds let a performer scrub back to exactly the same rhythm.
// Continuous locks interpolate on shared hits. Discrete choices switch once.
static int mixLock(int a,int b,int pos,int useB){
    return a&&b?(a*(100-pos)+b*pos+50)/100:useB?b:a;
}
// Store gestures on the same swung note clock used by playback and MIDI.
// The previous take stays intact until the very last point is captured.
int armRide(Engine *e,const Project *p,int bars){
    int a=p->activePattern,b=p->blend[a].target-1;
    if(b<0||b>3||b==a||!(p->patternMask&(1<<b))||p->patterns[b].bars!=p->bars||
       bars<1||bars>RIDE_BARS||bars%p->bars||e->trackIndex||e->stage.mode)return 0;
    e->scratch=(Ride){.bars=bars,.on=1};
    e->rideState=1;e->rideSource=a;e->rideCount=0;
    e->hand=(RidePoint){p->blend[a].amount,b+1};
    if(p->ride[a].on||p->blend[a].cycle){
        e->hand.amount=e->blendNow;
        if(e->rideOwner==a+1&&e->rideTarget)e->hand.target=e->rideTarget;
    }
    return 1;
}
static Blend rideTick(Engine *e,Project *p){
    int a=p->activePattern;
    Blend route=p->blend[a];
    Ride *r=&p->ride[a];
    int start=e->rideOwner!=a+1||!e->detailClock;
    e->rideOwner=a+1;
    if(e->rideState&&(e->rideSource!=a||e->stage.mode||e->trackIndex))e->rideState=0;
    if(e->rideState==1&&!e->step)e->rideState=2;
    if(e->rideState==2){
        e->rideAt=e->rideCount;
        e->scratch.point[e->rideCount++]=e->hand;
        route.target=e->hand.target;route.amount=e->hand.amount;route.cycle=0;
        if(e->rideCount==16*e->scratch.bars){
            *r=e->scratch;
            e->rideState=0;e->rideDone=1;
        }
    }else if(r->on&&r->bars){
        e->rideAt=start?0:(e->rideAt+1)%(16*r->bars);
        RidePoint v=r->point[e->rideAt];
        route.target=v.target;route.amount=v.amount;route.cycle=0;
    }else e->rideAt=e->step;
    e->rideTarget=route.target;
    return route;
}
static Project *blendScore(Engine *e,Project *p){
    int a=p->activePattern;
    Blend route=rideTick(e,p);
    int b=route.target-1;
    e->blending=e->blendNow=e->blendFx=e->blendMask=0;
    if(b<0||b>3||a==b||!(p->patternMask&(1<<b))||p->patterns[b].bars!=p->bars)return p;
    const Pattern *to=&p->patterns[b];
    int amount=route.amount;
    if(route.cycle){
        int span=16*blendSpan(route.cycle);
        int t=e->detailClock%(2*span);
        if(t>span)t=2*span-t;
        // Hold both ends for one eighth of each leg.
        amount=(t-span/8)*100/(span*3/4);
        amount=amount<0?0:amount>100?100:amount;
    }
    if(!amount)return p;
    e->blendNow=amount;e->blending=1;
    if(route.fx)e->blendFx=blendLane(amount,route.curve[4]);
    Project *q=&e->blended;
    *q=*p;
    for(int l=0;l<4;l++){
        int shortBass=l==2&&p->bassSpan;
        int bar=shortBass?0:e->step/16;
        int playing=shortBass?(int)(e->detailClock%(2*p->bassSpan+1)):e->step;
        if(p->lock&(1<<l))continue;
        int pos=blendLane(amount,route.curve[l]);
        if(!pos)continue;
        for(int i=0;i<16;i++){
            int bit=1<<i,j=16*bar+i;
            int useB=pos>=(int)(beatHash(19+j+71*l)%100)+1;
            int shared=p->grid[bar][l]&to->grid[bar][l]&bit;
            if(useB){
                if(j==playing)e->blendMask|=1<<l;
                q->grid[bar][l]=(q->grid[bar][l]&~bit)|(to->grid[bar][l]&bit);
                q->accent[bar][l]=(q->accent[bar][l]&~bit)|(to->accent[bar][l]&bit);
                q->chop[l][j]=to->chop[l][j];
                q->shape[a][l][j]=p->shape[b][l][j];
                q->rule[a][l][j]=p->rule[b][l][j];
                q->sound[a][l][j]=p->sound[b][l][j];
                q->detail[a][l][j]=p->detail[b][l][j];
                if(l==1)q->percHit[a][j]=p->percHit[b][j];
                if(l==2){q->bass[j]=to->bass[j];q->bassStyle[a][j]=p->bassStyle[b][j];}
                if(l==3){
                    q->keys[a][j]=p->keys[b][j];q->cuts[a][j]=p->cuts[b][j];
                    q->stepFX[a][j]=p->stepFX[b][j];
                }
            }
            if(shared&&j==playing){
                for(int h=0;h<=3;h++){
                    int va=soundValue(p,l,j,h);
                    int vb=h<2?(p->sound[b][l][j]>>(4*h))&15:(p->detail[b][l][j]>>(4*(h-2)))&15;
                    setSoundValue(q,l,j,h,mixLock(va,vb,pos,useB));
                }
                q->shape[a][l][j].velocity=mixLock(p->shape[a][l][j].velocity,p->shape[b][l][j].velocity,pos,useB);
            }
        }
    }
    return q;
}
static void tick(Engine *e,Project *p){
    int firstBar=e->step<0||(e->stage.mode==STAGE_ARMED&&e->step%16==15);
    if(e->trackIndex&&e->step>=0&&e->step%16==15){
        if(e->nextPart>0&&e->nextPart<=p->sectionCount){
            if(e->loopPart==e->nextPart)firstBar=1;
            e->trackIndex=e->nextPart;e->nextPart=0;e->sectionBar=0;e->step=-1;
            switchPattern(p,p->sections[e->trackIndex-1].pattern);
        }else if(++e->sectionBar>=p->sections[e->trackIndex-1].bars){
            if(e->loopPart==e->trackIndex)firstBar=1;
            else{
                if(e->trackIndex>=p->sectionCount){stopTrack(e,p);return;}
                switchPattern(p,p->sections[e->trackIndex++].pattern);
            }
            e->sectionBar=0;e->step=-1;
        }
    }
    if(e->stage.mode&&e->stage.quick)e->stage.current.mutes=e->stage.next.mutes;
    if(e->stage.mode&&(e->step<0||e->step%16==15)){stageBoundary(e,p);if(!e->playing)return;}
    if(e->step<0||e->step%16==15)liveBoundary(e,p);
    int fresh=e->step<0;
    e->step=(e->step+1)%(16*p->bars);
    if(e->stage.mode==STAGE_WRITE||e->stage.mode==STAGE_FINISH){
        Stage *s=&e->stage;
        int part=s->count-1;
        e->stageMutes[part][s->form[part].bars*16+(e->step&15)]=s->current.mutes;
    }
    if(e->queuedPattern&&!(e->step%16)){
        memset(e->skipPad,0,sizeof(e->skipPad));
        switchPattern(p,e->queuedPattern-1);e->queuedPattern=0;e->step=0;fresh=1;
        e->breathWrite=BREATH_IDLE;
    }
    callTick(e,p,firstBar);
    if(e->padMotionWrite&&e->step>=0&&e->step<STEPS){
        p->padMorph[e->step]=p->morph>100?100:p->morph;
        p->padRoom[e->step]=p->room>100?100:p->room;
    }
    if(e->step==0)e->pass=fresh?1:e->pass%4+1;
    if(e->trackIndex&&!(e->step&15)&&!e->liveNow)formBar(e,p);
    int mask=layerMutes(e,p);
    int building=autoRole(e,p)==4&&!e->liveNow&&p->bpm>=95;
    int toDrop=building?p->sections[e->trackIndex-1].bars-e->sectionBar:0;
    if(toDrop==1&&(e->step&15)>=12)mask|=5;
    if(e->step==0){
        if(e->breathWrite==BREATH_ARMED){e->breathWrite=BREATH_WRITING;p->breathReplay=1;}
        else if(e->breathWrite==BREATH_WRITING)e->breathWrite=BREATH_IDLE;
    }
    e->breathSub=0;
    sampleBreath(e,p);
    if(!(e->step%16)){
        if(firstBar)e->ledCount=0;
        e->moodBar=firstBar?0:(e->moodBar+1)&7;
        e->chordBar=firstBar?0:(e->chordBar+1)&3;
        e->cycleDegree=p->chordPath[e->chordBar]<=6?p->chordPath[e->chordBar]:0;
        e->bassChord=harmony(e,p);
    }
    if(e->writeMotion){
        p->motion[e->step]=p->filter;p->resMotionOn=1;
        p->motionRes[e->step]=p->resonance>100?100:p->resonance;
    }
    // Keep the send selective for this entire pattern pass. The eight-bar
    // harmony can start at any offset after a scene or pattern launch.
    int overlay=p->moodOn&&!sceneHarmony(e,p);
    e->detailClock=firstBar?0:e->detailClock+1;
    e->swellStep=firstBar?0:(e->swellStep+1)&1023;
    for(int k=0;k<6;k++)if(firstBar)e->rhythmPulse[k]=0;else if(e->rhythmPulse[k])e->rhythmPulse[k]--;
    driftTick(e,p);
    airTick(e,p,firstBar,overlay);
    droneTune(e,p,overlay);
    tickHeads(e,p,overlay);
    const Ink *draw=&p->phraseInk;
    if(firstBar)memset(e->inkRun.heard,0,32);
    int inkSlot=(e->air.time-1)&31;
    e->inkRun.heard[inkSlot]=0;
    if(draw->on&&draw->level){
        int row=draw->notes[(e->air.time-1)&(draw->two?31:15)];
        if(row){
            int code=overlay?moodAt(p,e->moodBar,e->step):0;
            int root=code?(code-1)%7:p->chordCycleOn&&!sceneHarmony(e,p)?e->cycleDegree:
                ((const int[]){0,3,4})[harmony(e,p)];
            int pitch=inkPitch(p,code,root,row);
            e->inkRun.heard[inkSlot]=pitch;
            if(e->noteEvent)e->noteEvent(e->noteContext,6,pitch,draw->level);
            else if(!e->stemOnly||e->stemOnly==6)airStrike(&e->inkRun.sound,(e->air.time>>1)&1,pitch,draw->tone);
        }
    }
    NatureRun *nr=&e->nature;
    unsigned index=(e->air.time-1)&31;
    if(nr->writing){
        p->nature.curve[index]=(uint8_t)nr->input;
        if(++nr->steps>=32){nr->writing=0;p->nature.repeat=1;}
    }
    nr->playing=p->nature.curve[index];
    Project *written=p;
    p=blendScore(e,p);
    if(p->bassSpan){
        // Read a short ostinato from bar one without resetting the drum clock.
        int j=e->step,i=e->detailClock%(2*p->bassSpan+1),a=p->activePattern;
        Project *q=&e->blended;
        if(p!=q)*q=*p;
        int bit=1<<(j&15);
        q->grid[j/16][2]=(q->grid[j/16][2]&~bit)|((p->grid[0][2]>>i&1)?bit:0);
        q->accent[j/16][2]=(q->accent[j/16][2]&~bit)|((p->accent[0][2]>>i&1)?bit:0);
        q->bass[j]=p->bass[i];q->chop[2][j]=p->chop[2][i];
        q->shape[a][2][j]=p->shape[a][2][i];q->rule[a][2][j]=p->rule[a][2][i];
        q->bassStyle[a][j]=p->bassStyle[a][i];
        q->sound[a][2][j]=p->sound[a][2][i];q->detail[a][2][j]=p->detail[a][2][i];
        p=q;e->blending=1;
    }
    int firstMoodBar=e->moodBar+8-e->step/16;
    e->selectiveDelay=0;
    for(int l=0;l<4&&!e->selectiveDelay;l++)for(int bar=0;bar<p->bars;bar++){
        unsigned hits=l==3&&overlay?chordHits(p,bar,(firstMoodBar+bar)&7):p->grid[bar][l];
        for(int j=0;j<16;j++)if((hits&(1u<<j))&&(p->rule[p->activePattern][l][16*bar+j]>>2)){
            e->selectiveDelay=1;break;
        }
        if(e->selectiveDelay)break;
    }
    for(int l=0;l<5;l++)if(e->skipPad[l]==e->step+1){
        if(e->skipPattern[l]==p->activePattern)mask|=1<<l;
        e->skipPad[l]=0;
    }
    e->rolling=0;
    if(remixTick(e,written,mask))mask|=8;
    if(p->texture.acid&&!(mask&4)&&!(p->lock&4))acidReply(e,p,overlay);
    for(int l=0;l<4;l++){
        int bits=p->grid[e->step/16][l];
        if(l==3&&overlay&&!(p->texture.slices&&(e->own[3].frames||(e->noteEvent&&p->file[3][0]))&&!(p->useFactory&8))){
            bits=chordHits(p,e->step/16,e->moodBar);
            if(bits&&p->texture.arp&&!(p->lock&8))bits=0x5555;
        }
        int j=e->step&15;
        int freeHit=!(p->lock&(1<<l))&&!(p->composer[p->activePattern].pinned[e->step/16][l]&(1<<j));
        if(e->liveNow&&(!e->trackIndex||bits))bits=liveHits(p,e->liveNow,l,e->step/16,e->moodBar,bits);
        if(mask&(1<<l))continue;
        // Keep the written rhythm intact. Thin ghost positions before offbeats and downbeats.
        if(l==1&&p->thinning&&freeHit&&!p->chop[1][e->step]&&
           !p->rule[p->activePattern][1][e->step]&&!p->shape[p->activePattern][1][e->step].repeats){
            int rank=(j&1?1:j&2?51:76)+(e->step*17%25);
            if(p->thinning>=rank)continue;
        }
        int move=l<2&&freeHit?rhythmChoice(p,e,l,bits):-1;
        if(move>=0)e->rhythmPulse[move]=2;
        if(!(bits&(1u<<j))){
            if(move>=0){
                int drum=move==5?(j==15?4:j==13?3:1):((int[]){0,1,3,2,0})[move];
                PadNote hit={.lane=l,.drum=drum};
                float gain=(move==0?.12f:.22f)+p->rhythmDepth[move]*(move==0?.003f:.005f);
                triggerAt(e,p,l,0,1,e->step,&hit,gain,-1);
                continue;
            }
            if(l==1&&e->gravity.preview&&!e->liveNow&&!e->trackIndex&&!e->stage.mode){
                int ball=gravityBall(&e->gravity,p,e->step);
                if(ball>=0){
                    PadNote hit={.lane=1,.drum=gravityDrum(ball)};
                    triggerAt(e,p,1,0,1,e->step,&hit,gravityLevel(ball,j)*.01f,-1);
                }
            }
            continue;
        }
        if(!due(p->rule[p->activePattern][l][e->step]&3,e->pass))continue;
        int chance=soundValue(p,l,e->step,4);
        int seedSlot=(e->blendMask&(1<<l))?e->rideTarget-1:p->activePattern;
        if(!hitDue(e->detailClock,l,seedSlot,chance))continue;
        trigger(e,p,l,p->chop[l][e->step],1);
        int rolls=p->shape[p->activePattern][l][e->step].repeats;
        if(building&&l==1&&freeHit&&!rolls&&move<0&&toDrop<=2&&
           !p->rule[p->activePattern][1][e->step]&&!p->chop[1][e->step]&&
           ((toDrop==1&&j>=8)||(toDrop==2&&j==14)))rolls=j>=14&&toDrop==1?2:1;
        if(move==4||move==5)rolls=p->rhythmDepth[move]>=85&&j==15?2:1;
        if(e->liveNow==LIVE_FILL&&l==1&&freeHit&&(j==12||j==15)&&!rolls)rolls=1;
        if(rolls){e->rollParts[l]=rolls+1;e->rollLeft[l]=rolls;e->rolling|=1u<<l;}
    }
    p=written;
    if(e->pending&&(p->snap!=2||!(e->step%2))){
        for(int l=0;l<5;l++)if(e->pending&(1u<<l))trigger(e,p,l,e->queuedSlice[l],0);
        e->pending=0;
    }
    if(!(e->liveVox&&e->liveVox->source)&&!(mask&16)&&(p->vocalGrid[e->step/16]&(1u<<(e->step%16))))playLane(e,p,4);
    e->breathQuarter=SR*30.0/p->bpm*(e->step%2?100-p->swing:p->swing)/(100.*BREATH_POINTS);
    e->remaining+=e->breathQuarter*BREATH_POINTS;
    // Cancel floating-point residue at exact sample boundaries after swing pairs.
    double nearest=floor(e->remaining+.5);
    if(fabs(e->remaining-nearest)<1.e-8)e->remaining=nearest;
}
static double rollBoundary(Engine *e,const Project *p){
    if(e->blending)p=&e->blended;
    double next=0,duration=e->breathQuarter*BREATH_POINTS;
    static const float level[]={1,.82f,.70f,.60f};
    for(int lane=0;lane<4;lane++)if(e->rolling&(1u<<lane)){
        double threshold=duration*e->rollLeft[lane]/e->rollParts[lane];
        if(e->remaining<=threshold){
            int index=e->rollParts[lane]-e->rollLeft[lane];
            if(!(layerMutes(e,p)&(1<<lane)))
                triggerAt(e,p,lane,p->chop[lane][e->step],1,e->step,NULL,level[index],-1);
            if(!--e->rollLeft[lane]){e->rolling&=~(1u<<lane);continue;}
            threshold=duration*e->rollLeft[lane]/e->rollParts[lane];
        }
        if(threshold>next)next=threshold;
    }
    return next;
}
#include "midi.inc"
static float sat(float v){return v/(1.f+.38f*fabsf(v));}
static float maximum(float a,float b){return a>b?a:b;}
static int16_t pcm(float v){
    v=sat(v);return (int16_t)(31000*(v>1?1:v< -1?-1:v));
}
static float interpolate(const Voice *v,int at,int channel,float frac){
    int stride=v->sample.channels,last=v->sample.frames-1;
    const int16_t *data=v->sample.pcm+channel;
    // Elapsed position always advances. Mirror the source coordinate only,
    // and clamp both cubic neighbours to this slice, including fractional rates.
    if(v->backwards){
        at=last-(at-v->cutFirst);
        if(frac>0&&at>v->cutFirst){at--;frac=1-frac;}
        else frac=0;
    }
    float b=data[at*stride];
    if(frac==0)return b;
    float a=data[(at>v->cutFirst?at-1:v->cutFirst)*stride],c=data[(at<last?at+1:last)*stride];
    float d=data[(at+2<last?at+2:last)*stride];
    return b+.5f*frac*(c-a+frac*(2*a-5*b+4*c-d+frac*(3*(b-c)+d-a)));
}
enum {SPAN=128};
static void addVoice(Voice *v,const Project *p,int muted,float breath,float bus[][2],float *word,float *echoInput,int selection,int n){
    if(v->pos>=v->sample.frames||v->fade<=0)return;
    int skip=v->wait<n?v->wait:n;v->wait-=skip;
    int first=v->sample.wordStart,last=v->sample.wordEnd;
    const WordMap *map=v->sample.words;
    if(word&&p->vocalFile[0]&&v->mixLane==4&&!map&&p->clipEchoEnd){
        first=v->sample.frames*p->clipEchoStart/1000;last=v->sample.frames*p->clipEchoEnd/1000;
    }
    if(word&&map&&selection<map->count){
        first=map->span[selection].start;last=map->span[selection].end;
    }
    int start=v->pos;
    float offset=v->frac;
    float gain=v->gain/32768;
    float gl=1,gr=1;
    if(v->mixLane>=0){
        int l=v->mixLane;
        float level=p->level[l]*.01f,pan=p->pan[l]*.02f;
        gl=level*(pan>1?2-pan:1);gr=level*(pan<1?pan:1);
    }
    if(v->mixL<0){v->mixL=gl;v->mixR=gr;}
    float lastL=0,lastR=0;
    float shade=0;
    float meter=v->meter;
    if(v->mixLane>=0&&v->mixLane<4)shade=fminf(1,p->damping[v->mixLane]*.01f);
    // One-pole filters at SR. Keep state per voice so chops and tails stay independent.
    static const float hpRate[]={0,.01145f,.02839f,.06499f,.14238f};
    static const float lpRate[]={0,.7848f,.5360f,.3189f,.1747f};
    static const float scale[]={0,2048,512,128,32};
    int fx=v->mixLane>=0&&v->mixLane<5?v->mixLane:-1;
    float hp=fx<0?0:hpRate[p->lowCut[fx]],lp=fx<0?0:lpRate[p->highCut[fx]];
    float steps=fx<0?0:scale[p->crush[fx]],unit=steps?1/steps:0;
    float toneRate=1.f/(1.f+27.f*shade*shade);
    // Resolve the pattern-local instrument once per span rather than per sample.
    const Patch *patch=v->oscillator?currentPatch(p,v->mixLane-2):NULL;
    for(int i=skip;i<n;i++){
        int advance=(int)offset,at=start+advance;
        if(at>=v->sample.frames)break;
        if(v->gateFrames>0&&!--v->gateFrames)v->gateFrames=-1;
        if(muted||v->gateFrames<0)v->fade=maximum(0,v->fade-.01f);
        float frac=offset-advance;
        float left,right;
        if(v->oscillator){
            oscSample(v,patch,&left,&right);
            left*=v->gain*v->fade;right*=v->gain*v->fade;
        }else{
            if(v->pad.left){
                padRead(v,&p->texture,&left,&right);
                left*=gain*v->fade;right*=gain*v->fade;
            }else{
            left=interpolate(v,at,0,frac)*gain*v->fade;
            right=v->sample.channels==1?left:interpolate(v,at,1,frac)*gain*v->fade;
            }
        }
        if(v->attackStep){
            v->attackGain+=v->attackStep;
            if(v->attackGain>=1){v->attackGain=1;v->attackStep=0;}
            left*=v->attackGain;right*=v->attackGain;
        }
        if(v->releaseMultiplier&&(!v->oscillator||!v->attackStep)){
            left*=v->releaseGain;right*=v->releaseGain;
            v->releaseGain*=v->releaseMultiplier;
            if(v->releaseGain<.00003f){v->fade=0;break;}
        }
        if(v->sliceLow){
            float rate=fabsf(v->sliceLow);
            v->sliceL+=rate*(left-v->sliceL);v->sliceR+=rate*(right-v->sliceR);
            if(v->sliceLow>0){left=v->sliceL;right=v->sliceR;}
            else{left-=v->sliceL;right-=v->sliceR;}
        }
        if(shade){
            v->toneLeft+=toneRate*(left-v->toneLeft);
            v->toneRight+=toneRate*(right-v->toneRight);
            left=v->toneLeft;right=v->toneRight;
        }
        if(v->hitDrive){
            float d=v->hitDrive,g=1+.52f*d;
            left=left*g/(1+d*fabsf(left));
            right=right*g/(1+d*fabsf(right));
        }
        if(v->noteDamp){
            float c=v->noteCut+v->noteSweep*v->acidEnv;
            v->acidEnv*=.99945f;
            float pair[2]={left,right};
            int stereo=v->mixLane==3||v->sample.channels==2;
            for(int ch=0;ch<=stereo;ch++){
                v->noteLow[ch]+=c*v->noteBand[ch];
                v->noteBand[ch]+=c*(pair[ch]-v->noteLow[ch]-v->noteDamp*v->noteBand[ch]);
                float x=v->noteLow[ch];
                pair[ch]=1.17f*x/(1.f+.96f*fabsf(x));
            }
            left=pair[0];right=pair[stereo];
        }else if(v->acid){
            // Resonant state-variable low-pass. Bounds keep the filter stable.
            float cutoff=.034f+(.12f+.055f*p->squelch)*v->acidEnv;
            float damping=.95f-.18f*p->squelch;
            v->acidLow+=cutoff*v->acidBand;
            v->acidBand+=cutoff*(left-v->acidLow-damping*v->acidBand);
            v->acidEnv*=.99945f;
            left=right=1.18f*v->acidLow/(1.f+.8f*fabsf(v->acidLow));
        }
        if(v->whisperLayers){
            // The two planes are synchronized articulation and air, mixed to mono.
            v->airMix+=(breath-v->airMix)*.004f;
            float air=v->airMix*(1.066667f+2.133333f*v->airMix);
            left+=air*right;right=left;
        }
        if(steps){
            left=(int)(left*steps+(left<0?-.5f:.5f))*unit;
            right=(int)(right*steps+(right<0?-.5f:.5f))*unit;
        }
        if(hp){
            v->hpL+=hp*(left-v->hpL);v->hpR+=hp*(right-v->hpR);
            left-=v->hpL;right-=v->hpR;
        }
        if(lp){
            v->lpL+=lp*(left-v->lpL);v->lpR+=lp*(right-v->lpR);
            left=v->lpL;right=v->lpR;
        }
        v->mixL+=(gl-v->mixL)*.008f;v->mixR+=(gr-v->mixR)*.008f;
        left*=v->mixL;right*=v->mixR;
        // Soften hard sample and slice endpoints, including resonant filter state.
        int remaining=v->sample.frames-at;
        if(remaining<96&&v->sample.frames>=192){
            float edge=remaining*(1.f/96);
            left*=edge;right*=edge;
        }
        meter=maximum(meter,maximum(fabsf(left),fabsf(right)));
        if(v->sliceSend)echoInput[i]+=.5f*(left+right)*v->sliceSend;
        else if(v->stepEcho)echoInput[i]+=.5f*(left+right);
        if(word&&at>=first&&at<last){
            int edge=at-first;
            if(edge>last-at)edge=last-at;
            float gate=edge<32?edge/32.f:1.f;
            word[i]+=.5f*(left+right)*gate;
        }
        lastL=left;lastR=right;bus[i][0]+=left;bus[i][1]+=right;if(!v->pad.left)offset+=v->oscillator?1:v->delta;
        if(!v->fade)break;
        if(v->glideFrames>0){v->delta+=v->glideStep;if(!--v->glideFrames)v->delta=v->targetDelta;}
    }
    v->meter=meter;v->lastLeft=lastL;v->lastRight=lastR;
    int whole=(int)offset;v->pos=start+whole;v->frac=offset-whole;
}
void setRepeatReady(Engine *e,int active){
    active=!!active;
    if(active==e->repeatReady)return;
    e->repeatReady=active;e->repeatDivision=0;
    if(!active){e->echoPressed=e->echoWrite=e->slipWrite=0;}
}
void setBeatRepeat(Engine *e,int division){
    int next=e->repeatReady&&division>=1&&division<=4?division:0;
    if(next&&e->repeatDivision!=next)e->repeatSpent=0;
    e->repeatDivision=next;
}
void setRepeatMode(Engine *e,int reverse){
    int next=!!reverse;
    if(e->repeatDivision&&next!=e->repeatMode)e->repeatSpent=0;
    e->repeatMode=next;
}
static int echoGate(Engine *e,const Project *p,int held){
    if(!held){e->echoOutActive=0;return 1;}
    if(e->echoOutActive)return 1;
    if(!p||!p->bpm)return 0;
    int length=(SR*60+p->bpm/2)/p->bpm;
    if(length>e->repeatValid)return 0;
    e->echoOutActive=1;e->echoOwner=p->activePattern;
    e->echoOutAt=(e->repeatAt-length)&(REPEAT_HISTORY-1);
    e->echoOutLeft=length;
    return 1;
}
int setEchoOut(Engine *e,const Project *p,int held){
    if(!held){e->echoPressed=e->echoWrite=0;return 1;}
    if(!e->repeatReady||!e->playing||!echoGate(e,p,1))return 0;
    e->echoPressed=1;return 1;
}
// Capture only live input. Untouched lanes keep their earlier pass.
// Playback never feeds a pattern gesture back into the arrangement.
static void songMotion(Engine *e,Project *p){
    e->songRead=(SongPoint){0};
    if(!e->playing||!e->trackIndex||e->step<0)return;
    int i=e->sectionBar*32+(e->step&15)*2+e->breathSub/2;
    SongPoint *cell=&p->songFX[e->trackIndex-1][i],pt=*cell;
    if(e->songWrite){
        Sweep *s=&e->sweep;
        if(s->down)pt.sweep=1+s->mode*10201+s->x*101+s->y;
        if(e->repeatReady&&e->repeatDivision)
            pt.slip=(pt.slip&16)|(e->repeatDivision+4*e->repeatMode);
        if(e->throwD)pt.slip|=16;
        if(e->echoPressed)pt.echo|=128;
        if(e->feedbackTouch)pt.echo=(pt.echo&128)|e->feedbackTouch;
        if(pt.sweep!=cell->sweep||pt.slip!=cell->slip||pt.echo!=cell->echo){
            *cell=pt;e->songEdits++;
        }
    }
    e->songRead=pt;
}
static void echoMotion(Engine *e,Project *p){
    int k=p->activePattern;
    EchoRide *r=&p->echoes[k];
    int value=0;
    if(!e->playing||e->echoWrite!=k+1)e->echoWrite=0;
    if(!e->playing||e->feedbackWrite!=k+1)e->feedbackWrite=0;
    if(e->playing&&r->on&&(unsigned)e->step<STEPS){
        uint8_t *cell=&r->point[e->step*BREATH_POINTS+e->breathSub];
        if(e->echoWrite&&e->echoPressed)*cell|=128;
        if(e->feedbackWrite&&e->feedbackTouch)*cell=(*cell&128)|e->feedbackTouch;
        value=*cell;
    }
    if(e->songRead.echo&127)value=(value&128)|(e->songRead.echo&127);
    value|=e->songRead.echo&128;
    e->feedbackRead=e->feedbackTouch?e->feedbackTouch:(value&127);
    // Adjacent patterns can both hold Out at the seam. A new recorded
    // hold catches the incoming boundary even when there was no dry cell.
    if(!e->echoPressed&&e->echoOwner!=k&&(value&128))e->echoOutActive=0;
    echoGate(e,p,e->playing&&(e->echoPressed||(value&128)));
}
static void captureRepeat(Engine *e,int bpm,int division,int mode){
    static const int subdivisions[]={1,1,2,4,3};
    int unit=bpm*subdivisions[division];
    if(unit<=0)return;
    int period=(SR*60+unit/2)/unit;
    if(period<REPEAT_EDGE*2||period>REPEAT_MAX||period>e->repeatValid)return;
    int pre=e->repeatValid-period;
    if(pre>REPEAT_EDGE)pre=REPEAT_EDGE;
    int count=pre+period;
    int index=(e->repeatAt-count)&(REPEAT_HISTORY-1);
    int first=REPEAT_HISTORY-index;if(first>count)first=count;
    memcpy(e->repeatLoop,e->repeatHistory+index,first*sizeof(e->repeatLoop[0]));
    if(first<count)memcpy(e->repeatLoop+first,e->repeatHistory,(count-first)*sizeof(e->repeatLoop[0]));
    e->repeatPre=pre;e->repeatLength=period;e->repeatPhase=0;e->repeatWet=0;
    e->repeatPlaying=division;e->repeatPlayingMode=mode;
    if(mode)e->repeatSpent=1;
}
static void repeatBlock(Engine *e,Project *p,int16_t *out,int frames){
    int k=p->activePattern;
    SlipRide *lane=&p->slips[k];
    int cmd=e->playing&&e->repeatReady&&e->repeatDivision?e->repeatDivision+4*e->repeatMode:0;
    if(!e->playing||e->slipWrite!=k+1)e->slipWrite=0;
    if(e->playing&&lane->on&&(unsigned)e->step<STEPS){
        int pos=e->step*BREATH_POINTS+e->breathSub;
        if(cmd&&e->slipWrite)lane->point[pos]=cmd;
        if(!cmd)cmd=lane->point[pos];
    }
    if(!e->repeatDivision&&(e->songRead.slip&15))cmd=e->songRead.slip&15;
    if(cmd!=e->slipTarget){e->slipTarget=cmd;e->repeatSpent=0;}
    int mode=cmd>4,division=cmd-mode*4;
    if(!e->repeatLength&&cmd&&!e->repeatSpent)captureRepeat(e,p->bpm,division,mode);
    // Prime across pattern and page boundaries. Never recycle a stopped song.
    if(e->playing){
        int first=REPEAT_HISTORY-e->repeatAt;if(first>frames)first=frames;
        memcpy(e->repeatHistory+e->repeatAt,out,first*sizeof(e->repeatHistory[0]));
        if(first<frames)memcpy(e->repeatHistory,out+2*first,(frames-first)*sizeof(e->repeatHistory[0]));
        e->repeatAt=(e->repeatAt+frames)&(REPEAT_HISTORY-1);
        e->repeatValid+=frames;if(e->repeatValid>REPEAT_HISTORY)e->repeatValid=REPEAT_HISTORY;
    }
    else e->repeatAt=e->repeatValid=0;
    if(!e->repeatLength)return;
    int length=e->repeatLength,pre=e->repeatPre;
    int holding=e->repeatPlaying==division&&e->repeatPlayingMode==mode;
    for(int i=0;i<frames;i++){
        int phase=e->repeatPhase;
        if(holding&&(!e->repeatPlayingMode||phase<length-REPEAT_EDGE)){if(e->repeatWet<REPEAT_EDGE)e->repeatWet++;}
        else if(--e->repeatWet<=0){e->repeatWet=e->repeatPlaying=e->repeatLength=0;break;}
        int join=phase-(length-REPEAT_EDGE);
        for(int ch=0;ch<2;ch++){
            int wet=e->repeatLoop[pre+(e->repeatPlayingMode?length-1-phase:phase)][ch];
            if(join>=0&&!e->repeatPlayingMode){
                // Cross into the captured pre-roll so the downbeat stays at its exact period.
                int arriving=pre+join-REPEAT_EDGE;if(arriving<0)arriving=0;
                wet+=(e->repeatLoop[arriving][ch]-wet)*(join+1)/REPEAT_EDGE;
            }
            int dry=out[2*i+ch];
            out[2*i+ch]=(int16_t)(dry+(wet-dry)*e->repeatWet/REPEAT_EDGE);
        }
        if(++e->repeatPhase==length)e->repeatPhase=0;
    }
}
/* A topology-preserving state-variable low-pass. One coefficient set serves
 * both channels. The integrator states stay separate for stereo material. */
static void resonantBus(Engine *e,float bus[2],float g,float damping,float trim,float wet){
    float a1=1.f/(1.f+g*(g+damping));
    float a2=g*a1,a3=g*a2;
    for(int ch=0;ch<2;ch++){
        float v3=bus[ch]-e->resLow[ch];
        float band=a1*e->resBand[ch]+a2*v3;
        float low=e->resLow[ch]+a2*e->resBand[ch]+a3*v3;
        e->resBand[ch]=2.f*band-e->resBand[ch];
        e->resLow[ch]=2.f*low-e->resLow[ch];
        // Softly limit elevated filter peaks while preserving low-level dynamics.
        float shaped=low*trim;
        shaped/=1.f+.18f*fabsf(shaped);
        bus[ch]+=(shaped-bus[ch])*wet;
    }
}
enum {ECHO_RAMP=160};
static int echoIndex(int write,int back){
    int at=write-back;return at<0?at+SR:at;
}
static void readEchoHead(const Engine *e,int numerator,int denominator,float head[2]){
    int at=echoIndex(e->dp,e->echoDelay*numerator/denominator);
    head[0]=e->delay[0][at];head[1]=e->delay[1][at];
    if(e->echoRetime){
        int prev=echoIndex(e->dp,e->echoPreviousDelay*numerator/denominator);
        float fade=e->echoRetime*(1.f/ECHO_RAMP);
        for(int ch=0;ch<2;ch++)head[ch]+=fade*(e->delay[ch][prev]-head[ch]);
    }
}
static float rampEcho(float current,float target){
    if(current==target)return current;
    return current<target?fminf(target,current+1.f/ECHO_RAMP):fmaxf(target,current-1.f/ECHO_RAMP);
}
/* Preserve the original delay as the neutral route. Each alternative uses the
 * same two delay lines, so changing echo style can keep the existing repeats. */
static void colorEcho(Engine *e,const Project *p,const float head[2],const float mix[2],
                      float word,float hit,float send,float space,const float capture[2],float live,const float *route,int focus){
    float half[2]={0},three[2]={0};
    for(int k=0;k<3;k++)e->echoStyle[k]=rampEcho(e->echoStyle[k],p->djEchoMode==k+1);
    float clean=e->echoStyle[0],tape=e->echoStyle[1],wide=e->echoStyle[2];
    float classic=fmaxf(0,1.f-clean-tape-wide);
    if(wide){readEchoHead(e,1,2,half);readEchoHead(e,3,4,three);}
    float oldFeedback=e->feedbackRead?(e->feedbackRead-1)*.01f:p->lastEcho?p->feedback*.01f:.53f+.13f*space;
    float feedback=fminf(.80f,(e->feedbackRead?e->feedbackRead-1:p->feedback)*.01f);
    float dry=.5f*(mix[0]+mix[1]);
    float oldInput=(p->lastEcho?word*(.92f+.3f*send):dry*(e->selectiveDelay?(e->throwD?.74f:0):send))+hit*(.85f+.25f*send);
    float global=(!e->selectiveDelay&&!p->lastEcho?p->delay*.006f:0)+.88f*e->echoThrow;
    float programmed=(p->lastEcho?word*(.92f+.3f*send):0)+hit*(.85f+.25f*send);
    if(route){
        global=.55f+.4f*send+.48f*e->echoThrow;
        oldInput=.5f*(route[0]+route[1])*global+programmed;
    }
    if(focus){
        global=.88f*e->echoThrow;
        oldInput=programmed+dry*global;
        route=NULL;
    }
    if(e->echoDip>0&&!e->throwD){
        global*=1-e->echoDip;
        oldInput=programmed+(oldInput-programmed)*(1-e->echoDip);
    }
    float oldDark[2]={0},tapeTap[2]={0};
    for(int ch=0;ch<2;ch++){
        if(classic)oldDark[ch]=e->dark[ch]+(head[ch]-e->dark[ch])*(.22f-.08f*space);
        if(tape){
            e->echoColor[ch]+=.13f*(head[ch]-e->echoColor[ch]);
            e->echoDC[ch]+=.0045f*(e->echoColor[ch]-e->echoDC[ch]);
            tapeTap[ch]=e->echoColor[ch]-e->echoDC[ch];
        }
    }
    for(int ch=0;ch<2;ch++){
        int other=1-ch;
        float in=(global*(route?route[ch]:mix[ch])+programmed)*live+capture[ch];
        float write=0,wet=0;
        if(classic){
            write=classic*sat((ch?.12f:1.f)*oldInput*live+capture[ch]+oldFeedback*oldDark[other]);
            wet=classic*oldDark[ch];
        }
        if(clean){
            float value=in+feedback*head[other];
            write+=clean*(value/(1.f+.13f*fabsf(value)));
            wet+=clean*head[ch];
        }
        if(tape){
            float value=in*1.14f+feedback*(.76f*tapeTap[other]+.24f*tapeTap[ch]);
            write+=tape*(value/(1.f+.64f*fabsf(value)));
            wet+=tape*tapeTap[ch];
        }
        if(wide){
            float side=ch?.15f*half[0]+.52f*three[0]:.53f*half[1]+.12f*three[1];
            write+=wide*sat(in+feedback*(.73f*head[other]+.27f*head[ch]));
            wet+=wide*(.68f*head[ch]+side);
        }
        e->delay[ch][e->dp]=write;e->dark[ch]=wet;
    }
}
static int focusedEcho(const Engine *e,const Project *p){
    // A tagged slice takes over the automatic send, leaving explicit throws,
    // step sends, word echo and already circulating repeats intact.
    int sliceEcho=0;
    if((p->texture.slices==1||p->texture.slices==3)&&!(p->useFactory&8)&&e->own[3].frames)
    {
        for(int j=0;j<16;j++)sliceEcho|=p->sliceFX[j].echo;
        for(int j=0;!sliceEcho&&j<16*p->bars;j++){
            if((p->stepFX[p->activePattern][j]>>17)>1&&hitPad(p,j)>=0)sliceEcho=1;
        }
    }
    return sliceEcho;
}
// Four all-pass stages and a variable, interpolated delay. The LFOs
// update once per block and the wet levels ramp across mode changes.
static void chordColor(Engine *e,const Project *p,int n){
    float a=e->fxPhase;
    float coeff[2]={.74f+.21f*sinf(a),.74f+.21f*sinf(a+.62f)};
    float rate=p->bpm*(6.2831853f/(60*16*SR));
    float d=159+52*sinf(3*a)+4*sinf(29*a);
    float end=a+n*rate;
    float inc=(159+52*sinf(3*end)+4*sinf(29*end)-d)/n;
    e->fxPhase=end>6.2831853f?end-6.2831853f:end;
    for(int i=0;i<n;i++,d+=inc){
        e->phMix=rampEcho(e->phMix,p->chordFX&1);
        e->wowMix=rampEcho(e->wowMix,(p->chordFX>>1)&1);
        int j=(e->tapeHead-(int)d)&511;
        for(int c=0;c<2;c++){
            float dry=e->laneBuf[3][i][c],x=dry;
            for(int h=0;h<4;h++){
                float y=e->phaseMemory[c][h]-coeff[c]*x;
                e->phaseMemory[c][h]=x+coeff[c]*y;
                x=y;
            }
            float v=dry+.46f*e->phMix*(x-dry);
            float *buf=e->tapeLine[c];
            buf[e->tapeHead]=v;
            float delayed=buf[j]+(d-(int)d)*(buf[(j-1)&511]-buf[j]);
            e->laneBuf[3][i][c]=v+e->wowMix*(delayed-v);
        }
        e->tapeHead=(e->tapeHead+1)&511;
    }
}
#include "livevox.inc"
#include "master.inc"
#include "vhs.inc"
#include "sweep.inc"
void render(Engine *e,Project *p,int16_t *out,int frames){
    int sliceEcho=focusedEcho(e,p);
    int blockFrames=frames;
    e->barEdge=-1;
    static const float beatTime[]={45.f,60.f,30.f,20.f};
    int delay=(int)(SR*beatTime[p->djBeat<4?p->djBeat:0]/p->bpm+.5f);
    if(delay>=SR)delay=SR-1;
    int custom=p->djEchoMode||p->djBeat;
    if(!e->echoDelay)e->echoDelay=delay;
    if(delay!=e->echoDelay){
        e->echoPreviousDelay=e->echoDelay;e->echoDelay=delay;
        e->echoRetime=ECHO_RAMP;
    }
    e->echoWasCustom=custom;
    float depth=p->ducking==2?.55f:p->ducking==1?.28f:0;
    int ducking=depth>0||e->duckDepth>.001f;
    float release=1-p->bpm/(SR*60.f*.23f);
    e->peak[0]*=.88f; e->peak[1]*=.88f;e->echo*=.93f;
    while(frames){
        if(e->playing&&e->remaining<=0){
            tick(e,p);
            if(!(e->step&15))sliceEcho=focusedEcho(e,p);
            if(e->playing&&!(e->step&15))e->barEdge=blockFrames-frames;
        }
        int readPad=p->padMotionOn&&!e->padMotionWrite&&e->playing&&e->step>=0&&e->step<STEPS;
        int morph=readPad?p->padMorph[e->step]:p->morph;
        int roomLevel=readPad?p->padRoom[e->step]:p->room;
        if(e->blendFx&&e->playing){
            int target=((int[]){0,0,50,100})[p->blend[p->activePattern].fx];
            morph+=(target-morph)*e->blendFx/100;
        }
        if(morph>100)morph=100;
        if(roomLevel>100)roomLevel=100;
        float space=1-fabsf(morph-50.f)/50.f;
        float steel=maximum(0,(morph-50.f)/50.f);
        float send=.33f*space+.004f*p->delay+(e->throwD?.74f:0);
        float room=.48f*space+.003f*roomLevel+(e->throwR?.75f:0);
        int role=autoRole(e,p);
        float phase=role?partPhase(e,p):0,formGoal=1;
        if(role==1){
            if(e->trackIndex==1)formGoal=.32f+.68f*phase;
            if(e->trackIndex==p->sectionCount)formGoal=1-phase*phase;
        }
        if(role==4){send+=phase*.42f;room+=phase*.24f;formGoal=1-.22f*phase;}
        if(role==2)room+=.22f;
        int n=frames<SPAN?frames:SPAN;
        if(e->playing){
            double boundary=0;
            int songClock=e->songWrite;
            if(e->trackIndex&&e->step>=0){
                const SongPoint *s=&p->songFX[e->trackIndex-1][32*e->sectionBar+2*(e->step&15)];
                songClock|=s[0].echo|s[0].slip|s[0].sweep|s[1].echo|s[1].slip|s[1].sweep;
            }
            if(songClock||e->breathWrite==BREATH_WRITING||p->breathReplay||e->liveVox||p->echoes[p->activePattern].on||p->slips[p->activePattern].on||p->rides[p->activePattern].on||p->throws[p->activePattern].on||p->ambience.replay[p->activePattern]){
                boundary=(BREATH_POINTS-1-e->breathSub)*e->breathQuarter;
                while(e->breathSub<BREATH_POINTS-1&&e->remaining<=boundary){
                    e->breathSub++;sampleBreath(e,p);boundary-=e->breathQuarter;
                }
                if(e->breathSub==BREATH_POINTS-1)boundary=0;
            }
            if(e->liveVox)vocalMotion(e->liveVox,p,e->step,e->breathSub);
            if(e->rolling){
                double roll=rollBoundary(e,p);if(roll>boundary)boundary=roll;
            }
            if(e->callIndex<e->callEnd){
                double event=callBoundary(e,p);
                if(event>boundary)boundary=event;
            }
            int until=(int)ceil(e->remaining-boundary);
            if(n>until)n=until;
            e->remaining-=n;
        }
        songMotion(e,p);
        int hand=e->throwD;
        if(!hand&&(e->songRead.slip&16)){e->throwD=1;send+=.74f;}
        echoMotion(e,p);
        if(e->callFlash>0)e->callFlash-=n;
        const Video *film=&p->video[p->activePattern];
        int useFilm=film->on||e->film.active;
        float siren[SPAN][2]={0};
        float duckBus[SPAN][2]={0},tonal[SPAN][2]={0},kit[SPAN][2]={0},word[SPAN]={0},echoInput[SPAN]={0};
        if(e->liveVox)liveVoxBlock(e->liveVox,e,p,tonal,n,e->barEdge==blockFrames-frames);
        float breath=effectiveBreath(e,p)*.01f;
        int muted=layerMutes(e,p);
        if(p->byLane)memset(e->sends,0,n*sizeof e->sends[0]);
        prepareThrows(e,p,n);
        unsigned processed=0;
        for(int l=0;l<5;l++){
            Strip f=p->strip[l];
            if((e->toss.mask&(1u<<l))||((l==3||l==4)&&(e->vinyl[l-3].drive||
                  (p->printColor&&(l==3?p->printBpm:p->layerBpm))))||
               (l==3&&(p->chordFX||e->phMix||e->wowMix||p->texture.wet||e->grains.gain||e->grains.punch))||p->swell[l]||e->reduction[l]||(p->byLane&&(p->echoSend[l]||p->roomSend[l]||e->sendGain[l][0]||e->sendGain[l][1]))||f.low||f.high||f.squeeze||fabsf(e->fx[l].low)+fabsf(e->fx[l].high)+e->fx[l].amount>.0001f){
                processed|=1u<<l;
                memset(e->laneBuf[l],0,n*sizeof(e->laneBuf[l][0]));
            }
        }
        for(int j=0;j<24;j++){
            Voice *v=&e->voice[j];
            float (*bus)[2]=v->drum?kit:ducking&&(v->mixLane==2||v->mixLane==3||(v->mixLane==4&&p->layerBpm))?duckBus:tonal;
            int silent=(v->lane<5&&(muted&(1<<v->lane)))||(e->soloMask&&v->mixLane>=0&&!(e->soloMask&(1u<<v->mixLane)));
            if(v->mixLane>=0&&(processed&(1u<<v->mixLane)))bus=e->laneBuf[v->mixLane];
            // Offline stems run the entire sequencer to preserve timing, voice allocation and kick ducking.
            // Silence before the strip, sends and voice-steal tail. stemOnly is immutable during a pass.
            if(e->stemOnly&&e->stemOnly!=v->mixLane+1)v->gain=0;
            addVoice(v,p,silent,breath,v->sirenVoice?siren:bus,p->lastEcho&&v->sample.wordEnd>0?word:NULL,echoInput,p->echoWord,n);
        }
        if(p->texture.wet||e->grains.gain||e->grains.punch)
            grains(e,p,n);
        for(int l=3;l<=4;l++)if(e->vinyl[l-3].drive||
            (p->printColor&&(l==3?p->printBpm:p->layerBpm)))printTone(e,p,l,n);
        if(p->chordFX||e->phMix||e->wowMix)chordColor(e,p,n);
        for(int l=0;l<5;l++)if(processed&(1u<<l))
            processStrip(e,p,l,n,l<2?kit:ducking&&(l<4||p->layerBpm)?duckBus:tonal);
        float airTarget=swellTarget(e,p,5);
        int auxSend=(e->toss.mask&32)||p->swell[5]||e->reduction[5]||(p->byLane&&(p->echoSend[5]||p->roomSend[5]||e->sendGain[5][0]||e->sendGain[5][1]));
        float (*auxDest)[2]=ducking?duckBus:tonal;
        float (*aux)[2]=auxSend?e->laneBuf[5]:auxDest;
        if(auxSend)memset(aux,0,n*sizeof aux[0]);
        if(!e->stemOnly||e->stemOnly>=6)mixHeads(e,p,aux,n);
        if((p->air.on||e->air.gain>0)&&(!e->stemOnly||e->stemOnly==6)){
            float goal=p->air.on&&!e->soloMask?p->air.level*.01f:0;
            e->air.gain+=(goal-e->air.gain)*(.004f*n);
            airMix(&e->air.sound,aux,n,e->air.gain);
            if(!p->air.on&&e->air.gain<.0001f){
                memset(&e->air.sound,0,sizeof e->air.sound);e->air.gain=0;
            }
        }
        if((p->phraseInk.on||e->inkRun.gain>0)&&(!e->stemOnly||e->stemOnly==6)){
            InkRun *r=&e->inkRun;
            float goal=p->phraseInk.on&&!e->soloMask?p->phraseInk.level*.01f:0;
            r->gain+=(goal-r->gain)*fminf(1,.004f*n);
            airMix(&r->sound,aux,n,r->gain);
            if(!goal&&r->gain<.0001f)memset(r,0,sizeof *r);
        }
        NatureRun *nr=&e->nature;
        if(!e->stemOnly||e->stemOnly==6){
            float (*ambience)[2]=aux;
            float gain=e->soloMask?0:1;
            if(p->nature.texture)nr->linger=SR;
            if(nr->linger>0){
                weatherMix(&nr->weather,ambience,n,p->nature.texture,gain*p->nature.volume*.01f);
                if((nr->linger-=n)<=0)memset(&nr->weather,0,sizeof nr->weather);
            }
            int pressure=nr->input?nr->input:
                p->nature.repeat&&e->playing&&!nr->writing?nr->playing:0;
            if(pressure)nr->decay=SR*7;
            if(nr->decay>0){
                int note=48+p->key+moodTone(p->nature.degree,0);
                bowlMix(&nr->bowl,ambience,n,note,pressure,gain);
                if((nr->decay-=n)<=0)memset(&nr->bowl,0,sizeof nr->bowl);
            }
        }
        if((p->drone||e->droneRun.chord[0].mode||e->droneRun.chord[1].mode)&&
           (!e->stemOnly||e->stemOnly==6))droneMix(e,p,aux,n);
        if(auxSend)for(int i=0;i<n;i++){
            float amount=swellGain(e,5,airTarget);
            aux[i][0]*=amount;aux[i][1]*=amount;
            auxDest[i][0]+=aux[i][0];auxDest[i][1]+=aux[i][1];
            if(e->toss.mask&32)feedThrow(&e->toss,5,i,.5f*(aux[i][0]+aux[i][1]));
            if(p->byLane)feedSend(e,5,i,aux[i][0],aux[i][1],p->echoSend[5]*.01f,p->roomSend[5]*.01f);
        }
        if(e->stealLeft){
            int count=e->stealLeft<n?e->stealLeft:n;
            for(int i=0;i<count;i++){
                int at=e->stealPos;
                for(int ch=0;ch<2;ch++){
                    tonal[i][ch]+=e->steal[0][at][ch];kit[i][ch]+=e->steal[1][at][ch];
                    e->steal[0][at][ch]=e->steal[1][at][ch]=0;
                }
                e->stealPos=(at+1)&31;
            }
            e->stealLeft-=count;
        }
        int shimmer=e->shineWrite==p->activePattern+1?e->shineInput:shimmerValue(p,e->step,e->breathSub,e->playing,e->shineWrite);
        int fc=(p->motionOn&&e->playing&&!e->writeMotion&&e->step>=0)?p->motion[e->step]:p->filter;
        fc-=(int)(fc*.88f*e->driftNow[2]);
        float target=.025f+.83f*(fc*.01f)*(fc*.01f);
        if(role){
            float scale=role==1?(e->trackIndex<=p->sectionCount/2?.45f+.45f*phase:1-.64f*phase):
                        role==2?.49f+.18f*phase:role==4?.48f+.54f*phase:role==5?1.12f:.9f;
            fc=(int)fminf(100,fc*scale);
            target=.025f+.83f*fc*fc*.0001f;
        }else if(e->trackIndex&&p->energy[e->trackIndex-1]&&!p->motionOn){
            int part=e->trackIndex-1;
            int level=p->energy[part];
            float t=(e->sectionBar+(e->step%16)/16.f)/p->sections[part].bars;
            float rise=part+1<p->sectionCount?p->energy[part+1]-level:-2;
            float tone=fc+8*(level-4)+6*rise*t;
            tone=tone<12?12:tone>100?100:tone;
            target=.025f+.83f*tone*tone*.0001f;
        }
        int res=p->motionOn&&p->resMotionOn&&e->playing&&!e->writeMotion&&e->step>=0?p->motionRes[e->step]:p->resonance;
        res+=(int)((100-res)*.75f*e->driftNow[3]);
        float amount=res>=100?1.f:res*.01f;
        int resActive=amount>0||e->resWet>.00001f;
        float g=0,damping=0,trim=1,wet=0;
        if(resActive){
            float x=fc>=100?1.f:fc*.01f;
            // g=tan(pi*f/SR), spanning roughly 70 Hz to 10.5 kHz.
            g=.0067f+x*(.075f+1.52f*x*x);
            damping=1.f/(.7071f+4.30f*amount*amount);
            trim=1.f/(1.f+.64f*amount);
            wet=fminf(1.f,12.5f*amount);
            if(!e->resWet){
                e->resG=g;e->resDamping=damping;e->resTrim=trim;
                memset(e->resBand,0,sizeof(e->resBand));
                memset(e->resLow,0,sizeof(e->resLow));
            }
        }else e->resWet=0;
        int colored=p->djEchoMode||e->echoStyle[0]||e->echoStyle[1]||e->echoStyle[2];
        for(int i=0;i<n;i++){
        float *mix=tonal[i],*drums=kit[i];
        if(ducking){
            e->duckDepth+=.008f*(depth-e->duckDepth);
            e->duckLevel+=.014f*(e->duckTrigger-e->duckLevel);e->duckTrigger*=release;
            float gain=1-e->duckDepth*e->duckLevel;
            mix[0]+=duckBus[i][0]*gain;mix[1]+=duckBus[i][1]*gain;
        }
        // The siren has a private mono feedback tap with a short stereo offset.
        // Latch its tempo through the tail so a cue cannot jump the read head.
        float trail=0;
        if(e->sirenLeft){
            if(!e->sirenTime)e->sirenTime=SR*45/(p->bpm<70?70:p->bpm);
            int at=e->sirenAt,delay=e->sirenTime;
            float tap=e->sirenValid>=delay?e->sirenLine[at]:0;
            int early=at+SR/62;
            if(early>=delay)early-=delay;
            float side=e->sirenValid>=delay-SR/62?e->sirenLine[early]:0;
            e->sirenLow+=.28f*(tap-e->sirenLow);
            e->sirenLine[at]=sat(siren[i][0]+.64f*e->sirenLow);
            if(e->sirenValid<delay)e->sirenValid++;
            e->sirenAt=at+1==delay?0:at+1;
            trail=.72f*e->sirenLow;
            float fade=e->sirenLeft<SR/2?e->sirenLeft/(SR*.5f):1.f;
            mix[0]+=(siren[i][0]+trail)*fade;
            mix[1]+=(siren[i][1]+.48f*e->sirenLow+.24f*side)*fade;
            if(!--e->sirenLeft){
                e->sirenAt=e->sirenTime=e->sirenValid=0;e->sirenLow=0;
            }
        }
        float masterCut=target;
        if(resActive){
            e->resG+=(g-e->resG)*.0035f;
            e->resDamping+=(damping-e->resDamping)*.0035f;
            e->resTrim+=(trim-e->resTrim)*.0035f;
            e->resWet+=(wet-e->resWet)*.005f;
            if(wet==1.f&&e->resWet>.9999f)e->resWet=1.f;
            if(!wet&&e->resWet<=.00001f){resActive=0;e->resWet=0;}
            resonantBus(e,mix,e->resG,e->resDamping,e->resTrim,e->resWet);
            // Full engagement opens the old master filter. Drums and FX returns
            // then bypass the tonal filter entirely while the performer sweeps it.
            masterCut+=e->resWet*(1.f-masterCut);
        }
        e->cut+=(masterCut-e->cut)*.009f;
        for(int ch=0;ch<2;ch++){
            float d=drums[ch];
            if(steel>0){
                float level=fabsf(d);e->drumLevel[ch]+=.012f*(level-e->drumLevel[ch]);
                float attack=maximum(0,level-e->drumLevel[ch]);
                float driven=d*(1+5*steel+2*attack);
                d+=(driven/(1+fabsf(driven))-d)*steel*.8f;
            }
            mix[ch]+=d;
        }
        if(role||e->formGain!=1){
            e->formGain+=.001f*(formGoal-e->formGain);
            if(formGoal==1&&e->formGain>.99995f)e->formGain=1;
            for(int ch=0;ch<2;ch++)mix[ch]*=e->formGain;
            if(p->byLane)for(int k=0;k<3;k++)e->sends[i][k]*=e->formGain;
        }
        float dry=(mix[0]+mix[1])*.5f;
        float live=1.f,capture[2]={0};
        if(e->echoOutActive||e->echoOutWet){
            if(e->echoOutActive){if(e->echoOutWet<REPEAT_EDGE)e->echoOutWet++;}
            else if(e->echoOutWet>0)e->echoOutWet--;
            if(!e->echoOutWet)e->echoOutLeft=0;
            float wet=e->echoOutWet*(1.f/REPEAT_EDGE);live=1.f-wet;
            if(e->echoOutLeft){
                float edge=e->echoOutLeft<REPEAT_EDGE?e->echoOutLeft*(1.f/REPEAT_EDGE):1.f;
                for(int ch=0;ch<2;ch++)capture[ch]=e->repeatHistory[e->echoOutAt][ch]*(wet*edge/32768.f);
                e->echoOutAt=(e->echoOutAt+1)&(REPEAT_HISTORY-1);e->echoOutLeft--;
            }
        }
        e->echoDip+=.001f*(e->driftNow[4]-e->echoDip);
        e->roomDip+=.001f*(e->driftNow[5]-e->roomDip);
        if(e->toss.mask)echoInput[i]+=e->toss.bus[i][0]*e->formGain;
        if(colored||e->echoRetime||live!=1.f){
            float head[2];readEchoHead(e,1,1,head);
            e->echoThrow=rampEcho(e->echoThrow,!!e->throwD);
            colorEcho(e,p,head,mix,word[i],echoInput[i],send,space,capture,live,p->byLane?e->sends[i]:NULL,sliceEcho);
            if(e->echoRetime)e->echoRetime--;
        }else{
            int tap=echoIndex(e->dp,delay);
            for(int ch=0;ch<2;ch++)e->dark[ch]+=(e->delay[ch][tap]-e->dark[ch])*(.22f-.08f*space);
            float feedback=e->feedbackRead?(e->feedbackRead-1)*.01f:p->lastEcho?p->feedback*.01f:.53f+.13f*space;
            float input=p->lastEcho?word[i]*(.92f+.3f*send):dry*(e->selectiveDelay?(e->throwD?.74f:0):send);
            if(p->byLane)input=.5f*(e->sends[i][0]+e->sends[i][1])*(.55f+.4f*send+(e->throwD?.48f:0))+
                (p->lastEcho?word[i]*(.92f+.3f*send):0);
            if(!e->throwD&&(!p->lastEcho||p->byLane)){
                float wordSend=p->lastEcho?word[i]*(.92f+.3f*send):0;
                input-=e->echoDip*(input-wordSend);
            }
            if(sliceEcho)input=(p->lastEcho?word[i]*(.92f+.3f*send):0)+(e->throwD?dry*.74f:0);
            input+=echoInput[i]*(.85f+.25f*send);
            e->delay[0][e->dp]=sat(input+feedback*e->dark[1]);
            e->delay[1][e->dp]=sat(input*.12f+feedback*e->dark[0]);
        }
        float d=(e->dark[0]+e->dark[1])*.5f;
        if(++e->dp==SR)e->dp=0;
        float a=e->roomA[e->ra],b=e->roomB[e->rb],c=e->roomC[e->rc];
        float excite=((p->lastEcho?0:dry*.7f*live)+d*.3f)*room;
        if(p->byLane)excite=e->sends[i][2]*live*(.35f+.6f*room);
        if(!e->throwR)excite*=1-e->roomDip;
        if(e->toss.mask)excite+=e->toss.bus[i][1]*e->formGain*live;
        e->roomA[e->ra]=excite+.67f*b;e->roomB[e->rb]=excite+.63f*c;e->roomC[e->rc]=excite-.61f*a;
        float fx[2]={.55f*e->dark[0]+.31f*a+.15f*c,.55f*e->dark[1]+.37f*b-.13f*c};
        if(p->master.freeze||shimmer||e->output.hold>0||e->output.shine>.0001f)
            bloom(e,&p->master,shimmer,p->activePattern,excite,a,b,c,fx);
        if(useFilm)filmRoom(&e->film,film,.42f*a+.32f*b+.26f*c,fx);
        if(++e->ra==1949)e->ra=0;
        if(++e->rb==2659)e->rb=0;
        if(++e->rc==3163)e->rc=0;
        e->echo=maximum(e->echo,maximum(fabsf(d),fabsf(trail)));
        for(int ch=0;ch<2;ch++){
            e->low[ch]+=(mix[ch]*live+capture[ch]+fx[ch]-e->low[ch])*e->cut;
        }
        float printed[2];
        if(useFilm)filmPrint(&e->film,e->low,printed);
        const float *signal=useFilm?printed:e->low;
        if(p->master.on||e->output.wet>.0001f)finishMix(&e->output,&p->master,signal,out+2*i);
        else{out[2*i]=pcm(signal[0]);out[2*i+1]=pcm(signal[1]);}
        }
        repeatBlock(e,p,out,n);
        if(e->songRead.sweep||e->sweep.down||e->sweep.wet||e->sweepDisplay.effect||p->rides[p->activePattern].on)
            processSweep(e,p,out,n);
        e->throwD=hand;
        for(int i=0;i<n;i++)for(int ch=0;ch<2;ch++)
            e->peak[ch]=maximum(e->peak[ch],fabsf(out[2*i+ch]/32768.f));
        out+=2*n;frames-=n;
    }
}

