#include "presets.h"
static const char *const waveNames[]={"Bell","Pulse","Organ","Saw","Sub","Acid","Piano","Choir","Strings","Glass","Drawbar","Tape EP","Tine","Reeds","Pluck","Cloud","Palm","Jangle","Brass","Hollow","Reese","Vowel","Chime","Stack"};
static void patchTabs(Screen s,const Panel *v){
    int row=v->synthLane,local=localPatch(&v->p,row);
    char scope[12];
    snprintf(scope,sizeof scope,"%c only",'A'+v->p.activePattern);
    button(s,0,23,72,31,"Bass",!row);button(s,72,23,72,31,"Chords",row);
    button(s,144,23,80,31,local?scope:"Shared",local);
    if(v->page==TONES_PAGE)button(s,224,23,96,31,"Edit tone",0);
    else{
        int on=currentPatch(&v->p,row)->on;button(s,224,23,96,31,on?"Synth on":"Use synth",on);
    }
}
static void toneScreen(Screen s,const Panel *v){
    int row=v->synthLane,chosen=toneIndex(row,currentPatch(&v->p,row));
    patchTabs(s,v);
    for(int i=0;i<24;i++){
        int x=i%4*80,y=55+i/4*26;
        int on=i<12?chosen==i:currentPatch(&v->p,row)->on&&currentPatch(&v->p,row)->wave==i;
        button(s,x,y,80,26,i<12?toneName[row][i]:waveNames[i],on);
    }
}
static const char *const arcNames[]={"Club","Two peaks","Ambient","Auto"};

static void studioFeedback(Screen s,const Panel *v){
    if(v->page==THROWS_PAGE||v->page==CHORD_PADS)return;
    const Project *p=&v->p;
    if(v->page==SYNTH_PAGE||v->page==TONES_PAGE){
        Patch osc=*currentPatch(p,v->synthLane);
        if(!osc.on)return;
        rect(s,0,153,400,65,BG);
        type(s,6,157,waveNames[osc.wave],MINT,1);
        int idx=toneIndex(v->synthLane,&osc);
        Patch base;initPatch(&base,2+v->synthLane,osc.wave);
        const char *name=idx>=0?toneName[v->synthLane][idx]:
            !memcmp(&base,&osc,sizeof base)?"Original":"Edited";
        type(s,82,157,name,DIM,1);type(s,254,157,"ATTACK / FADE",AMB,1);
        int y=188;
        for(int i=0;i<209;i++){
            int shift=(v->step<0?0:v->step*8);
            int z=188-(int)(21*oscShape(osc.wave,osc.color,(i*2+shift)&255));
            if(i)linePx(s,i+5,y,i+6,z,MINT);
            y=z;
        }
        int a=231+osc.attack/2,d=34+osc.decay*77/100;
        linePx(s,229,211,a,170,AMB);
        for(int i=0;i<d;i++){
            int h=d-i;
            rect(s,a+i,209-39*h*h/(d*d),2,2,AMB);
        }
        rect(s,229,211,166,1,MID);
        return;
    }
    if(!v->trackIndex&&v->page!=TRACK_PAGE)return;
    int active=v->trackIndex?v->trackIndex-1:v->selected;
    int total=trackBars(p),elapsed=0;
    for(int i=0;i<active;i++)elapsed+=p->sections[i].bars;
    if(v->trackIndex)elapsed+=v->sectionBar;
    int sec=elapsed*240/p->bpm,end=total*240/p->bpm;
    char text[60];rect(s,0,153,400,65,BG);
    snprintf(text,sizeof text,"%02d / %02d  %s",active+1,p->sectionCount,partName(p,active));
    type(s,6,157,text,TXT,1);
    if(p->formStyle==3&&v->trackIndex){
        int left=p->sections[active].bars-v->sectionBar,after=active+1;
        while(after<p->sectionCount&&!strcmp(partName(p,active),partName(p,after)))
            left+=p->sections[after++].bars;
        if(v->nextPart){left=1;after=v->nextPart-1;}
        snprintf(text,sizeof text,"%d %s > %s",left,left==1?"bar":"bars",
                 after<p->sectionCount?partName(p,after):v->page==SET_PAGE&&v->setNext[0]?"Next song":"End");
        if(v->page==SET_PAGE&&v->setHold)strcpy(text,"Holding this part");
        if(v->page==SET_PAGE&&v->setJump)strcpy(text,"Next downbeat");
        type(s,138,157,text,MINT,1);
    }
    snprintf(text,sizeof text,"%d:%02d / %d:%02d",sec/60,sec%60,end/60,end%60);
    type(s,306,157,text,AMB,1);
    int sum=0;
    for(int i=0;i<p->sectionCount;i++){
        int x=6+388*sum/total;sum+=p->sections[i].bars;
        int w=6+388*sum/total-x;
        int h=8+(p->energy[i]?p->energy[i]:2)*6;
        int color=i==active?MINT:i+1==v->nextPart?AMB:MID;
        rect(s,x,212-h,w>2?w-1:1,h,color);
        if(p->formStyle==3){
            if(w>=16){
                char index[8];snprintf(index,sizeof index,"%02d",i+1);
                type(s,x+(w-11)/2,202,index,i==active?BG:TXT,1);
            }
        }else if(w>12)type(s,x+3,202,(const char*[]){"A","B","C","D"}[p->sections[i].pattern],i==active?BG:TXT,1);
    }
    int pos=6+(elapsed*16+(v->trackIndex&&v->step>=0?v->step%16:0))*388/(16*total);
    rect(s,pos,169,2,45,AMB);rect(s,pos-2,168,6,3,AMB);
}
static void stemsScreen(Screen s,const Panel *v){
    const Project *p=&v->p;
    char b[52];
    int count=hasAir(p)?6:5;
    int sec=(trackBars(p)*240+p->bpm-1)/p->bpm+TAIL/SR;
    int kb=(sec*4*SR+999)/1000;
    button(s,0,23,94,29,"< Track",0);
    type(s,108,33,"EXPORT / STEREO STEMS",TXT,1);
    if(v->writing==8||v->writing==11){
        snprintf(b,sizeof b,"%s / %d%%",v->writing==11?"Splitting Heads":"Grouped export",v->jobPercent);
        type(s,10,75,b,MINT,1);
        rect(s,10,98,300,12,MID);rect(s,10,98,3*v->jobPercent,12,MINT);
        type(s,10,122,"Keep the SD card in until complete",DIM,1);
        button(s,0,144,320,66,"Cancel export",0);
        return;
    }
    snprintf(b,sizeof b,"About %d:%02d per file / starts aligned",sec/60,sec%60);
    type(s,8,63,b,DIM,1);
    for(int i=0;i<2;i++){
        int y=i?144:85,n=i?10:count;
        int enabled=!i||headsOn(p);
        rect(s,2,y,316,56,enabled?WELL:BG);
        rect(s,2,y,4,56,i?AMB:MINT);
        type(s,13,y+10,i?"Split Heads":"Grouped",enabled?TXT:DIM,1);
        if(enabled){
            snprintf(b,sizeof b,"%d WAV / %d MB",n,(kb*n+999)/1000);
            type(s,192,y+10,b,i?AMB:MINT,1);
        }
        type(s,13,y+33,!i?(count==6?"Air and Heads share one file":"Five main lanes"):enabled?
            "Air plus one WAV per Head":"Start Heads to unlock",DIM,1);
    }
}
static void trackScreen(Screen s,const Panel *v){
    const Project *p=&v->p;char b[44];
    for(int i=0;i<4;i++){int mode=(i+3)%4;button(s,i*80,23,80,28,arcNames[mode],mode==v->planStyle);}
    for(int i=0;i<4;i++){
        snprintf(b,sizeof b,"%d min",i+3);button(s,i*80,51,80,28,b,v->planMin==i+3);
    }
    int sec=(trackBars(p)*240+p->bpm/2)/p->bpm;
    snprintf(b,sizeof b,"%s %d:%02d",v->trackIndex?"Stop":"Play",sec/60,sec%60);
    button(s,0,80,106,36,"Build copy",0);button(s,106,80,106,36,"Stage >",0);button(s,212,80,108,36,b,v->trackIndex);
    for(int i=0;i<16;i++){
        int x=i%8*40,y=117+i/8*30;
        if(i>=p->sectionCount){rect(s,x+2,y+2,36,26,WELL);continue;}
        int active=i==(v->trackIndex?v->trackIndex-1:v->selected);
        if(p->formStyle==3)snprintf(b,sizeof b,"%.5s",p->energy[i]==3?"Beat":p->energy[i]==0?"Free":partName(p,i));
        else snprintf(b,sizeof b,"%d%c",i+1,65+p->sections[i].pattern);
        button(s,x,y,40,30,b,active);
        if(p->energy[i])rect(s,x+4,y+23,p->energy[i]*6,2,active?BG:AMB);
        if(i+1==v->trackIndex||i+1==v->nextPart)rect(s,x+3,y+3,34,3,i+1==v->nextPart?AMB:TXT);
    }
    snprintf(b,sizeof b,"%s / %s",p->formStyle==3?"Role":"Energy",partName(p,v->trackIndex?v->trackIndex-1:v->selected));
    button(s,0,178,105,32,b,0);
    button(s,105,178,82,32,"Edit part",0);
    button(s,187,178,67,32,"Synth",0);
    if(v->writing==8||v->writing==11)snprintf(b,sizeof b,"%d%%",v->jobPercent);
    button(s,254,178,66,32,(v->writing==8||v->writing==11)?b:"Stems",0);
}
static void synthScreen(Screen s,const Panel *v){
    Patch a=*currentPatch(&v->p,v->synthLane);
    patchTabs(s,v);
    int group=a.wave&~3;
    for(int i=0;i<4;i++)button(s,64*i,55,64,32,waveNames[group+i],a.on&&a.wave==group+i);
    button(s,256,55,64,32,"More >",0);
    int vals[]={a.color,a.attack,a.decay,a.sweep};char b[28];
    const char *label[]={"Bright","Attack","Length",a.wave>=12?((const char*[]){"Hammer","Bellows","Pick","Drift","Fret","Octave","Scoop","Breath","Beat","Mouth","Strike","Width"})[a.wave-12]:"Sweep"};
    for(int i=0;i<4;i++){
        int x=160*(i%2),y=88+i/2*42;
        rect(s,x+2,y+1,156,40,WELL);
        snprintf(b,sizeof b,"%s  %d",label[i],vals[i]);type(s,x+9,y+8,b,TXT,1);
        rect(s,x+10,y+28,140,3,MID);rect(s,x+10,y+28,vals[i]*14/10,3,i%2?AMB:MINT);
        rect(s,x+9+vals[i]*14/10,y+23,3,13,TXT);
    }
    button(s,0,174,106,36,"Hear",0);button(s,106,174,107,36,"Variation",0);
    button(s,213,174,107,36,"Reset",0);
}
