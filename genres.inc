/* Four original two-bar arrangements. Degree 1 is always the current root. */
static void genreStart(Project *p,int genre){
    static const uint16_t grooves[4][2][4]={
        {{0x1111,0x5454,0x4944,0x0048},{0x1111,0xd454,0x2144,0x0804}},
        {{0x0401,0x5252,0x0944,0x0040},{0x0241,0x5292,0x4809,0x1008}},
        {{0x0101,0x1010,0x0081,0x0001},{0x0141,0x5010,0x0401,0x0100}},
        {{0x0001,0x1000,0x0001,0x0001},{0x0100,0x0040,0x0100,0x0040}}
    };
    static const uint8_t phrases[4][8]={
        {1,5,3,1,1,7,5,2},{1,1,5,3,1,7,3,5},
        {1,5,3,6,1,7,3,2},{1,5,6,3,1,3,7,5}
    };
    starter(p);
    strcpy(p->songName,quickNames[4+genre]);p->bars=2;
    p->bpm=(int[]){124,132,92,74}[genre];p->swing=(int[]){56,64,59,54}[genre];
    p->key=(int[]){5,3,9,2}[genre];p->palette=(int[]){0,2,3,1}[genre];
    p->ninth=genre==1?0:genre==3?2:1;p->ducking=genre==0?2:genre==1?1:0;
    p->morph=(int[]){32,70,44,48}[genre];p->room=(int[]){24,20,56,78}[genre];
    p->feedback=(int[]){40,36,58,69}[genre];p->delay=(int[]){8,5,30,38}[genre];
    p->filter=(int[]){90,95,79,75}[genre];p->motionOn=0;
    memset(p->timbre,genre+1,sizeof(p->timbre));
    p->level[3]=(int[]){82,80,92,94}[genre];p->pan[1]=58;p->pan[3]=46;
    p->shortening[3]=(int[]){32,52,5,0}[genre];p->softness[3]=genre==3?21:0;
    for(int b=0;b<2;b++){
        memcpy(p->grid[b],grooves[genre][b],sizeof(p->grid[b]));
        int ordinal=0;
        for(int i=0;i<16;i++){
            int step=16*b+i;
            if(p->grid[b][2]&(1u<<i)){p->bass[step]=phrases[genre][(ordinal+b*3)%8];ordinal++;}
            if(genre<=1&&(i==4||i==12))p->percHit[0][step]=genre==0?2:3;
            if(genre==1&&i==1)p->percHit[0][step]=5;
            p->shape[0][1][step].velocity=i%4==0?95:i%2?59:79;
        }
    }
    makeFamily(p);arrangeFamily(p);
    static const uint8_t paths[4][4]={{0,0,3,6},{0,5,3,4},{0,5,2,6},{0,3,5,3}};
    memcpy(p->chordPath,paths[genre],4);p->chordCycleOn=1;
    if(genre>=2){
        static const Section drift[]={{0,4,1,7},{0,4,1,3},{0,8,1,0},{1,4,2,1},{2,8,2,0},{3,2,3,0},{0,4,1,0},{1,4,2,7}};
        memcpy(p->sections,drift,sizeof(drift));p->sectionCount=8;
    }
    for(int s=0;s<p->sectionCount;s++)p->sections[s].harmony=0;
}
