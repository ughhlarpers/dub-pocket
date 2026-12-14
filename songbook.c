#include "songbook.h"
#include <string.h>

const char *const quickNames[]={"Low Current","Fuse Line","Afterimage","Cold Iron"};
const char *const quickDescriptions[]={"122 BPM / submerged ninths","136 BPM / acid slides","112 BPM / swung hats + pad","132 BPM / struck metal"};

void arrangeFamily(Project *p){
    // A two-part introduction, arrival, breakdown, answer, turnaround and return.
    static const Section form[]={
        {0,4,1,28},{0,4,1,8},{0,8,0,0},{1,4,2,0},
        {2,4,3,0},{3,2,0,0},{0,4,1,0},{1,2,1,5}
    };
    memcpy(p->sections,form,sizeof(form));p->sectionCount=sizeof(form)/sizeof(form[0]);
}
void quickStart(Project *p,int style){
    if(style<0||style>=QUICK_STARTS)style=0;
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
