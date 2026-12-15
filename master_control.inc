static int filmDrag=-1,filmSlot;
static void filmMove(int x){
    Video *f=&project.video[filmSlot];
    f->amount[filmDrag]=limit((x-93)*100/215,0,100);
    f->on=1;changed();
}
static void filmAction(int x,int y){
    if(y<23||y>=211)return;
    filmSlot=project.activePattern;
    Video *f=&project.video[filmSlot];
    if(y<55||y>=180||x>=93)checkpoint();
    if(y<55){
        if(x<108)f->on^=1;
        else if(x<214){
            for(int k=0;k<4;k++)project.video[k]=*f;
            tell("VHS copied to A B C D / Y undoes");
        }else *f=(Video){0};
    }else if(y<180){
        filmDrag=(y-55)/25;
        if(x>=93)filmMove(x);
        else filmDrag=-1;
        tell(((const char*[]){"Reverse / backwards Room tails","Clouds / scatter Room into grains",
            "Cassette / soften peaks and highs","Drift / move Heads and Room in stereo",
            "Wear / pitch wobble, hiss and tracking dips"})[(y-55)/25]);
    }else{
        static const Video preset[]={{{0,0,67,8,19},1},{{90,0,12,55,5},1},
            {{35,84,18,84,17},1},{{81,76,57,88,59},1}};
        *f=preset[x/80];tell("VHS preset / tap On to compare");
    }
}
static int masterDrag=-1,shineArm;
static void masterMove(int row,int x){
    Master *m=&project.master;
    int n=limit((x-91)*100/218,0,100);
    if(row==0){
        int k=project.activePattern;
        if(synth.shineWrite){
            if(synth.shineWrite!=k+1||!synth.playing)return;
            synth.shineInput=n;
            if(synth.step>=0&&synth.step<STEPS)
                project.ambience.sweep[k][synth.step*BREATH_POINTS+synth.breathSub]=n;
        }else m->shimmer=n;
    }
    else if(row<=3)m->eq[row-1]=(n*12+50)/100-6;
    else if(row==4)m->width=n-50;
    else if(row==5)m->glue=n;
    else m->trim=(n*18+50)/100-9;
    changed();
}
static void masterAction(int x,int y){
    if(y<23||y>=211)return;
    Master *m=&project.master;
    int k=project.activePattern;
    if(y<51&&x>=80&&x<160){
        shineArm=shineArm==k+1?0:k+1;
        tell(shineArm?"Play and drag Shimmer / lift to loop":"Shimmer recording off");
        return;
    }
    checkpoint();
    if(y<51){
        if(x<80){
            m->freeze^=1<<project.activePattern;
            tell(m->freeze&(1<<project.activePattern)?"Holds the room on this pattern / tap to release":"Room released");
        }else if(x<240){
            project.ambience.replay[k]=0;shineArm=0;
            tell("Shimmer loop cleared / Y undoes");
        }else{
            m->on^=1;
            tell(m->on?"Master on / EQ, width, glue, output":"Bypass / shimmer and freeze stay audible");
        }
    }else if(y<184){
        masterDrag=(y-51)/19;
        if(masterDrag)m->on=1;
        else if(shineArm==k+1){
            if(!synth.playing){masterDrag=-1;tell("Start playback then drag Shimmer");return;}
            if(!project.ambience.replay[k])
                memset(project.ambience.sweep[k],m->shimmer,sizeof project.ambience.sweep[k]);
            synth.shineWrite=k+1;project.ambience.replay[k]=1;
        }else if(project.ambience.replay[k]){
            masterDrag=-1;tell("Rec sweep to edit / Clear to play by hand");return;
        }
        masterMove(masterDrag,x);
    }else{
        static const Master presets[]={
            {0},{.on=1,.glue=42,.eq={1,-1,2},.width=28,.trim=2},
            {.on=1,.glue=64,.eq={2,-2,1},.width=8,.trim=3},
            {.on=1,.glue=29,.eq={0,-1,3},.width=40,.trim=1}};
        int hold=m->freeze,shine=m->shimmer;
        *m=presets[x/80];m->freeze=hold;m->shimmer=shine;
        tell("Preset / tap Master to compare");
    }
}
