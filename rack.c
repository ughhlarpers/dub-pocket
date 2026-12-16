#include <stdlib.h>
#include "rack.h"
#include "arp17.h"
#include "guide.h"
#include "version.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

const char *kits[]={"Deep Press","Machine Room","After Hours","Pressure","Iron Yard","Night Wire"};
const char *chords[]={"Home","Lift","Tension"};
const char *notes[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
const char *lanes[]={"Kick","Perc","Bass","Chord"};
// 5-column pixel alphabet, low bit at the cap line.
static const unsigned char glyph[][5]={
{62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},{6,73,73,41,30},
{126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},{127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},{63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},{3,4,120,4,3},{97,81,73,69,67},
{0,0,0,0,0},{8,8,8,8,8},{8,8,62,8,8},{32,16,8,4,2},{0,96,96,0,0},{20,127,20,127,20},{0,65,34,20,8},{0,8,20,34,65},{0,54,54,0,0},{0,65,127,65,0},{99,19,8,100,99},{2,1,81,9,6},{0,0,95,0,0},{0,5,3,0,0},{0,80,48,0,0}};
static const int colors[][8]={
    {0x101716,0x1b2624,0x34413d,0xe5e8d8,0xa1afa3,0xf8bb63,0x88cead,0xee856d},
    {0x1c1226,0x302036,0x51405a,0xfff1e7,0xc6a9bf,0xffaa70,0xe49ee4,0xff8396},
    {0x0b1926,0x122d3c,0x305264,0xe3ffff,0x93bec8,0xf6ce7a,0x70d8de,0xff9380},
    {0x221913,0x36291e,0x5d4836,0xfff3d0,0xd8bb95,0xffb466,0xd1dc8e,0xff9783}
};
static const int *ink=colors[0];
#define BG ink[0]
#define WELL ink[1]
#define MID ink[2]
#define TXT ink[3]
#define DIM ink[4]
#define AMB ink[5]
#define MINT ink[6]
#define RED ink[7]
typedef struct {uint8_t *buf;int width;} Screen;
static void rect(Screen s,int x,int y,int w,int h,int color){
    if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
    if(x+w>s.width)w=s.width-x;
    if(y+h>240)h=240-y;
    for(int a=0;a<w;a++)for(int b=0;b<h;b++){
        uint8_t *p=s.buf+3*((x+a)*240+239-y-b);
        p[0]=color;p[1]=color>>8;p[2]=color>>16;
    }
}
static void type(Screen s,int x,int y,const char *t,int c,int z){
    const char *alpha="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ -+/.#><:|%?!',";
    for(;*t;t++,x+=6*z){
        const char *p=strchr(alpha,toupper((unsigned char)*t));if(!p)continue;
        for(int j=0;j<5;j++)for(int i=0;i<7;i++)if(glyph[p-alpha][j]&(1<<i))rect(s,x+j*z,y+i*z,z,z,c);
    }
}
static void button(Screen s,int x,int y,int w,int h,const char *t,int active){
    rect(s,x+1,y+1,w-2,h-2,active?MINT:WELL);
    type(s,x+(w-(int)strlen(t)*6)/2,y+(h-7)/2,t,active?BG:TXT,1);
}
static void linePx(Screen s,int x,int y,int ex,int ey,int color){
    int dx=abs(ex-x),dy=-abs(ey-y),sx=x<ex?1:-1,sy=y<ey?1:-1,err=dx+dy;
    for(;;){rect(s,x,y,1,1,color);if(x==ex&&y==ey)break;
        int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
}
static void ellipsePx(Screen s,int x,int y,int rx,int ry,int color){
    int w=rx,xx=rx*rx,yy=ry*ry;
    for(int j=0;j<=ry;j++){
        while(w>0&&w*w*yy+j*j*xx>xx*yy)w--;
        rect(s,x-w,y-j,2*w+1,1,color);
        if(j)rect(s,x-w,y+j,2*w+1,1,color);
    }
}

#include "gravity.h"
static int gravityColor(int i){return ((const int[]){MINT,AMB,0xe29ee0,0x88caff})[i];}
#include "monitor.inc"

static void degreeLabel(char text[9],int key,int degree);
#include "track_screen.inc"
void drawTop(uint8_t *fb,const Panel *v){
    ink=colors[v->p.palette%4];Screen s={fb,400};char text[64];
    int bar=v->step<0?0:v->step/16;
    int harmony=v->stage.mode?v->stage.current.harmony:v->trackIndex?v->p.sections[v->trackIndex-1].harmony:0;
    int mask=v->stage.mode?v->stage.current.mutes:v->p.mute|(v->liveNow==LIVE_BREAK?5:0)|(v->trackIndex?partMutes(&v->p,v->trackIndex-1,v->sectionBar,v->step):0);
    if(v->soloMask)mask=31&~v->soloMask;
    rect(s,0,0,400,32,BG);rect(s,0,153,400,87,BG);
    rect(s,0,0,4,32,MINT);type(s,10,4,v->p.songName,TXT,2);
    char cycleChord[9];degreeLabel(cycleChord,v->p.key,v->soundingDegree);
    const char *sounding=v->p.chordCycleOn&&!harmony?cycleChord:chords[harmony?harmony-1:v->p.chord];
    if(v->p.moodOn&&!harmony){
        char label[10];moodLabel(label,v->p.key,moodAt(&v->p,v->moodBar,v->step<0?0:v->step));
        snprintf(text,sizeof text,"%s / %s   %c / BAR %d OF %d  PATH %d/8",moods[v->p.mood-1],label,65+v->p.activePattern,bar+1,v->p.bars,v->moodBar+1);
    }else snprintf(text,sizeof text,"%s MIN / %s   %c / BAR %d OF %d",notes[v->p.key],sounding,65+v->p.activePattern,bar+1,v->p.bars);
    type(s,10,22,text,DIM,1);
    snprintf(text,sizeof text,"%d BPM",v->p.bpm);type(s,269,7,text,AMB,1);
    rect(s,329,4,64,14,v->recording?RED:WELL);type(s,337,8,v->recording?"REC":v->playing?"PLAY":"STOP",v->recording?BG:MINT,1);
    snprintf(text,sizeof text,"PASS %d",v->pass?v->pass:1);type(s,337,22,text,DIM,1);
    monitor(s,v,mask,bar);
    if(!v->lesson)studioFeedback(s,v);
    if(v->lesson){
        int i=v->lesson;
        const Lesson *step=&lessons[i];
        rect(s,0,153,400,87,BG);
        rect(s,0,153,400,2,MID);
        int progress=i>=BONUS_GUIDE?400*(i-BONUS_GUIDE+1)/(DONE_GUIDE-BONUS_GUIDE+1):400*(i-1)/(WAIT_GUIDE-1);
        rect(s,0,153,progress,2,MINT);
        if(i==INTRO_GUIDE)strcpy(text,"GUIDE");
        else if(i>=BONUS_GUIDE)snprintf(text,sizeof text,"+ %d/7",i-BONUS_GUIDE+1);
        else snprintf(text,sizeof text,"%02d/%02d",i-1,WAIT_GUIDE-1);
        type(s,9,162,text,MINT,1);type(s,51,162,step->title,AMB,1);
        type(s,320,162,"B / END GUIDE",DIM,1);
        type(s,9,178,i==STOP_GUIDE&&v->takeState==4?"Tap RETRY SAVE TAKE":step->action,TXT,2);
        type(s,9,201,step->why,TXT,1);
        rect(s,8,216,384,1,MID);
        type(s,9,225,v->status,DIM,1);return;
    }
}
static const char *extraBassNames[]={"Rubber","Twin coil","Octave FM","Acid saw","Acid square"};
static const char *patches[6][4]={
    {"Round","Tick","Sine sub","Smoke"},
    {"Hard kick","FM metal","FM bass","Steel stab"},
    {"Soft kick","Shuffle","Warm sub","Warm pad"},
    {"Piston","Wire snare","Reed bass","Velvet stab"},
    {"Knock","Stack clap","Grip bass","Glass tine"},
    {"Deep thud","Alloy hat","Low swell","Drift pad"}
};
#include "studio.inc"
#include "sweep_screen.inc"
#include "mood_screen.inc"
#include "playfx_screen.inc"

static void phraseScreen(Screen s,const PhraseEdit *e){
    char b[56];
    snprintf(b,sizeof b,"EDIT VOICE   %02d/80     TAP TEXT TO MOVE",(int)strlen(e->text));
    type(s,12,6,b,MINT,1);
    rect(s,0,20,320,37,WELL);
    for(int i=0;e->text[i];i++){
        char c[2]={e->text[i],0};int x=20+7*(i%40),y=25+19*(i/40);
        type(s,x,y,c,TXT,1);
    }
    int row=e->pos>=40;rect(s,18+7*(e->pos-row*40),22+19*row,1,13,AMB);
    for(int r=0;r<3;r++)for(int i=0;i<10;i++){
        char c[2]={phraseRow(e->numeric,r)[i],0};
        button(s,i*32,58+r*34,32,34,"",0);
        type(s,i*32+11,68+r*34,c,TXT,2);
    }
    button(s,0,160,64,40,e->numeric?"ABC":"123",0);
    button(s,64,160,160,40,"Space",0);button(s,224,160,96,40,"< Erase",0);
    button(s,0,200,80,40,"Cancel",0);button(s,80,200,80,40,"Clear",0);
    button(s,160,200,160,40,phraseReady(e)?"Apply + hear":"Enter words",phraseReady(e));
}
#include "ink.h"
#include "heads_screen.inc"
static void inkScreen(Screen s,const Panel *v){
    const Ink *d=&v->p.phraseInk;
    int bar=d->two&&v->inkBar;
    const uint8_t *row=d->notes+16*bar;
    const char *tone[]={"Pluck","Glass","Pad"};
    button(s,0,23,54,27,"< Back",0);
    button(s,54,23,60,27,d->on?"Ink on":"Ink off",d->on);
    button(s,114,23,76,27,tone[d->tone],0);
    button(s,190,23,65,27,"Bar 1",!bar);
    button(s,255,23,65,27,d->two?"Bar 2":"+ Bar 2",bar);
    int last=-1;
    for(int i=0;i<16;i++){
        int x=i*20,lit=d->on&&v->playing&&v->inkAt==16*bar+i;
        rect(s,x+1,51,19,112,i%4?WELL:MID);
        for(int h=0;h<8;h++)rect(s,x+1,51+14*h,19,1,BG);
        if(lit)rect(s,x+1,51,2,112,AMB);
    }
    for(int i=0;i<16;i++)if(row[i]){
        int x=i*20,y=52+14*(8-row[i]);
        int lit=d->on&&v->playing&&v->inkAt==16*bar+i;
        if(last==i-1&&last>=0)linePx(s,x-3,58+14*(8-row[last]),x+4,y+6,MINT);
        rect(s,x+3,y+1,15,11,lit?AMB:MINT);
        rect(s,x+5,y+3,10,1,TXT);
        last=i;
    }
    if(last<0)type(s,36,103,"Draw a line or tap + hits for a rhythm",TXT,1);
    button(s,0,163,72,24,v->inkErase?"Draw":"Erase",v->inkErase);
    button(s,72,163,64,24,"Shift",0);
    button(s,136,163,104,24,bar?"Reply > 1":"Reply > 2",0);
    button(s,240,163,80,24,d->two?"2 bars":"1 bar",d->two);
    char b[24];snprintf(b,sizeof b,"%d hits",inkCount(row));
    button(s,0,187,44,24,"-",0);button(s,44,187,76,24,b,0);button(s,120,187,44,24,"+",0);
    snprintf(b,sizeof b,"Level %d",d->level);
    button(s,164,187,156,24,b,0);rect(s,169,206,146*d->level/100,2,AMB);
}
#include "groove_patterns.h"
static void gravityScreen(Screen s,const Panel *v){
    const Gravity *g=&v->gravity;
    int bar=v->gravityBar;
    int moving=v->playing&&v->step>=0&&v->step/16==bar;
    const char *name[]={"Tick","Clap","Shuffle","Metal"};
    char text[32];
    button(s,0,23,56,26,"< Back",0);
    button(s,56,23,88,26,g->preview?"Preview":"Original",g->preview);
    if(g->bar)snprintf(text,sizeof text,"Bar %d",g->bar);else strcpy(text,"All bars");
    button(s,144,23,84,26,text,0);
    button(s,228,23,92,26,"Mix it up",0);
    int step=(int)v->gravityPhase&15;
    for(int i=0;i<4;i++){
        int y=50+i*32,c=gravityColor(i),enabled=(g->enabled>>i)&1;
        button(s,0,y,52,32,name[i],0);
        rect(s,4,y+26,44,2,enabled?c:MID);
        snprintf(text,sizeof text,"%d hit%s",g->count[i],g->count[i]==1?"":"s");button(s,260,y,60,32,text,0);
        for(int j=0;j<16;j++){
            int x=52+13*j;
            rect(s,x,y,12,31,j%4?WELL:MID);
            if(j==step&&moving)rect(s,x+6,y,1,30,DIM);
            if(gravityLands(g,i,j)){
                int wins=gravityBall(g,&v->p,bar*16+j)==i;
                rect(s,x+2,y+27,9,3,wins?c:DIM);
            }
        }
        if(!enabled)continue;
        // A ballistic arc between consecutive, quantized impact points.
        int a=0,b=1;
        while(a<16&&!gravityLands(g,i,step-a))a++;
        while(b<16&&!gravityLands(g,i,step+b))b++;
        float t=(a+v->gravityPhase-step)/(a+b);
        int x=58+(int)(13*v->gravityPhase);
        if(x>255)x=255;
        if(x<56)x=56;
        int lift=4*t*(1-t)*(a+b>=5?18:6+2*(a+b));
        int cy=y+22-lift;
        int lit=g->preview&&moving&&gravityBall(g,&v->p,bar*16+step)==i&&v->gravityPhase-step<.45f;
        rect(s,x-2,cy-4,5,9,lit?TXT:c);
        rect(s,x-4,cy-2,9,5,lit?TXT:c);
        rect(s,x-3,cy-3,7,7,lit?TXT:c);
        rect(s,x-2,cy-2,2,2,TXT);
        if(lit)rect(s,x-5,y+26,11,2,TXT);
    }
    for(int j=0;j<16;j++){
        int bit=1<<j,i=gravityBall(g,&v->p,16*bar+j);
        int old=v->p.grid[bar][1]&bit;
        rect(s,2+12*j,185,10,17,old?TXT:g->preview&&i>=0?gravityColor(i):MID);
    }
    int hits=0;
    for(int at=0;at<v->p.bars*16;at++)hits+=gravityBall(g,&v->p,at)>=0;
    snprintf(text,sizeof text,"Keep +%d",hits);
    button(s,196,179,124,31,hits?text:"No space",hits&&g->preview);
}
static void grooveScreen(Screen s,const Panel *v){
    const char *targets[]={"< Back","Drums","Bass","Both"};char b[40];
    for(int i=0;i<4;i++)button(s,i*80,23,80,27,targets[i],i==v->grooveTarget+1);
    for(int i=0;i<12;i++){
        int x=(i%3*320+2)/3,y=51+32*(i/3);
        button(s,x,y,((i%3+1)*320+2)/3-x,32,grooveNames[i],0);
        rect(s,x+4,y+5,2,22,(i/3)&1?AMB:MINT);
    }
    if(v->grooveBar)snprintf(b,sizeof b,"Change bar %d only >",v->grooveBar);
    else strcpy(b,"Change all bars >");
    button(s,0,180,190,30,b,0);button(s,190,180,130,30,"Gravity >",1);
}
static void natureScreen(Screen s,const Panel *v){
    const Nature *p=&v->p.nature;char b[40];
    const char *names[]={"< Back","Dry","Rain","Wind","Shore"};
    for(int i=0;i<5;i++)button(s,i*64,23,64,27,names[i],i==p->texture+1);
    int force=v->bowlForce;
    for(int k=0;k<5;k++){
        int r=51-6*k+(force*(k+1)/65),x=80+r,y=114;
        float u=r,w=0;
        for(int j=1;j<=40;j++){
            float t=.98768834f*u-.15643447f*w;
            w=.15643447f*u+.98768834f*w;u=t;
            int nx=80+(int)roundf(u),ny=114+(int)roundf(w);
            linePx(s,x,y,nx,ny,k==0?AMB:k==1?MINT:force>k*16?TXT:MID);x=nx;y=ny;
        }
    }
    if(force){float a=.19634954f*v->bowlPhase;rect(s,77+47*cosf(a),111-47*sinf(a),6,6,TXT);}
    type(s,60,110,"CIRCLE",TXT,1);
    snprintf(b,sizeof b,"Bowl note  %d >",p->degree+1);
    button(s,162,51,158,32,b,0);
    if(v->bowlWriting)snprintf(b,sizeof b,"Write %d / 32",v->bowlSteps);
    else strcpy(b,"Write 2 bars");
    button(s,162,83,158,33,b,v->bowlWriting);
    button(s,162,116,158,32,p->repeat?"Replay on":"Replay off",p->repeat);
    button(s,162,148,158,30,"Clear motion",0);
    snprintf(b,sizeof b,"Weather level  %d",p->volume);
    button(s,0,180,208,31,b,0);rect(s,8,205,192*p->volume/100,2,AMB);
    button(s,208,180,112,31,"Drone >",v->p.drone!=0);
}
static void droneScreen(Screen s,const Panel *v){
    button(s,0,23,86,27,"< Bowl",0);type(s,105,33,"CHORD DRONE",TXT,1);
    button(s,214,23,106,27,"FX sends >",0);
    const char *names[]={"Off","Organ","Strings","Choir"};
    for(int i=0;i<4;i++)button(s,i*80,51,80,33,names[i],v->p.drone==i);
    if(!v->p.drone)type(s,35,108,"Pick a sound to hold the current chord",DIM,1);
    else for(int k=0;k<3;k++){
        int y=94+18*k,note=v->droneNotes[k],c=k==1?AMB:MINT;
        char name[12];snprintf(name,sizeof name,"%s%d",notes[note%12],note/12-1);
        if(note)type(s,6,y-4,name,TXT,1);
        int prev=y;
        for(int i=1;i<=68;i++){
            float a=i*(1.f/68),phase=v->dronePhase[k]+i*8;
            while(phase>=256)phase-=256;
            int wave=v->p.drone==1?2:v->p.drone==2?3:7;
            int dy=(int)(v->playing?4*a*(1-a)*oscShape(wave,v->p.droneColor,phase)*v->p.droneLevel*.09f:0);
            linePx(s,38+4*(i-1),prev,38+4*i,y+dy,c);prev=y+dy;
        }
    }
    char label[40];
    for(int k=0;k<2;k++){
        int y=140+35*k,val=k?v->p.droneLevel:v->p.droneColor;
        snprintf(label,sizeof label,"%s   %d",k?"Level":"Color",val);
        button(s,0,y,320,35,label,0);rect(s,8,y+27,304,2,MID);
        rect(s,8,y+27,304*val/100,2,k?MINT:AMB);
    }
}
static void airScreen(Screen s,const Panel *v){
    const Air *a=&v->p.air;char b[40];
    if(!a->heads){
        button(s,8,60,304,64,"Start Air",1);
        type(s,16,140,"Add a melody that follows your chords.",TXT,1);
        type(s,16,158,"Hear a phrase you like / tap Catch.",TXT,1);
        type(s,16,176,"Your drums and chords stay as they are.",DIM,1);
        return;
    }
    button(s,0,51,80,31,a->on?"Air on":"Air off",a->on);
    button(s,80,51,100,31,((const char*[]){"Pluck >","Glass >","Pad >"})[a->tone],0);
    if(v->airCount<32)snprintf(b,sizeof b,"Listen %d / 32",v->airCount);
    else strcpy(b,"Catch 2 bars");
    button(s,180,51,140,31,a->caught?"Evolve":b,a->caught||v->airCount==32);
    int bar=a->caught?v->airBar:v->airAt/16;
    for(int j=0;j<16;j++)for(int k=0;k<4;k++){
        int i=bar*16+j,x=j*20,y=82+17*k;
        int lit=v->playing&&a->on&&v->airCount&&v->airAt==i;
        int n=v->airGrid[i][k];
        if(!a->caught&&((v->airAt+32-i)&31)>=v->airCount)n=0;
        rect(s,x+1,y+1,18,15,lit?AMB:j%4?WELL:MID);
        if(n){int h=4+(n%12)/2;rect(s,x+5,y+12-h,10,h,lit?BG:MINT);}
    }
    if(a->caught){
        button(s,0,150,68,30,"Bar 1",!bar);button(s,68,150,68,30,"Bar 2",bar);
        button(s,136,150,88,30,v->p.airLink?"Follow":"Fixed",v->p.airLink);
        button(s,224,150,96,30,"Keep sound",v->p.airLink&&v->airCount==32);
    }else{
        snprintf(b,sizeof b,"%d parts",a->heads);button(s,0,150,80,30,b,0);
        button(s,80,150,80,30,a->layout>=3?arpNames[a->layout-3]:((const char*[]){"Slow","Pulse","Drift"})[a->layout],0);
        button(s,160,150,80,30,a->follow?"Follow":"Root",a->follow);button(s,240,150,80,30,"New notes",0);
    }
    snprintf(b,sizeof b,"Chance %d%%",a->chance);
    int span=airSpan(&v->p);
    if(a->caught){
        if(span)snprintf(b,sizeof b,"Move  %d / %d bars",1+v->airProgress%span,span);
        else strcpy(b,"Move  /  Off");
    }
    button(s,0,180,160,30,b,span>0);
    if(span)rect(s,6,204,148*(1+v->airProgress%span)/span,2,BG);
    snprintf(b,sizeof b,"Level %d",a->level);button(s,160,180,160,30,b,0);
    rect(s,166,204,146*a->level/100,2,AMB);
}
void drawBottom(uint8_t *fb,const Panel *v){
    ink=colors[v->p.palette];Screen s={fb,320};rect(s,0,0,320,240,BG);char b[72];
    if(v->page==PACKS&&v->packListen){
        int ready=v->packListen==2;
        type(s,8,8,"PREVIEW",MINT,2);
        if(!ready)type(s,8,86,"Loading song and sounds...",TXT,1);
        else{
            type(s,8,30,"Tap a part to jump on the next bar",TXT,1);
            snprintf(b,sizeof b,"%02d / %02d",v->trackIndex,v->p.sectionCount);
            type(s,264,11,b,AMB,1);
            for(int i=0;i<16;i++){
                int x=i%4*80,y=46+i/4*36;
                if(i>=v->p.sectionCount){rect(s,x+1,y+1,78,34,WELL);continue;}
                int on=v->trackIndex==i+1;
                const Section *part=&v->p.sections[i];
                rect(s,x+1,y+1,78,34,on?MINT:WELL);
                snprintf(b,sizeof b,"%02d %c %2db",i+1,'A'+part->pattern,part->bars);
                type(s,x+12,y+7,b,on?BG:TXT,1);
                if(v->p.energy[i])type(s,x+12,y+20,partName(&v->p,i),on?BG:DIM,1);
                else{
                    int m=part->mutes|v->p.mute;
                    const char *role=i==0?"Intro":i==v->p.sectionCount-1?"Outro":
                        (m&15)==15?"Air":(m&3)==3?"Break":(m&1)?"No kick":
                        (m&12)==12?"Drums":(m&4)?"No bass":(m&8)?"Rhythm":(m&2)?"No perc":"Full";
                    type(s,x+12,y+20,role,on?BG:DIM,1);
                }
                if(v->nextPart==i+1)rect(s,x+4,y+31,72,3,AMB);
            }
        }
        button(s,0,198,106,42,"< Back",0);
        if(ready){
            button(s,106,198,107,42,"Import a copy",1);
            button(s,213,198,107,42,"Next song >",0);
        }
        return;
    }
    if(v->page==SET_PAGE){
        snprintf(b,sizeof b,"LIVE SET   %02d / %02d",v->setIndex+1,v->setCount);
        type(s,8,9,b,MINT,1);
        if(v->recording){
            snprintf(b,sizeof b,"REC %02d:%02d",v->seconds/60,v->seconds%60);
            type(s,134,9,b,RED,1);
            type(s,207,9,"SD",DIM,1);
            int fill=v->bufferMs/90;if(fill>88)fill=88;
            rect(s,224,9,88,6,MID);
            if(fill>0)rect(s,224,9,fill,6,fill>=66?RED:fill>=44?AMB:MINT);
        }else type(s,242,9,v->playing?"SELECT REC":"SET ENDED",DIM,1);
        type(s,9,30,v->p.songName,TXT,2);
        int elapsed=v->sectionBar;
        for(int i=0;i<v->trackIndex-1;i++)elapsed+=v->p.sections[i].bars;
        int bars=trackBars(&v->p);if(!v->trackIndex)elapsed=bars;
        rect(s,9,55,302,4,MID);rect(s,9,55,bars?302*elapsed/bars:0,4,MINT);
        snprintf(b,sizeof b,"%d BPM    %d %s left",v->p.bpm,bars-elapsed,bars-elapsed==1?"bar":"bars");type(s,9,67,b,TXT,1);
        type(s,9,90,v->setReady?"NEXT":v->setNext[0]?"LOAD":"LAST",AMB,1);
        type(s,49,90,v->setNext[0]?v->setNext:"End of set",TXT,1);
        button(s,0,108,106,48,v->setHold?"A / Resume":"A / Hold",v->setHold);
        button(s,106,108,108,48,v->setEcho?"Echo on":"Echo off",v->setEcho);
        button(s,214,108,106,48,v->setJump?"Cancel":v->setReady?"X / Next":v->setNext[0]?"Loading":"Last",v->setJump);
        button(s,0,158,160,45,"L / Echo",v->liveNext);
        button(s,160,158,160,45,"R / Room",v->liveNow);
        button(s,0,205,160,35,v->setEnd?"Confirm exit":"B / Exit",v->setEnd);
        button(s,160,205,160,35,v->takeState==4?"Retry save":v->takeState==3?"Saving FX tail":v->recording?"Save take":v->playing?"Record":"Finished",v->recording);
        return;
    }
    if(v->editingText){phraseScreen(s,&v->draft);return;}
    if(v->deleteMode==2){
        type(s,18,23,"DELETE SONG?",RED,2);
        snprintf(b,sizeof b,"%02d  %.19s",v->deleteSlot+1,v->songs[v->deleteSlot%8]);
        type(s,18,72,b,TXT,2);
        type(s,18,117,"This cannot be undone.",TXT,1);
        type(s,18,135,"Samples and exports stay on the SD card.",DIM,1);
        button(s,8,174,148,56,"Cancel",1);rect(s,165,175,146,54,RED);
        type(s,202,194,"DELETE",BG,2);return;
    }
    const char *tabs[]={"Grid","Kit","Pattern","FX","Record","Voice"};
    for(int t=0;t<6;t++)button(s,t*320/6,0,(t+1)*320/6-t*320/6,22,tabs[t],t==v->page||(t==FX&&(v->page==VHS_PAGE||v->page==SWEEP_PAGE||v->page==THROWS_PAGE||v->page==MASTER_PAGE))||(t==PATTERN&&v->page==PADS)||(t==KIT&&(v->page==SAMPLES||v->page==DRUMS||v->page==BASSLINE||v->page==LOOK))||(t==VOICE&&(v->page==WORD_ECHO||v->page==LIVE_VOX||v->page==VOCODER_PAGE)));
    if(v->page==CHORD_PADS){
        button(s,0,23,80,31,"X  Write",v->chordWrite);
        button(s,80,23,80,31,v->chordSnap?"Snap 1/8":"Snap 1/16",0);
        button(s,160,23,80,31,v->chordMajor?"Major":"Minor",0);
        button(s,240,23,80,31,v->chordFresh?"New bar":"Add hits",v->chordFresh);
        const char *role[]={"Home","Lift","Pull","Six","Three","Seven","Two","Home +"};
        for(int i=0;i<8;i++){
            int x=i%4*80,y=55+i/4*61,on=v->chordLit==i+1;
            int code=padHarmony(i,v->chordQuality,v->chordMajor);char name[10];
            moodLabel(name,v->p.key,code);
            int n=(int)strlen(name),size=n>6?1:2;
            rect(s,x+1,y+1,78,59,on?MINT:WELL);
            type(s,x+40-3*size*n,y+13,name,on?BG:TXT,size);
            type(s,x+40-3*(int)strlen(role[i]),y+36,role[i],on?BG:i<3?AMB:DIM,1);
            int dx=((int[]){-1,0,1,0})[i%4],dy=((int[]){0,-1,0,1})[i%4];
            int c=on?BG:v->chordShift==i/4?TXT:DIM;
            int tip=x+40+4*dx,ty=y+51+4*dy;
            linePx(s,x+40-4*dx,y+51-4*dy,tip,ty,c);
            for(int side=-1;side<=1;side+=2)
                linePx(s,tip,ty,tip-3*dx+3*side*dy,ty-3*dy+3*side*dx,c);
            if(i>=4)type(s,x+19,y+48,"B+",c,1);
        }
        const char *quality[]={"Plain","7th","9th","Sus 4","6th"};
        for(int i=0;i<5;i++)button(s,i*64,177,64,34,quality[i],i==v->chordQuality);
    }else if(v->page==THROWS_PAGE){
        const ThrowLoop *a=&v->p.throws[v->p.activePattern];
        const char *rows[]={"Kick","Perc","Bass","Chords","Voice","Air"};
        button(s,0,23,60,30,"Write",v->throwArm);
        button(s,60,23,54,30,"Loop",a->on);
        snprintf(b,sizeof b,"Clear %s",rows[v->throwLane]);button(s,114,23,88,30,b,0);
        button(s,202,23,65,30,((const char*[]){"Classic","Clean","Tape","Space"})[v->p.djEchoMode],0);
        button(s,267,23,53,30,((const char*[]){"3/4","1","1/2","1/3"})[v->p.djBeat],0);
        for(int k=0;k<6;k++){
            int y=54+26*k;
            button(s,0,y,56,26,rows[k],k==v->throwLane);
            for(int r=0;r<2;r++){
                int x=56+132*r,amount=(v->throwValue[k]>>(4*r))&15;
                int color=r?MINT:AMB,blocked=!r&&k==4&&v->p.lastEcho;
                rect(s,x+1,y+1,130,24,WELL);
                type(s,x+8,y+9,blocked?"Word":r?"Room":"Echo",blocked?DIM:color,1);
                for(int j=0;j<15;j++){
                    int h=3+j*11/14;
                    rect(s,x+48+5*j,y+20-h,4,h,j<amount?color:MID);
                }
            }
        }
    }else if(v->page==STEMS_PAGE)stemsScreen(s,v);
    else if(v->page==TRACK_PAGE)trackScreen(s,v);
    else if(v->page==SYNTH_PAGE)synthScreen(s,v);
    else if(v->page==TONES_PAGE)toneScreen(s,v);
    else if(v->page>=MOOD_PAGE&&v->page<=DRAW_PAGE)moodScreen(s,v);
    else if(v->page==LIVE_PAGE&&v->blendView){
        int a=v->p.activePattern;
        Blend route=v->p.blend[a];
        const Ride *ride=&v->p.ride[a];
        int pos=route.cycle||ride->on?v->blendNow:route.amount;
        if(ride->on&&v->rideTarget)route.target=v->rideTarget;
        if(v->rideState){pos=v->hand.amount;route.target=v->hand.target;}
        int mismatch=route.target&&(!(v->p.patternMask&(1<<(route.target-1)))||
            v->p.patterns[route.target-1].bars!=v->p.bars);
        if(mismatch)pos=0;
        button(s,0,23,80,29,"< Live",0);
        for(int k=0;k<4;k++){
            int valid=(v->p.patternMask&(1<<k))&&v->p.patterns[k].bars==v->p.bars;
            snprintf(b,sizeof b,k==a?"%c OFF":valid?"To %c":"%c -",'A'+k);
            button(s,80+k*60,23,60,29,b,route.target==k+1);
        }
        if(mismatch)snprintf(b,sizeof b,"Paused / match pattern lengths");
        else if(route.target)snprintf(b,sizeof b,"%c   /   %d%%   /   %c",'A'+a,pos,'A'+route.target-1);
        else snprintf(b,sizeof b,"Choose a matching pattern above");
        type(s,8,60,b,TXT,1);
        if(!mismatch&&(v->rideState||ride->on)){
            int bars=v->rideState?v->rideBars:ride->bars;
            if(v->rideState==1)snprintf(b,sizeof b,"ARM / STEP 01");
            else snprintf(b,sizeof b,"%s %02d/%02d",v->rideState?"WRITE":"PLAY",1+v->rideAt/16,bars);
            type(s,207,60,b,AMB,1);
            if(bars>0&&v->rideState!=1){
                int now=v->rideAt*64/(bars*16);
                for(int x=0;x<64;x++){
                    int j=x*bars*16/64;
                    if(v->rideState&&j>v->rideAt)break;
                    int y=69-ride->point[j].amount*13/100;
                    rect(s,128+x,y,1,2,x<=now?MINT:DIM);
                }
                if(now>=0&&now<64)rect(s,128+now,55,1,16,AMB);
            }
        }
        rect(s,8,77,304,12,WELL);rect(s,8,77,3*pos+1,12,MINT);
        rect(s,8+3*pos,73,5,20,AMB);
        const char *timing[]={"Even","Early","Late","Hold"};
        for(int l=0;l<5;l++){
            int locked=l<4&&(v->p.lock&(1<<l));
            int n=locked||(l==4&&!route.fx)?0:blendLane(pos,route.curve[l]);
            button(s,l*64,98,64,24,l==4?"FX":lanes[l],0);
            rect(s,l*64+4,123,56,4,WELL);
            if(n)rect(s,l*64+4,123,56*n/100+1,4,AMB);
            button(s,l*64,129,64,27,locked?"Locked":timing[route.curve[l]],route.curve[l]!=0);
        }
        const char *span[]={"Hand","8 bars","16 bars","32 bars","96 bars"};
        for(int i=0;i<5;i++)button(s,64*i,158,64,26,span[i],!ride->on&&!v->rideState&&route.cycle==i);
        const char *goal[]={"FX same","FX low","FX space","FX steel"};
        button(s,0,185,80,25,goal[route.fx],route.fx!=0);
        snprintf(b,sizeof b,"%d bars",v->rideBars);button(s,80,185,80,25,b,0);
        button(s,160,185,80,25,v->rideState?"Cancel":"Write",v->rideState!=0);
        button(s,240,185,80,25,v->rideState?"Waiting":ride->on?"Pause":"Replay",ride->on&&!v->rideState);
    }
    else if(v->page==LIVE_PAGE){
        const char *names[]={"Ready","Break","Fill","Answer","Mix A","Mix B"};
        int action=v->liveNext?v->liveNext:v->liveNow;
        snprintf(b,sizeof b,"%s / %s",v->liveNext?"NEXT BAR":v->liveNow?"ONE BAR":"LIVE",names[action]);
        type(s,6,31,b,v->liveNext?AMB:MINT,1);
        button(s,224,23,96,23,"Morph >",0);
        for(int i=0;i<16;i++)rect(s,154+4*i,29,3,i%4?7:11,v->playing&&i==v->liveBeat?AMB:i%4?WELL:MID);
        for(int l=0;l<5;l++)button(s,l*64,46,64,28,l==4?"Voice":lanes[l],!(v->p.mute&(1<<l)));
        for(int i=0;i<4;i++)button(s,i*80,75,80,38,i==3?"Cancel":names[i+1],i<3&&action==i+1);
        if(v->trackIndex){
            const char *nav[]={"Previous","Restart","Next","No jump"};
            for(int i=0;i<4;i++)button(s,i*80,114,80,34,nav[i],0);
            if(v->nextPart)snprintf(b,sizeof b,"PART %d / NEXT BAR > %d",v->trackIndex,v->nextPart);
            else snprintf(b,sizeof b,"PART %d OF %d / JUMP ON NEXT BAR",v->trackIndex,v->p.sectionCount);
            type(s,5,154,b,v->nextPart?AMB:DIM,1);
            const char *go[]={"Track","DJ FX","Synth","Mixer"};
            for(int i=0;i<4;i++)button(s,i*80,167,80,43,go[i],0);
        }else{
        for(int i=0;i<2;i++){
            button(s,160*i,114,98,34,i?"Recall B":"Recall A",action==LIVE_A+i);
            button(s,160*i+98,114,62,34,i?"Store B":"Store A",v->p.snaps[i].stored);
        }
        type(s,5,154,"WRITE A PART / UNDO TO GO BACK",DIM,1);
        const char *parts[]={"New perc","New bass","New stabs","Mixer >"};
        for(int i=0;i<4;i++)button(s,i*80,167,80,43,parts[i],0);
        }
    }else if(v->page==STYLE_PAGE){
        button(s,0,23,160,28,"< Back to grid",0);button(s,160,23,160,28,"Open saved songs >",0);
        for(int i=0;i<10;i++){
            int x=(i%2)*160,y=53+(i/2)*31;
            rect(s,x+1,y+1,158,29,WELL);rect(s,x+1,y+1,4,29,i%2?AMB:MINT);
            type(s,x+12,y+4,styles[i],TXT,1);type(s,x+12,y+17,styleTip[i],DIM,1);
        }
    }else if(v->page==SWEEP_PAGE){sweepBottom(s,v);
    }else if(v->page==DJ_PAGE){djBottom(s,v);
    }else if(v->page==HARMONY_PAGE){harmonyBottom(s,v);
    }else if(v->page==STUDIO_PAGE||v->page==XY_PAGE){studioBottom(s,v);
    }else if(v->page==GRID){
        if(!v->tools&&!v->lesson&&!v->gridMode){
            static const char *actions[]={"New","Change","Mixer","Track","Live","Save","Tools"};
            for(int i=0;i<7;i++){
                int x=(320*i+6)/7;
                button(s,x,23,(320*(i+1)+6)/7-x,26,actions[i],0);
                if(i==3)rect(s,x+5,45,35,2,AMB);
            }
        }else{
        const char *modes[]={"Hits","Notes","Acc","Rules"};
        for(int i=0;i<4;i++)button(s,i*36,23,36,25,modes[i],i==v->gridMode);
        gridDial(s,144,"CUT",v->filterNow,MINT);gridDial(s,185,"RES",v->resNow,AMB);
        button(s,226,23,35,25,"Write",v->motionWrite);
        snprintf(b,sizeof b,"Song %c >",65+v->p.activePattern);button(s,261,23,59,25,b,0);
        }
        snprintf(b,sizeof b,"%d/%d",v->bar+1,v->p.bars);type(s,4,50,b,DIM,1);
        for(int i=0;i<4;i++){snprintf(b,sizeof b,"%d",1+i*4);type(s,48+i*68,50,b,DIM,1);}
        for(int l=0;l<4;l++){
            int y=60+l*30;int muted=v->p.mute&(1<<l);
            rect(s,2,y,42,28,muted?RED:WELL);type(s,4,y+13,lanes[l],muted?BG:TXT,1);if(muted)rect(s,5,y+24,33,2,BG);
            for(int i=0;i<16;i++){
                int x=47+i*17;int bits=v->p.grid[v->bar][l];
                if(l==3&&v->p.moodOn)bits=chordHits(&v->p,v->bar,v->bar);
                int on=bits&(1u<<i);
                rect(s,x,y,16,28,on?(muted?MID:l<2?AMB:MINT):(i%4?WELL:MID));
                if(v->gridMode==3&&v->ruleLane==l&&v->ruleStep==i){rect(s,x,y,16,2,TXT);rect(s,x,y+25,16,2,TXT);}
                if(v->gridMode==3&&on&&v->p.rule[v->p.activePattern][l][16*v->bar+i])type(s,x+5,y+9,"R",BG,1);
                else if(on&&l==3&&v->p.keys[v->p.activePattern][16*v->bar+i]){snprintf(b,sizeof b,"%d",v->p.keys[v->p.activePattern][16*v->bar+i]);type(s,x+5,y+11,b,BG,1);}
                else if(on&&v->gridMode==1&&l==2){int degree=v->p.bass[16*v->bar+i];snprintf(b,sizeof b,"%d",degree?degree:(i==14?5:1));type(s,x+5,y+11,b,BG,1);}
                else if(on&&(v->p.accent[v->bar][l]&(1u<<i)))type(s,x+5,y+11,"+",BG,1);
                else if(on){int slice=v->p.chop[l][16*v->bar+i];if(slice){snprintf(b,sizeof b,"%d",slice);type(s,x+5,y+12,b,BG,1);}else rect(s,x+4,y+20,8,2,BG);}
            }
        }
        if(v->gridMode==3){
            int rule=v->p.rule[v->p.activePattern][v->ruleLane][v->bar*16+v->ruleStep];
            const char *cycles[]={"All","All","Every 2","Every 4"};
            snprintf(b,sizeof b,"Hit / %s",cycles[rule&3]);button(s,0,182,96,28,b,0);
            snprintf(b,sizeof b,"Echo / %s",rule>>2?cycles[rule>>2]:"Off");button(s,96,182,96,28,b,rule>>2);button(s,192,182,64,28,"Sound >",1);button(s,256,182,64,28,"Edit >",0);
        }else if(v->gridMode==1){for(int i=0;i<8;i++){snprintf(b,sizeof b,"%d",i+1);button(s,i*40,182,40,28,b,v->degree==i+1);}}
        else{
            for(int i=0;i<3;i++)button(s,i*80,182,80,28,chords[i],!v->p.moodOn&&!v->p.chordCycleOn&&v->p.chord==i);
            button(s,240,182,80,28,"Harmony >",v->p.moodOn);
        }
    }else if(v->page==SONGS){
        snprintf(b,sizeof b,"SONG %d / %.13s",v->song+1,v->p.songName);type(s,5,28,b,TXT,1);
        button(s,164,23,82,20,"Library >",0);button(s,246,23,74,20,"Rename",0);
        for(int i=0;i<8;i++){
            snprintf(b,sizeof b,"%d %.8s",v->shelf*8+i+1,v->songs[i][0]?v->songs[i]:"New");
            button(s,80*(i%4),45+28*(i/4),80,28,b,v->shelf*8+i==v->song);
        }
        button(s,0,102,320,20,"Build family / Break + Answer + Fill",0);
        for(int i=0;i<4;i++){
            snprintf(b,sizeof b,"%c %s",65+i,v->queued==i+1?"NEXT":v->p.patternMask&(1<<i)?"":"+");
            if(v->p.familyMade)snprintf(b,sizeof b,"%c %s",65+i,((const char*[]){"Main","Break","Answer","Fill"})[i]);
            button(s,i*80,122,80,30,b,i==v->p.activePattern);
        }
        button(s,0,156,80,28,"Fill",0);button(s,80,156,80,28,"Dub break",0);button(s,160,156,80,28,"Variation",0);button(s,240,156,80,28,"Stage >",0);
        button(s,0,186,106,24,"< Grid",0);button(s,106,186,106,24,"Mixer",0);button(s,212,186,108,24,"Arrange >",0);
    }else if(v->page==STEP_PAGE){
        int at=v->bar*16+v->ruleStep,bit=1<<v->ruleStep;
        StepShape sh=v->p.shape[v->p.activePattern][v->ruleLane][at];
        int velocity=sh.velocity?sh.velocity:100,rule=v->p.rule[v->p.activePattern][v->ruleLane][at];
        button(s,0,23,76,26,"< Grid",0);
        if(v->soundView){
            int lane=v->ruleLane,high=v->soundHigh;
            snprintf(b,sizeof b,"Step %02d / Timing >",v->ruleStep+1);button(s,76,23,148,26,b,0);
            snprintf(b,sizeof b,"Bar %d/%d >",v->bar+1,v->p.bars);button(s,224,23,96,26,b,0);
            for(int l=0;l<4;l++)button(s,l*80,51,80,26,lanes[l],lane==l);
            int base=high&~1,width=base==6?224:112;
            const char *next[]={"Drive >","Chance >",lane<2?"Tone >":"Wave >","Tone >"};
            button(s,224,78,96,30,next[base/2],0);
            for(int h=base;h<base+(base==6?1:2);h++){
                const char *name=h>=2?((const char*[]){"Drive","Evolve","Chance","Roll","Wave"})[h-2]:h?(lane<2?"Tune":"Cutoff"):lane==0?"Kick decay":lane==1?"Hat open":"Resonance";
                int val=soundValue(&v->p,lane,at,h);
                if(!val||!soundHit(&v->p,lane,at,h))snprintf(b,sizeof b,"%s / Auto",name);
                else if(h==6)snprintf(b,sizeof b,"Wave / %s",waveNames[((int[]){0,4,1,3,5,2,0,9,14,15})[val]]);
                else if(h==5)snprintf(b,sizeof b,"Roll / x%d",1+val/3);
                else if(h==4)snprintf(b,sizeof b,"Chance / %d%%",10*val);
                else if(h==1&&lane<2)snprintf(b,sizeof b,"%s / %+d",name,val-5);
                else snprintf(b,sizeof b,"%s / %d",name,val);
                button(s,width*(h-base),78,width,30,b,h==high);
            }
            for(int j=0;j<16;j++){
                int x=20*j,a=16*v->bar+j,val=soundValue(&v->p,lane,a,high);
                int active=soundHit(&v->p,lane,a,high),selected=j==v->ruleStep;
                rect(s,x+1,109,18,72,selected?MID:WELL);
                if(active){
                    int h=val?val*6:2;
                    rect(s,x+4,167-h,12,h,val?MINT:DIM);
                }
                snprintf(b,sizeof b,"%02d",j+1);type(s,x+4,171,b,active?TXT:DIM,1);
                if(v->playing&&v->step==a)rect(s,x+1,109,18,4,AMB);
            }
            button(s,0,183,106,28,"Rise all",0);button(s,106,183,106,28,"Fall all",0);
            button(s,212,183,108,28,"Clear bar",0);
        }else{
        snprintf(b,sizeof b,"B%d S%02d / Sound >",v->bar+1,v->ruleStep+1);button(s,76,23,148,26,b,0);
        int on=!!(v->p.grid[v->bar][v->ruleLane]&bit);button(s,224,23,96,26,on?"Hit on":"Hit off",on);
        for(int i=0;i<4;i++)button(s,i*80,51,80,26,lanes[i],v->ruleLane==i);
        for(int i=0;i<16;i++){snprintf(b,sizeof b,"%d",i+1);button(s,i*20,79,20,30,b,v->ruleStep==i);
            if(v->p.grid[v->bar][v->ruleLane]&(1u<<i))rect(s,i*20+5,103,10,2,v->ruleStep==i?BG:AMB);}
        rect(s,2,115,316,34,WELL);snprintf(b,sizeof b,"VELOCITY %d%%",velocity);type(s,8,120,b,TXT,1);
        rect(s,8,138,303,3,MID);int w=(velocity-1)*303/126;rect(s,8,138,w,3,MINT);rect(s,8+w,134,3,10,AMB);
        for(int i=0;i<4;i++){snprintf(b,sizeof b,"Repeat %d",i+1);button(s,i*80,154,80,29,b,sh.repeats==i);}
        const char *cycles[]={"All","All","Every 2","Every 4"};
        snprintf(b,sizeof b,"Hit / %s",cycles[rule&3]);button(s,0,185,106,26,b,0);
        snprintf(b,sizeof b,"Echo / %s",rule>>2?cycles[rule>>2]:"Off");button(s,106,185,106,26,b,rule>>2);
        button(s,212,185,108,26,"Reset shape",0);
        }
    }else if(v->page==PADS){
        if(v->padMode==10)headsScreen(s,v);
        else if(v->padMode==5)natureScreen(s,v);
        else if(v->padMode==6)grooveScreen(s,v);
        else if(v->padMode==7)inkScreen(s,v);
        else if(v->padMode==8)gravityScreen(s,v);
        else if(v->padMode==9)droneScreen(s,v);
        else{
        const char *mode[]={"< Back","Kit","Bass","Chops","Keys","Air"};
        for(int i=0;i<6;i++)button(s,i*320/6,23,(i+1)*320/6-i*320/6,26,mode[i],v->padMode==i-1);
        if(v->padMode==4)airScreen(s,v);
        else{
        if(v->padMode==2){
            for(int i=0;i<4;i++)button(s,i*80,51,80,29,lanes[i],v->padLane==i);
            for(int i=0;i<4;i++){snprintf(b,sizeof b,"Slice %d",i+1);button(s,i*80,82,80,91,b,v->padLight&&v->padIndex==i);}
        }else{
            const char *names[]={"Kick","Perc","FM metal","Stack clap","Alloy hat","Bass","Chord","Voice"};
            static const int minor[]={0,2,3,5,7,8,10,12};
            for(int i=0;i<8;i++){
                if(v->padMode==1||v->padMode==3){int shift=v->padMode==3?i:((const int[]){0,3,4})[v->p.chord]+i;
                    snprintf(b,sizeof b,"%d  %s",i+1,notes[(v->p.key+minor[shift%7])%12]);}
                else snprintf(b,sizeof b,"%s",names[i]);
                button(s,i%4*80,51+i/4*61,80,60,b,(v->padLight&&v->padIndex==i)||(v->padMode==3&&v->playing&&!(v->p.mute&8)&&v->step>=0&&v->step<STEPS&&v->p.keys[v->p.activePattern][v->step]==i+1&&(v->p.grid[v->step/16][3]&(1<<(v->step%16)))));
            }
        }
        button(s,0,177,126,33,v->padWrite?"Overdub on":"Overdub",v->padWrite);
        button(s,126,177,106,33,v->padEighth?"Snap 1/8":"Snap 1/16",0);button(s,232,177,88,33,"Accent",v->padAccent);
        }
        }
    }else if(v->page==STAGE_PAGE){
        const Stage *st=&v->stage;
        button(s,0,23,80,25,"< Songs",0);
        snprintf(b,sizeof b,"%s / %d bars",((const char*[]){"","Jam","Armed","Write","End","Ready"})[st->mode],st->bars);
        type(s,84,32,b,TXT,1);
        if(st->mode!=STAGE_READY)button(s,210,23,110,26,st->quick?"Mute  1/16":"Mute  bar",st->quick);
        else{snprintf(b,sizeof b,"%d PARTS",st->count);type(s,225,32,b,AMB,1);}
        for(int i=0;i<4;i++){
            snprintf(b,sizeof b,"%c %s",65+i,v->p.familyMade?((const char*[]){"Main","Break","Answer","Fill"})[i]:"");
            button(s,i*80,52,80,49,b,st->next.pattern==i);
            if(st->current.pattern==i)rect(s,i*80+7,94,66,2,MINT);
        }
        type(s,5,106,"LIT LANES PLAY",DIM,1);
        for(int j=0;j<16;j++)rect(s,100+10*j,106,8,6,v->step>=0&&(v->step&15)==j?AMB:j%4?MID:DIM);
        snprintf(b,sizeof b,"%d/16",st->count);type(s,275,106,b,TXT,1);
        for(int i=0;i<5;i++)button(s,i*64,117,64,28,i<4?lanes[i]:"Voice",!(st->next.mutes&(1<<i)));
        for(int i=0;i<4;i++)button(s,i*80,148,80,26,i?chords[i-1]:"Follow",st->next.harmony==i);
        if(st->mode==STAGE_READY){
            button(s,0,178,96,32,"Retry",0);button(s,96,178,96,32,"Keep",0);button(s,192,178,128,32,"Keep + play",1);
        }else{
            const char *action=st->mode==STAGE_ARMED?"Cancel arm":st->mode==STAGE_WRITE?"Finish on next bar":st->mode==STAGE_FINISH?"Ending this bar":"Write arrangement";
            button(s,0,178,320,32,action,st->mode==STAGE_WRITE||st->mode==STAGE_FINISH);
        }
    }else if(v->page==CUE_PAGE){
        button(s,0,23,85,27,"< DJ FX",0);
        snprintf(b,sizeof b,"Shelf %d / 4",v->shelf+1);type(s,96,33,b,TXT,1);
        button(s,180,23,70,27,"<",0);button(s,250,23,70,27,">",0);
        for(int i=0;i<8;i++){
            int slot=8*v->shelf+i;
            const char *mark=slot==v->song?"ON":slot==v->cueSlot?">>":"  ";
            snprintf(b,sizeof b,"%s %.19s",mark,v->songs[i][0]?v->songs[i]:"-");
            button(s,i%2*160,52+i/2*27,160,27,b,slot==v->cueSlot);
        }
        if(v->cueArmed)button(s,0,169,320,41,"Next bar / Cancel launch",1);
        else{
            button(s,0,169,120,41,v->cueEcho?"Echo throw":"Straight cut",v->cueEcho);
            if(v->cueReady)snprintf(b,sizeof b,"Launch / %d > %d BPM",v->p.bpm,v->cueBpm);
            else strcpy(b,v->cueSlot>=0?"Loading...":"Pick a saved song");
            button(s,120,169,200,41,b,v->cueReady);
        }
        button(s,0,212,80,28,v->playing?"Stop":"Play",v->playing);
        button(s,80,212,240,28,v->recording?"Save take":"Record take",v->recording);
        return;
    }else if(v->page==LIBRARY){
        button(s,0,23,85,27,"< Songs",0);snprintf(b,sizeof b,"Shelf %d / 4",v->shelf+1);type(s,96,33,b,TXT,1);
        button(s,180,23,140,27,v->deleteMode?"Cancel delete":"Delete song",v->deleteMode);
        for(int i=0;i<8;i++){
            int slot=8*v->shelf+i;
            snprintf(b,sizeof b,"%02d  %.19s",slot+1,v->songs[i][0]?v->songs[i]:(v->deleteMode?"-":"New"));
            button(s,i%2*160,52+i/2*27,160,27,b,slot==v->song);
        }
        if(v->deleteMode)button(s,0,166,320,42,"Choose a song above  /  Tap here to cancel",0);
        else{button(s,0,166,80,42,"Quick start",0);button(s,80,166,80,42,"Save a copy",0);button(s,160,166,80,42,"Song packs",0);button(s,240,166,80,42,"Album >",0);}
    }else if(v->page==PACKS){
        button(s,0,23,95,27,"< Library",0);button(s,95,23,131,27,((const char*[]){"Sort / Name","Sort / BPM","Sort / Length"})[v->packOrder],0);button(s,226,23,94,27,"Rescan",0);
        for(int i=0;i<4;i++){
            int at=v->packPage*4+i,t=v->packTime[i];
            snprintf(b,sizeof b,"%02d  %-19.19s  %3d BPM   %d:%02d",at+1,v->packNames[i],v->packBpm[i],t/60,t%60);
            button(s,0,54+23*i,320,23,at<v->packCount?b:"-",at==v->packSelected&&v->packCount);
        }
        button(s,0,149,80,26,"<",0);button(s,240,149,80,26,">",0);
        snprintf(b,sizeof b,"%d PACKS",v->packCount);type(s,105,158,b,DIM,1);
        button(s,0,178,106,32,"X Preview",1);button(s,106,178,107,32,"Import a copy",0);button(s,213,178,107,32,"Pack mine",0);
    }else if(v->page==ALBUM_PAGE){
        button(s,0,23,85,26,"< Library",0);snprintf(b,sizeof b,"Album %d / 4 >",v->albumSlot+1);
        button(s,85,23,135,26,b,0);button(s,220,23,100,26,"Rename",0);
        snprintf(b,sizeof b,"%.25s  /  %d:%02d",v->album.title,v->albumSeconds/60,v->albumSeconds%60);type(s,5,54,b,TXT,1);
        for(int i=0;i<8;i++){
            int at=v->albumPage*8+i;
            if(at<v->album.count)snprintf(b,sizeof b,"%02d %.8s",at+1,v->albumNames[i]);else strcpy(b,"-");
            button(s,80*(i%4),65+28*(i/4),80,28,b,at==v->albumSelected&&at<v->album.count);
        }
        button(s,0,123,50,22,"<",0);button(s,270,123,50,22,">",0);
        if(v->album.count)snprintf(b,sizeof b,"%02d  %.19s",v->albumSelected+1,v->albumNames[v->albumSelected%8]);else strcpy(b,"Add songs in playback order");
        type(s,57,130,b,DIM,1);
        const char *ops[]={"Add songs","Move <","Move >","Remove"};
        for(int i=0;i<4;i++)button(s,i*80,147,80,26,ops[i],0);
        if(v->albumJob)snprintf(b,sizeof b,"Cancel export  /  %d of %d  /  %d%%",v->jobTrack+1,v->jobTracks,v->jobPercent);
        else snprintf(b,sizeof b,"Export album  /  %d tracks",v->album.count);
        if(v->albumJob)button(s,0,177,320,33,b,1);
        else{button(s,0,177,100,33,"Play set",1);button(s,100,177,112,33,"Set + Rec",0);button(s,212,177,108,33,"Export album",0);}
    }else if(v->page==ALBUM_PICK){
        button(s,0,23,92,26,"< Done",0);snprintf(b,sizeof b,"Shelf %d/4",v->shelf+1);type(s,101,32,b,TXT,1);
        button(s,180,23,70,26,"<",0);button(s,250,23,70,26,">",0);
        for(int i=0;i<8;i++){
            int slot=8*v->shelf+i,added=0;
            for(int j=0;j<v->album.count;j++)if(v->album.slots[j]==slot)added=1;
            snprintf(b,sizeof b,"%02d  %.19s",slot+1,v->songs[i][0]?v->songs[i]:"-");
            button(s,i%2*160,52+i/2*27,160,27,b,added);
        }
        snprintf(b,sizeof b,"Done  /  %d on album",v->album.count);button(s,0,166,320,42,b,0);
    }else if(v->page==QUICK_START){
        button(s,0,23,100,28,"< Library",0);button(s,100,23,108,28,v->freshMode?"Fresh mix":"As written",v->freshMode);button(s,208,23,112,28,"Blank song",0);
        for(int i=0;i<QUICK_STARTS;i++){
            int x=(i/4)*160,y=53+(i%4)*38;rect(s,x+2,y+1,156,35,WELL);rect(s,x+5,y+5,3,26,i<4?AMB:MINT);
            type(s,x+12,y+6,quickNames[i],TXT,1);snprintf(b,sizeof b,"%.24s",quickDescriptions[i]);type(s,x+12,y+21,b,DIM,1);
        }
    }else if(v->page==MUTE_GRID){
        int part=v->selected,bar=v->muteBar;
        int bars=v->p.sections[part].bars;
        if(bar>=bars)bar=bars-1;
        button(s,0,23,90,29,"< Arrange",0);
        button(s,90,23,120,29,v->loopPart?"Exit loop":"Loop part",v->loopPart);
        button(s,210,23,110,29,v->trackIndex?"Stop track":"Play part",v->trackIndex);
        for(int i=0;i<5;i++)button(s,i*64,52,64,33,i<4?lanes[i]:"Voice",i==v->muteLane);
        snprintf(b,sizeof b,"Part %d  Bar %d/%d  /  Drag  /  Amber = off",part+1,bar+1,bars);
        type(s,6,92,b,AMB,1);
        for(int i=0;i<16;i++){
            int x=40*(i%8),y=108+51*(i/8);
            int off=partMutes(&v->p,part,bar,i)&(1<<v->muteLane);
            rect(s,x+1,y+1,38,49,off?AMB:WELL);
            snprintf(b,sizeof b,"%02d",i+1);
            type(s,x+14,y+12,b,off?BG:DIM,1);
            type(s,x+11,y+29,off?"OFF":" ON",off?BG:MINT,1);
            if(part+1==v->trackIndex&&v->sectionBar==bar&&(v->step&15)==i)rect(s,x+3,y+4,34,3,TXT);
        }
    }else if(v->page==ARRANGE){
        Section sec=v->p.sections[v->selected];
        button(s,0,23,64,27,"< Songs",0);
        if(v->trackIndex)snprintf(b,sizeof b,"Stop  %02d / %02d",v->trackIndex,v->sectionBar+1);
        else snprintf(b,sizeof b,"Play %d bars",trackBars(&v->p));
        button(s,64,23,90,27,b,v->trackIndex);button(s,154,23,78,27,"Mute grid",0);
        button(s,232,23,88,27,v->writing==3?"Writing":"Export track",0);
        for(int i=0;i<16;i++){
            int x=i%8*40,y=52+i/8*24;
            if(i<v->p.sectionCount)snprintf(b,sizeof b,"%02d%c",i+1,65+v->p.sections[i].pattern);
            else strcpy(b,"-");
            button(s,x,y,40,24,b,i==v->selected);
            if(v->trackIndex==i+1)rect(s,x+4,y+20,32,2,MINT);
        }
        snprintf(b,sizeof b,"Pat %c >",65+sec.pattern);button(s,0,102,80,26,b,0);
        snprintf(b,sizeof b,"%d bar -",sec.bars);button(s,80,102,60,26,b,0);button(s,140,102,60,26,"Bar +",0);
        button(s,200,102,120,26,sec.harmony?chords[sec.harmony-1]:"Pattern chord",0);
        int masks=0;
        for(int j=0;j<sec.bars*16;j++)masks|=v->p.muteSteps[v->selected][j];
        type(s,5,135,masks?"AMBER = AUTOMATED MUTES":"SECTION LANES   /   LIT PLAYS",DIM,1);
        int muted=v->trackIndex==v->selected+1?partMutes(&v->p,v->selected,v->sectionBar,v->step):sec.mutes;
        for(int i=0;i<5;i++){
            button(s,i*64,147,64,26,i<4?lanes[i]:"Voice",!(muted&(1<<i)));
            if(masks&(1<<i))rect(s,i*64+8,168,48,2,AMB);
        }
        const char *ops[]={"Duplicate","Remove","Move <","Move >"};
        const char *liveOps[]={"DJ deck","Sweep",v->songWrite?"Dub ON":"Dub FX","Jump"};
        for(int i=0;i<4;i++)button(s,i*80,178,80,31,v->trackIndex?liveOps[i]:ops[i],v->trackIndex&&i==2&&v->songWrite);
    }else if(v->page==PLAY_FX){textureScreen(s,v);
    }else if(v->page==PRINT_PAGE){
        const char *src[]={"Chord","Drums","Music","Full mix","Live"};
        for(int i=0;i<5;i++)button(s,i*64,23,64,32,src[i],v->printFrom==i);
        for(int i=0;i<3;i++){
            int bars=1<<i,ok=bars*240<=8*v->p.bpm;
            snprintf(b,sizeof b,ok?"%d bar%s":"%d > 8 sec",bars,bars>1?"s":"");
            button(s,107*i,55,i==2?106:107,33,b,ok&&v->printBars==bars);
        }
        if(v->writing==9)snprintf(b,sizeof b,"Capturing %d%%",v->jobPercent);
        else if(v->printFrom==4&&v->printBars*240>8*v->p.bpm)strcpy(b,"Pick fewer bars");
        else if(v->printFrom==4)snprintf(b,sizeof b,v->liveReady?"Grab last %d":"Play %d full bar%s",v->printBars,v->printBars==1?"":"s");
        else strcpy(b,"Capture pattern");
        button(s,0,88,154,36,b,v->writing==9);button(s,154,88,74,36,"Hear",v->printReady);
        button(s,228,88,92,36,((const char*[]){"Clean","Drive","Phase"})[v->p.printColor],v->p.printColor!=0);
        if(v->printReady){
            for(int i=0;i<96;i++){
                int h=v->printPeaks[i]*14/255;
                rect(s,16+3*i,139-h,2,1+2*h,i%6?MINT:AMB);
            }
            snprintf(b,sizeof b,"%s / %d BAR%s / %d BPM / Y UNDO",src[v->printLive?4:v->printSource],v->printLength,v->printLength==1?"":"S",v->printTempo);
            type(s,12,158,b,DIM,1);
        }else type(s,12,143,v->printFrom==4?"LAST COMPLETE BARS / MIX + LIVE FX":"CHOPS + PAD USE CHORD / LAYER USES VOICE",DIM,1);
        button(s,0,172,107,39,"Chops / Chord",0);button(s,107,172,107,39,"Pad / Chord",0);button(s,214,172,106,39,"Layer / Voice",0);
    }else if(v->page==PULSE_PAGE){
        const Project *song=&v->p;
        int values[]={song->level[1],100-song->thinning,song->swing,song->ducking};
        int amount[]={values[0],values[1],(values[2]-50)*5,values[3]*50};
        for(int i=0;i<4;i++){
            int y=23+i*47;
            rect(s,2,y,316,45,WELL);
            snprintf(b,sizeof b,"%s  %d",((const char*[]){"Perc level","Hits","Swing","Duck"})[i],values[i]);
            type(s,12,y+6,b,TXT,1);
            type(s,176,y+6,((const char*[]){"Quiet to loud","Sparse to original","Straight to loose","Off / light / deep"})[i],DIM,1);
            int x=12+amount[i]*295/100;
            rect(s,12,y+30,295,4,MID);rect(s,12,y+30,x-12,4,i&1?AMB:MINT);
            rect(s,x-2,y+24,5,16,TXT);
        }
    }else if(v->page==MIXER){
        if(v->mixEQ<3){
            button(s,0,23,56,23,"< Songs",0);
            button(s,56,23,44,23,"Mix",!v->mixEQ);button(s,100,23,43,23,"EQ",v->mixEQ==1);
            button(s,143,23,59,23,"Sends",v->mixEQ==2);
            button(s,202,23,54,23,"Move",0);
        }
        if(v->mixEQ>=3){
            int beats=v->mixEQ==5,drift=v->mixEQ==4;
            button(s,0,23,56,23,"< Mix",0);
            button(s,56,23,61,23,"Levels",v->mixEQ==3);
            button(s,117,23,78,23,"Notes FX",drift);
            button(s,195,23,61,23,"Drums",beats);
            button(s,256,23,64,23,beats&&!memcmp(v->p.rhythmDepth,(uint8_t[6]){0},6)?"Try":"Reset",0);
            for(int i=0;i<6;i++){
                int y=46+i*27,val=beats?v->p.rhythmDepth[i]:drift?v->p.drift[i]:v->p.swell[i];
                if(beats)type(s,5,y+10,((const char*[]){"Kick","Hats","Rim","Open","Roll","Fill"})[i],v->reduction[i]?AMB:TXT,1);
                else if(drift)type(s,5,y+10,((const char*[]){"Bass","Chord","Cutoff","Reso","Echo","Room"})[i],i<2?AMB:TXT,1);
                else type(s,5,y+10,i<4?lanes[i]:i==4?"Voice":"Air +",i<5&&(v->p.mute&(1<<i))?RED:TXT,1);
                int bars=beats?2<<v->p.rhythmPeriod[i]:4<<(drift?v->p.driftPeriod[i]:v->p.period[i]);
                snprintf(b,sizeof b,"%d bars",bars);
                button(s,56,y,82,27,b,val!=0);
                rect(s,139,y+1,180,25,WELL);
                snprintf(b,sizeof b,"Depth %d",val);
                type(s,147,y+5,b,TXT,1);
                rect(s,147,y+18,161,3,MID);
                rect(s,147,y+18,161*val/100,3,MINT);
                if(beats&&val&&v->reduction[i])rect(s,285,y+5,22,7,AMB);
                if(!beats&&val)rect(s,146+161*v->reduction[i]/100,y+15,3,9,AMB);
            }
        }else if(v->mixEQ==2){
            button(s,256,23,64,23,v->p.byLane?"By lane":"Full mix",v->p.byLane);
            for(int i=0;i<6;i++){
                int y=46+i*27;
                type(s,5,y+10,i<4?lanes[i]:i==4?"Voice":"Air +",i<5&&(v->p.mute&(1<<i))?RED:TXT,1);
                for(int j=0;j<2;j++){
                    int x=56+j*132,val=j?v->p.roomSend[i]:v->p.echoSend[i];
                    rect(s,x+1,y+1,130,25,WELL);
                    if(i==4&&v->p.lastEcho){type(s,x+8,y+10,j?"Word only":"Word echo",DIM,1);continue;}
                    snprintf(b,sizeof b,"%s  %d",j?"Room":"Echo",val);
                    type(s,x+6,y+5,b,TXT,1);rect(s,x+6,y+18,118,3,MID);
                    rect(s,x+6,y+18,118*val/100,3,!v->p.byLane?DIM:j?MINT:AMB);
                }
            }
        }else{
        button(s,256,23,64,23,((const char*[]){"Duck off","Duck 1","Duck 2"})[v->p.ducking],v->p.ducking);
        for(int i=0;i<5;i++){
            int y=46+i*31;
            int muted=v->p.mute&(1<<i),solo=v->soloMask&(1<<i);
            rect(s,2,y+2,52,26,solo?MINT:muted?RED:WELL);
            type(s,5,y+10,i<4?lanes[i]:"Voice",solo||muted?BG:TXT,1);
            if(v->mixEQ){
                Strip f=v->p.strip[i];
                int amount[]={f.low,f.high,f.squeeze};
                for(int j=0;j<3;j++){
                    int x=56+88*j,val=amount[j];
                    rect(s,x+1,y+2,86,26,WELL);
                    if(j==2)snprintf(b,sizeof b,"Comp %d",val);
                    else snprintf(b,sizeof b,"%s %s%d",j?"Hi":"Low",val>0?"+":"",val);
                    type(s,x+6,y+7,b,TXT,1);
                    int start=j==2?0:40,end=j==2?val*80/100:40+val*4;
                    rect(s,x+4,y+20,80,2,MID);
                    rect(s,x+4+(start<end?start:end),y+19,abs(end-start)+1,4,j==2?AMB:MINT);
                }
                continue;
            }
            rect(s,57,y+2,136,26,WELL);rect(s,62,y+19,126*v->p.level[i]/100,3,AMB);
            snprintf(b,sizeof b,"%d",v->p.level[i]);type(s,66,y+6,b,TXT,1);
            rect(s,196,y+2,122,26,WELL);rect(s,202,y+19,110,2,MID);rect(s,201+110*v->p.pan[i]/100,y+16,3,7,MINT);
            int pan=v->p.pan[i]-50;
            if(pan)snprintf(b,sizeof b,"%c %d",pan<0?'L':'R',pan<0?-2*pan:2*pan);else strcpy(b,"Center");
            type(s,205,y+6,b,TXT,1);
        }
        }
    }else if(v->page==KIT){
        for(int i=0;i<6;i++)button(s,106*(i%3),23+23*(i/3),106,23,kits[i],v->p.kit==i);
        for(int l=0;l<4;l++){
            int y=70+28*l;
            type(s,4,y+10,lanes[l],DIM,1);button(s,45,y,38,27,"<",0);
            int imported=v->p.file[l][0]&&!(v->p.useFactory&(1<<l));
            int patch=v->p.source[l];
            const char *name=imported?v->p.file[l]:v->p.timbre[l]?timbreName(v->p.timbre[l],l):l==2&&patch>=6?extraBassNames[patch-6]:patches[patch][l];
            if(l>=2&&currentPatch(&v->p,l-2)->on){
                int n=toneIndex(l-2,currentPatch(&v->p,l-2));
                name=n<0?waveNames[currentPatch(&v->p,l-2)->wave]:toneName[l-2][n];
            }
            snprintf(b,sizeof b,"%.28s",name);button(s,83,y,186,27,b,0);
            button(s,269,y,51,27,">",0);
        }
        button(s,0,184,80,25,"Drum steps",0);button(s,80,184,80,25,"Bass line",0);button(s,160,184,80,25,"User WAVs",0);button(s,240,184,80,25,"Colors",0);
    }else if(v->page==LOOK){
        button(s,0,23,64,25,"< Kit",0);
        for(int i=0;i<5;i++){
            int x=64+(i*256+4)/5,end=64+((i+1)*256+4)/5;
            button(s,x,23,end-x,25,i<4?lanes[i]:"Voice",v->flash[i]>5);
        }
        const char *names[]={"Mint","Orchid","Ocean","Amber"};
        for(int i=0;i<4;i++){
            int x=i%2*160,y=51+i/2*78;
            rect(s,x+2,y+1,156,70,i==v->p.palette?TXT:MID);
            rect(s,x+4,y+3,152,66,colors[i][0]);
            for(int j=0;j<5;j++)rect(s,x+10+j*28,y+10,25,26,colors[i][3+j]);
            type(s,x+10,y+48,names[i],colors[i][3],1);
            if(i==v->p.palette)type(s,x+103,y+48,"IN USE",MINT,1);
        }
    }else if(v->page==BASSLINE){
        button(s,0,23,70,28,"< Kit",0);int patch=v->p.source[2];int imported=v->p.file[2][0]&&!(v->p.useFactory&4);
        button(s,70,23,85,28,imported?"User bass":v->p.timbre[2]?timbreName(v->p.timbre[2],2):patch>=6?extraBassNames[patch-6]:patches[patch][2],0);
        int acid=!imported&&(v->p.timbre[2]==6||v->p.timbre[2]==11||(!v->p.timbre[2]&&patch>=9));
        if(acid)snprintf(b,sizeof b,"Squelch %d",v->p.squelch);else strcpy(b,"Try acid");
        button(s,229,23,91,28,b,acid);
        if(v->p.bassSpan)snprintf(b,sizeof b,"Loop %d",2*v->p.bassSpan+1);else strcpy(b,"Full >");
        button(s,155,23,74,28,b,v->p.bassSpan!=0);
        for(int i=0;i<8;i++){snprintf(b,sizeof b,"%d",i+1);button(s,i*40,54,40,28,b,v->degree==i+1);}
        const char *modes[]={"Short hits","One at a time","Let ring"};
        for(int i=0;i<3;i++){
            int x=(i*320+2)/3;
            button(s,x,83,((i+1)*320+2)/3-x,27,modes[i],bassPlayback(&v->p)==i+1);
        }
        const char *style[]={"Normal","Pluck","Slide","Erase"};
        for(int i=0;i<4;i++)button(s,i*80,111,80,27,style[i],v->bassBrush==i);
        for(int i=0;i<16;i++){
            int at=v->bar*16+i,on=v->p.grid[v->bar][2]&(1u<<i),x=i%8*40,y=140+i/8*35;
            int degree=v->p.bass[at];snprintf(b,sizeof b,"%d",degree?degree:i==14?5:1);
            button(s,x,y,40,35,on?b:"-",on);
            if(on){int mode=v->p.bassStyle[v->p.activePattern][at];if(mode)type(s,x+5,y+23,mode==1?"P":"S",BG,1);}
        }
    }else if(v->page==DRUMS){
        button(s,0,23,70,28,"< Kit",0);
        button(s,70,23,134,28,v->p.handKit?"Hand kit >":"Machine kit >",v->p.handKit);button(s,204,23,116,28,"Gravity >",0);
        for(int i=0;i<8;i++)button(s,80*(i%4),54+28*(i/4),80,28,i==0?"Lane":i==7?"Erase":v->p.handKit?((const char*[]){"Shaker","Guiro","Bongo","Conga","Slap","Wood"})[i-1]:patches[i-1][1],v->brush==i);
        for(int i=0;i<16;i++){
            int on=v->p.grid[v->bar][1]&(1u<<i),hit=v->p.percHit[v->p.activePattern][v->bar*16+i];
            snprintf(b,sizeof b,"%02d",i+1);int x=(i%8)*40,y=121+(i/8)*42;
            button(s,x,y,40,40,b,on);
            if(on&&hit)rect(s,x+5,y+34,hit*4,2,BG);
        }
    }else if(v->page==COMPOSE){
        const Composer *g=&v->p.composer[v->p.activePattern];
        button(s,0,23,90,26,"< Grid",0);snprintf(b,sizeof b,"COMPOSER / PAT %c",65+v->p.activePattern);type(s,95,33,b,TXT,1);button(s,220,23,100,26,"Release pins",0);
        const char *scope[]={"Groove","Bass","Drums","Chords"};
        for(int i=0;i<4;i++)button(s,i*80,51,80,29,scope[i],i==g->scope);
        const char *feel[]={"Sparse","Rolling","Driving"};
        for(int i=0;i<3;i++)button(s,i*106,82,106,30,feel[i],i==g->feel);
        for(int i=0;i<4;i++){snprintf(b,sizeof b,"%s %s",v->p.lock&(1<<i)?"Keep":"Free",lanes[i]);button(s,i*80,116,80,33,b,v->p.lock&(1<<i));}
        button(s,0,151,320,29,g->follow?"Follow my edits / On":"Follow my edits / Off",g->follow);
        button(s,0,182,160,28,"New idea",0);button(s,160,182,160,28,"Make answer >",0);
    }else if(v->page==PATTERN){
        snprintf(b,sizeof b,"Snap %s",((const char*[]){"Off","1/16","1/8"})[v->p.snap]);button(s,0,23,160,30,b,0);
        snprintf(b,sizeof b,"Feel %s",((const char*[]){"Tight","Light","Loose"})[v->p.feel]);button(s,160,23,160,30,b,0);
        for(int i=0;i<4;i++){snprintf(b,sizeof b,"%s%d %c",i<2?"BPM":"SWG",i<2?v->p.bpm:v->p.swing,i%2?'+':'-');button(s,i*80,55,80,29,b,0);}
        for(int i=0;i<3;i++){snprintf(b,sizeof b,"%d bar",1<<i);button(s,i*106,87,106,29,b,v->p.bars==(1<<i));}
        button(s,0,117,56,21,"Heads",headsOn(&v->p));
        button(s,56,117,52,21,"Pads",0);button(s,108,117,56,21,"Grooves",0);
        button(s,164,117,52,21,"Ink",v->p.phraseInk.on);button(s,216,117,52,21,"Air >",v->p.air.on);button(s,268,117,52,21,"Bowl",v->p.nature.repeat||v->p.nature.texture||v->p.drone);
        for(int i=0;i<4;i++)button(s,i*80,139,80,29,lanes[i],v->p.lock&(1<<i));
        button(s,0,174,154,30,"Composer >",0);snprintf(b,sizeof b,"Key  %s  >",notes[v->p.key]);button(s,156,174,164,30,b,0);
    }else if(v->page==VHS_PAGE){
        int k=v->p.activePattern;
        const Video *f=&v->p.video[k];
        snprintf(b,sizeof b,"VHS %c / %s",'A'+k,f->on?"On":"Bypass");
        button(s,0,23,108,32,b,f->on);
        button(s,108,23,106,32,"Copy to all",0);
        button(s,214,23,106,32,"Reset",0);
        for(int i=0;i<5;i++){
            int y=55+i*25,n=f->amount[i];
            snprintf(b,sizeof b,"%s %d",((const char*[]){"Reverse","Clouds","Cassette","Drift","Wear"})[i],n);
            type(s,5,y+9,b,f->on?TXT:DIM,1);
            rect(s,93,y+5,216,15,WELL);
            rect(s,93,y+10,215*n/100,5,f->on?MINT:MID);
            rect(s,91+215*n/100,y+4,5,17,f->on?AMB:DIM);
        }
        for(int j=0;j<4;j++)button(s,80*j,180,80,31,((const char*[]){"Cassette","Reverse","Clouds","Worn VHS"})[j],0);
    }else if(v->page==MASTER_PAGE){
        const Master *m=&v->p.master;
        int hold=m->freeze&(1<<v->p.activePattern);
        snprintf(b,sizeof b,"%s %c",hold?"Release":"Freeze",65+v->p.activePattern);
        button(s,0,23,80,28,b,hold);
        int k=v->p.activePattern,armed=v->shineArm==k+1,loop=v->p.ambience.replay[k];
        button(s,80,23,80,28,armed?"Armed":"Rec sweep",armed);
        button(s,160,23,80,28,loop?"Clear loop":"No loop",loop);
        button(s,240,23,80,28,m->on?"Master on":"Bypassed",m->on);
        rect(s,244,47,72*v->masterMeter/100,2,AMB);
        int value=v->shineWrite==k+1?v->shineInput:shimmerValue(&v->p,v->step,v->shineSub,v->playing,0);
        int values[]={value,m->eq[0],m->eq[1],m->eq[2],m->width,m->glue,m->trim};
        int max[]={100,6,6,6,50,100,9};
        for(int i=0;i<7;i++){
            int y=51+i*19,uni=i==0||i==5;
            snprintf(b,sizeof b,uni?"%s %d":"%s %+d",((const char*[]){"Shimmer","Low","Mid","High","Width","Glue","Output"})[i],values[i]);
            type(s,4,y+6,b,i&&!m->on?DIM:TXT,1);
            int x=uni?91:200,len=uni?218:109;
            int end=x+len*values[i]/max[i];
            rect(s,91,y+5,219,10,WELL);
            rect(s,x<end?x:end,y+8,abs(x-end),4,i?MINT:AMB);
            rect(s,end-2,y+3,5,14,i?MINT:AMB);
        }
        for(int i=0;i<4;i++)button(s,i*80,184,80,27,((const char*[]){"Reset","Warm","Club","Air"})[i],0);
    }else if(v->page==FX){
        rect(s,2,24,316,26,WELL);type(s,8,27,"CLEAN",TXT,1);type(s,148,27,"DUB",MINT,1);type(s,278,27,"STEEL",AMB,1);
        rect(s,8,41,304,3,MID);rect(s,8+v->p.morph*3,37,4,11,AMB);
        snprintf(b,sizeof b,"Delay send  %d",v->p.delay);button(s,0,51,160,26,b,0);
        snprintf(b,sizeof b,"Room send   %d",v->p.room);button(s,160,51,160,26,b,0);
        button(s,0,78,106,26,"Write motion",v->motionWrite);button(s,106,78,106,26,"Replay motion",v->p.motionOn);
        button(s,212,78,108,26,"Throws >",v->p.throws[v->p.activePattern].on);
        button(s,0,105,80,26,((const char*[]){"Triad","Ninth","Open"})[v->p.ninth],v->p.ninth);
        button(s,80,105,80,26,"XY pad >",0);button(s,160,105,80,26,"DJ deck >",0);
        button(s,240,105,80,26,"VHS >",v->p.video[v->p.activePattern].on);
        const SirenLoop *loop=&v->p.calls[v->p.activePattern];
        int bars=v->callBars?v->callBars:4;
        if(v->callWrite==1)strcpy(b,"ARMED / STARTS NEXT BAR");
        else if(v->callWrite==2)snprintf(b,sizeof b,"REC %02d/%02d   %d/64 HITS",1+v->callStep/16,bars,v->callCount);
        else if(loop->count)snprintf(b,sizeof b,"%s %02d/%02d   %d HITS",loop->on?"PLAY":"PAUSE",1+v->callStep/16,loop->bars,loop->count);
        else strcpy(b,v->perf.fast?"C-STICK UP / DOWN":"D-PAD U/D CALL  L/R CHORD");
        type(s,5,135,"SIRENS",MINT,1);type(s,59,135,b,v->callWrite?AMB:TXT,1);
        if(v->callFlash)type(s,264,135,v->callVoice<6?"TAP":v->callVoice<12?"UP":"DOWN",AMB,1);
        snprintf(b,sizeof b,"%d bar%s",bars,bars==1?"":"s");button(s,0,146,80,29,b,0);
        button(s,80,146,100,29,v->callWrite?"Cancel":"Rec sirens",v->callWrite!=0);
        if(v->callWrite){
            rect(s,182,148,136,25,WELL);
            if(v->callWrite==2)rect(s,182,169,136*(1+v->callStep)/(16*bars),3,AMB);
            type(s,192,155,v->callWrite==1?"WAIT FOR BAR":v->callCount==SIREN_HITS?"FULL / 64 HITS":"FLICK OR TAP",TXT,1);
        }else{
            button(s,180,146,76,29,loop->on?"Pause":"Replay",loop->on);
            button(s,256,146,64,29,"Clear",0);
        }
        for(int i=0;i<6;i++){
            int x=(i*320+5)/6,w=((i+1)*320+5)/6-x;
            button(s,x,176,w,34,((const char*[]){"Rise","Dive","Alarm","UKG","Zap","Wave"})[i],v->p.siren==i);
            if(v->callFlash&&i==v->callVoice%6)rect(s,x+4,204,w-8,3,AMB);
        }
    }else if(v->page==HEALTH){
        button(s,0,23,90,28,"< Record",0);type(s,96,34,"AUDIO / " DUB_POCKET_VERSION,TXT,1);button(s,224,23,96,28,"Save report",0);
        const Performance *pf=&v->perf;
        const char *mode=pf->choice==2?"Full":pf->choice==1?"Lite":liteMode(pf)?"Auto Lite":"Auto Full";
        snprintf(b,sizeof b,"%s / %s / %s >",modelName(pf->model),mode,
            pf->stage==2?"Guard":pf->stage?"Cool":"Normal");
        button(s,0,51,320,28,b,1);
        const char *labels[]={"Mix block","Peak block","Empty queue events","Peak voices","SD buffer now","SD buffer peak"};
        int values[]={v->mixPct,v->mixPeak,v->queueEmpty,v->maxVoices,v->bufferMs,v->bufferPeak};
        for(int i=0;i<6;i++){
            int y=79+16*i;rect(s,2,y,316,15,i%2?BG:WELL);type(s,8,y+5,labels[i],DIM,1);
            snprintf(b,sizeof b,"%d%s",values[i],i<2?"%":i>=4?" ms":"");
            type(s,202,y+5,b,i==2&&values[i]?AMB:TXT,1);
        }
        button(s,0,175,86,35,"Reset",0);button(s,86,175,112,35,v->checkConfirm?"Start + Rec":"30 min set",v->checkConfirm);button(s,198,175,122,35,"Open backup",0);
    }else if(v->page==REC){
        button(s,4,23,128,22,"Audio check >",0);button(s,132,23,70,22,"Guide",0);button(s,202,23,116,22,"Recover takes",0);
        if(v->takeState==4)strcpy(b,"Retry save take");else if(v->takeState==3)strcpy(b,"Finishing WAV");
        else if(v->recording)snprintf(b,sizeof b,"Save take   %02d:%02d",v->seconds/60,v->seconds%60);else strcpy(b,"Record take");
        button(s,4,48,156,43,b,v->recording);
        snprintf(b,sizeof b,"Grab last %d bar%s",v->printBars,v->printBars==1?"":"s");
        button(s,160,48,156,43,b,v->liveReady&&!v->recording);
        int passes=patternPasses(&v->p);
        if(v->writing==2)snprintf(b,sizeof b,"Writing loop %d%%",v->jobPercent);else if(hasAir(&v->p))snprintf(b,sizeof b,"Loop / %d bar%s",v->p.bars,v->p.bars==1?"":"s");else strcpy(b,"Export loop");
        if(passes>1){
            button(s,4,95,156,43,b,0);if(v->writing==5)snprintf(b,sizeof b,"Writing cycle %d%%",v->jobPercent);else if(hasAir(&v->p))snprintf(b,sizeof b,"Cycle / %d bars",passes*v->p.bars);else snprintf(b,sizeof b,"Cycle / %d passes",passes);button(s,160,95,156,43,b,0);
        }else button(s,4,95,312,43,b,0);
        button(s,4,142,156,34,"Save project",0);button(s,160,142,156,34,"Mic sampler",0);if(v->writing==3)snprintf(b,sizeof b,"Writing track %d%%",v->jobPercent);else strcpy(b,"Export track");
        button(s,4,178,156,32,b,0);button(s,160,178,156,32,"Album >",0);
    }else if(v->page==LIVE_VOX){
        if(v->singOn)button(s,0,23,250,26,((const char*[]){"MIC ON / tap to stop","Words / tap to stop","Hold / tap to stop"})[v->singSource],1);
        else{
            button(s,0,23,100,26,"Start mic",0);
            button(s,100,23,75,26,"Words",0);
            button(s,175,23,75,26,"Hold",0);
        }
        snprintf(b,sizeof b,"Vol %d",v->singLevel);
        button(s,250,23,70,26,b,0);
        for(int i=0;i<32;i++)rect(s,i*10,49,9,4,i*100<v->singPeak*32?MINT:WELL);
        for(int i=0;i<3;i++){
            int x=(i*320+2)/3,w=((i+1)*320+2)/3-x;
            button(s,x,54,w,26,((const char*[]){"Chord","Low","Pulse"})[i],v->singStyle==i);
            snprintf(b,sizeof b,"%d bar%s",1<<i,i?"s":"");
            button(s,i*54,146,54,28,b,v->singBars==(1<<i));
        }
        for(int i=0;i<4;i++)
            button(s,i*80,81,80,28,((const char*[]){"Classic","Lead","Trio","Choir"})[i],v->singStack==i);
        snprintf(b,sizeof b,"Deep      Formant %+d      Light",v->singFormant);
        button(s,0,110,320,26,b,0);
        rect(s,8,138,304,3,WELL);rect(s,159,136,2,8,MINT);
        rect(s,156+v->singFormant*19,136,8,8,AMB);
        button(s,162,146,81,28,v->singWrite==1?"Armed":v->singWrite?"Writing":"Write",v->singWrite!=0);
        button(s,243,146,77,28,v->singLoop?"Loop on":"Loop off",v->singLoop);
        button(s,0,175,160,36,v->writing==9?"Saving...":v->singReady?"Grab voice":!v->singOn?"Input off":v->singBars*240>8*v->p.bpm?"Over 8 sec":"Play full bars",v->singReady);
        button(s,160,175,160,36,"Chops > Chord",v->printLive==2&&v->printReady);
    }else if(v->page==VOCODER_PAGE){
        int busy=v->writing==10;
        button(s,0,23,82,27,"< Voice",0);
        button(s,82,23,142,27,v->vocMic?"Use Voice":v->p.vocalFile[0]?"Voice WAV":"Voice text",!v->vocMic);
        button(s,224,23,96,27,v->vocMic?"Mic trim >":"Mic >",v->vocMic);
        for(int i=0;i<3;i++){
            int x=(320*i+2)/3;
            button(s,x,51,(320*(i+1)+2)/3-x,29,((const char*[]){"Bright","Low","Fifths"})[i],v->vocStyle==i);
        }
        snprintf(b,sizeof b,"%s %s / Wet %d%%",notes[v->p.key],v->vocMajor?"Maj":"Min",v->vocWet);
        button(s,0,81,184,28,b,0);button(s,184,81,136,28,busy?"Making...":"Make WAV",busy);
        for(int i=0;i<16;i++){
            int x=(i%8)*40,y=110+(i/8)*34;
            snprintf(b,sizeof b,"%02d",i+1);
            if(v->vocReady&&!busy){
                button(s,x,y,40,34,b,v->vocPad==i+1);
                if(i<v->vocCount)rect(s,x+12,y+28,16,2,AMB);
            }else{rect(s,x+1,y+1,38,32,WELL);type(s,x+14,y+13,b,DIM,1);}
        }
        button(s,0,178,158,32,"Hear bank / 8 s",0);
        button(s,158,178,162,32,v->vocConfirm?"Yes / Replace":"Use on Chord >",v->vocConfirm);
    }else if(v->page==VOICE){
        button(s,180,24,140,23,"Word echo >",v->p.lastEcho);
        if(v->p.vocalFile[0]){
            button(s,0,24,180,23,"Recorded voice / Mic",0);
            snprintf(b,sizeof b,"%.40s",v->p.vocalFile);button(s,0,48,320,29,b,0);
            button(s,0,78,320,25,"Use synthesized phrase",0);
        }else{
        button(s,0,24,180,23,((const char*[]){"Voice  /  US Male   >","Voice  /  US Female   >","Voice  /  Scottish Male   >"})[v->p.speaker],0);
        int count=v->words?v->words->count:0;
        int selected=v->p.echoWord<count?v->p.echoWord:count-1;
        for(int i=0;i<3;i++){
            if(i==2&&count>3){button(s,176,48,88,29,"More words >",0);break;}
            if(i>=count)break;
            snprintf(b,sizeof b,"%.14s",v->words->span[i].label);
            button(s,i*88,48,88,29,b,v->p.lastEcho&&selected==i);
        }
        button(s,264,48,56,29,v->voiceBusy?"Making":"Edit",0);
        for(int i=0;i<3;i++)button(s,i*106,78,106,25,((const char*[]){"Deep","Whisper","Clear"})[i],v->p.whisper==i);
        if(v->p.whisper==1){
            rect(s,2,105,316,32,WELL);
            snprintf(b,sizeof b,"BREATH %d",v->airValue);type(s,7,111,b,TXT,1);
            type(s,242,111,"MORE AIR  >",DIM,1);
            rect(s,8,127,304,3,MID);rect(s,8,127,3*v->airValue,3,MINT);
            rect(s,8+3*v->airValue,123,4,10,AMB);
        }
        }
        snprintf(b,sizeof b,"VOCAL STEPS  /  BAR %d",v->bar+1);if(v->p.vocalFile[0]||v->p.whisper!=1)type(s,5,133,b,DIM,1);
        for(int i=0;i<16;i++)rect(s,2+20*i,146,17,28,(v->p.vocalGrid[v->bar]&(1<<i))?AMB:i%4?WELL:MID);
        if(v->p.whisper==1&&!v->p.vocalFile[0]){
            const char *label=v->breathWrite==BREATH_ARMED?"Armed":v->breathWrite==BREATH_WRITING?"Writing":"Write breath";
            button(s,0,178,106,31,label,v->breathWrite!=BREATH_IDLE);
            button(s,106,178,106,31,"Replay",v->p.breathReplay);
            button(s,212,178,108,31,"Vocoder >",0);
        }else{
            button(s,0,178,212,31,"B / Fire phrase",0);
            button(s,212,178,108,31,"Vocoder >",0);
        }
    }else if(v->page==WORD_ECHO){
        int count=v->words?v->words->count:0;
        int selected=v->p.echoWord<count?v->p.echoWord:count-1;
        button(s,0,24,100,27,"< Voice",0);
        button(s,100,24,220,27,v->p.lastEcho?"Word echo on":"Word echo off",v->p.lastEcho);
        if(v->p.vocalFile[0]){
            int end=v->p.clipEchoEnd?v->p.clipEchoEnd:1000,start=v->p.clipEchoStart;
            snprintf(b,sizeof b,"ECHO WINDOW  /  %d.%d TO %d.%d%%",start/10,start%10,end/10,end%10);type(s,6,57,b,DIM,1);
            rect(s,2,67,316,48,WELL);rect(s,8,91,303,1,MID);
            for(int i=0;i<CLIP_COLUMNS;i++){
                int h=v->clipView.peak[i]*20/255,at=i*1000/CLIP_COLUMNS;
                rect(s,8+i*303/CLIP_COLUMNS,91-h,2,1+2*h,at>=start&&at<end?MINT:MID);
            }
            rect(s,8+303*start/1000,68,2,45,AMB);rect(s,8+303*end/1000,68,2,45,AMB);
            button(s,0,117,80,28,"Set in",!v->clipEdge);button(s,80,117,80,28,"Set out",v->clipEdge);
            button(s,160,117,100,28,"Last gap",0);button(s,260,117,60,28,"Full",0);
        }else type(s,6,57,count?"TAP A WORD TO ECHO":"NO SPOKEN WORDS",DIM,1);
        for(int j=0;j<6;j++){
            int index=v->wordPage*6+j;if(index>=count)break;
            snprintf(b,sizeof b,"%.16s",v->words->span[index].label);
            button(s,(j%3)*106,68+(j/3)*26,106,26,b,index==selected&&v->p.lastEcho);
        }
        if(count>6){
            button(s,0,122,80,23,"< Words",0);button(s,240,122,80,23,"Words >",0);
            snprintf(b,sizeof b,"%d / %d",v->wordPage+1,(count+5)/6);type(s,143,130,b,DIM,1);
        }
        rect(s,2,148,316,41,WELL);
        snprintf(b,sizeof b,"FEEDBACK  %d%%",v->p.feedback);type(s,8,155,b,TXT,1);
        rect(s,8,178,304,3,MID);rect(s,8,178,v->p.feedback*300/85,3,MINT);
        rect(s,8+v->p.feedback*300/85,174,4,10,AMB);
        type(s,8,197,"ONE REPEAT",DIM,1);type(s,255,197,"LONG TAIL",DIM,1);
    }else if(v->page==MIC_PAGE){
        button(s,0,23,110,25,"< Samples",0);
        int frames=v->micLast-v->micFirst;
        if(v->micRecording||!v->micFrames)snprintf(b,sizeof b,"%d.%02d / 8 SEC",v->micFrames/SR,100*(v->micFrames%SR)/SR);
        else{
            int n=v->micTexture==3?4*SR:frames*(1<<v->micTexture);
            if(n>8*SR)n=8*SR;
            if(v->micTexture&&frames<128)strcpy(b,"WIDEN TRIM");
            else snprintf(b,sizeof b,"OUT %d.%02d SEC",n/SR,100*(n%SR)/SR);
        }
        type(s,120,32,b,DIM,1);button(s,230,23,90,25,v->micFrames&&!v->micRecording?"Vocoder >":"Vocal WAV >",0);
        if(v->micFrames&&!v->micRecording){
            const char *modes[]={"Raw","2x time","4x time","Hold"};
            button(s,0,50,80,32,"Record",0);
            for(int i=0;i<4;i++)button(s,80+60*i,50,60,32,modes[i],v->micTexture==i);
        }else button(s,0,50,320,32,v->micRecording?"Stop microphone":"Record microphone",v->micRecording);
        rect(s,4,84,312,52,WELL);rect(s,8,110,304,1,MID);
        int length=v->micRecording?8*SR:v->micFrames;
        for(int i=0;i<MIC_BINS;i++){
            int a=i*304/MIC_BINS,h=(v->micPeaks[i]*23)/255;
            int inside=v->micRecording||(i*length/MIC_BINS>=v->micFirst&&i*length/MIC_BINS<v->micLast);
            if(h)rect(s,8+a,110-h,2,2*h+1,inside?MINT:MID);
        }
        if(length&&!v->micRecording){
            rect(s,8+303*v->micFirst/length,85,2,50,AMB);
            rect(s,8+303*v->micLast/length,85,2,50,AMB);
        }
        if(!length)type(s,32,107,"TAP RECORD TO SAMPLE A SOUND",DIM,1);
        button(s,0,138,106,30,"Trim start",!v->micEdge);button(s,106,138,106,30,"Trim end",v->micEdge);
        snprintf(b,sizeof b,"Lane / %s",v->micLane==4?"Voice":lanes[v->micLane]);button(s,212,138,108,30,b,0);
        button(s,0,173,106,37,"Preview",0);button(s,106,173,106,37,"Save WAV",0);button(s,212,173,108,37,"Save + use",0);
    }else{
        if(v->page==CUT_PAGE){
            int l=v->lane;
            const char *rows[]={"BITS","HIGH PASS","LOW PASS"};
            const char *opts[][5]={{"Clean","12 bit","10 bit","8 bit","6 bit"},{"Off","60","150","350","800"},{"Off","8k","4k","2k","1k"}};
            int value[]={v->p.crush[l],v->p.lowCut[l],v->p.highCut[l]};
            snprintf(b,sizeof b,"%s >",l==4?"Voice":lanes[l]);
            button(s,0,24,106,32,b,1);if(l==3){
                button(s,106,24,89,32,((const char*[]){"FX off","Phaser","Wow","Both"})[v->p.chordFX],v->p.chordFX!=0);
                button(s,195,24,69,32,v->p.leading?"7 sharp":"7 normal",v->p.leading);
                button(s,264,24,56,32,"Reset",0);
            }else{button(s,106,24,107,32,"Hear",0);button(s,213,24,107,32,"Reset lane",0);}
            for(int r=0;r<3;r++){
                int y=57+51*r;
                type(s,6,y+4,rows[r],MINT,1);
                if(r)type(s,268,y+4,"HZ",DIM,1);
                for(int i=0;i<5;i++)button(s,64*i,y+16,64,34,opts[r][i],value[r]==i);
            }
        }else{
        button(s,218,24,102,26,"Mic sampler",0);
        if(v->lane==4)strcpy(b,"Lane / Voice");
        else if(v->lane<2)snprintf(b,sizeof b,"%s / Original pitch",lanes[v->lane]);
        else{int key=v->p.root[v->lane];snprintf(b,sizeof b,"%s / Root %s%d  %d",lanes[v->lane],notes[key%12],key/12-1,key);}type(s,8,36,b,TXT,1);
        button(s,0,52,106,30,"Lane >",0);if(v->lane==4)button(s,106,52,214,30,"Voice sequencer >",0);else if(v->lane<2){button(s,106,52,106,30,"Play lane",0);button(s,212,52,108,30,v->lane?"Drum steps >":"Grid >",0);}
        else{button(s,106,52,106,30,"Root -",0);button(s,212,52,108,30,"Root +",0);}
        snprintf(b,sizeof b,"%.48s",v->file);type(s,8,99,b,MINT,1);
        const char *opts[]={"< File","File >","Preview","Assign"};for(int i=0;i<4;i++)button(s,i*80,118,80,34,opts[i],0);
        if(v->lane==4){button(s,0,155,160,28,"Hear voice",0);button(s,160,155,160,28,"Echo window >",0);}
        else for(int i=0;i<4;i++){snprintf(b,sizeof b,"Chop %d",i+1);button(s,80*i,155,80,28,b,i+1==v->slice);}
        button(s,0,184,160,26,v->lane==4?"Voice steps >":"Stamp to step",0);button(s,160,184,160,26,v->lane==4?"Synth phrase":"Kit voice",0);
        }
    }
    const char *transport=v->page==TRACK_PAGE&&!v->trackIndex?(v->playing?"Stop loop":"Play loop"):v->playing?"Stop":v->page==STAGE_PAGE&&v->stage.mode==STAGE_READY?"Keep+play":"Play";
    button(s,0,212,80,28,transport,v->playing);
    if(v->page==STAGE_PAGE){button(s,80,212,120,28,"Reset queue",0);button(s,200,212,120,28,v->recording?"Save take":"Record take",v->recording);return;}
    const char *left="Grid",*right="Play pads";
    if(v->page==REC)left="Resample";
    if(v->page==VOCODER_PAGE){left="Voice";right="Live mic";}
    if(v->page==LIVE_VOX){left="Vocoder";right="Play FX";}
    if(v->page==PRINT_PAGE){left="Record";right="Play FX";}
    if(v->page==FX){left="Play FX";right="Master";}
    if(v->page==VHS_PAGE){left="FX";right="Master";}
    if(v->page==MASTER_PAGE){left="FX";right="Mixer";}
    if(v->page==SAMPLES)left="Tone FX";
    if(v->page==CUT_PAGE)left="Samples";
    if(v->page==DJ_PAGE){left="Cue song";right="Sweep >";}
    if(v->page==SWEEP_PAGE){left="< DJ deck";right="Throws >";}
    if(v->page==KIT){left="Sound edit";right="Synth";}
    if(v->page==THROWS_PAGE){left="< FX";right="DJ deck >";}
    if(v->page==STEMS_PAGE){left="Track";right="Record";}
    if(v->page==TRACK_PAGE){left=v->writing==3?"Writing":"Track WAV";right=v->writing==7?"Writing":"MIDI";}
    if(v->page==SYNTH_PAGE){left="Presets";right="Track";}
    if(v->page==TONES_PAGE){left="Hear";right="Kit";}
    if(v->page==PATTERN)left="Chord path";
    if(hasBarButtons(v->page)){left="< Bar";right="Bar >";}
    if(v->page==ARRANGE){left="< Section";right="Section >";}
    if(v->page==MUTE_GRID){left="< Bar";right="Bar >";}
    if(v->page==PACKS){left="< Pack";right="Pack >";}
    if(v->page==ALBUM_PAGE){left="< Track";right="Track >";}
    if(v->page==LIBRARY||v->page==ALBUM_PICK){left="< Shelf";right="Shelf >";}
    if(v->page==PADS)right="Song";
    if(v->page==LIVE_PAGE)right=v->recording?"Save take":"Record";
    if(v->page==MIXER){left="Pulse";right="Live";}
    if(v->page==PULSE_PAGE){left="Mixer";right="Play FX";}
    if(v->page==CUT_PAGE)right="Chops";
    if(v->page==PLAY_FX){left="Pulse";right="Grid";}
    if(v->page==CHORD_PADS){left="< Moods";right="Draw >";}
    if(v->page==MOOD_PAGE){left="House";right="Draw";}
    if(v->page==HOUSE_PAGE||v->page==DRAW_PAGE){left="Moods";right=v->page==HOUSE_PAGE?"Draw":"House";}
    button(s,80,212,80,28,v->page==ALBUM_PAGE||v->page==ALBUM_PICK?"Undo album":"Undo",0);
    button(s,160,212,80,28,left,0);button(s,240,212,80,28,v->lesson==PAUSE_GUIDE?"Skip":right,0);
    if(v->lesson){
        const Lesson *step=&lessons[v->lesson];
        int x=step->x,y=step->y,w=step->w,h=step->h;
        if(w){
            rect(s,x,y,w,2,TXT);rect(s,x,y+h-2,w,2,TXT);
            rect(s,x,y,2,h,TXT);rect(s,x+w-2,y,2,h,TXT);
        }
    }
}
