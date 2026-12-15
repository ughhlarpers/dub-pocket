static int headShape,headPick,headDrag,headErase,headX,headY;
static void drawHead(int x,int y){
    Playhead *h=&project.heads[headPick];
    if(headDrag>=3){h->shape[headDrag-3]=limit((x-68)*100/242-50,-50,50);changed();return;}
    if(headDrag==2){h->level=limit((x-167)*100/146,0,100);changed();return;}
    if(y<81||y>=161)return;
    int col=x/20,row=headErase?0:8-(y-81)/10;
    if(col>=h->length)return;
    if(headX<0){headX=col;headY=row;}
    inkLine(h->notes,headX,headY,col,row);headX=col;headY=row;changed();
}
static void headAction(int x,int y){
    if(y<23||y>=211)return;
    if(!project.heads[0].length){
        if(y>=75&&y<149){
            checkpoint();startHeads(&project);headPick=headErase=0;
            tell("Four parts playing / tap a name to edit");
        }
        return;
    }
    if(y<53){headPick=x/80;headErase=0;return;}
    Playhead *h=&project.heads[headPick];
    if(headShape){
        if(y>=187){
            if(x<80)headShape=0;
            else if(x<160){
                checkpoint();
                project.ambience.held[project.activePattern]^=1<<headPick;
                tell(project.ambience.held[project.activePattern]&(1<<headPick)?
                    "Sustain this part / clock keeps moving":"Release / next notes follow the clock");
            }
            else if(x<240){
                checkpoint();project.ambience.tape^=1<<headPick;
                tell(project.ambience.tape&(1<<headPick)?"Tape / slow pitch drift":"Tape off");
            }else{checkpoint();memset(h->shape,0,sizeof h->shape);}
        }else if(y>=53&&y<119){
            checkpoint();h->tone=4*((y-53)/22)+x/80;
        }else if(y>=119){
            checkpoint();headDrag=3+(y-119)*4/68;drawHead(x,y);
        }
        return;
    }
    if(y>=53&&y<81&&x>=60&&x<142){headShape=1;tell("Pick a sound / slide to shape the next note");return;}
    if(y>=186&&x>=240){headErase=!headErase;return;}
    if(y>=81&&y<161&&x/20>=h->length){tell("Tap Length + to reach this step");return;}
    checkpoint();
    if(y<81){
        if(x<60)h->on^=1;
        else if(x<238)h->direction=(h->direction+1)%4;
        else h->speed=(h->speed+1)%6;
        tell("Sound / direction / steps per note");
    }else if(y<161){
        headDrag=1;headX=-1;drawHead(x,y);
    }else if(y<186){
        if(x<164)h->length=limit(h->length+(x<82?-1:1),1,16);
        else{headDrag=2;drawHead(x,y);}
    }else if(x<160){
        h->patterns^=1<<(x/40);
        tell("Lit letters play this part / Y undoes");
    }else{
        varyHead(h,++randomState);tell("New phrase for this part / Y undoes");
    }
}
