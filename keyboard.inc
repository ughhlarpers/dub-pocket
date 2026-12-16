// Last attack monitor. Read notes after voice leading and pitch variation,
// including inversions, rather than guessing from the chord name.
static void chordKeys(Screen s,const Panel *v){
    static const int white[]={0,2,4,5,7,9,11};
    int glow=v->flash[3],n=v->keyCount;
    const char *pitch[]={"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
    char label[12]="";
    if(v->keyCode)moodLabel(label,v->p.key,v->keyCode);
    else if(n==1)snprintf(label,sizeof label,"%s",pitch[v->keyNotes[0]%12]);
    else strcpy(label,n?"Chord":"Ready");
    type(s,12,40,label,MINT,2);
    type(s,116,43,n?"NOTES":"TAP ANY CHORD",DIM,1);
    int x=164;
    for(int i=0;i<n;i++){
        type(s,x,43,pitch[v->keyNotes[i]%12],TXT,1);x+=24;
    }
    type(s,335,43,v->chordWrite?"WRITING":"LIVE",v->chordWrite?RED:AMB,1);
    for(int layer=0;layer<2;layer++)for(int j=0;j<22;j++){
        int pos=j%7;
        if(layer&&(pos==2||pos==6||j==21))continue;
        int note=48+12*(j/7)+white[pos]+layer;
        int active=0;
        for(int i=0;i<n;i++)if(v->keyNotes[i]==note)active=1;
        int left=13+17*j+(layer?11:0),w=layer?11:16;
        int y=65+active*(glow+1)/3,h=layer?36:60;
        int color=active?(layer?AMB:MINT):layer?BG:TXT;
        rect(s,left,y,w,h,color);
        rect(s,left,y+h-3,w,3,active?color:layer?MID:DIM);
        if(active){
            int rise=10-glow;
            int mark=left+w/2;
            rect(s,mark-2,y+h-11,4,4,BG);
            if(glow)rect(s,mark-1,60-rise/2,3,3,layer?AMB:MINT);
        }else if(!layer&&pos==0){
            char key[]={'C',(char)('3'+j/7),0};type(s,left+2,y+h-14,key,BG,1);
        }
    }
    int bits=v->p.moodOn?chordHits(&v->p,v->step<0?0:v->step/16,v->moodBar):v->p.grid[v->step<0?0:v->step/16][3];
    for(int j=0;j<16;j++){
        int now=v->playing&&v->step>=0&&(v->step&15)==j;
        rect(s,10+j*24,138,21,10,(bits&(1<<j))?MINT:j%4?WELL:MID);
        if(now)rect(s,10+j*24,150,21,3,AMB);
    }
}
