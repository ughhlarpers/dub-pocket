#include "audio.h"
#include "takefile.h"
#include "folders.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <math.h>

static unsigned u16(const unsigned char *p){return p[0]+256u*p[1];}
static uint32_t u32(const unsigned char *p){return u16(p)+(u16(p+2)<<16);}
// Build a small polyphase low-pass table once per high-rate import.
static int reduceRate(Sample *s){
    enum {PHASES=64,TAPS=24};
    if(s->rate<=SR)return 1;
    int count=(int)lround((double)s->frames*SR/s->rate);
    if(count<1)count=1;
    int16_t *out=malloc(count*s->channels*2);if(!out)return 0;
    float coeff[PHASES][TAPS];
    double cutoff=.93*SR/s->rate;
    for(int p=0;p<PHASES;p++){
        double sum=0;
        for(int k=0;k<TAPS;k++){
            double x=k-(TAPS/2-1)-(double)p/PHASES;
            double sinc=fabs(x)<1e-10?cutoff:sin(3.14159265359*cutoff*x)/(3.14159265359*x);
            double w=.5+.5*cos(6.28318530718*x/TAPS);
            coeff[p][k]=sinc*w;sum+=coeff[p][k];
        }
        for(int k=0;k<TAPS;k++)coeff[p][k]/=(float)sum;
    }
    for(int i=0;i<count;i++){
        double pos=(double)i*s->rate/SR;int at=(int)pos;
        const float *row=coeff[(int)((pos-at)*PHASES)];
        for(int c=0;c<s->channels;c++){
            float sum=0;
            for(int k=0;k<TAPS;k++){
                int index=at+k-(TAPS/2-1);
                if(index<0)index=0;
                if(index>=s->frames)index=s->frames-1;
                sum+=row[k]*s->pcm[index*s->channels+c];
            }
            out[i*s->channels+c]=(int16_t)lrintf(fminf(32767,fmaxf(-32768,sum)));
        }
    }
    free((void*)s->pcm);s->pcm=out;s->rate=SR;s->frames=count;return 1;
}
#include "attacks.inc"
int loadWav(const char *path,Sample *s){
    FILE *f=fopen(path,"rb"); if(!f)return 0;
    unsigned char h[16];int ch=0,bits=0,rate=0,ok=0;long at=0;
    uint32_t bytes=0;
    if(fread(h,1,12,f)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4))goto done;
    while(fread(h,1,8,f)==8){
        uint32_t len=u32(h+4); long start=ftell(f);
        if(len>0x10000000u||start<0||start>0x3fffffff)break;
        if(!memcmp(h,"fmt ",4)){
            if(len<16||fread(h,1,16,f)!=16||u16(h)!=1)break;
            ch=u16(h+2);rate=u32(h+4);bits=u16(h+14);
        }else if(!memcmp(h,"data",4)){at=start;bytes=len;}
        if(at && ch)break;
        if(fseek(f,start+len+(len&1),SEEK_SET))break;
    }
    if(!at||(ch!=1&&ch!=2)||(bits!=8&&bits!=16)||rate<4000||rate>96000||!bytes)goto done;
    unsigned stride=ch*(bits/8);
    if(bytes%stride || bytes/stride>(unsigned)rate*8 || bytes/stride>384000)goto done;
    int count=bytes/(bits/8);
    int16_t *data=malloc(count*sizeof(*data));if(!data)goto done;
    if(fseek(f,at,SEEK_SET)||fread(data,1,bytes,f)!=bytes){free(data);goto done;}
    if(bits==8)for(int i=count-1;i>=0;i--)data[i]=(((uint8_t*)data)[i]-128)*256;
    Sample loaded={data,count/ch,rate,ch,0,0,NULL,{0},0};
    if(!reduceRate(&loaded)){free(data);goto done;}
    findAttacks(&loaded);*s=loaded;ok=1;
done: fclose(f);return ok;
}
static uint32_t hash(const Project *p,size_t bytes){
    uint32_t h=2166136261u;const unsigned char *s=(const unsigned char*)p;
    for(unsigned i=0;i<bytes;i++)h=(h^s[i])*16777619u;
    return h;
}
typedef struct {char magic[4];uint32_t seq,sum;Project p;} Save;
static int checkSlot(const char *dir,int i,Save *s){
    char path[320];
    if(i==2)snprintf(path,sizeof(path),"%s/pre15.dp",dir);
    else snprintf(path,sizeof(path),"%s/session%d.dp",dir,i);
    FILE *f=fopen(path,"rb");
    if(!f)return errno==ENOENT?SONG_UNREADABLE:SONG_IO;
    memset(s,0,sizeof(*s));
    size_t size=fread(s,1,sizeof(*s),f);
    int extra=fgetc(f),error=ferror(f);
    if(fclose(f)||error)return SONG_IO;
    // A newer writer can leave a perfectly good older copy in the other
    // slot. Never rotate into the unknown file, even when the other loads.
    if(size>=4&&!memcmp(s->magic,"DP",2)&&memcmp(s->magic,"DP52",4)>0)
        return SONG_NEWER;
    if(extra!=EOF)return SONG_IO;
    const size_t oldBytes=(offsetof(Project,breath)+1u)&~(size_t)1;
    int legacy=!memcmp(s->magic,"DP01",4);
    int v2=!memcmp(s->magic,"DP02",4);
    int v3=!memcmp(s->magic,"DP03",4);
    int v4=!memcmp(s->magic,"DP04",4);
    int v5=!memcmp(s->magic,"DP05",4);
    int v6=!memcmp(s->magic,"DP06",4);
    int v7=!memcmp(s->magic,"DP07",4);
    int v8=!memcmp(s->magic,"DP08",4);
    int v9=!memcmp(s->magic,"DP09",4);
    int v10=!memcmp(s->magic,"DP10",4);
    int v11=!memcmp(s->magic,"DP11",4);
    int v12=!memcmp(s->magic,"DP12",4);
    int v13=!memcmp(s->magic,"DP13",4);
    int v17=!memcmp(s->magic,"DP17",4);
    int v16=!memcmp(s->magic,"DP16",4);
    int v15=!memcmp(s->magic,"DP15",4);
    int v14=!memcmp(s->magic,"DP14",4);
    size_t bytes=legacy?oldBytes:v2?((offsetof(Project,breathReplay)+1u)&~(size_t)1):v3?((offsetof(Project,lastEcho)+1u)&~(size_t)1):v4?offsetof(Project,echoWord):v5?offsetof(Project,accent):v6?offsetof(Project,sections):v7?offsetof(Project,source):v8?offsetof(Project,composer):v9?offsetof(Project,rule):v10?offsetof(Project,vocalFile):v11?offsetof(Project,shape):v12?offsetof(Project,ducking):v13?offsetof(Project,timbre):v14?offsetof(Project,resonance):v15?offsetof(Project,mood):v16?offsetof(Project,strip):v17?offsetof(Project,synth):(!memcmp(s->magic,"DP18",4)||!memcmp(s->magic,"DP19",4))?offsetof(Project,keys):!memcmp(s->magic,"DP20",4)?offsetof(Project,air):!memcmp(s->magic,"DP21",4)?offsetof(Project,nature):!memcmp(s->magic,"DP22",4)?offsetof(Project,bassMode):!memcmp(s->magic,"DP23",4)?offsetof(Project,phraseInk):!memcmp(s->magic,"DP24",4)?offsetof(Project,byLane):!memcmp(s->magic,"DP25",4)?offsetof(Project,swell):!memcmp(s->magic,"DP26",4)?offsetof(Project,drift):!memcmp(s->magic,"DP27",4)?offsetof(Project,rhythmDepth):!memcmp(s->magic,"DP32",4)?offsetof(Project,printBpm):!memcmp(s->magic,"DP33",4)?offsetof(Project,sliceFX):!memcmp(s->magic,"DP34",4)?offsetof(Project,stepFX):!memcmp(s->magic,"DP35",4)?offsetof(Project,sound):!memcmp(s->magic,"DP36",4)?offsetof(Project,detail):!memcmp(s->magic,"DP37",4)?offsetof(Project,blend):!memcmp(s->magic,"DP38",4)?offsetof(Project,ride):!memcmp(s->magic,"DP39",4)?offsetof(Project,handKit):!memcmp(s->magic,"DP40",4)?offsetof(Project,calls):!memcmp(s->magic,"DP41",4)?offsetof(Project,vocalRide):!memcmp(s->magic,"DP42",4)?offsetof(Project,heads):!memcmp(s->magic,"DP43",4)?offsetof(Project,master):!memcmp(s->magic,"DP44",4)?offsetof(Project,ambience):!memcmp(s->magic,"DP45",4)?offsetof(Project,video):!memcmp(s->magic,"DP46",4)?offsetof(Project,throws):!memcmp(s->magic,"DP47",4)?offsetof(Project,rides):!memcmp(s->magic,"DP48",4)?offsetof(Project,slips):!memcmp(s->magic,"DP49",4)?offsetof(Project,echoes):!memcmp(s->magic,"DP50",4)?offsetof(Project,muteSteps):!memcmp(s->magic,"DP51",4)?offsetof(Project,songFX):!memcmp(s->magic,"DP52",4)?sizeof(Project):!memcmp(s->magic,"DP31",4)?offsetof(Project,texture):offsetof(Project,crush);
    if((!legacy&&!v2&&!v3&&!v4&&!v5&&!v6&&!v7&&!v8&&!v9&&!v10&&!v11&&!v12&&!v13&&!v14&&!v15&&!v16&&!v17&&memcmp(s->magic,"DP18",4)&&memcmp(s->magic,"DP19",4)&&memcmp(s->magic,"DP20",4)&&memcmp(s->magic,"DP21",4)&&memcmp(s->magic,"DP22",4)&&memcmp(s->magic,"DP23",4)&&memcmp(s->magic,"DP24",4)&&memcmp(s->magic,"DP25",4)&&memcmp(s->magic,"DP26",4)&&memcmp(s->magic,"DP27",4)&&memcmp(s->magic,"DP28",4)&&memcmp(s->magic,"DP29",4)&&memcmp(s->magic,"DP30",4)&&memcmp(s->magic,"DP31",4)&&memcmp(s->magic,"DP32",4)&&memcmp(s->magic,"DP33",4)&&memcmp(s->magic,"DP34",4)&&memcmp(s->magic,"DP35",4)&&memcmp(s->magic,"DP36",4)&&memcmp(s->magic,"DP37",4)&&memcmp(s->magic,"DP38",4)&&memcmp(s->magic,"DP39",4)&&memcmp(s->magic,"DP40",4)&&memcmp(s->magic,"DP41",4)&&memcmp(s->magic,"DP42",4)&&memcmp(s->magic,"DP43",4)&&memcmp(s->magic,"DP44",4)&&memcmp(s->magic,"DP45",4)&&memcmp(s->magic,"DP46",4)&&memcmp(s->magic,"DP47",4)&&memcmp(s->magic,"DP48",4)&&memcmp(s->magic,"DP49",4)&&memcmp(s->magic,"DP50",4)&&memcmp(s->magic,"DP51",4)&&memcmp(s->magic,"DP52",4))||size<offsetof(Save,p)+bytes||s->sum!=hash(&s->p,bytes))return 0;
    if(bytes<sizeof(Project))memset((char*)&s->p+bytes,0,sizeof(Project)-bytes);
    for(int k=0;k<16;k++)for(int j=0;j<512;j++){
        SongPoint pt=s->p.songFX[k][j];
        if(pt.sweep>40804||pt.slip>24||(pt.slip&15)>8||(pt.echo&127)>86)return 0;
    }
    if(s->p.ambience.tape>15)return 0;
    for(int k=0;k<4;k++){
        if(s->p.echoes[k].on>1)return 0;
        for(int j=0;j<STEPS*BREATH_POINTS;j++)if((s->p.echoes[k].point[j]&127)>86)return 0;
        if(s->p.slips[k].on>1)return 0;
        for(int j=0;j<STEPS*BREATH_POINTS;j++)if(s->p.slips[k].point[j]>8)return 0;
        if(s->p.rides[k].on>1)return 0;
        for(int i=0;i<STEPS*BREATH_POINTS;i++){
            SweepPoint pt=s->p.rides[k].point[i];
            if(pt.effect>4||pt.x>100||pt.y>100)return 0;
        }
        if(s->p.throws[k].on>1||s->p.video[k].on>1)return 0;
        for(int i=0;i<5;i++)if(s->p.video[k].amount[i]>100)return 0;
        if(s->p.ambience.held[k]>15||s->p.ambience.replay[k]>1)return 0;
        for(int j=0;j<STEPS*BREATH_POINTS;j++)if(s->p.ambience.sweep[k][j]>100)return 0;
    }
    const Master *master=&s->p.master;
    if(master->on>1||master->freeze>15||master->shimmer>100||master->glue>100||
       abs(master->width)>50||abs(master->trim)>9)return 0;
    for(int i=0;i<3;i++)if(abs(master->eq[i])>6)return 0;
    for(int i=0;i<6;i++)if(s->p.rhythmDepth[i]>100||s->p.rhythmPeriod[i]>4||s->p.drift[i]>100||s->p.driftPeriod[i]>4||s->p.swell[i]>100||s->p.period[i]>4)return 0;
    for(int i=0;i<5;i++)if(s->p.crush[i]>4||s->p.highCut[i]>4||s->p.lowCut[i]>4)return 0;
    for(int j=0;j<16;j++){
        if(j<4){
            const Playhead *h=&s->p.heads[j];
            if(h->length>16||h->speed>5||h->direction>3||h->tone>11||h->level>100||
               h->patterns>15||h->on>1||(h->on&&!h->length))return 0;
            for(int t=0;t<16;t++)if(h->notes[t]>8)return 0;
            for(int t=0;t<4;t++)if(h->shape[t]<-50||h->shape[t]>50)return 0;
            const VocalRide *v=&s->p.vocalRide[j];
            if(v->bars>4||(v->bars&(v->bars-1))||v->on>1||(!v->bars&&v->on))return 0;
            for(int k=0;k<v->bars*16*BREATH_POINTS;k++)
                if(v->point[k]>=68)return 0;
            const SirenLoop *c=&s->p.calls[j];
            if(c->bars>16||(c->bars&(c->bars-1))||c->on>1||c->count>SIREN_HITS||(c->on&&!c->count))return 0;
            for(int k=0;k<c->count;k++){
                SirenHit h=c->hit[k];
                if(h.voice>=18||h.step>=16*c->bars)return 0;
                if(k&&h.step*256+h.phase<c->hit[k-1].step*256+c->hit[k-1].phase)return 0;
            }
            const Ride *r=&s->p.ride[j];
            if(r->bars>RIDE_BARS||r->on>1||(r->on&&!r->bars))return 0;
            for(int i=0;i<16*r->bars;i++){
                RidePoint v=r->point[i];
                if(!v.target||v.target>4||v.target==j+1||v.amount>100)return 0;
            }
            Blend b=s->p.blend[j];
            if(b.target>4||b.amount>100||b.cycle>4||b.fx>3)return 0;
            for(int l=0;l<5;l++)if(b.curve[l]>3)return 0;
        }
        SliceFX f=s->p.sliceFX[j];
        if(f.reverse>1||f.pitch< -12||f.pitch>12||f.filter< -4||f.filter>4||
           f.attack>4||f.gate>4||f.echo>3)return 0;
    }
    for(int k=0;k<4;k++)for(int l=0;l<4;l++)for(int j=0;j<STEPS;j++){
        int d=s->p.detail[k][l][j];
        for(int h=0;h<4;h++,d>>=4)if((d&15)>9)return 0;
        int v=s->p.sound[k][l][j];
        if((v&15)>9||(v>>4)>9)return 0;
    }
    if(s->p.printColor>2||(s->p.layerBpm&&s->p.layerBpm<60)||s->p.stored>3||(s->p.printBpm&&s->p.printBpm<60))return 0;
    for(int i=0;i<3;i++){
        struct Texture t=i?s->p.snapshots[i-1]:s->p.texture;
        if(t.wet>100||t.size>100||t.scatter>100||t.shift>3||t.arp>3||t.acid>3||t.slices>3||t.order>3)return 0;
    }
    for(int k=0;k<4;k++)for(int j=0;j<64;j++)if(s->p.cuts[k][j]>16||!stepValid(s->p.stepFX[k][j]))return 0;
    if(s->p.thinning>100||s->p.strumMode>3)return 0;
    if(s->p.byLane>1||s->p.drone>3||s->p.droneLevel>100||s->p.droneColor>100)return 0;
    for(int i=0;i<6;i++)if(s->p.echoSend[i]>100||s->p.roomSend[i]>100)return 0;
    for(int k=0;k<2;k++){
        if(s->p.sendMix[k].saved>1||s->p.sendMix[k].byLane>1)return 0;
        for(int j=0;j<6;j++)if(s->p.sendMix[k].echo[j]>100||s->p.sendMix[k].room[j]>100)return 0;
    }
    const Ink *draw=&s->p.phraseInk;
    if(draw->on>1||draw->tone>2||draw->level>100||draw->two>1)return 0;
    for(int i=0;i<32;i++)if(draw->notes[i]>8)return 0;
    if(s->p.airLink>1||s->p.airMove>4)return 0;
    if(s->p.bassMode>BASS_RING)return 0;
    const Nature *nature=&s->p.nature;
    if(nature->texture>3||nature->volume>100||nature->degree>7||nature->repeat>1)return 0;
    for(int i=0;i<32;i++)if(nature->curve[i]>100)return 0;
    const Air *air=&s->p.air;
    if(air->on>1||air->tone>2||air->chance>100||air->level>100||air->heads>4||
       (air->on&&!air->heads)||air->caught>1||air->follow>1||air->layout>10)return 0;
    for(int i=0;i<32;i++)for(int k=0;k<4;k++){
        int note=air->loop[i][k];if(note&&(note<36||note>96))return 0;
    }
    for(size_t k=0;k<sizeof(s->p.keys);k++)if(((uint8_t*)s->p.keys)[k]>8)return 0;
    if(legacy||v2||v3||v4||v5){
        memset((char*)&s->p+offsetof(Project,accent),0,sizeof(Project)-offsetof(Project,accent));
        s->p.patternMask=1;strcpy(s->p.songName,"My session");
    }
    if(legacy||v2||v3||v4||v5||v6)arrangeDefaults(&s->p);
    if(legacy||v2||v3||v4||v5||v6||v7){memset(s->p.source,s->p.kit,4);s->p.squelch=2;}
    for(size_t k=0;k<sizeof(s->p.rule);k++)if(((uint8_t*)s->p.rule)[k]>15)return 0;
    for(int j=0;j<4;j++){
        for(int lane=0;lane<4;lane++)for(int step=0;step<STEPS;step++){
            StepShape sh=s->p.shape[j][lane][step];if(sh.repeats>3||sh.velocity>127)return 0;
        }
        if(s->p.composer[j].feel>2||s->p.composer[j].scope>3||s->p.composer[j].follow>1)return 0;
        if(s->p.timbre[j]>(j<2?19:12)||s->p.softness[j]>100||s->p.damping[j]>100||s->p.shortening[j]>100)return 0;
        if(s->p.source[j]>=(j==2?11:6))return 0;
        for(int i=0;i<STEPS;i++)if(s->p.percHit[j][i]>6||s->p.bassStyle[j][i]>2)return 0;
    }
    if(s->p.djEchoMode>3||s->p.djBeat>3||s->p.djSlip>1)return 0;
    if(s->p.resonance>100||s->p.resMotionOn>1)return 0;
    for(int i=0;i<STEPS;i++)if(s->p.motionRes[i]>100)return 0;
    for(int i=0;i<3;i++){
        const Snapshot *mix=i?&s->p.snaps[i-1]:NULL;
        if(mix&&(mix->stored>1||mix->mute>31||mix->filter>100||mix->resonance>100||
            mix->delay>100||mix->room>100||mix->morph>100))return 0;
        for(int l=0;l<5;l++){
            Strip f=mix?mix->strip[l]:s->p.strip[l];
            if(f.low< -10||f.low>10||f.high< -10||f.high>10||f.squeeze>100)return 0;
            if(mix&&(mix->pan[l]>100||mix->level[l]>100))return 0;
        }
    }
    for(int k=0;k<4;k++){
        int mask=s->p.localMask[k];
        if(mask>15||(mask&(mask>>2)))return 0;
    }
    for(int i=0;i<10;i++){
        Patch a=i<2?s->p.synth[i]:s->p.localTone[i/2-1][i%2];
        if(a.on>1||a.wave>=24||a.color>100||a.attack>100||a.decay>100||a.sweep>100)return 0;
    }
    if(s->p.formStyle>3||s->p.formMinutes>6)return 0;
    for(int i=0;i<16;i++)if(s->p.energy[i]>5)return 0;
    if(s->p.rhythmChoice>7)return 0;
    for(int b=0;b<8;b++)if(s->p.rhythm[b]>DRAWN_RHYTHM)return 0;
    if(s->p.mood>8||s->p.moodOn>1||s->p.moodTake>=24||(!s->p.mood&&(s->p.moodOn||s->p.moodLocks)))return 0;
    for(int i=0;i<128;i++)if(s->p.changes[i]>70||(s->p.mood&&!(i%16)&&!s->p.changes[i]))return 0;
    if(s->p.chordCycleOn>1||s->p.padMotionStored>1)return 0;
    for(int b=0;b<4;b++)if(s->p.chordPath[b]>6)return 0;
    if(s->p.padMotionOn>1)return 0;
    for(int i=0;i<STEPS;i++)if(s->p.padMorph[i]>100||s->p.padRoom[i]>100)return 0;
    if(s->p.ducking>2||s->p.clipEchoEnd>1000||s->p.clipEchoStart>s->p.clipEchoEnd)return 0;
    if(!memchr(s->p.vocalFile,0,PATHLEN)||strpbrk(s->p.vocalFile,"/\\:"))return 0;
    if(s->p.palette>=4||s->p.character>=3||s->p.squelch>3)return 0;
    if(!s->p.sectionCount||s->p.sectionCount>16)return 0;
    for(int i=0;i<16;i++)for(int j=0;j<256;j++)if(s->p.muteSteps[i][j]>31)return 0;
    for(int j=0;j<s->p.sectionCount;j++){
        Section sec=s->p.sections[j];
        if(sec.pattern>3||!(s->p.patternMask&(1<<sec.pattern))||!sec.bars||sec.bars>16||sec.harmony>3||sec.mutes>31)return 0;
    }
    for(int j=0;j<5;j++)if(s->p.level[j]>100||s->p.pan[j]>100)return 0;
    if(s->p.patternMask>15||s->p.mute>31||s->p.lock>15||s->p.useFactory>15||s->p.motionOn>1)return 0;
    if(s->p.activePattern>=4||!(s->p.patternMask&(1<<s->p.activePattern))||!memchr(s->p.songName,0,sizeof(s->p.songName)))return 0;
    for(int j=0;j<4;j++)if(j!=s->p.activePattern&&(s->p.patternMask&(1<<j))){
        Pattern *pat=&s->p.patterns[j];
        if((pat->bars!=1&&pat->bars!=2&&pat->bars!=4)||pat->chord>2)return 0;
    }
    if(legacy||v2||v3)s->p.lastEcho=0;
    if(legacy||v2||v3||v4){
        s->p.echoWord=LAST_WORD;
        s->p.feedback=53+13*(50-abs((int)s->p.morph-50))/50;
    }
    if(s->p.feedback>85)return 0;
    if(s->p.lastEcho>1)return 0;
    if(legacy)s->p.breath=25;
    if(legacy||v2){s->p.breathReplay=0;memset(s->p.breathCurve,s->p.breath,sizeof(s->p.breathCurve));}
    if(s->p.breathReplay>1)return 0;
    for(unsigned j=0;j<sizeof(s->p.breathCurve);j++)if(s->p.breathCurve[j]>100)return 0;
    Project *p=&s->p;
    if(p->filter>100||p->delay>100||p->room>100)return 0;
    for(int i=0;i<STEPS;i++){
        if(p->bass[i]>8||p->motion[i]>100)return 0;
        for(int l=0;l<4;l++)if(p->chop[l][i]>4)return 0;
        for(int j=0;j<4;j++)if(j!=p->activePattern&&(p->patternMask&(1<<j))){
            if(p->patterns[j].bass[i]>8)return 0;
            for(int l=0;l<4;l++)if(p->patterns[j].chop[l][i]>4)return 0;
        }
    }
    if(p->breath>100||p->kit>=6||p->chord>2||p->key>11||
       p->bpm<70||p->bpm>180||(p->bars!=1&&p->bars!=2&&p->bars!=4)||p->swing<50||p->swing>70)return 0;
    if(!memchr(p->phrase,0,sizeof(p->phrase))||p->speaker>2||p->whisper>2||p->snap>2||p->feel>2||p->siren>5||p->handKit>1||p->bassSpan>7||p->chordFX>3||p->leading>1||p->morph>100||p->ninth>2)return 0;
    for(int l=0;l<4;l++)if(!memchr(p->file[l],0,PATHLEN)||strpbrk(p->file[l],"/\\:")||p->root[l]>127)return 0;
    return 1;
}
static int slot(const char *dir,int i,Save *s){
    return checkSlot(dir,i,s)==SONG_OK;
}
static int latest(const char *dir,Save *result){
    int x=checkSlot(dir,0,result);
    if(x<0)return x;
    // Keep the second 65 KiB candidate off the cue and preview stacks.
    Save *b=x?malloc(sizeof *b):result;
    if(!b)return SONG_IO;
    int y=checkSlot(dir,1,b);
    int chosen=x?0:-1;
    if(y<0)chosen=y;
    else if(y&&(!x||(b->seq!=result->seq&&(uint32_t)(b->seq-result->seq)<0x80000000u))){
        if(x)*result=*b;
        chosen=1;
    }
    if(x)free(b);
    if(chosen==-1)result->seq=0;
    return chosen;
}
int projectStatus(const char *dir,Project *p){
    Save s;int which=latest(dir,&s);
    if(which<0)return which==-1?SONG_UNREADABLE:which;
    *p=s.p;return SONG_OK;
}
int readProject(const char *dir,Project *p){return projectStatus(dir,p)==SONG_OK;}
// Slot zero shares a directory with the album book and every other slot.
// Remove only known project files. Keep the most recent valid save until last.
int deleteSongFiles(const char *dir,unsigned expectedRevision){
    Save s;int current=latest(dir,&s);
    if(current<0||s.p.revision!=expectedRevision||strlen(dir)>280)return 0;
    char path[320];
    const char *names[]={"pre15.tmp","pre15.dp",current?"session0.dp":"session1.dp",
                         current?"session1.dp":"session0.dp"};
    for(int i=0;i<4;i++){
        snprintf(path,sizeof path,"%s/%s",dir,names[i]);
        if(remove(path)&&(i==3||errno!=ENOENT))return 0;
    }
    return 1;
}
int readBackup(const char *dir,Project *p){
    Save old;if(!slot(dir,2,&old))return 0;
    *p=old.p;return 1;
}
// Preserve the actual old file, including its original format and checksum.
// Do this once, before either rotating slot is overwritten by the upgrade.
static int preserveOld(const char *dir,int prev,Save *old){
    char path[320],temp[320];struct stat st;
    snprintf(path,sizeof path,"%s/pre15.dp",dir);
    unsigned seq=old->seq,sum=old->sum;
    int exists=!stat(path,&st);
    if(!exists&&errno!=ENOENT)return 0;
    if(exists&&slot(dir,2,old)&&old->seq==seq&&old->sum==sum)return 1;
    snprintf(temp,sizeof temp,"%s/session%d.dp",dir,prev);
    FILE *in=fopen(temp,"rb");if(!in)return 0;
    size_t bytes=fread(old,1,sizeof(*old),in);
    int ok=bytes>=offsetof(Save,p)&&fgetc(in)==EOF&&!ferror(in);
    if(fclose(in))ok=0;
    if(!ok)return 0;
    snprintf(temp,sizeof temp,"%s/pre15.tmp",dir);
    FILE *out=fopen(temp,"wb");if(!out)return 0;
    ok=fwrite(old,1,bytes,out)==bytes;
    if(fclose(out)||!ok)return 0;
    if(exists){
        // A restored or downgraded song might have a different old backup.
        // Archive that file before installing the newer recovery point.
        char archive[320];int moved=0;
        for(int n=1;n<=999;n++){
            snprintf(archive,sizeof archive,"%s/pre15-%03d.dp",dir,n);
            if(!stat(archive,&st))continue;
            if(errno!=ENOENT||rename(path,archive))return 0;
            moved=1;break;
        }
        if(!moved)return 0;
    }
    if(rename(temp,path))return 0;
    return slot(dir,2,old)&&old->seq==seq&&old->sum==sum;
}
int saveProject(const char *dir,const Project *p){
    Save s={0};int prev=latest(dir,&s);
    if(prev < -1)return 0;
    if(prev<0){
        for(int i=0;i<2;i++){
            char previous[320];struct stat st;
            snprintf(previous,sizeof(previous),"%s/session%d.dp",dir,i);
            if(stat(previous,&st)==0||errno!=ENOENT)return 0;
        }
    }
    uint32_t seq=s.seq;
    if(prev>=0&&memcmp(s.magic,"DP52",4)&&!preserveOld(dir,prev,&s))return 0;
    s.seq=seq+1;s.sum=hash(p,sizeof(*p));s.p=*p;memcpy(s.magic,"DP52",4);
    char path[320];snprintf(path,sizeof(path),"%s/session%d.dp",dir,prev==0?1:0);
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fwrite(&s,sizeof(s),1,f)==1;
    if(fclose(f)||!ok)return 0;
    return slot(dir,prev==0?1:0,&s)&&s.seq==seq+1;
}
// Safe on FAT and portable to the desktop transfer companion.
void songSlug(char out[20],const char *title){
    int length=0,separator=0;
    for(;*title&&length<19;title++){
        unsigned char c=(unsigned char)*title;
        if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')){
            if(separator&&length<18)out[length++]='-';
            separator=0;out[length++]=c;
        }else if(length)separator=1;
    }
    if(!length){memcpy(out,"Song",4);length=4;}
    out[length]=0;
}

static int available(const char *path){
    FILE *file=fopen(path,"rb");
    if(file){fclose(file);return 0;}
    return errno==ENOENT?1:-1;
}
static int openWave(WaveOutput *w,const char *dir,const char *type,const char *title,
                    int bpm,int frames,int channels,char name[48]){
    if(frames<1||(channels!=1&&channels!=2))return 0;
    char slug[20];songSlug(slug,title?title:"");
    for(int n=1;n<100000;n++){
        if(!bpm)snprintf(name,48,"%s-%05d.wav",type,n);
        else if(title&&*title)snprintf(name,48,"%s-%s-%03dBPM-%05d.wav",type,slug,bpm,n);
        else snprintf(name,48,"%s-%03dBPM-%05d.wav",type,bpm,n);
        if(snprintf(w->final,sizeof(w->final),"%s/%s",dir,name)>=(int)sizeof(w->final))return 0;
        snprintf(w->partial,sizeof(w->partial),"%s.part",w->final);
        int finalFree=available(w->final),partFree=available(w->partial);
        if(finalFree<0||partFree<0)return 0;
        if(!finalFree||!partFree)continue;
        w->file=fopen(w->partial,"wb");break;
    }
    if(!w->file)return 0;
    unsigned char header[44]="RIFF";memcpy(header+8,"WAVEfmt ",8);
    uint32_t size=(uint32_t)frames*channels*2,chunk=size+36,fmt=16,sr=SR,br=SR*channels*2;
    memcpy(header+4,&chunk,4);memcpy(header+16,&fmt,4);header[20]=1;header[22]=channels;
    memcpy(header+24,&sr,4);memcpy(header+28,&br,4);header[32]=channels*2;header[34]=16;
    memcpy(header+36,"data",4);memcpy(header+40,&size,4);
    if(fwrite(header,1,44,w->file)==44)return 1;
    fclose(w->file);remove(w->partial);return 0;
}
static int finishWave(WaveOutput *w,int ok){
    if(fclose(w->file))ok=0;
    if(ok)ok=rename(w->partial,w->final)==0;
    if(!ok)remove(w->partial);
    return ok;
}
int openTakeFile(TakeFile *take,const char *dir,const char *title,int bpm){
    *take=(TakeFile){0};
    return openWave(&take->wav,dir,"Take",title,bpm,1,2,take->name);
}
void closeTakeFile(TakeFile *take){
    if(take->wav.file)fclose(take->wav.file);
    take->wav.file=NULL;
}
int resumeTakeFile(TakeFile *take){
    take->wav.file=fopen(take->wav.partial,"r+b");
    long expected=44L+4L*take->frames;
    if(take->wav.file&&!fseek(take->wav.file,0,SEEK_END)&&ftell(take->wav.file)>=expected&&
       !fseek(take->wav.file,expected,SEEK_SET))return 1;
    closeTakeFile(take);return 0;
}
int appendTakeFile(TakeFile *take,const int16_t *pcm,int frames){
    if(!take->wav.file||frames<0||frames>0x1ffff000-take->frames)return 0;
    if(fwrite(pcm,4,frames,take->wav.file)!=(size_t)frames||fflush(take->wav.file))return 0;
    take->frames+=frames;return 1;
}
int commitTakeFile(TakeFile *take){
    FILE *file=take->wav.file;
    if(!file||take->frames<1)return 0;
    uint32_t bytes=(uint32_t)take->frames*4,chunk=bytes+36;
    int ok=!fseek(file,4,SEEK_SET)&&fwrite(&chunk,4,1,file)==1&&
        !fseek(file,40,SEEK_SET)&&fwrite(&bytes,4,1,file)==1;
    if(fclose(file))ok=0;
    take->wav.file=NULL;
    return ok&&available(take->wav.final)==1&&rename(take->wav.partial,take->wav.final)==0;
}
int recoverTakeFile(const char *dir,const char *partial,char name[48]){
    size_t len=strlen(partial);
    if(len<14||len>=53||strncmp(partial,"Take-",5)||strcmp(partial+len-9,".wav.part"))return 0;
    for(size_t i=5;i<len-9;i++){
        unsigned char c=partial[i];
        if(c!='-'&&!(c>='A'&&c<='Z')&&!(c>='a'&&c<='z')&&!(c>='0'&&c<='9'))return 0;
    }
    TakeFile take={0};
    if(snprintf(take.wav.partial,sizeof(take.wav.partial),"%s/%s",dir,partial)>=(int)sizeof(take.wav.partial))return 0;
    snprintf(name,48,"%.*s",(int)len-5,partial);
    if(snprintf(take.wav.final,sizeof(take.wav.final),"%s/%s",dir,name)>=(int)sizeof(take.wav.final))return 0;
    if(available(take.wav.final)!=1)return 0;
    FILE *f=take.wav.file=fopen(take.wav.partial,"r+b");if(!f)return 0;
    unsigned char h[44];long length=0;
    if(fread(h,sizeof(h),1,f)==1&&!memcmp(h,"RIFF",4)&&!memcmp(h+8,"WAVEfmt ",8)&&u32(h+16)==16&&
       u16(h+20)==1&&u16(h+22)==2&&u32(h+24)==SR&&u16(h+32)==4&&u16(h+34)==16&&
       !memcmp(h+36,"data",4)&&!fseek(f,0,SEEK_END))length=ftell(f);
    if(length<48){closeTakeFile(&take);return 0;}
    take.frames=(int)((length-44)/4);
    if((length-44)%4){
        uint32_t silent=0;
        if(fseek(f,44L+4L*take.frames,SEEK_SET)||fwrite(&silent,4,1,f)!=1){closeTakeFile(&take);return 0;}
        take.frames++;
    }
    int ok=commitTakeFile(&take);closeTakeFile(&take);return ok;
}
static int wav(const char *dir,const char *type,const char *title,int bpm,
               const int16_t *pcm,int frames,int channels,char *name){
    WaveOutput w={0};
    if(!openWave(&w,dir,type,title,bpm,frames,channels,name))return 0;
    return finishWave(&w,fwrite(pcm,channels*2,frames,w.file)==(size_t)frames);
}
#include "resample.inc"
#include "vocoder.inc"
int writeMicClip(const char *dir,const int16_t *pcm,int frames,char name[48]){
    if(!pcm||frames<1||frames>8*SR)return 0;
    return wav(dir,"Mic",NULL,0,pcm,frames,1,name);
}
int writeTake(const char *dir,int bpm,const int16_t *pcm,int frames,char *name){
    return wav(dir,"Take",NULL,bpm,pcm,frames,2,name);
}
int writeSongTake(const char *dir,const char *title,int bpm,const int16_t *pcm,int frames,char *name){
    return wav(dir,"Take",title,bpm,pcm,frames,2,name);
}
int exportMidi(const char *dir,Project p,char name[48]){
    char path[320],partial[330],slug[20];songSlug(slug,p.songName);
    for(int i=1;i<100000;i++){
        snprintf(name,48,"Notes-%s-%03dBPM-%05d.mid",slug,p.bpm,i);
        if(snprintf(path,sizeof path,"%s/%s",dir,name)>=(int)sizeof path)return 0;
        snprintf(partial,sizeof partial,"%s.part",path);
        int a=available(path),b=available(partial);
        if(a<0||b<0)return 0;
        if(!a||!b)continue;
        FILE *fp=fopen(partial,"wb");if(!fp)return 0;
        int ok=writeMidi(fp,&p);
        if(fclose(fp)||!ok||rename(partial,path)){remove(partial);return 0;}
        return 1;
    }
    return 0;
}
static int renderPass(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context,int stem,const char *label,int total){
    int body=(int)lround(SR*240.0*trackBars(&p)/p.bpm);
    Engine *e=calloc(1,sizeof(*e));if(!e)return 0;
    memcpy(e->own,own,sizeof(e->own));startTrack(e,&p);
    WaveOutput w={0};
    e->stemOnly=stem;
    // 0 groups the playheads as before. -1 omits them from the split Air pass.
    e->headStem=total==10?(stem==6?-1:stem>6?stem-6:0):0;
    if(!openWave(&w,dir,label,p.songName,stem?0:p.bpm,body+TAIL,2,name)){free(e);return 0;}
    int16_t block[1024*2];int ok=1;
    int nextUpdate=0;
    for(int at=0;at<body+TAIL;){
        if(progress&&at>=nextUpdate){
            if(!progress(context,at+(stem?stem-1:0)*(body+TAIL),total*(body+TAIL))){ok=0;break;}
            nextUpdate=at+8192;
        }
        int tail=at>=body,remain=(tail?body+TAIL:body)-at;
        int n=remain<1024?remain:1024;
        if(at==body){holdTailPad(e,&p);p.nature.texture=0;e->playing=0;}
        render(e,&p,block,n);
        if(tail)for(int i=0;i<n;i++){
            float gain=(body+TAIL-1-at-i)/(float)TAIL;
            block[2*i]*=gain;block[2*i+1]*=gain;
        }
        if(fwrite(block,4,n,w.file)!=(unsigned)n){ok=0;break;}
        at+=n;
    }
    if(ok&&progress)ok=progress(context,(stem?stem:1)*(body+TAIL),total*(body+TAIL));
    free(e);return finishWave(&w,ok);
}
int exportTrackProgress(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context){
    return renderPass(dir,p,own,name,progress,context,0,"Track",1);
}
int exportTrack(const char *dir,Project p,const Sample own[5],char *name){
    return exportTrackProgress(dir,p,own,name,NULL,NULL);
}
static int basePasses(const Project *p){
    int largest=p->moodOn?8/p->bars:p->chordCycleOn ? 4/p->bars : 1;
    if(headsOn(p))largest=32/p->bars;
    Blend blend=p->blend[p->activePattern];
    if(p->ride[p->activePattern].on){
        int bars=p->ride[p->activePattern].bars;
        return bars/p->bars+(bars%p->bars!=0);
    }
    if(blend.target&&blend.cycle)largest=2*blendSpan(blend.cycle)/p->bars;
    // Capture a 32-bar performance of non-periodic motion in Cycle mode.
    for(int l=0;l<4;l++)for(int j=0;j<p->bars*16;j++)
        if((p->grid[j/16][l]&(1u<<(j%16)))&&(p->detail[p->activePattern][l][j]&0xff0)
           &&largest*p->bars<32)largest=32/p->bars;
    for(int i=0;i<6;i++)if(p->swell[i]&&(4<<p->period[i])>largest*p->bars)largest=(4<<p->period[i])/p->bars;
    for(int i=0;i<6;i++)if(p->drift[i]&&(4<<p->driftPeriod[i])>largest*p->bars)largest=(4<<p->driftPeriod[i])/p->bars;
    for(int i=0;i<6;i++)if(p->rhythmDepth[i]&&(2<<p->rhythmPeriod[i])>largest*p->bars)largest=(2<<p->rhythmPeriod[i])/p->bars;
    if(p->air.on&&airSpan(p)>largest*p->bars)largest=airSpan(p)/p->bars;
    if((p->air.on||p->nature.repeat||(p->phraseInk.on&&p->phraseInk.two))&&p->bars==1&&largest<2)largest=2;
    for(int lane=0;lane<4;lane++)for(int i=0;i<p->bars*16;i++){
        if(!(p->grid[i/16][lane]&(1u<<(i%16))))continue;
        int rule=p->rule[p->activePattern][lane][i],hit=rule&3,send=(rule>>2)&3;
        if(hit==3||send==3)return largest>4?largest:4;
        if((hit==2||send==2)&&largest<2)largest=2;
    }
    return largest;
}
int patternPasses(const Project *p){
    int n=basePasses(p),m=2*p->bassSpan+1;
    const SirenLoop *s=&p->calls[p->activePattern];
    if(s->on&&s->bars>p->bars){
        int span=s->bars/p->bars;
        while(n%span)n*=2;
    }
    int a=n,b=m;
    while(b){int t=a%b;a=b;b=t;}
    int whole=(n/a)*m;
    return whole*p->bars<=192?whole:n;
}
int exportPattern(const char *dir,Project p,const Sample own[5],int cycle,char *name,RenderProgress progress,void *context){
    int passes=cycle?patternPasses(&p):1;
    int frames=(int)lround(SR*240.0*p.bars*passes/p.bpm),ok=1;
    Engine *e=calloc(1,sizeof(*e));if(!e)return 0;
    resetEngine(e);memcpy(e->own,own,sizeof(e->own));
    WaveOutput w={0};
    if(!openWave(&w,dir,cycle?"Cycle":"Loop",p.songName,p.bpm,frames,2,name)){free(e);return 0;}
    int16_t block[2048],first[2]={0};
    for(int pass=0;pass<2&&ok;pass++){
        e->step=-1;e->remaining=0;
        for(int at=0;at<frames&&ok;){
            int n=frames-at;if(n>1024)n=1024;
            if(progress&&!(at%8192)&&!progress(context,pass*frames+at,2*frames)){ok=0;break;}
            render(e,&p,block,n);
            if(pass){
                if(!at)memcpy(first,block,sizeof(first));
                int seam=frames-72-at;if(seam<0)seam=0;
                for(int i=seam;i<n;i++){
                    float join=(at+i-frames+72)/71.f;
                    for(int ch=0;ch<2;ch++)block[2*i+ch]=(int16_t)(block[2*i+ch]*(1-join)+first[ch]*join);
                }
                ok=fwrite(block,4,n,w.file)==(size_t)n;
            }
            at+=n;
        }
    }
    if(ok&&progress)ok=progress(context,2*frames,2*frames);
    free(e);return finishWave(&w,ok);
}
int exportLoop(const char *dir,Project p,const Sample own[5],char *name){
    return exportPattern(dir,p,own,0,name,NULL,NULL);
}

int reserveExportDir(const char *exports,const char *kind,const char *title,char name[48],char final[320],char partial[328]){
    struct stat st;char slug[20];songSlug(slug,title);
    for(int n=1;n<100000;n++){
        snprintf(name,48,"%s-%s-%05d",kind,slug,n);
        if(snprintf(final,320,"%s/%s",exports,name)>=320)return 0;
        if(stat(final,&st)==0)continue;
        if(errno!=ENOENT)return 0;
        snprintf(partial,328,"%s.part",final);
        if(dpMkdir(partial)==0)return 1;
        if(errno!=EEXIST)return 0;
    }
    return 0;
}

#include "stems.inc"
