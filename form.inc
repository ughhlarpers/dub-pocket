#include "form_plan.h"
// Auto uses the selected groove only. Roles live in the ordinary energy slots.
const char *partName(const Project *p,int i){
    if(i<0||i>=p->sectionCount)return "";
    int role=p->energy[i];
    if(p->formStyle!=3)return ((const char*[]){"Manual","Space","Light","Groove","Drive","Peak"})[role];
    if(role==1)return i<p->sectionCount/2?"Intro":"Outro";
    return ((const char*[]){"Manual","Edge","Break","Beat","Build","Drop"})[role];
}
static void autoPlan(Project *p,int minutes,unsigned seed){
    static const uint8_t shapes[][16]={
        {1,1,3,4,5,3,2,2,4,5,5,3,4,5,1,1},
        {1,3,3,4,5,5,3,2,4,5,3,2,4,5,3,1},
        {1,1,3,3,4,5,3,2,2,4,5,5,3,3,1,1}
    };
    unsigned r=seed+0x9e3779b9u;
    int variant=formNext(&r)%3;
    uint8_t len[16],unused[16];
    formPlan(variant,p->bpm,minutes,seed,len,unused);
    int lanes=0;
    for(int b=0;b<p->bars;b++){
        for(int l=0;l<4;l++)if(p->grid[b][l]&&p->level[l])lanes|=1<<l;
        if(p->vocalGrid[b]&&p->level[4])lanes|=16;
    }
    lanes&=~p->mute;
    p->formStyle=3;p->formMinutes=minutes;p->formSeed=seed;p->sectionCount=16;
    for(int i=0;i<16;i++){
        int role=shapes[variant][i],mask=0;
        switch(role){
        case 1:mask=i==0||i==15?21:20;break;
        case 2:mask=shapes[variant][i-1]==2?5:7;break;
        case 3:mask=(formNext(&r)&1)?16:24;break;
        case 4:mask=shapes[variant][i-1]==2?5:4;break;
        case 5:mask=0;break;
        }
        // Keep a lead audible even on a one-lane or drumless song.
        if(!(lanes&~mask)){
            int lead=lanes&8?8:lanes&2?2:lanes&4?4:lanes&1?1:16;
            mask&=~lead;
        }
        p->sections[i]=(Section){p->activePattern,len[i],0,mask};
        p->energy[i]=role;
    }
}
static int autoRole(const Engine *e,const Project *p){
    return e->trackIndex&&p->formStyle==3?p->energy[e->trackIndex-1]:0;
}
static float partPhase(const Engine *e,const Project *p){
    return (e->sectionBar+((e->step&15)+1)/16.f)/p->sections[e->trackIndex-1].bars;
}
// Sections are ordinary editable arrangement entries. An energy of zero
// means an original, manually arranged section with no extra gestures.
void buildForm(Project *p,int style,int minutes,unsigned seed){
    if((unsigned)style>3||minutes<3||minutes>6)return;
    memset(p->muteSteps,0,sizeof p->muteSteps);memset(p->songFX,0,sizeof p->songFX);
    if(style==3){autoPlan(p,minutes,seed);return;}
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
    if(p->formStyle==3){
        // Keep the drop's first phrase intact. Answer only on later phrases.
        if(energy==5&&bar%8==7&&p->bpm>=95)e->liveNow=LIVE_ANSWER;
        return;
    }
    if(last&&next>energy&&p->formStyle!=2&&energy>=2)e->liveNow=LIVE_FILL;
    else if(energy>=3&&bar%4==3)e->liveNow=LIVE_ANSWER;
    else if(last&&energy>=4&&next&&next<energy-1)e->liveNow=LIVE_BREAK;
}
