/* An intertidal shelf drawn directly at the native LCD resolution. The
 * background only runs when the theatre re-caches its static artwork. */
typedef struct {uint16_t x;uint8_t y,length,ink;} TideRun;
typedef struct {const TideRun *run;unsigned count;} TideDrawing;
#include "tidepool_pixels.inc"
#define TIDE_DRAWING(array) {array,sizeof(array)/sizeof((array)[0])}
static const TideDrawing poolBed=TIDE_DRAWING(tidePoolBed),poolCard=TIDE_DRAWING(tidePoolCard);
static const TideDrawing tideMinnowSchool=TIDE_DRAWING(tideMinnows);
static const TideDrawing tideKelpFrames[]={TIDE_DRAWING(tideKelp0),TIDE_DRAWING(tideKelp1),
    TIDE_DRAWING(tideKelp2),TIDE_DRAWING(tideKelp3),TIDE_DRAWING(tideKelp4)};
static const TideDrawing tideCrownFrames[]={TIDE_DRAWING(tideCrown0),TIDE_DRAWING(tideCrown1),
    TIDE_DRAWING(tideCrown2),TIDE_DRAWING(tideCrown3),TIDE_DRAWING(tideCrown4)};
static const TideDrawing tideHermitFrames[]={TIDE_DRAWING(tideHermit0),TIDE_DRAWING(tideHermit1),
    TIDE_DRAWING(tideHermit2),TIDE_DRAWING(tideHermit3)};

/* All call sites use bounded whole sprites. Runs go down a framebuffer column,
 * so they write contiguous pixels on the rotated 3DS display. */
static void tideStamp(Screen s,int x,int y,TideDrawing art){
    for(unsigned i=0;i<art.count;i++){
        const TideRun *r=art.run+i;
        unsigned color=tideInk[r->ink];
        int end=y+r->y+r->length-1;
        uint8_t *dst=s.buf+3*((x+r->x)*240+239-end);
        for(unsigned j=0;j<r->length;j++,dst+=3){dst[0]=color;dst[1]=color>>8;dst[2]=color>>16;}
    }
}
typedef struct {int position,velocity;} TideSpring;
static struct {
    TideSpring blade,crown,dart,walk;
    unsigned phase,foot,pulses;
    int crest[3],claw;
} tideLife;
static void tideSettle(TideSpring *spring){
    /* The negative restoring force also acts while playback is stopped. */
    spring->velocity-=spring->position/9;
    spring->velocity=spring->velocity*4/5;
    spring->position+=spring->velocity;
    if(abs(spring->position)<9&&abs(spring->velocity)<2){
        spring->position=0;spring->velocity=0;
    }
}
static int tideClamp(int value,int low,int high){return value<low?low:value>high?high:value;}
static void tidepoolBackground(Screen s){
    memset(&tideLife,0,sizeof(tideLife));
    tideStamp(s,0,32,poolBed);
}
static void tidepoolThumbnail(Screen s,int x,int y){tideStamp(s,x+6,y+4,poolCard);}
static void tideSurface(Screen s){
    for(int i=0;i<3;i++){
        int age=tideLife.crest[i];if(!age)continue;
        /* An arriving swell broadens away from the break in the opposite
         * directions, trailing successively darker reflections underneath. */
        int reach=age*3,width=12+age/2;
        int left=188-reach,right=191+reach;
        int y=44+(age+3)/10;
        int color=tideInk[age<9?10:age<18?9:age<29?8:7];
        linePx(s,left-width,y+1,left-width/3,y+1,color);
        linePx(s,left-width/3,y+1,left,y,color);
        linePx(s,right,y,right+width/2,y-1,color);
        linePx(s,right+width/2,y-1,right+width,y-1,color);
        rect(s,left-width/2-6,y+3,width/2,1,tideInk[6]);
        rect(s,right+4,y+2,width/3,1,tideInk[7]);
        tideLife.crest[i]=age>=38?0:age+1;
    }
}
static void tidepoolPerformance(Screen s,const Panel *v){
    if(v->playing)tideLife.phase=(tideLife.phase+1)%480;
    if(show.onsets&1u)tideLife.crest[tideLife.pulses++%3]=1;
    if(show.onsets&2u){
        tideLife.claw=16;
        tideLife.walk.velocity=tideClamp(tideLife.walk.velocity+
            ((tideLife.foot++%6<3)?16:-16),-35,35);
    }
    if(show.onsets&4u)tideLife.blade.velocity=tideLife.blade.position>10?-55:55;
    if(show.onsets&8u)tideLife.crown.velocity=tideClamp(tideLife.crown.velocity+46,-10,72);
    if(show.onsets&16u)tideLife.dart.velocity=tideLife.dart.position>18?-75:75;
    tideSettle(&tideLife.blade);tideSettle(&tideLife.crown);
    tideSettle(&tideLife.dart);tideSettle(&tideLife.walk);
    tideSurface(s);
    int blade=tideClamp(2+tideLife.blade.position/28,0,4);
    int crown=tideClamp((tideLife.crown.position+22)/24,0,4);
    int claw=tideLife.claw?1+tideLife.claw/6:0;
    if(tideLife.claw)tideLife.claw--;
    int drift=(int)(tideLife.phase%96);drift=(drift<48?drift:95-drift)/12;
    tideStamp(s,282,67,tideKelpFrames[blade]);
    tideStamp(s,133,66,tideCrownFrames[crown]);
    tideStamp(s,44+tideClamp(tideLife.walk.position/14,-7,7),104,tideHermitFrames[tideClamp(claw,0,3)]);
    int dart=tideClamp(tideLife.dart.position/5,-27,27);
    tideStamp(s,228+drift+dart,62-abs(dart)/5,tideMinnowSchool);
}
#undef TIDE_DRAWING
