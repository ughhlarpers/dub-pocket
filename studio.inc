/* The editable surface and its response scale share the same coordinates. */
static void studioBottom(Screen s,const Panel *v){
    const Project *p=&v->p;char label[48];
    if(v->page==XY_PAGE){
        button(s,0,23,80,28,"< FX",0);type(s,87,27,v->repeatDivision?"BEAT REPEAT":"LIVE XY / HOLD D-PAD",TXT,1);
        const char *divisions[]={"DOWN 1/4  LEFT 1/8  RIGHT 1/16  UP 1/8T","QUARTER","EIGHTH","SIXTEENTH","EIGHTH TRIPLET"};
        type(s,84,41,divisions[v->repeatDivision],v->repeatDivision?AMB:DIM,1);
        rect(s,3,54,314,122,WELL);
        for(int i=0;i<=8;i++)rect(s,8+38*i,58,1,112,MID);
        for(int i=0;i<=4;i++)rect(s,7,60+27*i,306,1,MID);
        type(s,12,64,"WIDE ROOM",DIM,1);type(s,12,160,"CLEAN",DIM,1);type(s,270,160,"DRIVE",DIM,1);
        int x=8+(v->xyMorph*303)/100,y=168-(v->xyRoom*108)/100;
        rect(s,x-6,y-1,13,3,AMB);rect(s,x-1,y-6,3,13,AMB);rect(s,x-1,y-1,3,3,TXT);
        button(s,0,180,160,30,v->xyWrite?"Finish writing":"Write XY",v->xyWrite);
        button(s,160,180,160,30,"Replay XY",p->padMotionOn);return;
    }
    int lane=v->studioLane;
    for(int i=0;i<4;i++)button(s,i*80,23,80,27,lanes[i],lane==i);
    const char *banks[]={"Kit","House","Garage","Vapor","Slush","08","09","Reed","Press","Tine","Drift","Bite"};
    const char *drum[2][4]={{"Punch","Rumble","Snap","Sub"},{"Shut","Metal","Shake","Ride"}};
    int cols=lane<2?8:6;
    for(int i=0;i<cols*2;i++){
        int col=i%cols,x=(col*320+cols-1)/cols;
        button(s,x,50+i/cols*24,((col+1)*320+cols-1)/cols-x,24,i<12?banks[i]:drum[lane][i-12],p->timbre[lane]==i);
    }
    const char *patch=p->file[lane][0]&&!(p->useFactory&(1<<lane))?p->file[lane]:p->timbre[lane]?timbreName(p->timbre[lane],lane):"Original kit voice";
    snprintf(label,sizeof label,"%.43s",patch);type(s,6,101,label,MINT,1);
    const char *params[]={"Soft attack","Damping","Shorten"};
    int values[]={p->softness[lane],p->damping[lane],p->shortening[lane]};
    for(int i=0;i<3;i++){
        int y=111+i*24;rect(s,2,y,316,23,WELL);type(s,7,y+9,params[i],TXT,1);
        rect(s,95,y+15,214,3,MID);rect(s,95,y+15,1+values[i]*213/100,3,MINT);
        rect(s,94+values[i]*213/100,y+10,3,12,AMB);
        snprintf(label,sizeof label,"%d",values[i]);type(s,285,y+2,label,DIM,1);
    }
    button(s,0,183,104,27,"Audition",0);button(s,104,183,106,27,"Reset shape",0);button(s,210,183,110,27,"Quick start >",0);
}
static void degreeLabel(char text[9],int key,int degree){
    static const int offsets[]={0,2,3,5,7,8,10};
    static const char *quality[]={"m","dim","","m","m","",""};
    snprintf(text,9,"%s%s",notes[(key+offsets[degree])%12],quality[degree]);
}
static void harmonyBottom(Screen s,const Panel *v){
    const Project *p=&v->p;
    button(s,0,23,80,27,"< Pattern",0);type(s,86,32,"CHORD PATH",DIM,1);
    button(s,180,23,140,27,p->moodOn?"Use 4 bars":p->chordCycleOn?"Cycle on":"Cycle off",p->chordCycleOn&&!p->moodOn);
    for(int i=0;i<4;i++){
        char chord[9],label[20];degreeLabel(chord,p->key,p->chordPath[i]);
        snprintf(label,sizeof label,"%d / %s",i+1,chord);
        button(s,i*80,56,80,42,label,i==v->chordSlot);
        if(v->playing&&p->chordCycleOn&&v->chordBar==i)rect(s,i*80+5,94,70,2,AMB);
    }
    type(s,6,103,"PICK A CHORD FOR THIS BAR",DIM,1);
    for(int i=0;i<7;i++){
        char chord[9];degreeLabel(chord,p->key,i);
        int x=(i*320+6)/7,end=((i+1)*320+6)/7;
        button(s,x,114,end-x,45,chord,p->chordPath[v->chordSlot]==i);
    }
    type(s,6,166,"TRY A FOUR-BAR PATH",DIM,1);
    const char *presets[]={"Float","Climb","Return"};
    for(int i=0;i<3;i++){int x=(i*320+2)/3;button(s,x,178,((i+1)*320+2)/3-x,31,presets[i],0);}
}
static void gridDial(Screen s,int x,const char *name,int value,int tint){
    static const int8_t marks[11][2]={{-4,4},{-5,2},{-5,-1},{-4,-3},{-2,-5},{0,-5},{2,-5},{4,-3},{5,-1},{5,2},{4,4}};
    rect(s,x+1,24,39,23,WELL);ellipsePx(s,x+11,35,8,8,MID);ellipsePx(s,x+11,34,6,6,BG);
    int index=(value+5)/10;linePx(s,x+11,34,x+11+marks[index][0],34+marks[index][1],tint);
    type(s,x+21,26,name,DIM,1);char label[5];snprintf(label,sizeof label,"%d",value);type(s,x+21,37,label,TXT,1);
}
static void djBottom(Screen s,const Panel *v){
    const Project *p=&v->p;
    button(s,0,23,65,27,v->trackIndex?"< Song":"< FX",0);button(s,65,23,77,27,"Roll",!p->djSlip);
    button(s,142,23,78,27,"Reverse",p->djSlip);button(s,220,23,100,27,"XY pad >",0);
    const char *modes[]={"Classic","Clean","Tape","Space"};
    const char *beats[]={"3/4 beat","1 beat","1/2 beat","1/3 beat"};
    const char *rolls[]={"1/4","1/8","1/16","1/8T"};
    char label[26];
    snprintf(label,sizeof label,"Echo  %s >",modes[p->djEchoMode]);
    button(s,0,50,160,26,label,0);
    snprintf(label,sizeof label,"Time  %s >",beats[p->djBeat]);
    button(s,160,50,160,26,label,0);
    button(s,0,76,108,26,v->trackIndex?(v->songWrite?"Dub ON":"Dub FX"):"Write echo",v->trackIndex?v->songWrite:v->echoArm);
    button(s,108,76,108,26,v->trackIndex?"Sweep >":"Echo loop",!v->trackIndex&&p->echoes[p->activePattern].on);
    button(s,216,76,104,26,"Clear echo",0);
    int level=v->feedbackRead?v->feedbackRead-1:p->feedback;
    snprintf(label,sizeof label,"FEEDBACK %d",level);
    rect(s,2,102,316,24,WELL);type(s,6,111,label,TXT,1);
    rect(s,86,113,223,3,MID);rect(s,86,113,1+222*level/85,3,MINT);
    rect(s,85+222*level/85,107,3,15,AMB);
    button(s,0,126,160,27,"Hold echo / L",v->djThrow);button(s,160,126,160,27,"Echo out / R",v->djOut);
    snprintf(label,sizeof label,"Replay %02d",v->trackIndex);
    button(s,0,153,108,28,v->trackIndex?label:"Write slip",v->trackIndex?v->nextPart==v->trackIndex:v->slipArm);
    button(s,108,153,108,28,v->trackIndex?"Song >":v->slipReplay?(v->slipReplay>4?"Reverse":"Roll"):"Slip loop",!v->trackIndex&&p->slips[p->activePattern].on);
    button(s,216,153,104,28,"Clear slip",0);
    for(int i=0;i<4;i++){
        int rev=v->slipReplay&&v->repeatDivision==i+1?v->slipReplay>4:p->djSlip;
        snprintf(label,sizeof label,"%s %s",rev?"Rev":"Roll",rolls[i]);
        button(s,i*80,182,80,28,label,v->repeatDivision==i+1);
    }
}
