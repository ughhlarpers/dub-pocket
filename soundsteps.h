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
    return (p->sound[p->activePattern][lane][at]>>(high*4))&15;
}
static inline void setSoundValue(Project *p,int lane,int at,int high,int val){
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
