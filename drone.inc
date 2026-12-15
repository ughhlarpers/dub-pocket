// Six phase-continuous wavetables. Overlap the previous voicing on changes.
static void droneTune(Engine *e,const Project *p,int overlay){
    DroneRun *r=&e->droneRun;
    if(!p->drone){r->code=0;return;}
    int code=overlay?moodAt(p,e->moodBar,e->step):0;
    if(!code){
        int degree=p->chordCycleOn&&!sceneHarmony(e,p)?e->cycleDegree:((const int[]){0,3,4})[harmony(e,p)];
        code=moodCode(degree,1,0);
    }
    DroneChord *old=&r->chord[r->current];
    if(r->code==code&&r->key==p->key&&old->mode==p->drone)return;
    r->code=code;r->key=p->key;
    r->current^=1;
    DroneChord *next=&r->chord[r->current];
    int root=(code-1)%7,q=((code-1)/7)%5;
    // Rapid changes can steal a still-audible release. Ease its last sample to zero.
    for(int c=0;c<2;c++){
        if(next->mode)r->spill[c]+=next->last[c];
        next->last[c]=0;
    }
    next->mode=p->drone;
    next->gain=0;
    for(int k=0;k<3;k++){
        int slot=k==2&&(q==1||q==2||q==4)?3:k;
        int note=48+p->key+arp17Tone(code,root,slot);
        // Keep motion local and stay above the bass.
        int target=old->mode?old->note[k]:55+5*k;
        while(note>target+6)note-=12;
        while(note<target-6)note+=12;
        while(note<48+4*k)note+=12;
        while(note>65+4*k)note-=12;
        next->note[k]=note;
        float rate=440.f*256.f/SR*exp2f((note-69)/12.f);
        float spread=(p->drone==2?.0033f:.0015f)*(1+.13f*k);
        next->rate[2*k]=rate*(1-spread);next->rate[2*k+1]=rate*(1+spread);
        next->phase[2*k]=old->mode?old->phase[2*k]:k*41;
        next->phase[2*k+1]=old->mode?old->phase[2*k+1]:k*41+12;
    }
}
static void droneMix(Engine *e,const Project *p,float out[][2],int frames){
    DroneRun *r=&e->droneRun;
    float level=e->playing&&p->drone&&!e->soloMask?.00065f*p->droneLevel:0;
    for(int i=0;i<frames;i++){
        for(int c=0;c<2;c++){
            out[i][c]+=r->spill[c];
            r->spill[c]=fabsf(r->spill[c])<.000001f?0:r->spill[c]*.98f;
        }
        r->color+=.0015f*(p->droneColor*.08f-r->color);
        for(int j=0;j<2;j++){
            DroneChord *v=&r->chord[j];
            if(!v->mode)continue;
            float goal=j==r->current&&v->mode==p->drone?level:0;
            v->gain+=(goal-v->gain)*(goal>v->gain?.00021f:.00016f);
            if(!goal&&v->gain<.000001f){v->mode=0;continue;}
            int wave=v->mode==1?2:v->mode==2?3:7;
            float l=0,rgt=0;
            for(int k=0;k<6;k++){
                float phase=v->phase[k]+v->rate[k];
                if(phase>=256)phase-=256;
                v->phase[k]=phase;
                float sample=waveAt(wave,r->color,phase);
                if(k&1)rgt+=sample;else l+=sample;
            }
            v->last[0]=v->gain*(.8f*l+.2f*rgt);
            v->last[1]=v->gain*(.2f*l+.8f*rgt);
            out[i][0]+=v->last[0];out[i][1]+=v->last[1];
        }
    }
}
