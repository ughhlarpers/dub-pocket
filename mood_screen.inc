static void moodScreen(Screen s,const Panel *v){
    const Project *p=&v->p;
    char text[40],label[10];
    if(v->page==HOUSE_PAGE){
        type(s,6,27,"HOUSE / Tap to try  -  Draw to change the hits",TXT,1);
        for(int i=0;i<8;i++){
            int x=i%2*160,y=39+i/2*43,on=i==v->housePick;
            button(s,x,y,160,43,"",on);
            type(s,x+10,y+7,house[i].name,on?BG:TXT,1);
            for(int bar=0;bar<2;bar++)for(int j=0;j<16;j++){
                char m=house[i].steps[bar][j];
                int h=m=='.'?1:m=='x'?6:10;
                rect(s,x+10+bar*73+4*j+j/4,y+34-h,3,h,on?BG:m=='.'?DIM:m=='x'?MINT:AMB);
            }
        }
        return;
    }
    if(v->page==DRAW_PAGE){
        int b=v->moodEdit,hits=p->mood?chordHits(p,b%p->bars,b):p->grid[b%p->bars][3];
        int brush=v->chordBrush,major=brush>35,q=(brush-1)/7%5;
        for(int i=0;i<8;i++){
            snprintf(text,sizeof text,"Bar %d",i+1);
            button(s,i*40,23,40,28,text,i==b);
            if(v->playing&&v->moodBar==i)rect(s,i*40+4,47,32,2,AMB);
        }
        for(int i=0;i<7;i++){
            int x=(i*320+6)/7,r=((i+1)*320+6)/7,code=moodCode(i,q,major);
            moodLabel(label,p->key,code);button(s,x,51,r-x,35,label,code==brush);
        }
        for(int j=0;j<16;j++){
            int x=j%8*40,y=86+j/8*37,on=!!(hits&(1<<j));
            button(s,x,y,40,37,"",on);
            snprintf(text,sizeof text,"%d",j+1);
            type(s,x+4,y+5,text,on?BG:DIM,1);
            if(j%4==2)rect(s,x+23,y+7,12,3,on?BG:AMB);
            if(on){
                moodLabel(label,p->key,p->mood?moodAt(p,b,j):moodCode(0,q,major));
                type(s,x+(40-6*(int)strlen(label))/2,y+21,label,BG,1);
            }
        }
        button(s,0,160,64,30,major?"Major":"Minor",0);
        button(s,64,160,64,30,((const char*[]){"Triad","7th","9th","Sus4","6th"})[q],0);
        button(s,128,160,80,30,"Clear bar",0);
        snprintf(text,sizeof text,"Copy to bar %d",1+((b+1)&7));
        button(s,208,160,112,30,text,0);
        for(int i=0;i<4;i++)button(s,80*i,190,80,21,((const char*[]){"Together","Strum up","Down","Slow"})[i],p->strumMode==i);
        return;
    }
    if(v->page==MOOD_PAGE){
        for(int i=0;i<8;i++)button(s,i%4*80,23+i/4*28,80,28,moods[i],p->moodOn&&i+1==p->mood);
        if(!p->mood){
            button(s,0,82,320,39,"Play chords >",0);
            type(s,14,135,"Your beat stays the same.",MINT,1);
            type(s,14,153,"Tap Another for a different progression.",DIM,1);
            type(s,14,171,"Tap a bar to keep it.",DIM,1);
            type(s,14,189,"Undo takes you back.",DIM,1);
            return;
        }
        button(s,0,80,65,29,"Another",0);
        int custom=0;
        for(int i=0;i<8;i++)if(p->rhythm[i]==DRAWN_RHYTHM&&!(p->moodLocks&(1<<i)))custom=1;
        snprintf(text,sizeof text,"Rhythm: %s",custom?"Drawn":rhythms[p->rhythmChoice]);
        button(s,65,80,108,29,text,p->rhythmChoice&&p->moodOn);
        button(s,173,80,76,29,p->moodOn?"Original":"Hear mood",!p->moodOn);
        button(s,249,80,71,29,"Edit steps",0);
        button(s,0,110,119,29,"Play chords >",0);
        type(s,130,121,"Tap a bar to lock or free it",DIM,1);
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
