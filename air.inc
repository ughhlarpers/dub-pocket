// One project-wide layer. The step clock is shared, the random stream is independent.
void airDefaults(Air *a){
    *a=(Air){.seed=317,.on=1,.level=72,.chance=70,.heads=3,.follow=1};
}
int airCatch(Engine *e,Project *p){
    if(!p->air.on||e->air.count<32||p->air.caught)return 0;
    memcpy(p->air.loop,e->air.history,sizeof p->air.loop);
    p->airLink=p->airMove=0;
    p->air.caught=1;return 1;
}
static uint32_t airHash(uint32_t x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
#include "arp17.h"
static int airPitch(const Project *p,const Engine *e,int head,unsigned t,int overlay){
    static const int period[3][4]={{8,6,5,12},{4,3,6,8},{6,5,7,9}};
    static const int motif[3][8]={{0,4,2,6,4,0,2,7},{0,2,4,7,6,4,2,4},{4,2,0,6,2,7,4,0}};
    const Air *a=&p->air;
    int d=a->layout>=3?1:period[a->layout][head];
    if(t%d)return 0;
    unsigned h=airHash(a->seed+head*103u+t*37u);
    if(h%100>=a->chance)return 0;
    int i=((head&1?7-(int)(t/d%8):(int)(t/d%8))+head*2+(int)(a->seed%8))%8;
    if((h>>10)%5==0)i=(i+2)%8;
    int code=overlay?moodAt(p,e->moodBar,e->step):0;
    int root=code?(code-1)%7:p->chordCycleOn&&!sceneHarmony(e,p)?e->cycleDegree:
             ((const int[]){0,3,4})[harmony(e,p)];
    if(!a->follow)root=0;
    if(a->layout>=3)return arpNote(p,a->follow?code:0,root,a->layout-3,head,t);
    int n=60+p->key+moodTone(root+motif[a->layout][i],code>35);
    if(root>=4)n-=12;
    if(p->key>6)n-=12;
    n+=((const int[]){0,12,0,-12})[head];
    return n<36?n+12:n>96?n-12:n;
}
// Freeze the last complete rolling window in its original metrical positions.
int airKeep(Engine *e,Project *p){
    if(!p->air.on||!p->air.caught||!p->airLink||e->air.count<32)return 0;
    memcpy(p->air.loop,e->air.history,sizeof p->air.loop);
    p->airLink=p->airMove=0;
    return 1;
}

// Find the closest chord member across octaves. Each head has its own
// register. Alternate upward/downward tie breaking to avoid stacking.
static int airFit(const Project *p,int code,int root,int wanted,int head){
    int q=code?((code-1)/7)%5:0;
    int count=!code||q==2?5:q==1||q==4?4:3;
    int best=60,distance=127;
    for(int i=0;i<count;i++){
        int pc=(p->key+arp17Tone(code,root,i))%12;
        int n=wanted-(wanted+120-pc)%12;
        if(wanted-n>6||(wanted-n==6&&(head&1)))n+=12;
        while(n<36)n+=12;
        while(n>96)n-=12;
        int d=abs(wanted-n);
        if(d<distance||(d==distance&&((head&1)?n>best:n<best))){
            best=n;distance=d;
        }
    }
    return best;
}
static int airLinked(const Project *p,const Engine *e,int n,int head,unsigned t,int overlay){
    int code=overlay?moodAt(p,e->moodBar,e->step):0;
    int root=code?(code-1)%7:p->chordCycleOn&&!sceneHarmony(e,p)?e->cycleDegree:
             ((const int[]){0,3,4})[harmony(e,p)];
    int shift=moodTone(root,code>35);
    if(shift>6)shift-=12;
    int target=n+shift;
    int span=airSpan(p);
    if(span){
        unsigned phase=t%(span*16),half=span*8;
        unsigned rise=phase<=half?phase:2*half-phase;
        // The same steps open outward each cycle, then retrace their path.
        unsigned h=airHash(p->air.seed+(t%32)*503u+head*997u);
        int lift=(int)((rise*10+(h%half))/half);
        target+=((h>>10)&1)?lift:-(lift*2/3);
    }
    return airFit(p,code,root,target,head);
}
static void airTick(Engine *e,const Project *p,int firstBar,int overlay){
    AirRun *r=&e->air;const Air *a=&p->air;
    if(firstBar){r->time=0;r->count=0;}
    unsigned t=r->time++,at=t%32;
    if(!a->on){r->count=0;memset(r->lit,0,4);return;}
    for(int k=0;k<4;k++){
        int n=a->caught?a->loop[at][k]:k<a->heads?airPitch(p,e,k,t,overlay):0;
        if(n&&a->caught&&p->airLink)n=airLinked(p,e,n,k,t,overlay);
        r->lit[k]=r->history[at][k]=n;
        if(!n)continue;
        if(e->noteEvent){
            if(a->level)e->noteEvent(e->noteContext,5,n,a->level);
        }else if(!e->stemOnly||e->stemOnly==6)airStrike(&r->sound,k,n,a->tone);
    }
    if(r->count<32)r->count++;
}
