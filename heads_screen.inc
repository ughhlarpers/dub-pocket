static void headsScreen(Screen s,const Panel *v){
    char b[40];
    const char *names[]={"Strings","Tines","Pad","Organ","Cello","Glass","Halo","Reed","Felt","Nylon","Marimba","Flute"};
    if(!v->p.heads[0].length){
        type(s,48,44,"FOUR INDEPENDENT PLAYHEADS",TXT,1);
        button(s,8,75,304,74,"Start four parts",1);
        type(s,28,165,"Draw notes / all follow your chords",TXT,1);
        type(s,52,184,"Y undoes / Pattern to exit",DIM,1);
        return;
    }
    for(int k=0;k<4;k++){
        const Playhead *h=&v->p.heads[k];
        snprintf(b,sizeof b,"%d %s",k+1,names[h->tone]);
        button(s,80*k,23,80,25,b,k==v->headPick);
        if(v->p.ambience.held[v->p.activePattern]&(1<<k)){
            rect(s,80*k+69,31,2,8,k==v->headPick?WELL:AMB);
            rect(s,80*k+73,31,2,8,k==v->headPick?WELL:AMB);
        }
        int active=h->on&&(h->patterns&(1<<v->p.activePattern));
        for(int i=0;i<h->length;i++)rect(s,80*k+5*i,48,4,4,
            active&&v->playing&&i==v->headAt[k]?AMB:h->notes[i]&&active?MINT:MID);
    }
    int k=v->headPick;
    const Playhead *h=&v->p.heads[k];
    if(v->headShape){
        for(int j=0;j<12;j++)button(s,j%4*80,53+(j/4)*22,80,22,names[j],j==h->tone);
        for(int j=0;j<4;j++){
            int y=119+17*j;
            type(s,4,y+6,((const char*[]){"Color","Attack","Decay","Width"})[j],TXT,1);
            rect(s,67,y+4,244,12,WELL);rect(s,188,y+3,2,14,DIM);
            int x=68+(50+h->shape[j])*242/100;
            rect(s,x-3,y+2,6,14,MINT);
        }
        button(s,0,187,80,24,"< Notes",0);
        int held=v->p.ambience.held[v->p.activePattern]&(1<<k);
        snprintf(b,sizeof b,"%s %c",held?"Release":"Freeze",65+v->p.activePattern);
        button(s,80,187,80,24,b,held);
        button(s,160,187,80,24,"Tape",v->p.ambience.tape&(1<<k));
        button(s,240,187,80,24,"Reset tone",0);return;
    }
    button(s,0,53,60,27,h->on?"On":"Muted",h->on);
    snprintf(b,sizeof b,"%s >",names[h->tone]);button(s,60,53,82,27,b,0);
    button(s,142,53,96,27,((const char*[]){"Forward","Reverse","Bounce","Wander"})[h->direction],0);
    snprintf(b,sizeof b,"1 / %d",headStride(h->speed));button(s,238,53,82,27,b,0);
    for(int i=0;i<16;i++){
        int x=20*i,lit=h->on&&(h->patterns&(1<<v->p.activePattern))&&v->playing&&v->headAt[k]==i;
        if(i>=h->length){rect(s,x+7,119,6,2,DIM);continue;}
        for(int j=0;j<8;j++)rect(s,x+1,81+j*10,19,9,lit?MID:i%4?WELL:MID);
        if(lit)rect(s,x+1,81,2,79,AMB);
        if(h->notes[i])rect(s,x+3,82+10*(8-h->notes[i]),15,7,lit?AMB:MINT);
    }
    button(s,0,161,82,24,"- Length",0);
    snprintf(b,sizeof b,"%d steps +",h->length);button(s,82,161,82,24,b,0);
    snprintf(b,sizeof b,"Level %d",h->level);button(s,164,161,156,24,b,0);
    rect(s,167,182,146*h->level/100,2,MINT);
    for(int i=0;i<4;i++){
        snprintf(b,sizeof b,"%c",'A'+i);button(s,40*i,186,40,25,b,h->patterns&(1<<i));
    }
    button(s,160,186,80,25,"New notes",0);
    button(s,240,186,80,25,v->headErase?"Draw":"Erase",v->headErase);
}
