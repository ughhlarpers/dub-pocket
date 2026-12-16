#include "presets.h"
static int planStyle=3,planMin=4,synthLane=1,patchDrag=-1,patchOwner;
static void buildCopy(void){
    if(songBusy())return;
    static Project copy;
    LightLock_Lock(&lock);
    int busy=synth.trackIndex||synth.stage.mode||synth.writeMotion||synth.breathWrite||synth.padMotionWrite||synth.queuedPattern;
    if(!busy)copy=project;
    LightLock_Unlock(&lock);
    if(busy){tell("Stop the track or finish motion first");return;}
    int slot=nextEmptySong();
    if(slot<0||!save())return;
    buildForm(&copy,planStyle,planMin,++randomState);
    snprintf(copy.songName,sizeof copy.songName,"%.16s %02d",project.songName,slot+1);
    if(!useSong(slot,&copy))return;
    LightLock_Lock(&lock);startTrack(&synth,&project);LightLock_Unlock(&lock);
    selected=0;
    tell("New track playing / tap a part to cue it");
}
static void trackAction(int x,int y){
    if(y<23)return;
    if(y<51){planStyle=(x/80+3)%4;tell(planStyle==3?"Auto uses this groove / Build saves a copy":"Build a copy to hear this shape");}
    else if(y<79){
        planMin=3+x/80;
        tell(planMin*project.bpm>1024?"Maximum 256 bars / time limited by tempo":"Build a copy uses this approximate length");
    }else if(y>=80&&y<116){
        if(x<212){openStage();return;}
        if(synth.trackIndex){selected=synth.trackIndex-1;stopTrack(&synth,&project);tell("Stopped / tap a part then Edit part");}
        else if(!synth.writeMotion&&!synth.breathWrite&&!synth.padMotionWrite){
            startTrack(&synth,&project);tell("Tap a part to jump on the next bar");
        }else tell("Finish recording motion first");
    }else if(y>=117&&y<177){
        int idx=x/40+(y-117)/30*8;
        if(idx>=project.sectionCount)return;
        selected=idx;
        if(synth.trackIndex){synth.nextPart=idx+1;tell("Part queued / lands on the next bar");}
        else tell(project.formStyle==3?"Tap Role for movement / Edit part for lanes":"Tap Energy for movement or Edit part for lanes");
    }else if(y>=178&&y<210){
        selected=synth.trackIndex?synth.trackIndex-1:limit(selected,0,project.sectionCount-1);
        if(x>=187){page=SYNTH_PAGE;tell("Tap a wave then Hear / Undo goes back");}
        else if(x>=105){page=ARRANGE;tell("Set pattern length and mutes / Grid to exit");}
        else{
            checkpoint();project.energy[selected]=(project.energy[selected]+1)%6;
            tell(project.formStyle==3?"Role changes motion / Edit part sets lanes":"Energy shapes tone and fills / Manual turns off");
        }
    }
}
static void patchMove(int x){
    Patch *s=editPatch(&project,synthLane);
    int value=limit((x-10-160*(patchDrag%2))*100/140,0,100);
    if(patchDrag==0)s->color=value;
    if(patchDrag==1)s->attack=value;
    if(patchDrag==2)s->decay=value;
    if(patchDrag==3)s->sweep=value;
}
static void patchSelect(int x){
    if(x<144){synthLane=x/72;tell("Shared edits the song / tap for this pattern only");}
    else{
        checkpoint();togglePatchScope(&project,synthLane);
        tell(localPatch(&project,synthLane)?"Only this pattern / tap again for shared sound":"Shared / tap again to recall the local tone");
    }
}
static void toneAction(int x,int y){
    if(y<23||y>=211)return;
    if(y<55){
        if(x>=224)page=SYNTH_PAGE;
        else patchSelect(x);
        return;
    }
    int n=x/80+4*((y-55)/26);
    if(n>=12){
        checkpoint();initPatch(editPatch(&project,synthLane),2+synthLane,n);
        if(!synth.playing)playLane(&synth,&project,2+synthLane);
        tell("Edit tone / last slider shapes expression");return;
    }
    Patch *a=editPatch(&project,synthLane);
    if(toneIndex(synthLane,a)!=n){
        checkpoint();*a=tonePatch[synthLane][n];
    }
    if(!synth.playing)playLane(&synth,&project,2+synthLane);
    tell("Edit tone to shape it / Undo goes back");
}
static void synthAction(int x,int y){
    Patch *s=editPatch(&project,synthLane);
    if(y<23)return;
    if(y<54&&x<224){patchSelect(x);return;}
    if(y>=174&&x<106){playLane(&synth,&project,2+synthLane);return;}
    if(y==54||y==87||y==172||y==173||y>=210)return;
    checkpoint();
    if(y<54){
        if(!s->on&&!s->decay&&!s->attack&&!s->color&&!s->sweep)initPatch(s,2+synthLane,1);
        else s->on=!s->on;
    }else if(y<87)initPatch(s,2+synthLane,x>=256?((s->wave+4)%24):((s->wave&~3)+x/64));
    else if(y<172){
        if(!s->on&&!s->decay)initPatch(s,2+synthLane,1);
        s->on=1;patchOwner=project.activePattern;patchDrag=x/160+2*((y-88)/42);patchMove(x);
        if(s->wave>=12&&patchDrag==3)
            tell(((const char*[]){"Hammer / harder hits add more bite","Bellows / swell and vibrato after the attack","Pick / tune the snap of the first instant","Drift / spread and sway the held chord",
                "Fret / shape the short click of the string","Octave / bring up the second string",
                "Scoop / bend into the note","Breath / air and vibrato after the attack",
                "Beat / detune around a steady low note","Mouth / sweep the vowel sound",
                "Strike / make the first instant metallic","Width / spread the outer two voices"})[s->wave-12]);
        else tell(((const char*[]){"Bright adds upper harmonics","Attack controls how fast the note enters","Length sets how long the note rings","Sweep starts bright then softens"})[patchDrag]);
        return;
    }else{
        initPatch(s,2+synthLane,s->wave);
        if(x<213){
            uint32_t r=(++randomState)*2654435761u;
            s->color=14+r%87;s->attack=(r>>7)%(synthLane?69:12);
            s->decay=22+(r>>13)%71;s->sweep=(r>>21)%101;
        }
    }
    playLane(&synth,&project,2+synthLane);
    tell(s->on?"Drag to shape / Hear to try / Undo goes back":"Back to your previous kit sound");
}
