static int moodEdit,moodStep;
static int chordWrite,chordTouched,chordLight,chordLit,chordSnap,chordMajor,chordQuality=1,chordFresh;
static void chordPadTouch(int x,int y){
    if(y<23||y>=211)return;
    if(y<55){
        if(x<80){
            if(!synth.playing&&!chordWrite){tell("Start playback first / then tap Write");return;}
            chordWrite=!chordWrite;chordTouched=0;
            tell(chordWrite?"Write on / Undo takes back one chord":"Write off / pads play live");
        }else if(x<160){chordSnap=!chordSnap;tell("Snap follows swing");}
        else if(x<240){chordMajor=!chordMajor;tell("Only new chords use this scale");}
        else{chordFresh=!chordFresh;chordTouched=0;
            tell(chordFresh?"First tap replaces this bar / others stay":"Add hits to the rhythm already playing");}
        return;
    }
    if(y>=177){chordQuality=x/64;tell("Choose a colour / play any pad");return;}
    int cell=x/80+4*((y-55)/61);
    int code=padHarmony(cell,chordQuality,chordMajor);
    if(chordWrite){
        int early,spot=chordPadSpot(&synth,&project,chordSnap,&early);
        int error=chordPadCheck(&synth,&project,spot);
        if(error){
            tell(((const char*[]){"","Write needs pattern playback / no queued change",
                "Unlock Chords or the bar first","Keys, chops or arp here / try a free step","Unmute Chords on the grid first"})[error]);
            return;
        }
        checkpoint();
        int at=stampChord(&synth,&project,code,chordSnap,chordFresh?(255^chordTouched):0);
        if(at<0)return;
        chordTouched|=1<<(at/16);
        char name[10];moodLabel(name,project.key,code);
        snprintf(status,sizeof status,"Wrote %s / bar %d step %02d / Undo",name,at/16+1,at%16+1);
    }else previewMood(&synth,&project,code);
    chordLit=cell;chordLight=10;
}
static void hearMood(void){
    if(!synth.playing)previewMood(&synth,&project,moodAt(&project,0,0));
    if(project.mute&8)tell("Chord muted / tap Grid then Chord to hear");
    else if(synth.trackIndex||synth.stage.mode)tell("Set section harmony to Follow to hear moods");
    else tell("Another changes chords / Rhythm changes timing");
}
static void paintTouch(int x,int y){
    int b=moodEdit,major=chordBrush>35,q=(chordBrush-1)/7%5,d=(chordBrush-1)%7;
    if(y<51){moodEdit=x/40;return;}
    if(y<86||(y>=160&&x<128&&y<190)){
        if(y<86)d=x*7/320;
        else if(x<64)major=!major;
        else q=(q+1)%5;
        chordBrush=moodCode(d,q,major);
        previewMood(&synth,&project,chordBrush);
        tell("Tap a step to place / same chord erases");return;
    }
    if(y>=190){
        checkpoint();project.strumMode=x/80;
        if(!synth.playing)previewMood(&synth,&project,chordBrush);
        tell("Strum changes chord timing across the song");return;
    }
    if(project.moodLocks&(1<<b)){tell("Locked / tap Moods then this bar to unlock");return;}
    int next=(b+1)&7;
    if(y>=160&&x>=208&&(project.moodLocks&(1<<next))){
        tell("Next bar locked / unlock it in Moods");return;
    }
    checkpoint();
    if(!project.mood){
        project.mood=major?2:1;
        for(int i=0;i<8;i++)project.changes[16*i]=moodCode(0,q,major);
    }
    project.moodOn=1;drawBar(&project,b);
    uint8_t *row=project.changes+16*b;
    if(y<160){
        int j=x/40+8*((y-86)/37),bit=1<<j;
        if((project.strum[b]&bit)&&row[j]==chordBrush){
            project.strum[b]&=~bit;if(j)row[j]=0;
            tell("Rest / Undo brings the chord back");
        }else{
            row[j]=chordBrush;project.strum[b]|=bit;
            if(!synth.playing)previewMood(&synth,&project,chordBrush);
            tell("Placed / tap again to erase");
        }
    }else if(x<208){
        memset(row+1,0,15);project.strum[b]=0;tell("Bar cleared / try steps 3 7 11 15");
    }else{
        memcpy(project.changes+16*next,row,16);
        project.strum[next]=project.strum[b];project.rhythm[next]=DRAWN_RHYTHM;
        moodEdit=next;tell("Copied / edit this bar for an answer");
    }
}
static void moodTouch(int x,int y){
    if(page==DRAW_PAGE){paintTouch(x,y);return;}
    if(page==HOUSE_PAGE){
        if(y<39||y>=211)return;
        if(project.moodLocks==255){tell("Unlock a bar in Moods first");return;}
        checkpoint();housePick=x/160+2*((y-39)/43);
        housePattern(&project,housePick);hearMood();
        if(!(project.mute&8)&&!synth.trackIndex&&!synth.stage.mode)
            tell("Draw edits hits / Moods locks bars");
        return;
    }
    if(page==MOOD_PAGE){
        if((!project.mood&&y>=82&&y<121)||(project.mood&&y>=110&&y<139&&x<119)){
            page=CHORD_PADS;chordWrite=chordTouched=chordLight=0;
            int home=project.mood?project.changes[0]:0;
            chordMajor=home>35;chordQuality=home?(home-1)/7%5:1;
            tell("Tap pads or D-pad / hold B for bottom row");
        }else if(y>=23&&y<79){
            int mood=1+x/80+4*((y-23)/28);
            if(project.moodLocks==255){tell("All bars locked / tap one to free it");return;}
            checkpoint();
            if(mood==project.mood)project.moodOn=1;
            else generateMood(&project,mood,0);
            hearMood();
        }else if(!project.mood)tell("Tap one of the eight moods first");
        else if(y>=80&&y<109){
            if(x<65){
                if(project.moodLocks==255){tell("All bars locked / tap one to free it");return;}
                checkpoint();
                const Project *old=&history[(oldest+histories-1)%12];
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
        tell(project.rhythm[moodEdit]==DRAWN_RHYTHM?"Hit removed":"Change removed / original grid hits stay");return;
    }
    checkpoint();project.moodOn=1;
    project.changes[at]=moodCode(degree,quality,major);
    project.strum[moodEdit]|=1<<moodStep;
    previewMood(&synth,&project,project.changes[at]);
    tell("Chord added / lock this bar to keep it");
}
