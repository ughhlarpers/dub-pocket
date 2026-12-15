static void moodScreen(Screen s,const Panel *v){
    const Project *p=&v->p;
    char text[40],label[10];
    if(v->page==MOOD_PAGE){
        for(int i=0;i<8;i++)button(s,i%4*80,23+i/4*32,80,32,moods[i],p->moodOn&&i+1==p->mood);
        if(!p->mood){
            type(s,14,102,"PICK A MOOD",TXT,2);
            type(s,14,135,"Your beat stays the same.",MINT,1);
            type(s,14,153,"Tap Another for a different progression.",DIM,1);
            type(s,14,171,"Tap a bar to keep it.",DIM,1);
            type(s,14,189,"Undo takes you back.",DIM,1);
            return;
        }
        button(s,0,90,65,33,"Another",0);
        snprintf(text,sizeof text,"Rhythm: %s",rhythms[p->rhythmChoice]);
        button(s,65,90,108,33,text,p->rhythmChoice&&p->moodOn);
        button(s,173,90,76,33,p->moodOn?"Original":"Hear mood",!p->moodOn);
        button(s,249,90,71,33,"Edit steps",0);
        type(s,6,129,"Tap a bar to lock it / tap again to free it",DIM,1);
        for(int i=0;i<8;i++){
            int x=i%4*80,y=141+i/4*35;
            moodLabel(label,p->key,p->changes[i*16]);
            snprintf(text,sizeof text,"%d  %s",i+1,label);
            button(s,x,y,80,35,text,p->moodLocks&(1<<i));
            if(p->moodOn&&v->playing&&i==v->moodBar)rect(s,x+3,y+30,74,3,AMB);
            int hits=chordHits(p,i%p->bars,i);
            for(int k=0;k<16;k++)if(hits&(1<<k))rect(s,x+9+4*k,y+24,3,3,p->moodLocks&(1<<i)?BG:AMB);
            if(p->moodLocks&(1<<i))rect(s,x+6,y+4,68,2,BG);
        }
        return;
    }
    int b=v->moodEdit,at=16*b+v->moodStep;
    int code=moodAt(p,b,v->moodStep),major=code>35;
    button(s,0,23,81,27,"< Moods",0);
    moodLabel(label,p->key,code);snprintf(text,sizeof text,"BAR %d  /  %s",b+1,label);type(s,91,33,text,TXT,1);
    button(s,213,23,107,27,p->moodLocks&(1<<b)?"Unlock bar":"Lock bar",p->moodLocks&(1<<b));
    for(int i=0;i<8;i++){snprintf(text,sizeof text,"Bar %d",i+1);button(s,i*40,51,40,26,text,i==b);}
    for(int j=0;j<16;j++){
        int x=j%8*40,y=79+j/8*28;
        snprintf(text,sizeof text,"%d",j+1);
        button(s,x,y,40,28,text,j==v->moodStep);
        if(p->changes[16*b+j])rect(s,x+4,y+22,32,2,j==v->moodStep?BG:AMB);
    }
    for(int i=0;i<7;i++){
        int x=(i*320+6)/7,r=((i+1)*320+6)/7;
        button(s,x,137,r-x,34,notes[(p->key+moodTone(i,major))%12],i==(code-1)%7);
    }
    button(s,0,173,80,37,major?"Major":"Minor",0);
    button(s,80,173,120,37,((const char*[]){"Triad >","7th >","9th >","Sus4 >","6th >"})[(code-1)/7%5],0);
    button(s,200,173,120,37,at%16?"Clear change":"Bar start",0);
}
