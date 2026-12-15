#pragma once
// These functions operate on pattern slots. Only the trigger reads the
// result into a voice, so later edits never retune a ringing note.
static inline int soundHit(const Project *p,int lane,int at,int high){
    if(!(p->grid[at/16][lane]&(1u<<(at&15))))return 0;
    if(lane==3&&p->texture.slices)return 0;
    if(lane==1&&!high&&p->percHit[p->activePattern][at]>2)return 0;
    return 1;
}
static inline int soundValue(const Project *p,int lane,int at,int high){
    if(high==5)return p->shape[p->activePattern][lane][at].repeats*3;
    if(high>=2)return (p->detail[p->activePattern][lane][at]>>(high==6?12:4*(high-2)))&15;
    return (p->sound[p->activePattern][lane][at]>>(high*4))&15;
}
static inline void setSoundValue(Project *p,int lane,int at,int high,int val){
    if(high==5){p->shape[p->activePattern][lane][at].repeats=(val+2)/3;return;}
    if(high>=2){
        uint16_t *d=&p->detail[p->activePattern][lane][at];
        int shift=high==6?12:4*(high-2);
        *d=(*d&~(15<<shift))|(val<<shift);
        return;
    }
    uint8_t *v=&p->sound[p->activePattern][lane][at];
    int shift=high*4;
    *v=(*v&~(15<<shift))|(val<<shift);
}
static inline int soundRamp(Project *p,int lane,int high,int falling){
    if(p->lock&(1<<lane))return 0;
    int hits[STEPS],n=0;
    for(int i=0;i<16*p->bars;i++){
        if(!soundHit(p,lane,i,high))continue;
        if(p->composer[p->activePattern].pinned[i/16][lane]&(1u<<(i&15)))continue;
        hits[n++]=i;
    }
    for(int i=0;i<n;i++){
        int val=n<2?9:1+(8*i+(n-1)/2)/(n-1);
        setSoundValue(p,lane,hits[i],high,falling?10-val:val);
    }
    return n;
}

static inline int hitDue(unsigned clock,int lane,int slot,int chance){
    if(!chance)return 1;
    unsigned x=clock+0x9e3779b9u*(1+lane+slot*4);
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return (x^(x>>16))%100u<(unsigned)chance*10u;
}
// Shared 29-bar swell plus a slower lane-specific counter-cycle.
static inline float hitMotion(unsigned clock,int lane){
    unsigned bar=clock>>4;
    int period=37+lane*4;
    int x=(int)(bar%29)-14,y=(int)(bar%period)-period/2;
    return .65f*(1-(x<0?-x:x)/7.f)+.35f*(1-4.f*(y<0?-y:y)/period);
}
