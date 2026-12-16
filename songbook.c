#include "songbook.h"
#include <string.h>

const char *const quickNames[]={"Low Current","Fuse Line","Afterimage","Cold Iron","Glass House","Pocket Garage","Faded Lobby","Slow Bloom"};
const char *const quickDescriptions[]={"122 BPM / submerged ninths","136 BPM / acid slides","112 BPM / swung hats + pad","132 / Struck metal","124 / House","132 / Two-step garage","92 / Vapor keys","74 / Slushwave"};

void arrangeFamily(Project *p){
    // A two-part introduction, arrival, breakdown, answer, turnaround and return.
    static const Section form[]={
        {0,4,1,28},{0,4,1,8},{0,8,0,0},{1,4,2,0},
        {2,4,3,0},{3,2,0,0},{0,4,1,0},{1,2,1,5}
    };
    memset(p->muteSteps,0,sizeof p->muteSteps);memset(p->songFX,0,sizeof p->songFX);
    memcpy(p->sections,form,sizeof(form));p->sectionCount=sizeof(form)/sizeof(form[0]);
}
#include "genres.inc"

void quickStart(Project *p,int style){
    if(style<0||style>=QUICK_STARTS)style=0;
    if(style>=4){genreStart(p,style-4);return;}
    starter(p);p->bars=2;
    strcpy(p->songName,quickNames[style]);
    p->bpm=(int[]){122,136,112,132}[style];p->swing=(int[]){55,52,63,54}[style];
    p->kit=(int[]){0,3,2,4}[style];memset(p->source,p->kit,4);
    p->key=(int[]){2,0,5,3}[style];p->filter=(int[]){78,92,79,84}[style];
    p->delay=(int[]){53,18,38,23}[style];p->room=(int[]){60,18,51,27}[style];
    p->morph=(int[]){42,72,29,86}[style];p->ninth=style==0?1:style==2?2:0;
    p->feel=style==2?2:1;p->palette=style;p->motionOn=1;
    for(int b=0;b<2;b++){
        p->grid[b][0]=(uint16_t[]){0x1111,0x1111,0x1101,0x1511}[style];
        p->grid[b][1]=(uint16_t[]){0x4444,0x4c44,0x2c4a,0x8426}[style]|(b?0x8000:0);
        p->grid[b][2]=(uint16_t[]){0x4125,0xb54b,0x1409,0x4521}[style];
        p->grid[b][3]=(uint16_t[]){0x0408,0x4000,0x0208,0x1040}[style];
        p->accent[b][0]=0x0101;p->accent[b][1]=0x0400;
        for(int i=0;i<16;i++){
            int at=b*16+i;
            p->bass[at]=(uint8_t[]){1,3,1,5,1,7,3,5,1,3,8,1,5,3,7,8}[i];
            p->motion[at]=p->filter-14+(i+3*b)%12;
            if(style==1)p->bassStyle[0][at]=i%4==3?2:1;
            if(style==2)p->percHit[0][at]=i%4==1?5:6;
        }
    }
    if(style==0){p->source[2]=6;p->rule[0][3][3]=12;}
    if(style==1){p->source[2]=9;p->squelch=3;p->accent[0][2]=p->accent[1][2]=0x1101;}
    if(style==2){p->source[2]=7;p->source[3]=5;}
    if(style==3){p->source[1]=1;p->source[3]=4;p->rule[0][1][15]=2;}
    makeFamily(p);arrangeFamily(p);
}
/* Mutate a newly created song, retaining its authored kick, form and bank. */
static uint32_t nextColor(uint32_t *seed){
    *seed=*seed*1664525u+1013904223u;return *seed>>8;
}
void freshPressing(Project *p,uint32_t seed){
    int original=p->activePattern;
    static const uint8_t turns[]={0,2,3,4,5,6};
    int shift=(int)(nextColor(&seed)%5);
    p->key=(p->key+(int[]){0,2,5,7,10}[shift])%12;
    for(int l=0;l<4;l++){
        p->damping[l]=nextColor(&seed)%(l<2?31:46);
        p->shortening[l]=nextColor(&seed)%(l==3?38:24);
    }
    for(int s=0;s<4;s++)if(p->patternMask&(1<<s)){
        switchPattern(p,s);
        for(int b=0;b<p->bars;b++){
            int ghost=1+2*(nextColor(&seed)%8),end=10+nextColor(&seed)%6;
            p->grid[b][1]|=1u<<ghost;p->shape[s][1][16*b+ghost].velocity=38+nextColor(&seed)%24;
            p->grid[b][2]|=1u<<end;p->bass[16*b+end]=turns[nextColor(&seed)%6]+1;
            int last=15;
            while(last>0&&!(p->grid[b][3]&(1u<<last)))last--;
            if(p->grid[b][3]&&last<15&&!(p->grid[b][3]&(1u<<(last+1)))&&(nextColor(&seed)&1)){
                p->grid[b][3]^=(3u<<last);
                p->rule[s][3][16*b+last+1]=p->rule[s][3][16*b+last];p->rule[s][3][16*b+last]=0;
            }
        }
    }
    switchPattern(p,original);
    if(p->chordCycleOn)p->chordPath[3]=turns[nextColor(&seed)%6];
}
/* Eight playable entries for the Grid. The Quick Start library keeps its original songs. */
const char *const styles[10]={"Techno","House","Dub techno","Minimal techno","Ambient","Vaporwave","Slushwave","Cumbia","Trance","Garage"};
const char *const styleTip[10]={"136 / acid bass","124 / club kick","122 / deep echo","128 / tiny clicks","76 / slow chords","92 / tape keys","74 / long tails","96 / scraper","138 / offbeat","132 / two step"};
void styleStart(Project *p,int style){
    if(style==8||style==9){
        int garage=style==9;
        starter(p);strcpy(p->songName,garage?"Garage 132":"Trance 138");
        p->bpm=garage?132:138;p->key=garage?3:5;p->swing=garage?63:50;
        p->level[0]=84;p->level[1]=73;p->level[2]=82;p->level[3]=92;
        p->ducking=garage?1:2;p->delay=garage?15:31;p->room=garage?24:44;
        p->morph=garage?9:20;p->filter=92;p->timbre[0]=8;p->timbre[1]=garage?8:6;
        p->timbre[2]=garage?9:8;p->timbre[3]=9;
        if(!garage){
            initPatch(p->synth,2,1);initPatch(p->synth+1,3,3);
            p->synth[0].decay=48;p->synth[1].color=84;p->synth[1].decay=39;
        }
        for(int b=0;b<2;b++){
            p->grid[b][0]=garage?(b?0x0241:0x0401):0x1111;
            p->grid[b][1]=garage?(b?0x5292:0x9252):(b?0xd454:0x5454);
            p->grid[b][2]=garage?(b?0x4488:0x490c):(b?0x44c4:0x4444);
            p->grid[b][3]=garage?(b?0x1020:0x0480):(b?0x44a4:0x2249);
            p->percHit[0][16*b+4]=p->percHit[0][16*b+12]=5;
            p->bass[16*b+14]=b?5:1;
            p->bass[16*b+7]=8;
        }
        housePattern(p,garage?2:0);
        if(!garage){
            setRhythm(p,0);generateMood(p,1,0);
            for(int b=0;b<8;b++)p->changes[16*b]=moodCode("11664477"[b]-'1',0,0);
        }
        makeFamily(p);arrangeFamily(p);
        for(int i=0;i<p->sectionCount;i++)p->sections[i].harmony=0;
        return;
    }
    if(style<0||style>7)style=0;
    quickStart(p,(int[]){1,4,0,3,7,6,7,2}[style]);
    if(style==0||style==1||style==2){
        p->timbre[0]=style==2?5:6;p->timbre[1]=style==0?5:6;
        p->shortening[1]=style==0?14:7;
        p->ducking=1;
        if(style==0){p->timbre[2]=6;p->timbre[3]=6;}
        if(style==2)p->timbre[3]=5;
    }
    if(style==3||style==4||style==7){
        starter(p);
        int cumbia=style==7,quiet=style==4;
        strcpy(p->songName,cumbia?"Rio de noche":quiet?"Still water":"Pin drop");
        p->bpm=cumbia?96:quiet?76:128;p->swing=cumbia?54:quiet?50:57;
        p->filter=cumbia?86:quiet?71:80;p->ninth=quiet;
        p->key=cumbia?5:quiet?2:3;p->room=cumbia?20:quiet?92:30;
        p->delay=cumbia?9:quiet?52:18;p->morph=quiet?50:12;p->feel=1;
        p->chordCycleOn=cumbia||quiet;
        p->chordPath[1]=quiet?5:0;p->chordPath[2]=3;p->chordPath[3]=quiet?2:4;
        memset(p->timbre,cumbia?7:quiet?4:5,4);
        if(!cumbia&&!quiet){p->shortening[0]=19;p->shortening[2]=29;p->timbre[3]=2;p->rule[0][3][6]=12;}
        if(cumbia){p->bars=4;p->key=2;p->swing=51;p->level[3]=98;}
        for(int b=0;b<(cumbia?4:2);b++){
            p->grid[b][0]=cumbia?0x1010:quiet?0:0x1111;
            p->grid[b][1]=cumbia?0x5555:quiet?0:(b?0x4484:0x4404);
            p->grid[b][2]=cumbia?0x4949:quiet?0x0001:(b?0x0821:0x0841);
            p->grid[b][3]=cumbia?0x4444:quiet?(b?0x0401:0x0001):(b?0x4000:0x0040);
            for(int j=0;j<16;j++){
                int at=16*b+j;p->bass[at]=(j%8==3||j%8==6)?5:1;
                if(cumbia){
                    if(j%4==0)p->shape[0][1][at].velocity=44;
                    static const char *line[]={"..5.5.785..3.2..","1..3+.4.32..1.+.","..5.5.787..5.4..","3.2.1..23.2.1.+."};
                    char n=line[b][j];
                    if(j==0)p->grid[b][3]=0;
                    if(n!='.')p->grid[b][3]|=1u<<j;
                    if(n>'0'&&n<='8'){
                        p->keys[0][at]=n-'0';
                        p->shape[0][3][at].velocity=j%4==2?112:j%2?77:98;
                    }
                    if(j==4||j==12)p->percHit[0][at]=3;
                    if(j%4==0)p->shape[0][0][at].velocity=j%8?104:62;
                    p->bassStyle[0][at]=j%8==3;
                }
            }
        }
        makeFamily(p);arrangeFamily(p);
        for(int i=0;i<p->sectionCount;i++){
            p->sections[i].harmony=0;
            if(quiet)p->sections[i].mutes=i%3==0?4:0;
        }
    }
    snprintf(p->songName,sizeof p->songName,"%.14s %d",styles[style],p->bpm);
}
