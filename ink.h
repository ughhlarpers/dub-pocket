#pragma once
#include "audio.h"
#include "arp17.h"

// Heights follow chord members, so a saved line can move with new harmony.
static inline int inkPitch(const Project *p,int code,int root,int height){
    int q=code?((code-1)/7)%5:0;
    int size=code==0||q==2?5:q==1||q==4?4:3;
    int i=height-1,slot=i%size;
    int note=60+p->key+arp17Tone(code,root,slot)+12*(i/size);
    if(root>=4)note-=12;
    if(p->key>6)note-=12;
    return note;
}
static inline void inkLine(uint8_t *bar,int x0,int h0,int x1,int h1){
    if(x0==x1){bar[x1]=h1;return;}
    int dir=x1>x0?1:-1,n=(x1-x0)*dir;
    for(int j=0;j<=n;j++)bar[x0+j*dir]=(h0*(n-j)+h1*j+n/2)/n;
}
static inline void inkTurn(uint8_t *bar){
    int last=bar[15];
    for(int i=15;i>0;i--)bar[i]=bar[i-1];
    bar[0]=last;
}
static inline int inkCount(const uint8_t *bar){
    int count=0;for(int i=0;i<16;i++)count+=!!bar[i];
    return count;
}
// Preserve note order while distributing attacks evenly around the bar.
static inline void inkSpread(uint8_t *bar,int count){
    uint8_t contour[16];int n=0;
    for(int i=0;i<16;i++)if(bar[i])contour[n++]=bar[i];
    if(!n){
        static const uint8_t seed[]={1,3,5,4,2,6,3,2};
        for(int i=0;i<8;i++)contour[n++]=seed[i];
    }
    for(int i=0;i<16;i++)bar[i]=0;
    for(int i=0;i<count;i++)bar[i*16/count]=contour[i*n/count];
}
static inline void inkAnswer(Ink *d,int bar){
    uint8_t *src=d->notes+bar*16,*dst=d->notes+(1-bar)*16;
    int last=-1;
    for(int i=0;i<16;i++){
        int v=src[i];
        dst[i]=!v?0:i<8?v:v>2?v-2:v+2;
        if(v)last=i;
    }
    if(last>=0)dst[last]=1;
    d->two=1;
}
