static int moodEdit,moodStep;
static void hearMood(void){
    if(!synth.playing)previewMood(&synth,&project,moodAt(&project,0,0));
    if(project.mute&8)tell("Chord muted / tap Grid then Chord to hear");
    else if(synth.trackIndex||synth.stage.mode)tell("Set section harmony to Follow to hear moods");
    else tell("Another changes chords / Rhythm changes timing");
}
static void moodTouch(int x,int y){
    if(page==MOOD_PAGE){
        if(y>=23&&y<87){
            int mood=1+x/80+4*((y-23)/32);
            if(project.moodLocks==255){tell("All bars locked / tap one to free it");return;}
            checkpoint();
            if(mood==project.mood)project.moodOn=1;
            else generateMood(&project,mood,0);
            hearMood();
        }else if(!project.mood)tell("Tap one of the eight moods first");
        else if(y>=90&&y<123){
            if(x<65){
                if(project.moodLocks==255){tell("All bars locked / tap one to free it");return;}
                checkpoint();
                const Project *old=&history[histories-1];
                for(int n=0;n<24;n++){
                    generateMood(&project,project.mood,1);
                    if(memcmp(old->changes,project.changes,sizeof project.changes))break;
                }
                hearMood();
            }else if(x<173){
                if(project.moodLocks==255){tell("Tap a bar to unlock it first");return;}
                checkpoint();setRhythm(&project,(project.rhythmChoice+1)%8);
                tell("Tap Rhythm again to change when chords hit");
            }else if(x<249){
                checkpoint();project.moodOn=!project.moodOn;
                if(project.moodOn)hearMood();else tell("Original harmony / Hear mood brings it back");
            }else{
                page=MOOD_EDIT;moodStep=0;moodEdit=synth.moodBar;
                tell("Pick a step then tap a note to place a chord");
            }
        }else if(y>=141&&y<211){
            int b=x/80+4*((y-141)/35);
            checkpoint();project.moodLocks^=1<<b;
            snprintf(status,sizeof status,"Bar %d %s",b+1,project.moodLocks&(1<<b)?"locked / Another will keep it":"free");
        }
        return;
    }
    if(!project.mood){page=MOOD_PAGE;return;}
    if(y<50){
        if(x<81)page=MOOD_PAGE;
        else if(x>=213){checkpoint();project.moodLocks^=1<<moodEdit;}
        return;
    }
    if(y>=51&&y<77){moodEdit=x/40;moodStep=0;return;}
    if(y>=79&&y<135){moodStep=x/40+8*((y-79)/28);tell("Tap a note / the chord starts on this step");return;}
    if(y<137||y>=210||(y>=171&&y<173))return;
    if(project.moodLocks&(1<<moodEdit)){tell("Unlock this bar to edit it");return;}
    int at=moodEdit*16+moodStep,code=moodAt(&project,moodEdit,moodStep);
    int degree=(code-1)%7,major=code>35,quality=(code-1)/7%5;
    if(y<171)degree=x*7/320;
    else if(x<80)major=!major;
    else if(x<200)quality=(quality+1)%5;
    else{
        if(!moodStep){tell("Bar starts need a chord / pick a different note");return;}
        checkpoint();project.changes[at]=0;project.strum[moodEdit]&=~(1<<moodStep);
        tell("Change removed / original grid hits stay");return;
    }
    checkpoint();project.moodOn=1;
    project.changes[at]=moodCode(degree,quality,major);
    project.strum[moodEdit]|=1<<moodStep;
    previewMood(&synth,&project,project.changes[at]);
    tell("Chord added / lock this bar to keep it");
}
