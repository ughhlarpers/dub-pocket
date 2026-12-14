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
static void glint(Screen s,int x,int y,int color){
    rect(s,x-2,y,5,1,color);rect(s,x,y-2,1,5,color);
}
/* Reflected sky and horizon across a polished metal ball. */
static void marble(Screen s,int x,int y,int r,int variation){
    int rr=r*r;
    for(int dy=-r;dy<=r;dy++){
        int half=r;while(half>0&&half*half+dy*dy>rr)half--;
        int a=dy+r,c= a<r/3?5:a<r?7:a==r?8:a<r+r/3?1:a<r*5/3?3:6;
        rect(s,x-half,y+dy,2*half+1,1,paint[2]);
        if(half>1){
            rect(s,x-half+1,y+dy,half*2-1,1,paint[c]);
            int rim=1+(r-dy)/5;if(rim>=2*half-1)rim=1;
            rect(s,x+half-rim,y+dy,rim,1,paint[a<r?5:4]);
            if(a>r+1&&a<r+r/2&&half>3)rect(s,x-half+1,y+dy,half/2,1,paint[variation?12:10]);
        }
    }
    int hx=x-r/3,hy=y-r/2;rect(s,hx-1,hy,3,2,paint[8]);rect(s,hx,hy-1,3,1,paint[8]);
}
static const int seats[5]={53,121,196,269,342},radii[5]={12,8,15,10,7};
static const int strikeY[5]={116,112,109,105,101};
static const int wood[][6]={
    {0x4b2d36,0x77404a,0x9e5852,0xc17d65,0xe1a078,0xf3be83},
    {0x443035,0x714438,0x9e5c41,0xc18255,0xe9a766,0xf5cc8b},
    {0x492d39,0x724048,0xa45950,0xc48163,0xe5a27b,0xf7bf8c},
    {0x4a3730,0x77503d,0xa36c49,0xbd9060,0xd9ab73,0xf1ce91},
    {0x47333b,0x75454a,0x9b5a54,0xbe7c69,0xd69a79,0xedbe9c}
};
static void arcadeBackdrop(Screen s){
    for(int y=32;y<153;y++)rect(s,0,y,400,1,paint[y<57?0:y<80?1:y<113?2:1]);
    /* The felt-lined case and rain-lit clerestory sit behind a rosewood marimba. */
    for(int x=-50;x<410;x+=70){
        rect(s,x,32,3,57,paint[2]);linePx(s,x+3,85,x+41,32,paint[2]);
        rect(s,x+5,38,32,1,paint[2]);
    }
    for(int i=0;i<63;i++){unsigned u=scatter(i+147);int x=u%400,y=37+(u>>10)%51;rect(s,x,y,1,1,paint[i%3?2:3]);}
    /* Shadowed half-step keys in the rear rank give the main five bars scale. */
    for(int i=0;i<4;i++){
        int x=(seats[i]+seats[i+1])/2,y=strikeY[i]-23;
        for(int j=0;j<20;j++){
            int left=x+5-j/2,w=24-(j==0||j==19?3:0);
            rect(s,left,y+j,w,1,wood[i][j==0?3:1]);rect(s,left+2,y+j,1,1,wood[i][2]);
            if(j>3&&j<16)rect(s,left+w-6,y+j,1,1,wood[i][0]);
        }
        rect(s,x+7,y+4,2,1,wood[i][4]);rect(s,x-1,y+20,21,2,wood[i][0]);
    }
    for(int i=0;i<3;i++)linePx(s,0,122+i,399,97+i,paint[i==0?5:3]);
    for(int i=0;i<3;i++)linePx(s,0,140+i,399,115+i,paint[i==0?5:3]);
    for(int i=0;i<5;i++){
        int x=seats[i],y=strikeY[i],depth=29-i*2;
        for(int k=0;k<3;k++){
            int a=x-16+k*12,top=y+4,bot=y+depth+2-k;
            rect(s,a,top,9,bot-top,paint[1]);rect(s,a+1,top,6,bot-top,paint[4]);
            rect(s,a+2,top,2,bot-top-1,paint[6]);rect(s,a+4,top,2,bot-top-1,paint[3]);
            rect(s,a+1,bot,6,1,paint[5]);rect(s,a+2,bot+1,4,1,paint[2]);
        }
        rect(s,x-22,y+17,4,5,paint[0]);rect(s,x+14,y+15,4,5,paint[0]);
    }
    for(int i=0;i<25;i++){
        unsigned u=scatter(i+9);int x=u%400,y=143+(u>>11)%10;
        rect(s,x,y,6+(u>>18)%17,1,paint[2]);
    }
}
static void woodKey(Screen s,int lane,int drop,int light){
    int x=seats[lane],y=strikeY[lane]+drop;const int *c=wood[lane];
    int length=43-lane*3,half=18+((lane+1)&1);
    for(int j=0;j<=length+4;j++){
        int u=j<=length?j:length,dx=11-21*u/length,cut=(u==0||u==length)?3:(u==1||u==length-1);
        int left=x+dx-half+cut,w=2*(half-cut)+1,py=y-length/2+j;
        if(j>length){rect(s,left,py,w,1,c[j==length+1?1:0]);continue;}
        rect(s,left,py,w,1,c[u==0?4:u==length?2:3]);
        if(u>1&&u<length-1){
            rect(s,left,py,2,1,c[4]);rect(s,left+w-2,py,2,1,c[2]);
            int curve=(u-length/2)*(u-length/2)/108;
            rect(s,x+dx-9+curve,py,1,1,c[2]);rect(s,x+dx-7+curve,py,1,1,c[4]);
            if(u>5&&u<length-5)rect(s,x+dx+8-curve,py,1,1,c[2]);
            if(light>60)rect(s,x+dx-4,py,1,1,c[4]);
        }
    }
    int pegX=x+6,pegY=y-length/2+7;
    ellipsePx(s,pegX,pegY,2,1,c[0]);rect(s,pegX-1,pegY-1,2,1,c[4]);
    pegX=x-7;pegY=y+length/2-6;ellipsePx(s,pegX,pegY,2,1,c[0]);
    rect(s,pegX,pegY,1,1,c[5]);
}
static void sprig(Screen s,int x,int y,int ex,int ey,int w,int tone){
    for(int i=0;i<w;i++)linePx(s,x,y+i,ex,ey+i,paint[i==0?tone+1:tone]);
}
static void leaf(Screen s,int x,int y,int dx,int dy,int size){
    for(int i=0;i<size;i++){
        int width=1+(i<=size/2?i:size-i)/2;
        int a=x+dx*i,b=y+dy*i/2;
        rect(s,a,b-width,1,width+1,paint[4]);rect(s,a,b+1,1,width,paint[3]);
        if(i%2==0)rect(s,a,b-1,1,1,paint[6]);
    }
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
static void glassBackdrop(Screen s){
    for(int k=0;k<10;k++)rect(s,0,32+k*12,400,13,paint[k<3?0:k<6?1:2]);
    for(int i=0;i<11;i++){
        int x=14+i*42;
        for(int j=0;j<4;j++)linePx(s,x+j,33,x-53+j,121,paint[1]);
    }
    for(int i=0;i<45;i++){unsigned u=scatter(i+315);rect(s,u%399,38+(u>>8)%80,1,1,paint[3+i%2]);}
    for(int i=0;i<96;i++){unsigned u=scatter(i+377);int x=i*5,y=125+(u%9);
        rect(s,x,y,5,154-y,paint[2]);rect(s,x,y,5,1,paint[4]);}
    for(int i=0;i<46;i++){unsigned u=scatter(i+51);int x=u%400,y=136+(u>>7)%16;
        rect(s,x,y,2+(u>>15)%9,1,paint[i%3?3:4]);}
    for(int i=0;i<12;i++){unsigned u=scatter(i+314);int x=u%400,y=139-(u>>6)%8;
        sprig(s,x,y,x-4,y-7,2,3);sprig(s,x-4,y-7,x-1,y-16,2,3);
        leaf(s,x-3,y-7,1,-1,7);leaf(s,x-2,y-13,-1,-1,6);}
}
static void tapeDeck(Screen s){
    rect(s,0,32,400,121,paint[1]);
    for(int i=0;i<4;i++){int y=39+i*32;rect(s,0,y,400,1,paint[2]);}
    /* The transport is an open tape path with two tension rollers. */
    rect(s,17,39,366,107,paint[3]);rect(s,21,36,358,113,paint[3]);
    rect(s,21,38,358,1,paint[6]);rect(s,19,40,1,105,paint[5]);
    rect(s,23,42,354,100,paint[2]);rect(s,26,45,348,94,paint[1]);
    for(int j=0;j<2;j++)for(int k=0;k<2;k++){
        int x=j?379:20,y=k?143:42;ellipsePx(s,x,y,2,2,paint[5]);rect(s,x-1,y,3,1,paint[2]);
    }
    for(int side=0;side<2;side++){
        int x=side?306:94,y=83;
        ellipsePx(s,x+2,y+3,38,38,paint[0]);ellipsePx(s,x,y,38,38,paint[4]);
        ellipsePx(s,x,y,36,36,paint[7]);ellipsePx(s,x,y,34,34,paint[2]);
        ellipsePx(s,x,y,side?27:31,side?27:31,paint[5]);
        ellipsePx(s,x,y,side?24:27,side?24:27,paint[3]);
        ellipsePx(s,x,y,side?21:24,side?21:24,paint[5]);
        ellipsePx(s,x,y,17,17,paint[2]);ellipsePx(s,x,y,15,15,paint[6]);
        int guide=side?337:63;
        linePx(s,side?330:68,102,guide,123,paint[6]);
        ellipsePx(s,guide,123,5,5,paint[4]);ellipsePx(s,guide,122,3,3,paint[7]);
    }
    linePx(s,63,128,171,133,paint[6]);rect(s,171,133,58,1,paint[7]);linePx(s,229,133,337,128,paint[6]);
    rect(s,143,47,114,25,paint[2]);rect(s,145,49,110,21,paint[4]);rect(s,147,51,106,17,paint[1]);
    for(int k=0;k<19;k++){int x=151+k*5;rect(s,x,53,1,k%3?2:4,paint[k>14?12:5]);}
    for(int i=0;i<16;i++)rect(s,151+i*6,80,3,1,paint[i%4?4:6]);
    rect(s,159,88,82,13,paint[2]);
    for(int i=0;i<5;i++){rect(s,162+i*15,90,12,8,paint[1]);rect(s,164+i*15,92,8,1,paint[3]);}
    rect(s,184,114,32,17,paint[2]);rect(s,187,116,26,14,paint[5]);
    rect(s,188,118,24,4,paint[7]);rect(s,190,124,20,7,paint[3]);
    for(int k=0;k<7;k++)rect(s,191+k*3,126,1,5,paint[6]);
}
static void tapeHubs(Screen s,int tick){
    static const int circle[24][2]={{10,0},{10,3},{9,5},{7,7},{5,9},{3,10},{0,10},{-3,10},{-5,9},{-7,7},{-9,5},{-10,3},{-10,0},{-10,-3},{-9,-5},{-7,-7},{-5,-9},{-3,-10},{0,-10},{3,-10},{5,-9},{7,-7},{9,-5},{10,-3}};
    for(int side=0;side<2;side++){
        int x=side?306:94,y=83,phase=(tick/(side?2:3))%24;
        for(int k=0;k<3;k++){
            const int *a=circle[(phase+k*8)%24],*b=circle[(phase+k*8+2)%24];
            int dx=x+a[0],dy=y+a[1];
            ellipsePx(s,dx,dy,3,3,paint[2]);rect(s,dx-1,dy-2,2,1,paint[4]);
            linePx(s,x+a[0]*2,y+a[1]*2,x+b[0]*2,y+b[1]*2,paint[6]);
        }
        ellipsePx(s,x,y,4,4,paint[7]);ellipsePx(s,x,y,2,2,paint[2]);rect(s,x-1,y-1,1,1,paint[8]);
    }
}
typedef struct {int x,y,vx,vy,age,kind,land,rest;} Petal;
typedef struct {
    int position[5],speed[5],lastFlash[5],contact[5],tick;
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
    if(show.shedWait)show.shedWait--;
    for(int l=0;l<5;l++){
        if(show.missing[l]&&v->playing)show.missing[l]--;
        if(show.contact[l])show.contact[l]--;
        int flash=v->flash[l],hit=flash>show.lastFlash[l]||(flash>=9&&flash==show.lastFlash[l]);
        show.lastFlash[l]=flash;
        if(hit){
            if(palette==0){
                /* The audio onset always coincides with contact. Every lane can
                   be struck again during an unfinished rebound. */
                show.position[l]=0;show.speed[l]=0;show.contact[l]=6;
            }else if(show.position[l]<64)show.speed[l]=123+3*flash+(l==2?13:0);
            else if(show.speed[l]>0)show.speed[l]+=5;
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
            }else if(palette==2){
                unsigned u=scatter(++show.cursor);Petal *p=&show.falling[(show.cursor-1)%16];
                p->x=seats[l]*16;p->y=127*16;p->vx=(int)(u%11)-5;
                p->vy=-8-(int)(u%14);p->kind=l;p->age=1;p->rest=0;
            }
        }
        if(palette==0&&show.contact[l]==5)show.speed[l]=120+(l==2?15:0);
        show.position[l]+=show.speed[l];show.speed[l]-=20;
        if(show.position[l]>16*60){show.position[l]=16*60;show.speed[l]=-6;}
        if(show.position[l]<=0){show.position[l]=0;show.speed[l]=show.speed[l]<-47?-show.speed[l]/3:0;}
    }
    if(palette==1){
        spring(&show.kick,&show.kickV,4,3,40);spring(&show.sway,&show.swayV,8,5,128);
        spring(&show.flutter,&show.flutterV,3,4,50);
    }
    for(int i=0;i<16;i++)if(show.falling[i].age){
        Petal *p=&show.falling[i];
        if(palette==1&&p->rest){
            if(v->playing&&++p->rest>85)p->age=0;
            continue;
        }
        p->age++;int waft=((p->age/10+i)%2?1:-1);
        p->x+=p->vx+waft*(palette==1?8:3);p->y+=p->vy;
        if(palette==1){
            if(p->age%5==0&&p->vy<22)p->vy++;
            if(p->y>=p->land*16){p->y=p->land*16;p->rest=1;p->vy=p->vx=0;}
        }else if(p->y<36*16||p->age>=150)p->age=0;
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
static void drawTheatre(Screen s,const Panel *v){
    static uint8_t backdrop[400][THEATRE_H*3];
    static int lastPalette=-1;
    int palette=v->p.palette%4;paint=scenery[palette];
    if(lastPalette!=palette){
        rect(s,0,THEATRE_Y,400,THEATRE_H,paint[0]);
        if(palette==1)gardenBackdrop(s);else if(palette==2)glassBackdrop(s);else if(palette==3)tapeDeck(s);else arcadeBackdrop(s);
        for(int x=0;x<400;x++)memcpy(backdrop[x],s.buf+3*(240*x+240-THEATRE_Y-THEATRE_H),sizeof(backdrop[x]));
        memset(&show,0,sizeof(show));lastPalette=palette;
    }else for(int x=0;x<400;x++)memcpy(s.buf+3*(240*x+240-THEATRE_Y-THEATRE_H),backdrop[x],sizeof(backdrop[x]));
    animateTheatre(v,palette);
    if(palette==1)orchidPlant(s,v);
    else if(palette==2){
        for(int i=0;i<16;i++)if(show.falling[i].age){
            Petal *p=&show.falling[i];int x=p->x/16,y=p->y/16,r=2+p->kind%3;
            ellipsePx(s,x,y,r,r,paint[5]);ellipsePx(s,x,y,r-1,r-1,paint[2]);rect(s,x-1,y-r+1,2,1,paint[8]);
        }
        for(int l=0;l<5;l++){
            int x=seats[l],r=radii[l],y=104-show.position[l]/30;
            ellipsePx(s,x,y,r,r,paint[5]);ellipsePx(s,x,y-1,r-2,r-2,paint[1]);rect(s,x-r/2,y-r+2,r/2,2,paint[7]);
            rect(s,x+2,y+r-3,r/2,1,paint[9]);glint(s,x-r/2,y-r/2,paint[v->flash[l]?8:6]);
        }
    }else if(palette==3){
        tapeHubs(s,show.tick);
        int w=(int)(v->peak[0]*156);if(w>100)w=100;
        for(int j=0;j<w;j+=5)rect(s,150+j,59,4,5,paint[j>75?12:10]);
        for(int l=0;l<5;l++)if(v->flash[l]){
            rect(s,163+l*15,92,10,4,paint[v->flash[l]>5?12:5]);
            rect(s,165+l*15,92,6,1,paint[v->flash[l]>5?8:6]);
        }
    }else for(int l=0;l<5;l++){
        int x=seats[l],r=radii[l],height=show.position[l]/16,age=show.contact[l];
        int flex=(int[]){0,0,1,-1,0,1,3}[age];
        int face=strikeY[l]+flex,y=face-r-height;
        woodKey(s,l,flex,v->filterNow);
        int shadow=r-height/7;if(shadow<3)shadow=3;
        ellipsePx(s,x+2,face+1,shadow,2,wood[l][1]);
        if(age>=4){
            int spread=11+(6-age)*3;
            rect(s,x-spread-3,face-1,4,1,wood[l][5]);rect(s,x+spread,face-1,4,1,wood[l][5]);
            if(v->resNow>40){rect(s,x-spread,face-3,2,1,wood[l][4]);rect(s,x+spread,face-3,2,1,wood[l][4]);}
        }
        if(height>7){rect(s,x-1,y+r+3,1,3,paint[4]);rect(s,x+2,y+r+4,1,5,paint[3]);}
        marble(s,x,y,r,0);
        if(age>=4)glint(s,x+r/2,y-r+1,paint[8]);
    }
}
