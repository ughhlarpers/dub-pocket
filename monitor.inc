/* The monitor reads snapshots. No animation work runs inside the mixer. */
static void instrument(Screen s,int l,int y,int hit,int color){
    int x=16,c=hit?color:DIM,h=hit/3;
    switch(l){
    case 0: // A kick head and sprung beater
        ellipsePx(s,x-2,y,7,7,c);ellipsePx(s,x-2,y,6,6,BG);
        ellipsePx(s,x-2,y,2+h,2+h,c);
        linePx(s,x+10,y+7,x+10-2*h,y,c);rect(s,x+8-2*h,y-2,4,4,TXT);break;
    case 1: // Pair of hats closes on a strike
        rect(s,x,y-7,1,15,DIM);ellipsePx(s,x,y+2,9,1,c);
        linePx(s,x-9,y-6+h,x+9,y-3+h,c);rect(s,x-2,y-6+h,5,2,c);break;
    case 2: // Low string
        for(int j=0;j<3;j++){
            int a=y-4+j*4;
            linePx(s,x-10,a,x,a+(j%2?h:-h),c);linePx(s,x,a+(j%2?h:-h),x+10,a,c);
        }break;
    case 3: // Three keys move together
        for(int j=0;j<3;j++){
            rect(s,x-8+j*6,y-7+h,5,13,c);
            if(j)rect(s,x-10+j*6,y-7+h,3,7,BG);
        }break;
    case 4: // Vocal waveform
        for(int j=-3;j<=3;j++){
            int a=1+((j*j+2)%4)*(hit+3)/5;
            rect(s,x+3*j,y-a,2,2*a+1,c);
        }break;
    }
}
static void monitor(Screen s,const Panel *v,int mask,int bar){
    const int colors[]={AMB,0xf7d984,MINT,0x85bcfa,0xe8a7dc};
    int col=v->step<0?-1:v->step%16;
    rect(s,0,32,400,208,BG);
    for(int i=0;i<16;i++){
        int x=70+14*i;
        if(i%4==0){char num[4];snprintf(num,sizeof num,"%02d",i+1);type(s,x,37,num,DIM,1);}
        if(i==col){rect(s,x-1,47,14,105,TXT);rect(s,x+2,34,8,2,MINT);}
    }
    type(s,307,37,"LEVEL",DIM,1);
    for(int l=0;l<5;l++){
        int y=49+l*21,mute=mask&(1<<l),c=mute?RED:colors[l];
        int bits=l==4?v->p.vocalGrid[bar]:v->p.grid[bar][l];
        if(l==3&&v->p.moodOn&&!(v->stage.mode?v->stage.current.harmony:v->trackIndex?v->p.sections[v->trackIndex-1].harmony:0))bits=chordHits(&v->p,bar,v->moodBar);
        if(v->liveNow&&(!v->trackIndex||bits))bits=liveHits(&v->p,v->liveNow,l,bar,v->moodBar,bits);
        instrument(s,l,y+8,mute?0:v->flash[l],c);
        type(s,32,y+5,l==4?"Voice":lanes[l],c,1);
        for(int i=0;i<16;i++){
            int x=70+i*14,on=bits&(1<<i);
            rect(s,x,y,12,17,on&&!mute?c:i%4?WELL:MID);
            if(!on)continue;
            if(mute)rect(s,x+3,y+8,6,2,RED);
            else if(l==2){
                int degree=v->p.bass[bar*16+i];
                if(degree){char text[2]={(char)('0'+degree),0};type(s,x+4,y+5,text,BG,1);}
            }else if(l<4&&(v->p.accent[bar][l]&(1<<i)))type(s,x+4,y+5,"+",BG,1);
        }
        if(mute)type(s,307,y+5,"MUTED",RED,1);
        else for(int i=0;i<18;i++)rect(s,305+5*i,y+3,4,11,v->meters[l]>i?c:WELL);
    }
    if(v->lesson)return;
    type(s,6,162,"OUTPUT",DIM,1);type(s,212,162,"ECHO RETURN",DIM,1);
    for(int i=0;i<96;i++){
        int h=1+abs(v->scope[i])*18/32768;
        rect(s,6+2*i,193-h,2,2*h,MINT);
    }
    for(int i=0;i<64;i++){
        int h=(int)fminf(37,110*v->echo[i]);
        rect(s,206+i*3,211-h,2,1+h,h?AMB:MID);
    }
    if(v->motionWrite||v->breathWrite||v->page==VOICE||v->page==XY_PAGE){
        int air=v->page==VOICE||v->breathWrite;
        rect(s,6,160,195,56,BG);type(s,6,162,air?"BREATH":"FILTER",DIM,1);
        int n=16*v->p.bars;
        for(int i=0;i<n;i++){
            int val=air?(v->p.breathReplay?v->p.breathCurve[i*4]:v->airValue):(v->p.motionOn?v->p.motion[i]:v->filterNow);
            int h=1+val/3;
            rect(s,6+192*i/n,212-h,192/n-1,h,i==v->step?AMB:MINT);
        }
    }
    rect(s,6,219,388,1,MID);type(s,7,226,v->status,TXT,1);
}
