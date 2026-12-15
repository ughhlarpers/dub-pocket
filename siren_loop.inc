// Keep the played fraction of a swung sixteenth, so tempo changes stay musical.
int armCalls(Engine *e,const Project *p,int bars){
    if(!e->playing||e->callWrite||bars<1||bars>16||(bars&(bars-1)))return 0;
    e->draft=(SirenLoop){.bars=bars,.on=1};
    e->callWrite=1;e->callSource=p->activePattern;e->callDone=0;
    return 1;
}
void playCall(Engine *e,const Project *p,int mode,int direction){
    bendSiren(e,mode,direction);
    if(e->callWrite!=2||e->callSource!=p->activePattern||!e->playing)return;
    double length=e->breathQuarter*BREATH_POINTS;
    int phase=length>0?(int)(256*(1-e->remaining/length)+.5):0;
    SirenLoop *s=&e->draft;
    if(s->count<SIREN_HITS){
        s->hit[s->count++]=(SirenHit){e->callStep,phase<0?0:phase>255?255:phase,e->callVoice};
    }
}
static void callTick(Engine *e,Project *p,int first){
    int slot=p->activePattern;
    SirenLoop *s=&p->calls[slot];
    e->callIndex=e->callEnd=0;
    int next=first||e->callOwner!=slot+1?0:e->callStep+1;
    e->callOwner=slot+1;
    if(e->callWrite==2&&e->callStep+1==16*e->draft.bars){
        if(e->draft.count)p->calls[e->callSource]=e->draft;
        e->callDone=e->draft.count?1:2;e->callWrite=0;next=0;
    }
    if(e->callWrite&&slot!=e->callSource){e->callWrite=0;e->callDone=2;}
    if(e->callWrite==1&&!(e->step%16)){e->callWrite=2;next=0;}
    if(e->callWrite==2){e->callStep=next;return;}
    e->callStep=s->bars?next%(16*s->bars):0;
    if(!s->on||e->noteEvent)return;
    while(e->callIndex<s->count&&s->hit[e->callIndex].step<e->callStep)e->callIndex++;
    e->callEnd=e->callIndex;
    while(e->callEnd<s->count&&s->hit[e->callEnd].step==e->callStep)e->callEnd++;
}
static double callBoundary(Engine *e,const Project *p){
    const SirenLoop *s=&p->calls[p->activePattern];
    if(!s->on||e->callOwner!=p->activePattern+1){e->callEnd=0;return 0;}
    while(e->callIndex<e->callEnd&&e->callIndex<s->count){
        SirenHit h=s->hit[e->callIndex];
        double at=e->breathQuarter*BREATH_POINTS*(256-h.phase)/256.;
        if(h.phase&&e->remaining>at+1.e-7)return at;
        bendSiren(e,h.voice%6,h.voice<6?0:h.voice<12?1:-1);
        e->callIndex++;
    }
    return 0;
}
