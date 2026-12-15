static int fxTab,rootPad,qualityPad=2,majorPad,cutPad=1,grainDrag=-1,fxBar;
static unsigned answerTurn,remixEdits;
static int remixView,remixDrag,remixWrite,remixRate=2;
static void setCuts(int mode){
    if(project.lock&8){tell("Unlock Chord first");return;}
    if(mode&&!synth.own[3].frames){tell("Assign a WAV to Chord first");return;}
    if(mode==3&&!synth.own[3].attacks){
        tell("No clear hits / using even slices");mode=1;
    }else if(mode==3)tell("Amber marks detected hits / Remix to play");
    checkpoint();project.texture.slices=mode;
    if(mode)project.useFactory&=~8;else project.useFactory|=8;
}
static void textureMove(int x){
    int v=limit(((x-78)*100+115)/230,0,100);
    struct Texture *t=&project.texture;
    if(grainDrag==0)t->wet=v;
    if(grainDrag==1)t->size=v;
    if(grainDrag==2)t->scatter=v;
}
static void editSlice(int x,int y){
    if(y<110){
        cutPad=1+x/40+8*(y>=82);
        if(!synth.playing)playCut(&synth,&project,cutPad);
        else tell("Editing this pad / changes on the next hit");
        return;
    }
    if(y<144&&x<80){remixView=1;return;}
    if(project.lock&8){tell("Unlock Chord to edit slices");return;}
    SliceFX *f=project.sliceFX+cutPad-1;
    SliceFX before=*f,after=before;
    if(y<144){
        if(x<160)after.reverse=!after.reverse;
        else if(x<240){
            after.echo=(after.echo+1)%4;
            tell(after.echo?"Only marked pads feed automatic delay":"Pad send off / repeats decay");
        }else after=(SliceFX){0};
    }else{
        int dir=(x%160)<80?-1:1;
        if(y<177){
            if(x<160)after.pitch=limit(after.pitch+dir,-12,12);
            else after.filter=limit(after.filter+dir,-4,4);
        }else if(x<160)after.attack=limit(after.attack+dir,0,4);
        else after.gate=limit(after.gate-dir,0,4);
    }
    if(memcmp(&before,&after,sizeof before)){
        checkpoint();*f=after;
        if(!synth.playing)playCut(&synth,&project,cutPad);
    }
}
static void textureTouch(int x,int y){
    struct Texture *t=&project.texture;
    int col=x/80;
    if(y<54){
        fxTab=col;
        tell(((const char*[]){"Pick a sound and root / Build writes 8 bars","Slide amount / hold Throw for octave grains","Even > Smart finds hits / Remix for pads","Acid answers bass / save settings in A or B"})[fxTab]);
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
        else if((t->slices==1||t->slices==3)&&synth.own[3].frames)playCut(&synth,&project,cutPad);
        else playLane(&synth,&project,3);
    }else if(fxTab==2){
        if(remixView==2){editSlice(x,y);return;}
        if(remixView){
            if(y<86){
                synth.remix.pad=0;col=x/64;
                if(col==4){
                    remixView=2;remixDrag=remixWrite=0;
                    tell("Choose pad / left half - / right half +");return;
                }
                if(!col){remixView=remixWrite=0;return;}
                if(col==1)setCuts(t->slices==3?1:3);
                if(col==2){
                    remixWrite=!remixWrite;
                    tell(remixWrite?"Write / swipe to record / Y undoes stroke":"Jam / release to return to the pattern");
                }
                if(col==3)remixRate=3-remixRate;
                return;
            }
            if(y>=210)return;
            if(!(t->slices==1||t->slices==3)||(project.useFactory&8)||synth.own[3].frames<256){
                tell("Choose Even or Smart with a Chord WAV");return;
            }
            cutPad=1+x/80+4*((y-86)/31);
            if(!synth.playing){playCut(&synth,&project,cutPad);tell("Preview / press A to play in time");return;}
            if(project.mute&8){tell("Unmute Chord to play pads");return;}
            if(remixWrite){
                if(project.lock&8||synth.trackIndex||synth.stage.mode){tell("Write needs unlocked Chord in pattern play");return;}
                checkpoint();
            }
            remixDrag=1;
            remixPress(&synth,&project,cutPad,remixRate,remixWrite);
            return;
        }
        if(y<86){
            int op=x/64;
            if(op==1)setCuts(t->slices==1?(synth.own[3].attacks?3:0):t->slices==3?0:1);
            if(op==2){checkpoint();t->order=(t->order+1)&3;}
            if(op==3)fxBar=(fxBar+1)%project.bars;
            if(op==4){
                if(synth.own[3].frames<256){tell("Load a Chord WAV or grab a bar first");return;}
                if(!t->slices||t->slices==2||(project.useFactory&8)){
                    if(project.lock&8){tell("Unlock Chord first");return;}
                    setCuts(synth.own[3].attacks?3:1);
                }
                remixView=1;remixWrite=0;
                tell("Jam / slide across pads / tap Jam to write");
            }
            return;
        }
        if(synth.own[3].frames<256){tell("Assign a longer WAV on Chord first");return;}
        if(y<146){cutPad=1+x/40+8*((y-86)/30);playCut(&synth,&project,cutPad);}
        else{
            int b=fxBar%project.bars,j=x/40+8*(y>=179),at=b*16+j;
            if(project.lock&8){tell("Unlock Chord first");return;}
            checkpoint();if(t->slices!=3)t->slices=1;project.useFactory&=~8;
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
