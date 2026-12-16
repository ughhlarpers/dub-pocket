// Map the same swung snap used by Notes onto the eight-bar harmony timeline.
// A pickup at the end of bar 8 belongs to bar 1, even in a one-bar pattern.
int chordPadSpot(const Engine *e,const Project *p,int eighth,int *early){
    int target=nearestPad(e,p,eighth,early);
    if(e->step<0)return 0;
    int delta=target-e->step;
    return (16*e->moodBar+(e->step&15)+delta)&127;
}
int chordPadCheck(const Engine *e,const Project *p,int spot){
    if((unsigned)spot>=128||!e->playing||e->trackIndex||e->stage.mode||e->queuedPattern)return 1;
    if((p->lock&8)||(p->moodLocks&(1<<(spot/16))))return 2;
    int at=spot%(16*p->bars);
    if(p->keys[p->activePattern][at]||p->chop[3][at]||p->texture.arp||
       (p->texture.slices&&e->own[3].frames))return 3;
    if(p->mute&8)return 4;
    return 0;
}
// Called with transport locked. "New bar" is non-destructive until the
// first successful tap. Never erase the other seven bars or edit a locked one.
int stampChord(Engine *e,Project *p,int code,int eighth,int freshMask){
    int early=0,at=chordPadSpot(e,p,eighth,&early),b=at/16,j=at%16;
    if(code<1||code>70||chordPadCheck(e,p,at))return -1;
    if(!p->mood){
        p->mood=code>35?6:1;
        for(int i=0;i<8;i++)p->changes[16*i]=moodCode(0,0,code>35);
    }
    p->moodOn=1;
    if(freshMask&(1<<b)){
        p->rhythm[b]=DRAWN_RHYTHM;p->strum[b]=0;
        memset(p->changes+16*b+1,0,15);
    }else if(p->rhythm[b]!=DRAWN_RHYTHM)drawBar(p,b);
    p->changes[at]=(uint8_t)code;p->strum[b]|=1u<<j;
    if(early){
        // skipPad stores step + 1. Zero is the unused sentinel.
        e->skipPad[3]=at%(p->bars*16)+1;
        e->skipPattern[3]=p->activePattern;
    }
    previewMood(e,p,code);
    return at;
}
