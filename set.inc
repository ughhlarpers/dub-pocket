// Caller preloads the next slot off the audio thread and retires samples after landing.
void beginSet(SetRun *s,const Project *first,const Sample own[5],int count){
    memset(s,0,sizeof *s);
    s->song=*first;s->count=count;s->echo=1;
    memcpy(s->engine.own,own,sizeof s->engine.own);
    startTrack(&s->engine,&s->song);
}
static void landSet(SetRun *s){
    Engine *e=&s->engine;
    memcpy(s->retired,e->own,sizeof s->retired);
    memcpy(e->own,s->incoming,sizeof e->own);
    memset(s->incoming,0,sizeof s->incoming);
    // Leave stereo delay, room, filter and the fractional transport remainder running.
    memset(e->voice,0,sizeof e->voice);
    // A held oscillator belongs to the outgoing song. Let only its FX tail
    // cross the boundary, so an incoming freeze catches the new key.
    memset(e->heads,0,sizeof e->heads);
    e->shineWrite=0;
    memset(&e->air,0,sizeof e->air);
    memset(&e->nature,0,sizeof e->nature);
    memset(&e->inkRun,0,sizeof e->inkRun);
    memset(&e->droneRun,0,sizeof e->droneRun);
    memset(e->fx,0,sizeof e->fx);
    memset(e->sendGain,0,sizeof e->sendGain);
    memset(e->reduction,0,sizeof e->reduction);
    e->pending=e->rolling=e->previousBass=e->stealLeft=e->liveNow=e->liveNext=0;
    e->sectionBar=e->nextPart=e->pass=e->ledCount=0;
    e->step=-1;e->trackIndex=1;
    s->song=s->next;e->homePattern=s->song.activePattern;
    switchPattern(&s->song,s->song.sections[0].pattern);
    s->index++;s->jump=s->ready=s->hold=0;s->landed=1;s->fade=96;
}
void renderSet(SetRun *s,int16_t *out,int frames){
    Engine *e=&s->engine;Project *p=&s->song;
    while(frames>0){
        int n=frames>256?256:frames;
        int part=e->trackIndex;
        int last=part&&e->sectionBar+1>=p->sections[part-1].bars;
        int due=part&&s->index+1<s->count&&(s->jump||(last&&part==p->sectionCount&&!s->hold));
        int change=due&&s->ready&&!s->landed;
        int distance=-1;
        if(part&&e->step>=0&&(e->step&15)==15){
            distance=(int)ceil(e->remaining);
            if(change&&distance<=0){landSet(s);continue;}
            if(change&&n>distance)n=distance;
            if(last&&!change&&(s->hold||due))e->nextPart=part;
            else if(e->nextPart==part)e->nextPart=0;
        }
        int manual=e->throwD;
        if(change&&s->echo&&e->step>=0&&(e->step&15)>=12)e->throwD=1;
        render(e,p,out,n);
        e->throwD=manual;
        if(change&&distance>=0&&distance<n+96)
            for(int i=0;i<n;i++)if(distance-i<96)
                for(int ch=0;ch<2;ch++)out[2*i+ch]=out[2*i+ch]*(distance-i)/96;
        for(int i=0;i<n&&s->fade;i++,s->fade--)
            for(int ch=0;ch<2;ch++)out[2*i+ch]=out[2*i+ch]*(96-s->fade)/96;
        frames-=n;out+=2*n;
        if(change&&distance==n)landSet(s);
    }
}
