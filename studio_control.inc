/* Shared coordinates with studioBottom. Called with the audio lock held. */
static uint8_t *studioParameter(int row){
    if(row==0)return &project.softness[studioLane];
    if(row==1)return &project.damping[studioLane];
    return &project.shortening[studioLane];
}
static void studioMove(int x,int y){
    if(studioDrag>=0){
        *studioParameter(studioDrag)=limit((x-95)*100/213,0,100);
    }else if(xyDrag){
        project.morph=limit((x-8)*100/303,0,100);
        project.room=limit((168-y)*100/108,0,100);
        if(synth.padMotionWrite&&synth.step>=0&&synth.step<STEPS){
            project.padMorph[synth.step]=project.morph;
            project.padRoom[synth.step]=project.room;
        }
    }
    changed();
}
static void studioAction(int x,int y){
    if(page==XY_PAGE){
        if(y>=23&&y<51&&x<80){synth.padMotionWrite=0;page=FX;return;}
        if(y>=54&&y<176){
            if(!synth.padMotionWrite)checkpoint();
            if(!synth.padMotionWrite)project.padMotionOn=0;
            xyDrag=1;studioMove(x,y);
        }else if(y>=180&&y<210){
            if(x<160){
                if(synth.padMotionWrite){synth.padMotionWrite=0;return;}
                if(!synth.playing){tell("Press Play before writing XY");return;}
                checkpoint();
                if(!project.padMotionStored){memset(project.padMorph,project.morph,STEPS);memset(project.padRoom,project.room,STEPS);}
                project.padMotionStored=1;project.padMotionOn=1;synth.padMotionWrite=1;
            }else if(project.padMotionStored){checkpoint();synth.padMotionWrite=0;project.padMotionOn=!project.padMotionOn;}
            else tell("Write an XY pass first");
        }
        return;
    }
    if(y>=23&&y<50){
        studioLane=limit(x/80,0,3);playLane(&synth,&project,studioLane);
    }else if(y>=50&&y<98){
        checkpoint();if(studioLane>=2)editPatch(&project,studioLane-2)->on=0;int cols=studioLane<2?8:6;project.timbre[studioLane]=x*cols/320+cols*((y-50)/24);
        project.useFactory|=1<<studioLane;
        tell(studioLane==1?"New drum on Lane steps / painted hits stay":"Drag a control then tap Audition to hear it");
        playLane(&synth,&project,studioLane);
    }else if(y>=111&&y<183&&x>=90){
        checkpoint();studioDrag=(y-111)/24;studioMove(x,y);
    }else if(y>=183&&y<210){
        if(x<104)playLane(&synth,&project,studioLane);
        else if(x<210){checkpoint();project.softness[studioLane]=project.damping[studioLane]=project.shortening[studioLane]=0;}
    }
}
static void harmonyAction(int x,int y){
    static const uint8_t paths[3][4]={{0,5,2,6},{0,3,5,4},{0,6,3,0}};
    if(y>=23&&y<50){
        if(x<80)page=PATTERN;
        else if(x>=180){checkpoint();project.chordCycleOn=project.moodOn||!project.chordCycleOn;project.moodOn=0;}
    }else if(y>=56&&y<99){
        chordSlot=limit(x/80,0,3);
        auditionDegree(&synth,&project,project.chordPath[chordSlot]);
    }else if(y>=114&&y<159){
        int degree=limit(x*7/320,0,6);
        checkpoint();project.chordPath[chordSlot]=degree;
        project.moodOn=0;project.chordCycleOn=1;auditionDegree(&synth,&project,degree);
    }else if(y>=178&&y<209){
        checkpoint();memcpy(project.chordPath,paths[limit(x*3/320,0,2)],4);
        project.moodOn=0;project.chordCycleOn=1;auditionDegree(&synth,&project,project.chordPath[chordSlot]);
    }
}
static int effectiveTone(int resonance){
    const int step=synth.step;
    if(project.motionOn&&!synth.writeMotion&&step>=0&&step<STEPS){
        if(!resonance)return project.motion[step];
        if(project.resMotionOn)return project.motionRes[step];
    }
    return resonance?project.resonance:project.filter;
}
static void setTone(int resonance,int value){
    if(!synth.writeMotion){
        if(resonance)project.resMotionOn=0;
        else if(project.motionOn){
            project.resonance=effectiveTone(1);project.motionOn=0;
        }
    }
    if(resonance)project.resonance=value;else project.filter=value;
    if(synth.writeMotion&&synth.step>=0&&synth.step<STEPS){
        project.motion[synth.step]=project.filter;project.motionRes[synth.step]=project.resonance;
    }
    changed();
}
static void toggleToneWrite(void){
    if(!synth.writeMotion&&!synth.playing){tell("Press Play before writing tone");return;}
    checkpoint();
    if(!synth.writeMotion){
        int cutoff=effectiveTone(0),res=effectiveTone(1);
        if(!project.motionOn)memset(project.motion,cutoff,STEPS);
        if(!project.resMotionOn)memset(project.motionRes,res,STEPS);
        project.filter=cutoff;project.resonance=res;
    }
    synth.writeMotion=!synth.writeMotion;project.motionOn=1;project.resMotionOn=1;
    tell(synth.writeMotion?"Writing cutoff + resonance":"Replaying cutoff + resonance");
}
static void deckLevel(int x){
    int level=limit((x-86)*85/222,0,85);
    synth.feedbackTouch=level+1;
    if(deckFeedback==1){project.feedback=level;changed();}
}
static void trackFXAction(int action,int lane){
    if(action==0){
        if(!synth.songWrite){
            checkpoint();switchPattern(&history[(oldest+histories-1)%12],synth.homePattern);
        }
        synth.songWrite=!synth.songWrite;
        tell(synth.songWrite?"Dub ON / moves stay here in the song":"Dub off / replaying song moves");
    }else if(action==1){
        page=lane==0?DJ_PAGE:lane==1?SWEEP_PAGE:ARRANGE;
    }else{
        checkpoint();switchPattern(&history[(oldest+histories-1)%12],synth.homePattern);
        synth.songWrite=0;
        for(int i=0;i<512;i++){
            SongPoint *pt=&project.songFX[synth.trackIndex-1][i];
            if(!lane)pt->sweep=0;
            else if(lane==1){pt->echo=0;pt->slip&=15;}
            else pt->slip&=16;
        }
        tell("Cleared this FX lane in current part / Y undo");
    }
}
static void djAction(int x,int y){
    if(synth.trackIndex){
        if(y>=76&&y<102){trackFXAction(x/108,1);return;}
        if(y>=153&&y<181){
            if(x<108){
                synth.nextPart=synth.trackIndex;synth.songWrite=0;
                tell("Dub off / replay this part on next bar");
            }else trackFXAction(x/108,2);
            return;
        }
        if(y>=102&&y<126&&x>=82){deckFeedback=2;deckLevel(x);return;}
        if(y>=23&&y<50&&x<65){page=ARRANGE;return;}
    }
    if(y>=23&&y<50){
        if(x<65){page=FX;return;}
        if(x>=220){page=XY_PAGE;return;}
        checkpoint();project.djSlip=x>=142;
    }else if(y>=50&&y<76){
        checkpoint();
        if(x<160)project.djEchoMode=(project.djEchoMode+1)%4;
        else project.djBeat=(project.djBeat+1)%4;
    }else if(y>=76&&y<102){
        EchoRide *lane=&project.echoes[project.activePattern];
        if(x<108){
            echoArm=!echoArm;
            tell(echoArm?"Hold R or drag feedback / lift to loop":"Write off / play live over loop");
        }else{
            checkpoint();echoArm=0;
            if(x<216){
                lane->on=!lane->on;tell(lane->on?"Echo loop on":"Echo loop off / moves kept");
            }else{
                memset(lane,0,sizeof *lane);tell("Echo moves cleared / Undo restores");
            }
        }
    }else if(y>=102&&y<126&&x>=82){
        EchoRide *lane=&project.echoes[project.activePattern];
        if(echoArm&&!synth.playing){tell("Press Play to write feedback");return;}
        deckFeedback=echoArm||lane->on?2:1;
        if(echoArm||deckFeedback==1)checkpoint();
        if(echoArm){synth.feedbackWrite=project.activePattern+1;lane->on=1;}
        deckLevel(x);
    }else if(y>=126&&y<153){
        deckHold=x<160?1:6;
    }else if(y>=153&&y<181){
        SlipRide *lane=&project.slips[project.activePattern];
        if(x<108){
            slipArm=!slipArm;
            tell(slipArm?"Play / hold pads or D-pad to write":"Slip live / lift to resume loop");
        }else{
            checkpoint();slipArm=0;
            if(x<216){
                lane->on=!lane->on;tell(lane->on?"Slip loop on":"Slip off / moves kept");
            }else{
                memset(lane,0,sizeof *lane);tell("Slip cleared / Undo restores");
            }
        }
    }else if(y>=182&&y<210){
        deckHold=2+limit(x/80,0,3);
    }
}
