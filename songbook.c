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
