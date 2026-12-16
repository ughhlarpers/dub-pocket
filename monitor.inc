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
static const signed char airOrbit[12][2]={
    {12,0},{10,6},{6,10},{0,12},{-6,10},{-10,6},
    {-12,0},{-10,-6},{-6,-10},{0,-12},{6,-10},{10,-6}
};
static void airArc(Screen s,int x,int y,int r,int phase,int color){
    for(int j=0;j<3;j++){
        int a=(phase+j)%12,b=(a+1)%12;
        linePx(s,x+r*airOrbit[a][0]/12,y+r*airOrbit[a][1]/12,
            x+r*airOrbit[b][0]/12,y+r*airOrbit[b][1]/12,color);
    }
}
static void airLayer(Screen s,const Panel *v){
    const int headColor[]={AMB,MINT,0x85bcfa,0xe8a7dc};
    rect(s,303,32,97,121,BG);type(s,307,37,"AIR",MINT,1);
    rect(s,329,40,64,1,MID);
    for(int h=0;h<4;h++){
        int x=315+23*h;
        linePx(s,x,55,x,149,WELL);
        rect(s,x-2,55,5,1,MID);rect(s,x-2,149,5,1,MID);
    }
    /* Color identifies the head, height shows pitch, and glow sheds arcs. */
    for(int h=0;h<4;h++){
        int g=v->airGlow[h],pitch=v->airPitch[h];
        if(g<0)g=0;
        if(g>12)g=12;
        if(pitch<36)pitch=36;
        if(pitch>96)pitch=96;
        int x=315+23*h,y=138-(pitch-36)*70/60,c=g?headColor[h]:MID;
        int r=2+g/4,phase=(pitch+2*g+(v->step<0?0:v->step)+3*h)%12;
        if(g){
            airArc(s,x,y,6+g/4,phase,c);
            if(g>4)airArc(s,x,y,6+g/4,phase+6,c);
            for(int j=0;j<4;j++)if(g>3*j){
                int a=(phase+3*j+2)%12,d=8+g/3;
                int px=x+d*airOrbit[a][0]/12,py=y+d*airOrbit[a][1]/12;
                rect(s,px,py,1+(g>8),1+(g>8),c);
            }
        }
        switch(h){
        case 0:
            ellipsePx(s,x,y,r,r,c);
            if(r>2)ellipsePx(s,x,y,r-2,r-2,BG);
            break;
        case 1:
            linePx(s,x,y-r,x+r,y,c);linePx(s,x+r,y,x,y+r,c);
            linePx(s,x,y+r,x-r,y,c);linePx(s,x-r,y,x,y-r,c);
            break;
        case 2:
            linePx(s,x-r,y-r,x+r,y+r,c);linePx(s,x+r,y-r,x-r,y+r,c);
            rect(s,x-1,y-1,3,3,c);break;
        case 3:
            linePx(s,x,y-r,x+r,y+r,c);linePx(s,x+r,y+r,x-r,y+r,c);
            linePx(s,x-r,y+r,x,y-r,c);break;
        }
        if(g>8)rect(s,x,y,1,1,TXT);
    }
}
#include "keyboard.inc"
static void monitor(Screen s,const Panel *v,int mask,int bar){
    const int colors[]={AMB,0xf7d984,MINT,0x85bcfa,0xe8a7dc};
    int col=v->step<0?-1:v->step%16;
    rect(s,0,32,400,208,BG);
    if(v->page==CHORD_PADS)chordKeys(s,v);
    else if(v->page==PADS&&v->padMode==10&&v->p.heads[0].length){
        type(s,9,37,"PART",DIM,1);type(s,305,37,"DIRECTION",DIM,1);
        for(int i=0;i<16;i++)rect(s,69+14*i,38,12,4,i==col?TXT:i%4?WELL:MID);
        for(int k=0;k<4;k++){
            const Playhead *h=&v->p.heads[k];
            int y=47+k*26;
            int on=h->on&&!v->soloMask&&(h->patterns&(1<<v->p.activePattern));
            int c=on?colors[k]:DIM;
            type(s,9,y+7,((const char*[]){"Strings","Tines","Pad","Organ","Cello","Glass","Halo","Reed","Felt","Nylon","Marimba","Flute"})[h->tone],c,1);
            if(v->headPick==k)rect(s,1,y+2,3,19,c);
            for(int i=0;i<h->length;i++){
                int x=69+14*i,lit=v->playing&&i==v->headAt[k];
                rect(s,x,y,12,22,lit?c:i%4?WELL:MID);
                if(h->notes[i])rect(s,x+1,y+18-2*h->notes[i],10,4,lit?BG:c);
            }
            char mode[20];
            snprintf(mode,sizeof mode,"%s 1/%d",((const char*[]){"Forward","Reverse","Bounce","Wander"})[h->direction],headStride(h->speed));
            type(s,305,y+7,on?mode:h->on?"Rest":"Muted",c,1);
        }
    }else{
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
            if(!on&&l==1&&!mute&&v->page==PADS&&v->padMode==8&&v->gravity.preview){
                int ball=gravityBall(&v->gravity,&v->p,bar*16+i);
                if(ball>=0){
                    rect(s,x+1,y+2,10,13,gravityColor(ball));
                    rect(s,x+4,y+5,4,2,BG);
                }
            }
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
    }
    if(v->p.air.on&&v->page==PADS&&v->padMode==4)airLayer(s,v);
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
    if(v->page==VHS_PAGE){
        rect(s,0,159,400,56,BG);
        for(int ch=0;ch<2;ch++){
            int x=6+200*ch,last=193,peak=0;
            type(s,x,162,ch?"RIGHT":"LEFT",DIM,1);
            rect(s,x,193,190,1,MID);
            for(int j=0;j<96;j++){
                int a=v->stereo[ch][j],y=193-a*18/32768;
                if(abs(a)>peak)peak=abs(a);
                if(j)linePx(s,x+2*j-2,last,x+2*j,y,ch?AMB:MINT);
                last=y;
            }
            rect(s,x+53,163,136,5,WELL);
            rect(s,x+53,163,136*peak/32768,5,ch?AMB:MINT);
        }
    }
    if(v->page==PADS&&v->padMode==7){
        rect(s,205,159,195,56,BG);
        type(s,207,162,"INK / LAST TWO BARS",DIM,1);
        int last=-1;
        for(int i=0;i<32;i++){
            int x=206+i*6,n=v->inkHeard[i];
            if(!(i%8))rect(s,x,175,1,37,WELL);
            if(!n)continue;
            int y=210-(n-48)*34/52;
            if(last>=0&&i-last<5){
                int prev=210-(v->inkHeard[last]-48)*34/52;
                linePx(s,208+last*6,prev,x+2,y,MID);
            }
            rect(s,x,y-2,5,4,i==31?AMB:MINT);last=i;
        }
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
    if(v->page==CHORD_PADS){
        rect(s,6,159,389,58,BG);
        for(int k=0;k<8;k++){
            int x=6+49*k,now=v->playing&&v->moodBar==k;
            int bits=v->p.moodOn?chordHits(&v->p,k%v->p.bars,k):v->p.grid[k%v->p.bars][3];
            char label[10];
            if(v->p.moodOn)moodLabel(label,v->p.key,moodAt(&v->p,k,now&&v->step>=0?v->step:0));
            else strcpy(label,"-");
            rect(s,x,160,45,54,now?MID:WELL);
            char num[]={(char)('1'+k),0};
            type(s,x+3,164,num,now?AMB:DIM,1);
            if(v->p.moodLocks&(1<<k))type(s,x+15,164,"LOCK",RED,1);
            type(s,x+3,180,label,now?TXT:MINT,1);
            for(int i=0;i<16;i++){
                int h=bits&(1<<i)?12:3;
                rect(s,x+6+2*i,208-h,1,h,now&&(v->step&15)==i?AMB:h==12?MINT:DIM);
            }
        }
    }
    if(v->page==THROWS_PAGE){
        const ThrowLoop *a=&v->p.throws[v->p.activePattern];
        int count=32*v->p.bars;
        rect(s,6,159,389,58,BG);
        type(s,7,162,v->throwArm?"WRITE":a->on?"LOOP":"LIVE",v->throwArm?RED:TXT,1);
        type(s,7,177,"ECHO",AMB,1);type(s,7,201,"ROOM",MINT,1);
        for(int i=0;i<count;i++){
            int x=50+344*i/count,w=50+344*(i+1)/count-x;
            int pair=a->points[v->throwLane][i],hi=pair&15,lo=pair>>4;
            if(i==v->throwPos&&v->playing)rect(s,x,161,w,54,TXT);
            else if(!(i%8))rect(s,x,161,1,54,MID);
            if(hi)rect(s,x,187-hi*5/3,w,hi*5/3,a->on?AMB:DIM);
            if(lo)rect(s,x,190,w,lo*5/3,a->on?MINT:DIM);
        }
    }
    rect(s,6,219,388,1,MID);type(s,7,226,v->status,TXT,1);
}
