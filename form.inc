#include "form_plan.h"
// Sections are ordinary editable arrangement entries. An energy of zero
// means an original, manually arranged section with no extra gestures.
void buildForm(Project *p,int style,int minutes,unsigned seed){
    if((unsigned)style>2||minutes<3||minutes>6)return;
    unsigned char len[16],level[16];
    formPlan(style,p->bpm,minutes,seed,len,level);
    int main=p->activePattern,parts[4],count=0;
    if(p->patternMask==(1<<main))makeFamily(p);
    for(int i=0;i<4;i++)if(p->patternMask&(1<<((main+i)&3)))parts[count++]=(main+i)&3;
    p->formStyle=style;p->formMinutes=minutes;p->formSeed=seed;
    p->sectionCount=16;
    for(int i=0;i<16;i++){
        int energy=level[i],which=0;
        if(!energy||energy==1)which=1;
        else if(energy>=3)which=(i%3==0)?3:2;
        else if(i>1&&level[i-1]==energy)which=2;
        int pattern=parts[which%count];
        int mask=0;
        if(style==2)mask=energy==0?23:energy==1?17:energy==2?1:0;
        else if(i==0||i==15)mask=28;
        else if(!energy)mask=7;
        else if(energy==1)mask=(i==7||i==8)?5:20;
        else if(energy==2)mask=16;
        const Pattern *pat=p->patterns+pattern;
        int available=0;
        for(int b=0;b<(pattern==main?p->bars:pat->bars);b++){
            for(int l=0;l<4;l++)if(pattern==main?p->grid[b][l]:pat->grid[b][l])available|=1<<l;
            if(pattern==main?p->vocalGrid[b]:pat->vocalGrid[b])available|=16;
        }
        if(!(available&~(mask|p->mute)))mask=0;
        if(!(available&~p->mute)){pattern=main;mask=0;}
        p->sections[i]=(Section){pattern,len[i],0,mask};
        p->energy[i]=1+energy;
    }
}
static void formBar(Engine *e,const Project *p){
    int i=e->trackIndex-1,energy=p->energy[i],bar=e->sectionBar;
    if(!energy)return;
    int last=bar+1==p->sections[i].bars;
    int next=i+1<p->sectionCount?p->energy[i+1]:0;
    if(last&&next>energy&&p->formStyle!=2&&energy>=2)e->liveNow=LIVE_FILL;
    else if(energy>=3&&bar%4==3)e->liveNow=LIVE_ANSWER;
    else if(last&&energy>=4&&next&&next<energy-1)e->liveNow=LIVE_BREAK;
}
