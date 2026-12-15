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
