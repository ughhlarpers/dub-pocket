static void guideInput(u32 down,u32 held,int x,int y){
    if((down&KEY_B)||(lesson==PAUSE_GUIDE&&(down&KEY_TOUCH)&&x>=240&&y>=212)){
        if(capturing)record();
        if(!takePending&&!writer)tell(page==GRID?"New song picks a style / Record > Guide helps":"Record > Guide to practice / START saves and exits");
        if(page==GRID)gridMode=toolsOpen=0;
        lesson=OFF_GUIDE;return;
    }
    switch(lesson){
    case INTRO_GUIDE:
        if(down&KEY_A){
            int slot=nextEmptySong();
            if(slot<0||!save())return;
            static Project practice;
            starter(&practice);
            snprintf(practice.songName,sizeof practice.songName,"Practice %d",slot+1);
            if(!useSong(slot,&practice))return;
            LightLock_Lock(&lock);
            if(!synth.playing)transport();
            LightLock_Unlock(&lock);
            page=GRID;toolsOpen=gridMode=0;bassDegree=1;lesson=PAUSE_GUIDE;
            tell("Practice song ready");
        }
        return;
    case WAIT_GUIDE:
        if(!writer)lesson=jobOK?BONUS_GUIDE:EXPORT_GUIDE;
        return;
    case BONUS_GUIDE:
        if(down&KEY_A)lesson=TAKE_GUIDE;
        return;
    case THROW_GUIDE:
    case RELEASE_GUIDE:
    case STOP_GUIDE:
        if(!capturing){lesson=FLUSH_GUIDE;return;}
        if(lesson==THROW_GUIDE){if(down&KEY_L)lesson++;return;}
        if(lesson==RELEASE_GUIDE){if(!(held&KEY_L))lesson++;return;}
        break;
    case FLUSH_GUIDE:
        if(atomic_load(&tape.state)==TAKE_RETRY)lesson=STOP_GUIDE;
        else if(atomic_load(&tape.state)==TAKE_IDLE)lesson=tape.ok?DONE_GUIDE:TAKE_GUIDE;
        return;
    default:break;
    }
    const Lesson *step=&lessons[lesson];
    if(!(down&KEY_TOUCH)||x<step->x||x>=step->x+step->w||y<step->y||y>=step->y+step->h)return;
    if(lesson==SAVE_GUIDE){
        if(!save())return;
        tell("Project saved");
    }else touch(x,y);
    if(lesson==EXPORT_GUIDE&&!writer)return;
    if(lesson==NOTES_GUIDE)tell("Notes selected / choose a number below");
    if(lesson==PITCH_GUIDE)tell("Pitch 5 selected / tap the outlined step");
    if(lesson==BASS_GUIDE)tell("Note 5 added / listen as bar 1 repeats");
    if(lesson==HITS_GUIDE)tell("Hits selected / row labels mute a whole sound");
    if(lesson==MUTE_GUIDE)tell("Kick muted / red means silent");
    if(lesson==RESTORE_GUIDE)tell("Kick on / all four sounds playing");
    if(lesson==RECORD_GUIDE)tell("Project for editing / WAV for listening");
    if(lesson==TAKE_GUIDE&&!capturing)return;
    if(lesson==DONE_GUIDE){
        lesson=OFF_GUIDE;tell("New song picks a style / START saves and exits");
    }else lesson++;
}
