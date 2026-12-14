/* Original 1:1 pixel scenes. Static scenery is copied once per palette change,
   leaving hit animation outside the mix thread. Coordinates are native LCD pixels. */
#define THEATRE_Y 32
#define THEATRE_H 121
static const int scenery[4][16]={
    {0x0c1424,0x121e32,0x1c2e43,0x2d465a,0x466073,0x608291,0x91a9ac,0xc3d5c7,0xeaf4d1,0x177e82,0x47b6ab,0x9ce0bb,0xf4bd68,0xffe2a0,0xd76a5c,0x775068},
    {0x19162f,0x251c3b,0x362445,0x513553,0x734a66,0x9b677b,0xbc8992,0xe6b5a7,0xffe4bb,0x854666,0xb15d86,0xe57fa6,0xffa9a3,0xffd7b0,0xb984a9,0x635073},
    {0x081b2c,0x0c263a,0x12364a,0x1a485b,0x286170,0x347e83,0x5ba59e,0x96ccc0,0xd4ecd0,0x297688,0x45adb3,0x82dbcd,0xf6b978,0xffdea0,0xdb8477,0x477a94},
    {0x21182a,0x302235,0x473039,0x624142,0x86594f,0xa77b64,0xc59d79,0xe4c69b,0xffebbc,0x8a6c52,0xaba66d,0xd8d7a0,0xf0a367,0xffcc8d,0xca6e60,0x875268}
};
static const int *paint=scenery[0];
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
static unsigned scatter(unsigned n){
    n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);
}
static void sprig(Screen s,int x,int y,int ex,int ey,int w,int tone){
    for(int i=0;i<w;i++)linePx(s,x,y+i,ex,ey+i,paint[i==0?tone+1:tone]);
}
#include "orchid_pixels.inc"
typedef struct {const ArtSpan *spans;int count;} BotanicalSprite;
#define BOT_SPRITE(name) {name,(int)(sizeof(name)/sizeof(name[0]))}
static const BotanicalSprite blossoms[5][2]={
    {BOT_SPRITE(flower0_0),BOT_SPRITE(flower0_1)},{BOT_SPRITE(flower1_0),BOT_SPRITE(flower1_1)},
    {BOT_SPRITE(flower2_0),BOT_SPRITE(flower2_1)},{BOT_SPRITE(flower3_0),BOT_SPRITE(flower3_1)},
    {BOT_SPRITE(flower4_0),BOT_SPRITE(flower4_1)}
};
static const BotanicalSprite loose[5][4]={
    {BOT_SPRITE(loose0_0),BOT_SPRITE(loose0_1),BOT_SPRITE(loose0_2),BOT_SPRITE(loose0_3)},
    {BOT_SPRITE(loose1_0),BOT_SPRITE(loose1_1),BOT_SPRITE(loose1_2),BOT_SPRITE(loose1_3)},
    {BOT_SPRITE(loose2_0),BOT_SPRITE(loose2_1),BOT_SPRITE(loose2_2),BOT_SPRITE(loose2_3)},
    {BOT_SPRITE(loose3_0),BOT_SPRITE(loose3_1),BOT_SPRITE(loose3_2),BOT_SPRITE(loose3_3)},
    {BOT_SPRITE(loose4_0),BOT_SPRITE(loose4_1),BOT_SPRITE(loose4_2),BOT_SPRITE(loose4_3)}
};
static const BotanicalSprite blades[]={BOT_SPRITE(blade0),BOT_SPRITE(blade1),BOT_SPRITE(blade2),BOT_SPRITE(blade3)};
static const BotanicalSprite potArt=BOT_SPRITE(orchidPot),budArt=BOT_SPRITE(orchidBud);
static void tiltedArt(Screen s,int x,int y,BotanicalSprite sprite,const int *inks,int tilt){
    for(int i=0;i<sprite.count;i++){
        const ArtSpan *r=sprite.spans+i;
        rect(s,x+r->x,y+r->y+r->x*tilt/32,1,r->length,inks[r->ink]);
    }
}
static void artSprite(Screen s,int x,int y,BotanicalSprite sprite,const int *inks){
    tiltedArt(s,x,y,sprite,inks,0);
}
static const int *orchidLight(int cutoff){
    static int ramps[5][sizeof(orchidInk)/sizeof(orchidInk[0])],ready;
    if(!ready){
        for(unsigned i=0;i<sizeof(orchidInk)/sizeof(orchidInk[0]);i++){
            int r=orchidInk[i]>>16,g=(orchidInk[i]>>8)&255,b=orchidInk[i]&255;
            for(int j=0;j<5;j++){
                int shade=4-j;
                ramps[j][i]=((r-r*shade/32)<<16)|((g-g*shade/28)<<8)|(b-b*shade/52);
            }
        }
        ready=1;
    }
    return ramps[(cutoff<0?0:cutoff>100?100:cutoff)/25];
}
static void gardenBackdrop(Screen s){
    /* A cool greenhouse at dusk sets off warm petals and celadon glaze. */
    static const int sky[]={0x14172b,0x192034,0x1d293c,0x233448,0x2d3c4b,0x394653};
    for(int i=0;i<6;i++)rect(s,0,32+i*17,400,18,sky[i]);
    ellipsePx(s,338,58,19,19,0x64586b);ellipsePx(s,337,57,17,17,0x85747e);
    for(int i=0;i<9;i++){unsigned u=scatter(i+55);rect(s,329+u%13,45+(u>>9)%23,2+i%4,1,0x776a77);}
    for(int i=0;i<86;i++){unsigned u=scatter(i+211);int x=u%399,y=35+(u>>10)%43;
        if((x-338)*(x-338)+(y-58)*(y-58)>400)rect(s,x,y,1,1,i%5?0x394253:0x6a7180);}
    for(int x=0;x<400;x+=3){
        int rise=abs((x+25)%114-57)/5+abs((x+14)%71-35)/5+scatter(x+11)%4;
        rect(s,x,119-rise,3,28+rise,0x273d49);
        int nearer=abs((x+41)%155-77)/6+scatter(x+111)%9;
        rect(s,x,129-nearer,3,12+nearer,0x1e323d);
    }
    for(int x=-60;x<400;x+=114){
        rect(s,x,32,2,102,0x222b38);rect(s,x+2,32,1,101,0x303947);
        linePx(s,x+3,96,x+32,32,0x2a3340);
    }
    rect(s,0,128,400,2,0x4d5056);rect(s,0,130,400,4,0x222832);
    rect(s,0,134,400,19,0x41383f);rect(s,0,136,400,1,0x60515a);rect(s,0,149,400,4,0x292b36);
    for(int i=0;i<45;i++){unsigned u=scatter(i+77);int x=u%394,y=138+(u>>9)%10;
        rect(s,x,y,3+(u>>18)%14,1,i%3?0x53434a:0x6b5355);}
    ellipsePx(s,88,145,35,3,0x2e2b34);
}
typedef struct {int x,y,vx,vy,age,kind,land,rest;} Petal;
typedef struct {
    int lastFlash[5],tick;unsigned onsets;
    unsigned cursor,bloomTurn;int kick,kickV,sway,swayV,flutter,flutterV;
    int shedWait,missing[5],windDir;
    Petal falling[16];
} Theatre;
static Theatre show;
typedef struct {int x,y;} ArtPoint;
static const ArtPoint flowers[5]={{150,79},{196,69},{246,67},{293,78},{333,95}};
static const ArtPoint detached[5]={{-5,11},{19,8},{-16,8},{8,11},{-10,4}};
static int clipArt(int x,int low,int high){return x<low?low:x>high?high:x;}
static void spring(int *offset,int *speed,int stiffness,int drag,int limit){
    *speed-=*offset/stiffness+*speed/drag;*offset=clipArt(*offset+*speed,-limit,limit);
    if(abs(*offset)<stiffness&&abs(*speed)<drag){*offset=0;*speed=0;}
}
static ArtPoint branchPoint(int x,int y){
    int distance=clipArt(x-82,0,295);
    return (ArtPoint){x+show.sway*distance/(16*275),
        y+show.kick*(300-distance)/(16*300)+show.sway*distance*distance/(16*295*295)};
}
static ArtPoint blossomPoint(int i){
    ArtPoint p=branchPoint(flowers[i].x,flowers[i].y);
    p.y+=show.flutter*(i%2?1:-1)/26;
    return p;
}
static void shedPetal(int i){
    ArtPoint stem=blossomPoint(i);unsigned u=scatter(++show.cursor);
    Petal *p=&show.falling[(show.cursor-1)%16];
    p->x=(stem.x+detached[i].x)*16;p->y=(stem.y+detached[i].y)*16;
    p->vx=-9+(int)(u%19);p->vy=4+(int)(u>>12)%6;p->age=1;p->kind=i;
    p->land=140+(u>>16)%9;p->rest=0;show.missing[i]=170;
}
static void animateTheatre(const Panel *v,int palette){
    show.onsets=0;
    if(show.shedWait)show.shedWait--;
    for(int l=0;l<5;l++){
        if(show.missing[l]&&v->playing)show.missing[l]--;
        int flash=v->flash[l],hit=flash>show.lastFlash[l]||(flash>=9&&flash==show.lastFlash[l]);
        show.lastFlash[l]=flash;
        if(hit){
            show.onsets|=1u<<l;
            if(palette==1){
                if(l==0)show.kickV=27;
                if(l==2)show.swayV=clipArt(show.swayV+(show.sway>18?-33:38),-48,48);
                if(l==1||l>=3){
                    show.windDir=!show.windDir;
                    show.flutterV=(show.windDir?1:-1)*(l==1?23:32);
                    if(l>=3&&!show.shedWait){
                        int i=show.bloomTurn++%5;
                        if(!show.missing[i])shedPetal(i);
                        show.shedWait=23;
                    }
                }
            }
        }
    }
    if(palette==1){
        spring(&show.kick,&show.kickV,4,3,40);spring(&show.sway,&show.swayV,8,5,128);
        spring(&show.flutter,&show.flutterV,3,4,50);
    }
    for(int i=0;i<16;i++)if(show.falling[i].age){
        Petal *p=&show.falling[i];
        if(p->rest){
            if(v->playing&&++p->rest>85)p->age=0;
            continue;
        }
        p->age++;int waft=((p->age/10+i)%2?1:-1);
        p->x+=p->vx+waft*8;p->y+=p->vy;
        if(p->age%5==0&&p->vy<22)p->vy++;
        if(p->y>=p->land*16){p->y=p->land*16;p->rest=1;p->vy=p->vx=0;}
    }
    if(v->playing)show.tick=(show.tick+1)%12000;
}
static void orchidStem(Screen s,ArtPoint a,ArtPoint b,int width){
    for(int i=width;i>=0;i--)linePx(s,a.x,a.y+i,b.x,b.y+i,i==0?0x8fa084:i==width?0x3b4040:0x5d6f54);
}
static void earthPetal(Screen s,const Petal *p,const int *inks){
    int x=p->x/16,y=p->y/16;
    if(p->rest){ellipsePx(s,x+1,y+1,5,1,0x382b37);rect(s,x-4,y,8,1,0xa56d85);rect(s,x-1,y-1,5,1,0xd7a4a0);return;}
    static const int turns[]={0,1,2,3,2,1};
    int face=turns[((p->age-1)/7)%6];
    artSprite(s,x,y,loose[p->kind][face],inks);
}
static void orchidPlant(Screen s,const Panel *v){
    const int *inks=orchidLight(v->filterNow);int bounce=show.kick/16;
    ArtPoint base=branchPoint(83,117);
    static const ArtPoint spike[]={{83,117},{89,103},{99,88},{116,75},{137,64},{167,55},{203,52},{237,53},{270,59},{297,68},{321,79},{345,94},{364,104}};
    ArtPoint prev=base;
    for(unsigned i=1;i<sizeof(spike)/sizeof(spike[0]);i++){
        ArtPoint next=branchPoint(spike[i].x,spike[i].y);orchidStem(s,prev,next,i<5?3:2);
        if(i%2==0){rect(s,next.x-1,next.y,4,2,0x9ba586);rect(s,next.x+1,next.y+2,3,1,0x665751);}
        prev=next;
    }
    /* One node and curved pedicel per flower; no leaves grow from the spike. */
    for(int i=0;i<5;i++){
        ArtPoint node=branchPoint((int[]){137,167,237,270,321}[i],(int[]){64,55,53,59,79}[i]);
        ArtPoint face=blossomPoint(i);
        ArtPoint mid={face.x-8,face.y-7};orchidStem(s,node,mid,1);orchidStem(s,mid,face,1);
    }
    ArtPoint tip=branchPoint(357,101);artSprite(s,tip.x,tip.y,budArt,inks);
    ArtPoint small=branchPoint(367,106);ellipsePx(s,small.x,small.y,4,3,0x677c60);
    rect(s,small.x,small.y-2,2,1,0xb6a697);
    tiltedArt(s,base.x,base.y,blades[1],inks,-show.sway/58);
    tiltedArt(s,base.x,base.y,blades[3],inks,show.sway/54);
    artSprite(s,83,141+bounce,potArt,inks);
    tiltedArt(s,base.x-1,base.y-1,blades[0],inks,show.kick/17);
    tiltedArt(s,base.x+2,base.y,blades[2],inks,-show.kick/18);
    /* Farthest and smallest blossoms first, the broad frontal flower last. */
    static const int order[]={4,0,3,2,1};
    for(int k=0;k<5;k++){
        int i=order[k];ArtPoint f=blossomPoint(i);
        int tilt=show.flutter*(i%2?1:-1)/19+show.sway/72;
        tiltedArt(s,f.x,f.y,blossoms[i][show.missing[i]>0],inks,tilt);
        if(show.missing[i]>0&&show.missing[i]<28){
            const BotanicalSprite sep=loose[i][0];int advance=28-show.missing[i];
            for(int j=0;j<sep.count;j++){
                const ArtSpan *span=sep.spans+j;
                int dx=span->x+detached[i].x,dy=span->y+detached[i].y;
                if(dx*dx+dy*dy<=advance*advance)rect(s,f.x+dx,f.y+dy+dx*tilt/32,1,span->length,inks[span->ink]);
            }
        }
    }
    for(int i=0;i<16;i++)if(show.falling[i].age)earthPetal(s,&show.falling[i],inks);
    if(v->resNow>25&&v->flash[1]>=7){
        ArtPoint f=blossomPoint(show.bloomTurn%5);
        rect(s,f.x-4,f.y-2,2+v->resNow/35,1,0xffe7ba);
        rect(s,f.x-3,f.y-3,1,2,0xfff1cc);
    }
}
#include "rain_art.inc"
#include "tape_art.inc"
#include "tidepool_art.inc"
static void drawTheatre(Screen s,const Panel *v){
    static uint8_t backdrop[400][THEATRE_H*3];
    static int lastPalette=-1;
    int palette=v->p.palette%4;paint=scenery[palette];
    if(lastPalette!=palette){
        rect(s,0,THEATRE_Y,400,THEATRE_H,paint[0]);
        if(palette==1)gardenBackdrop(s);else if(palette==2)tidepoolBackground(s);else if(palette==3)tapeBackground(s);else rainBackground(s);
        for(int x=0;x<400;x++)memcpy(backdrop[x],s.buf+3*(240*x+240-THEATRE_Y-THEATRE_H),sizeof(backdrop[x]));
        memset(&show,0,sizeof(show));lastPalette=palette;
    }else for(int x=0;x<400;x++)memcpy(s.buf+3*(240*x+240-THEATRE_Y-THEATRE_H),backdrop[x],sizeof(backdrop[x]));
    animateTheatre(v,palette);
    if(palette==1)orchidPlant(s,v);
    else if(palette==2)tidepoolPerformance(s,v);
    else if(palette==3)tapePerformance(s,v);
    else rainPerformance(s,v);
}
