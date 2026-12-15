static const char *const waveNames[]={"Bell","Pulse","Organ","Saw"};
static const char *const arcNames[]={"Club","Two peaks","Ambient"};
static const char *const weightNames[]={"Manual","Space","Light","Groove","Drive","Peak"};
static void studioFeedback(Screen s,const Panel *v){
    const Project *p=&v->p;
    if(v->page==SYNTH_PAGE){
        Patch osc=p->synth[v->synthLane];
        if(!osc.on)return;
        rect(s,0,153,400,65,BG);
        type(s,6,157,waveNames[osc.wave],MINT,1);
        type(s,76,157,"WAVE",DIM,1);type(s,254,157,"ATTACK / FADE",AMB,1);
        int y=188;
        for(int i=0;i<209;i++){
            int shift=(v->step<0?0:v->step*8);
            int z=188-(int)(21*oscShape(osc.wave,osc.color,(i*2+shift)&255));
            if(i)linePx(s,i+5,y,i+6,z,MINT);
            y=z;
        }
        int a=231+osc.attack/2,d=34+osc.decay*77/100;
        linePx(s,229,211,a,170,AMB);
        for(int i=0;i<d;i++){
            int h=d-i;
            rect(s,a+i,209-39*h*h/(d*d),2,2,AMB);
        }
        rect(s,229,211,166,1,MID);
        return;
    }
    if(!v->trackIndex&&v->page!=TRACK_PAGE)return;
    int active=v->trackIndex?v->trackIndex-1:v->selected;
    int total=trackBars(p),elapsed=0;
    for(int i=0;i<active;i++)elapsed+=p->sections[i].bars;
    if(v->trackIndex)elapsed+=v->sectionBar;
    int sec=elapsed*240/p->bpm,end=total*240/p->bpm;
    char text[60];rect(s,0,153,400,65,BG);
    snprintf(text,sizeof text,"%02d / %02d  %s",active+1,p->sectionCount,weightNames[p->energy[active]]);
    type(s,6,157,text,TXT,1);
    snprintf(text,sizeof text,"%d:%02d / %d:%02d",sec/60,sec%60,end/60,end%60);
    type(s,306,157,text,AMB,1);
    int sum=0;
    for(int i=0;i<p->sectionCount;i++){
        int x=6+388*sum/total;sum+=p->sections[i].bars;
        int w=6+388*sum/total-x;
        int h=8+(p->energy[i]?p->energy[i]:2)*6;
        int color=i==active?MINT:i+1==v->nextPart?AMB:MID;
        rect(s,x,212-h,w>2?w-1:1,h,color);
        if(w>12)type(s,x+3,202,(const char*[]){"A","B","C","D"}[p->sections[i].pattern],i==active?BG:TXT,1);
    }
    int pos=6+(elapsed*16+(v->trackIndex&&v->step>=0?v->step%16:0))*388/(16*total);
    rect(s,pos,169,2,45,AMB);rect(s,pos-2,168,6,3,AMB);
}
static void trackScreen(Screen s,const Panel *v){
    const Project *p=&v->p;char b[44];
    for(int i=0;i<3;i++)button(s,i*107,23,i==2?106:107,28,arcNames[i],i==v->planStyle);
    for(int i=0;i<4;i++){
        snprintf(b,sizeof b,"%d min",i+3);button(s,i*80,51,80,28,b,v->planMin==i+3);
    }
    int sec=(trackBars(p)*240+p->bpm/2)/p->bpm;
    snprintf(b,sizeof b,"%s %d:%02d",v->trackIndex?"Stop":"Play",sec/60,sec%60);
    button(s,0,80,160,36,"Build new copy",0);button(s,160,80,160,36,b,v->trackIndex);
    for(int i=0;i<16;i++){
        int x=i%8*40,y=117+i/8*30;
        if(i>=p->sectionCount){rect(s,x+2,y+2,36,26,WELL);continue;}
        int active=i==v->selected;
        snprintf(b,sizeof b,"%d%c",i+1,65+p->sections[i].pattern);
        button(s,x,y,40,30,b,active);
        if(p->energy[i])rect(s,x+4,y+23,p->energy[i]*6,2,active?BG:AMB);
        if(i+1==v->trackIndex||i+1==v->nextPart)rect(s,x+3,y+3,34,3,i+1==v->nextPart?AMB:TXT);
    }
    snprintf(b,sizeof b,"Energy / %s",weightNames[p->energy[v->selected]]);
    button(s,0,178,139,32,b,0);
    button(s,139,178,90,32,"Edit part",0);
    button(s,229,178,91,32,"Synth",0);
}
static void synthScreen(Screen s,const Panel *v){
    Patch a=v->p.synth[v->synthLane];
    button(s,0,23,106,31,"Bass",!v->synthLane);button(s,106,23,106,31,"Chords",v->synthLane);
    button(s,212,23,108,31,a.on?"Synth on":"Use synth",a.on);
    for(int i=0;i<4;i++)button(s,80*i,55,80,32,waveNames[i],a.on&&a.wave==i);
    int vals[]={a.color,a.attack,a.decay,a.sweep};char b[28];
    const char *label[]={"Bright","Attack","Length","Sweep"};
    for(int i=0;i<4;i++){
        int x=160*(i%2),y=88+i/2*42;
        rect(s,x+2,y+1,156,40,WELL);
        snprintf(b,sizeof b,"%s  %d",label[i],vals[i]);type(s,x+9,y+8,b,TXT,1);
        rect(s,x+10,y+28,140,3,MID);rect(s,x+10,y+28,vals[i]*14/10,3,i%2?AMB:MINT);
        rect(s,x+9+vals[i]*14/10,y+23,3,13,TXT);
    }
    button(s,0,174,106,36,"Hear",0);button(s,106,174,107,36,"Variation",0);
    button(s,213,174,107,36,"Reset",0);
}
