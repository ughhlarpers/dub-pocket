#ifndef DP_PERFORMANCE_H
#define DP_PERFORMANCE_H

// CFG_SystemModel values are checked against libctru in main.c. No settings
// here are serialized with a song or used when rendering an offline file.
typedef struct {
    int model,fast,choice,stage,hot,cool;
} Performance;

static inline Performance detectProfile(int model,int aptFast){
    if(model<0||model>5)model=-1;
    int fast=model<0?aptFast==1:model==2||model==4||model==5;
    return (Performance){.model=model,.fast=fast};
}
static inline const char *modelName(int model){
    static const char *const names[]={"3DS","3DS XL","New 3DS","2DS","New 3DS XL","New 2DS XL"};
    return model>=0&&model<6?names[model]:"Unknown";
}
static inline int liteMode(const Performance *p){
    return p->choice==1||(!p->choice&&!p->fast);
}
static inline int queueDepth(const Performance *p){return p->fast?3:4;}
static inline void cycleProfile(Performance *p){
    p->choice=(p->choice+1)%3;
    p->stage=p->hot=p->cool=0;
}
// ~128 blocks/sec. Brief peaks should not change timbre. Slow graphics first,
// then ease cloud overlap under sustained load. Recover one tier every ~4 s.
static inline void observeLoad(Performance *p,int percent,int drained){
    if(p->choice==2)return;
    if(drained||percent>=82){
        p->cool=0;
        p->hot+=drained?16:1;
        if(p->hot>=16){
            if(p->stage<2)p->stage++;
            p->hot=0;
        }
    }else{
        if(p->hot>0)p->hot--;
        if(percent>=64)p->cool=0;
        else if(p->stage&&++p->cool>=512){p->stage--;p->cool=p->hot=0;}
    }
}
static inline int drawPeriod(const Performance *p,int touch){
    if(p->stage==2)return touch?3:5;
    if(touch)return 2;
    return p->stage?4:liteMode(p)?3:2;
}
#endif
