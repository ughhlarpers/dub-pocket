static int fxTab,rootPad,qualityPad=2,majorPad,cutPad=1,grainDrag=-1,fxBar;
static unsigned answerTurn;
static void textureMove(int x){
    int v=limit(((x-78)*100+115)/230,0,100);
    struct Texture *t=&project.texture;
    if(grainDrag==0)t->wet=v;
    if(grainDrag==1)t->size=v;
    if(grainDrag==2)t->scatter=v;
}
static void textureTouch(int x,int y){
    struct Texture *t=&project.texture;
    int col=x/80;
    if(y<54){
        fxTab=col;
        tell(((const char*[]){"Pick a sound and root / Build writes 8 bars","Slide amount / hold Throw for octave grains","Tap S then step / hold D-pad to flip","Acid answers bass / save settings in A or B"})[fxTab]);
        return;
    }
    if(fxTab==0){
        if(y<86){
            if(x<80)majorPad=!majorPad;
            else qualityPad=(x-80)/48;
        }else if(y<124)rootPad=x*7/320;
        else if(y<161){
            if(col<2){
                if(project.moodLocks==255){tell("All bars locked in Moods");return;}
                checkpoint();
                buildAnswer(&project,rootPad,qualityPad,majorPad,answerTurn++&0x7fff);
                int any=0;
                for(int b=0;b<project.bars;b++)any|=project.grid[b][3];
                if(!any&&!project.rhythmChoice)setRhythm(&project,2);
                if(t->slices){t->slices=0;project.useFactory|=8;}
                tell("8 bars / Build again for a reply / Undo returns");
            }else if(col==2){page=DRAW_PAGE;moodEdit=0;chordBrush=moodCode(rootPad,qualityPad,majorPad);return;}
            else{
                if(project.moodLocks==255){tell("All bars locked in Moods");return;}
                checkpoint();
                if(!project.mood)buildAnswer(&project,rootPad,qualityPad,majorPad,0);
                setRhythm(&project,1+(project.rhythmChoice%7));tell("Timing changed / Undo restores");
            }
        }else{
            if(col&&(project.lock&8)){tell("Unlock Chord before starting the arp");return;}
            checkpoint();t->arp=col;
            if(col&&t->slices){t->slices=0;project.useFactory|=8;}
            if(col&&!project.mood)buildAnswer(&project,rootPad,qualityPad,majorPad,0);
            if(col&&project.mood)project.moodOn=1;
            tell(col?"Arp plays eighths on active mood bars":"Full chords / original timing");return;
        }
        previewMood(&synth,&project,moodCode(rootPad,qualityPad,majorPad));
    }else if(fxTab==1){
        if(y<156){checkpoint();grainDrag=(y-54)/34;textureMove(x);}
        else if(y<184){checkpoint();t->shift=col;}
        else if(x<160)synth.grains.punch=1;
        else if(t->slices==1&&synth.own[3].frames)playCut(&synth,&project,cutPad);
        else playLane(&synth,&project,3);
    }else if(fxTab==2){
        if(y<86){
            if(col==0)return;
            if(col==3){fxBar=(fxBar+1)%project.bars;return;}
            checkpoint();
            if(col==1){
                if(!t->slices&&!synth.own[3].frames){tell("Load WAV / assign it to Chord first");return;}
                t->slices=t->slices==1?0:1;
                if(t->slices&&synth.own[3].frames)project.useFactory&=~8;
                if(!t->slices)project.useFactory|=8;
            }
            else t->order=(t->order+1)&3;
            return;
        }
        if(synth.own[3].frames<256){tell("Assign a longer WAV on Chord first");return;}
        if(y<146){cutPad=1+x/40+8*((y-86)/30);playCut(&synth,&project,cutPad);}
        else{
            int b=fxBar%project.bars,j=x/40+8*(y>=179),at=b*16+j;
            if(project.lock&8){tell("Unlock Chord first");return;}
            checkpoint();t->slices=1;project.useFactory&=~8;
            uint8_t *v=&project.cuts[project.activePattern][at];
            if(*v==cutPad&&(project.grid[b][3]&(1u<<j))){*v=0;project.grid[b][3]&=~(1u<<j);}
            else{*v=cutPad;project.grid[b][3]|=1u<<j;project.chop[3][at]=0;}
            tell("Same slice erases / Off keeps the slice map");
        }
    }else{
        if(y<98){checkpoint();t->acid=col;tell("Upper acid follows chord roots / uses bass mix");}
        else if(y<134){checkpoint();project.squelch=col;}
        else{
            int slot=x>=160;
            if(y<172){
                checkpoint();project.snapshots[slot]=*t;project.stored|=1<<slot;
                tell("Saved grains, arp, acid and slice settings");
            }else if(project.stored&(1<<slot)){
                checkpoint();
                if(t->slices&&!project.snapshots[slot].slices)project.useFactory|=8;
                *t=project.snapshots[slot];
                if(t->slices&&synth.own[3].frames)project.useFactory&=~8;
                tell("Recalled / pattern keeps its place");
            }else tell("Save this slot first");
        }
    }
}
