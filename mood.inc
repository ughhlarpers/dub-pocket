/* Harmony is a song-wide overlay. Zero holds the previous chord.
   Every bar starts with a chord, so seeks and pattern changes are bounded. */
const char *const moods[8]={"Deep","Euphoric","Nostalgic","Hypnotic","Dark","Floating","Funky","Tropical"};
const char *const rhythms[8]={"Grid","Offbeat","Skip","Sparse","Push","Pulse","Tresillo","Answer"};
void setRhythm(Project *p,int rhythm){
    if(!p->mood||rhythm<0||rhythm>7||p->moodLocks==255)return;
    p->moodOn=1;p->rhythmChoice=rhythm;
    for(int b=0;b<8;b++)if(!(p->moodLocks&(1<<b))){
        if(p->rhythm[b]==DRAWN_RHYTHM)p->strum[b]=0;
        p->rhythm[b]=rhythm;
    }
}
uint16_t chordHits(const Project *p,int bar,int pathBar){
    static const uint16_t rhythm[][2]={
        {0,0},{0x4444,0x4444},{0x0489,0x4241},{0x0001,0x0100},
        {0x0888,0x8808},{0x1111,0x1111},{0x4949,0x4949},{0x0041,0x4900}
    };
    int choice=p->rhythm[pathBar];
    // Drawn bars own the whole attack mask, including deliberate silence.
    if(choice==DRAWN_RHYTHM)return p->strum[pathBar];
    uint16_t grid=p->grid[bar][3],pinned=p->composer[p->activePattern].pinned[bar][3];
    uint16_t beats=choice?rhythm[choice][pathBar&1]:grid;
    return ((beats&~pinned)|(grid&pinned))|p->strum[pathBar];
}
// Triad, seventh, ninth, suspended fourth and sixth. Each step carries
// its own mode so a locked bar survives a change to the other scale.
int moodCode(int degree,int quality,int major){return 1+degree+7*quality+35*major;}
int moodAt(const Project *p,int bar,int step){
    int at=(bar&7)*16+(step&15);
    while((at&15)&&!p->changes[at])at--;
    return p->changes[at];
}
int moodTone(int degree,int major){
    static const int scale[][7]={{0,2,3,5,7,8,10},{0,2,4,5,7,9,11}};
    return scale[!!major][degree%7]+12*(degree/7);
}
void moodLabel(char *out,int key,int code){
    static const char *const names[]={"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
    if(!code){strcpy(out,"-");return;}
    int major=code>35,d=(code-1)%7,q=((code-1)/7)%5;
    int root=moodTone(d,major);
    int minor=moodTone(d+2,major)-root==3,dim=moodTone(d+4,major)-root==6;
    int maj7=moodTone(d+6,major)-root==11;
    const char *suffix=dim?"dim":q==3?"sus4":q==4?(minor?"m6":"6"):
        q==2?(minor?"m9":maj7?"maj9":"9"):q==1?(minor?"m7":maj7?"maj7":"7"):minor?"m":"";
    snprintf(out,10,"%s%s",names[(key+root)%12],suffix);
}
void generateMood(Project *p,int mood,int another){
    if(mood<1||mood>8)return;
    // Eight-bar phrases with alternate answers, expressed as scale degrees.
    static const char *const paths[8][3]={
        {"14641374","16471464","41761471"},{"15644125","41566245","16453245"},
        {"43625151","16254325","62514325"},{"11141171","14116114","11714111"},
        {"12617654","61714251","17126127"},{"14561425","46152461","61425145"},
        {"22516325","25164125","46536251"},{"14515645","15642551","45121451"}
    };
    static const char *const colors[]={"23212123","03101310","11212121","23012321",
                                       "10120101","23213231","12112121","01401010"};
    int m=mood-1,major=m==1||m==2||m>=5;
    unsigned take=another&&p->mood==mood?p->moodTake+1u:0;
    // Feed the last phrase back into Another so a session need not return
    // to the same three paths. Save the actual notes, never a playback RNG.
    unsigned pathSeed=2166136261u;
    for(int j=0;j<128;j++)pathSeed=(pathSeed^p->changes[j])*16777619u;
    p->mood=mood;p->moodOn=1;p->moodTake=take%24;
    for(int b=0;b<8;b++){
        if(p->moodLocks&(1<<b))continue;
        uint8_t *row=p->changes+b*16;
        memset(row,0,16);if(p->rhythm[b]!=DRAWN_RHYTHM)p->strum[b]=0;
        int d=paths[m][take%3][b]-'1';
        // Rotate the middle of later phrases while retaining the starting mood.
        if(take>=3&&b>0&&b<7&&((take/3+b)&1))
            d=paths[m][(take+1)%3][(b+take/3)%8]-'1';
        int q=colors[m][(b+take/3)%8]-'0';
        if(take){
            pathSeed=pathSeed*1664525u+1013904223u;
            unsigned pick=pathSeed>>16;
            if(b>0&&b<7){
                int prior=(p->changes[(b-1)*16]-1)%7;
                if((pick&7)<(m==3?4:1))d=prior;
                else if((pick&7)<=5)d=(prior+((int[]){2,3,4,5,6,1,3,4})[(pick>>3)&7])%7;
                if(d==(major?6:1))d=(d+1)%7;
            }
            if(pick&256)q=((int[]){0,1,3,4,1,2,0,2})[(pick>>9)&7];
        }
        if(d==(major?6:1))q=0;
        if(q==4&&moodTone(d+5,major)-moodTone(d,major)!=9)q=1;
        if(q==3&&moodTone(d+3,major)-moodTone(d,major)!=5)q=2;
        row[0]=moodCode(d,q,major);
    }
    // Use the last existing offbeat for a passing chord. No new drum or chord attacks.
    for(int b=0;b<8;b++){
        if((p->moodLocks&(1<<b))||((b+take)%4!=3&&!(m==6&&b%2)))continue;
        int hits=chordHits(p,b%p->bars,b);
        // Leave a lone stab on the main chord. Two late hits can still answer.
        if(!(hits&(hits-1)))continue;
        int next=(p->changes[((b+1)%8)*16]-1)%7;
        int pass=(next+6)%7;
        if(pass==(p->changes[b*16]-1)%7)pass=(next+4)%7;
        for(int j=15;j>=8;j--)if(hits&(1<<j)){
            p->changes[b*16+j]=moodCode(pass,pass==(major?6:1)?0:1,major);break;
        }
    }
}
// x strikes the opening chord, + answers it, > anticipates the next bar.
const House house[8]={
    {"Piano bounce","16454125","41424541",{"..x...x...+...+.","..x...x...x..+.>"},2,0},
    {"Deep shuffle","14671467","75741541",{"..x..x....+..+..","...x..x....+..>."},1,2},
    {"Garage skip","64156245","12545121",{".x....x..+....+.","...x.x....+....>"},7,1},
    {"Dub pockets","11141467","47417141",{"......x.......+.","..x........+...."},4,2},
    {"Disco lift","25164125","51512541",{"..x.x..x..+...+.","..x...x..+..+..>"},7,1},
    {"Late night","61746175","47171641",{"...x...x...+....","..x....x..+..+.."},1,1},
    {"Latin push","14564125","45124561",{"x..x..x...+..+..","..x..x..+..+..>."},8,1},
    {"Silk chords","43625125","16541541",{"..x.......+....>",".....x..x.....+."},3,2}
};
void housePattern(Project *p,int index){
    if((unsigned)index>=8||p->moodLocks==255)return;
    const House *h=&house[index];
    int major=h->mood!=1&&h->mood!=4;
    p->mood=h->mood;p->moodOn=1;p->moodTake=0;p->rhythmChoice=0;
    for(int b=0;b<8;b++)if(!(p->moodLocks&(1<<b))){
        uint8_t *row=p->changes+b*16;
        memset(row,0,16);row[0]=moodCode(h->path[b]-'1',h->quality,major);
        p->rhythm[b]=DRAWN_RHYTHM;p->strum[b]=0;
    }
    for(int b=0;b<8;b++)if(!(p->moodLocks&(1<<b))){
        int bar=b%p->bars,pin=p->composer[p->activePattern].pinned[bar][3];
        uint8_t *row=p->changes+b*16;
        for(int j=0;j<16;j++){
            int bit=1<<j;
            char mark=h->steps[b&1][j];
            if((pin&bit)?!(p->grid[bar][3]&bit):mark=='.')continue;
            p->strum[b]|=bit;
            if(mark=='+')row[j]=moodCode(h->reply[b]-'1',h->quality?1:0,major);
            if(mark=='>')row[j]=p->changes[((b+1)&7)*16];
        }
    }
}
// Freeze each sounding chord before a paint operation so replacing one
// attack never repitches the other hits in the bar.
void drawBar(Project *p,int b){
    if(!p->mood||p->moodLocks&(1<<b))return;
    int hits=chordHits(p,b%p->bars,b);
    for(int j=15;j>0;j--)if(hits&(1<<j))p->changes[b*16+j]=moodAt(p,b,j);
    p->rhythm[b]=DRAWN_RHYTHM;p->strum[b]=hits;
}
// Compare sorted inversions across adjacent octaves, preferring small voice
// movements and a stable register. Runs once per chord attack, never per sample.
static int leadChord(Engine *e,int key,int code,int *notes){
    int d=(code-1)%7,q=((code-1)/7)%5,major=code>35;
    int n=q==2?5:q==1||q==4?4:3;
    int root=60+key+moodTone(d,major);
    int raw[5]={root,60+key+moodTone(d+2,major),60+key+moodTone(d+4,major),
                60+key+moodTone(d+6,major),60+key+moodTone(d+8,major)-12};
    if(q==3)raw[1]=root+5;
    if(q==4)raw[3]=root+9;
    for(int j=1;j<n;j++)for(int k=j;k&&raw[k]<raw[k-1];k--){
        int temp=raw[k];raw[k]=raw[k-1];raw[k-1]=temp;
    }
    int best=100000;
    for(int inv=0;inv<n;inv++)for(int oct=-3;oct<=1;oct++){
        int test[5],cost=0;
        for(int j=0;j<n;j++){
            int i=j+inv;
            int pitch=raw[i%n]+12*(oct+i/n);
            int home=59+j*4;
            int from=e->ledCount?e->led[j*(e->ledCount-1)/(n-1)]:home;
            int distance=pitch-from;
            cost+=distance*distance+abs(pitch-home);
            test[j]=pitch;
        }
        if(test[0]<50||test[n-1]>84)cost+=1000;
        if(cost<best){best=cost;memcpy(notes,test,n*sizeof(int));}
    }
    e->ledCount=n;memcpy(e->led,notes,n*sizeof(int));return n;
}
