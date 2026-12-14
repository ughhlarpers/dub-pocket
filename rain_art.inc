/* Original open-window chime mobile, struck by the five audio lanes. */
#include "rain_pixels.inc"
static const BotanicalSprite chimeBodies[]={
    BOT_SPRITE(cedarBell),BOT_SPRITE(brassCup),BOT_SPRITE(bambooPipe),BOT_SPRITE(shellBell),BOT_SPRITE(blueBell)
};
static const BotanicalSprite chimeMates[]={BOT_SPRITE(cupMate),BOT_SPRITE(shellMate)};
static const BotanicalSprite tagSprite=BOT_SPRITE(paperSail);
static const ArtPoint knots[5]={{48,60},{126,54},{196,49},{272,48},{343,49}};
static const int dropCord[5]={42,39,49,33,32};
typedef struct {int displacement,velocity,clapper,tipSpeed,strike,side;} MobilePiece;
static MobilePiece chimeSwing[5];
static int rainClock;
static void braidedLine(Screen s,int x,int y,int ex,int ey,int dark,int yarn){
    linePx(s,x,y,ex,ey,dark);
    int n=abs(ex-x)+abs(ey-y);
    for(int k=2;k<n;k+=5){
        int a=x+(ex-x)*k/n,b=y+(ey-y)*k/n;
        rect(s,a,b,1,1,yarn);
    }
}
static void windowJamb(Screen s,int x,int width){
    rect(s,x,32,width,121,0x343a3c);rect(s,x+1,32,2,121,0x7a6854);
    rect(s,x+3,32,width-5,121,0x53574e);rect(s,x+width-2,32,2,121,0x293438);
    for(int i=0;i<27;i++){unsigned u=scatter(i+x+9);int xx=x+3+u%(width-5),yy=34+(u>>10)%109;
        rect(s,xx,yy,1,1+(u>>17)%7,i%4?0x404c47:0x727361);}
    rect(s,x+2,43,width-5,1,0x767565);rect(s,x+2,133,width-5,1,0x2f3938);
}
static void beamSegment(Screen s,ArtPoint a,ArtPoint b,int thick){
    for(int x=a.x;x<=b.x;x++){
        int y=a.y+(b.y-a.y)*(x-a.x)/(b.x-a.x),t=thick+(int)(scatter(x+144)%2);
        rect(s,x,y,1,t,0x654d40);rect(s,x,y+1,1,2,0xa08560);rect(s,x,y+3,1,1,0x80664b);
        if(x%21<12)rect(s,x,y+1,1,1,0xb69b75);
        if(x%36<17)rect(s,x,y+t-2,1,1,0x4e403b);
    }
}
static void rainBackground(Screen s){
    memset(chimeSwing,0,sizeof(chimeSwing));rainClock=0;
    static const int sky[]={0x142332,0x192c39,0x203743,0x28434c,0x334e52,0x3c5858};
    for(int i=0;i<6;i++)rect(s,0,32+i*17,400,18,sky[i]);
    /* Rain-softened roof tiles, one lit room and trees across the courtyard. */
    for(int x=0;x<400;x+=2){
        int ridge=90+abs((x+13)%133-66)/9+abs((x+32)%59-30)/7+scatter(x+9)%5;
        rect(s,x,ridge,2,137-ridge,0x314751);
        int hedge=109+abs((x+69)%111-55)/8+scatter(x+2)%3;
        rect(s,x,hedge,2,136-hedge,0x283e47);
    }
    rect(s,208,106,70,26,0x2a3b43);rect(s,217,111,10,10,0x70675a);
    rect(s,219,113,3,6,0xb49a73);rect(s,224,113,2,6,0x99886b);
    for(int k=0;k<8;k++)linePx(s,197-k,107+k/2,242-k,92+k/2,0x38484e);
    for(int k=0;k<6;k++)linePx(s,242,92+k,291,107+k,0x33444b);
    for(int i=0;i<27;i++){unsigned u=scatter(i+622);int x=14+u%370,y=62+(u>>9)%66;linePx(s,x,y,x-1,y+3,0x455960);}
    /* Sill varnish and hinges frame the suspended branch. */
    rect(s,0,134,400,5,0x524b45);rect(s,0,136,400,1,0x95826b);
    rect(s,0,139,400,10,0x746052);rect(s,0,149,400,4,0x483f3c);rect(s,0,146,400,1,0x9a8164);
    for(int i=0;i<60;i++){unsigned u=scatter(i+49);int x=u%390,y=139+(u>>10)%7;
        rect(s,x,y,2+(u>>18)%13,1,i%4?0x63554a:0x927b63);}
    windowJamb(s,0,15);windowJamb(s,385,15);
    for(int j=0;j<2;j++){int x=j?387:3;rect(s,x,88,9,13,0x363b3b);
        rect(s,x+1,89,7,10,0x697169);rect(s,x+3,90,3,1,0xaba58a);rect(s,x+3,96,2,1,0x4a504c);}
    /* The right casement is cracked open; the foreshortened sash reveals the
       thickness of the timber and the little brass latch on its stile. */
    for(int j=0;j<4;j++){
        linePx(s,398,35+j,374,47+j,j==0?0x9c866c:0x555a4e);
        linePx(s,374+j,48,374+j,127,j==0?0x91846b:0x47554d);
        linePx(s,374,127+j,396,141+j,j==0?0x92856d:0x52574d);
    }
    rect(s,375,97,3,6,0x524e43);rect(s,375,98,5,2,0xa99a72);
    rect(s,378,100,3,1,0x77795e);
    /* A creeper has grown through the lower hinge. Keep it behind the mobile. */
    static const ArtPoint vine[]={{5,135},{14,126},{19,116},{22,108},{24,95}};
    for(int i=1;i<5;i++)linePx(s,vine[i-1].x,vine[i-1].y,vine[i].x,vine[i].y,0x65765c);
    for(int k=0;k<4;k++){
        int bx=vine[k+1].x,by=vine[k+1].y,dir=(k&1)?-1:1;
        for(int j=0;j<9;j++){
            int w=j<4?j/2:(9-j)/2;
            rect(s,bx+dir*j,by-j/2-w,1,w+2,0x4c695a);
            if(j>1&&j<7)rect(s,bx+dir*j,by-j/2-1,1,1,0x829073);
        }
    }
    for(int j=0;j<3;j++){
        int x=(int[]){104,241,298}[j],w=(int[]){8,12,6}[j],y=142+j%2;
        ellipsePx(s,x,y,w,1,0x546766);rect(s,x-w+1,y-1,w/2,1,0x93988a);
    }
    /* Twine shoulders the weight on two ceiling pins; bundles wrap the wood. */
    braidedLine(s,90,32,48,60,0x857863,0xc2b28a);
    braidedLine(s,90,32,142,54,0x786d5b,0xb9ab86);
    braidedLine(s,282,32,239,48,0x887a64,0xbfb28f);
    braidedLine(s,282,32,348,48,0x786e5f,0xbdb092);
    static const ArtPoint spar[]={{25,64},{46,57},{78,56},{104,51},{138,51},{161,47},{190,46},{217,43},{245,44},{264,42},{294,45},{327,45},{346,46},{371,42}};
    for(unsigned i=1;i<sizeof(spar)/sizeof(spar[0]);i++)beamSegment(s,spar[i-1],spar[i],i==1||i>10?5:7);
    linePx(s,122,53,105,42,0x80684e);linePx(s,121,54,104,43,0x544539);
    linePx(s,105,42,101,42,0xae9470);linePx(s,296,48,311,55,0x6c5644);
    for(int i=0;i<20;i++){unsigned u=scatter(i+407);int x=161+u%62,y=46-(x-161)/21;
        rect(s,x,y,2+(u>>9)%5,1,0x728067);rect(s,x+1,y-1,2,1,0x8d9270);}
    for(int i=0;i<5;i++){
        int x=knots[i].x,y=knots[i].y;
        for(int j=-3;j<=3;j+=2){linePx(s,x+j,y-3,x+j+2,y+3,0x514e44);
            rect(s,x+j,y-2,1,3,0xc2ad83);}
        ellipsePx(s,x+1,y+4,2,2,0x6c6251);rect(s,x,y+3,2,1,0xe0c6a0);
    }
}
static void chimeCord(Screen s,ArtPoint head,ArtPoint knot,int bow){
    int mx=(head.x+knot.x)/2+bow,my=(head.y+knot.y)/2;
    braidedLine(s,head.x,head.y,mx,my,0xa1997b,0xd7c39e);
    braidedLine(s,mx,my,knot.x,knot.y,0x979178,0xc2b797);
}
static void chimeBead(Screen s,int x,int y,int r,int clay,int light){
    ellipsePx(s,x,y,r,r,0x463c3d);ellipsePx(s,x,y-1,r-1,r-1,clay);rect(s,x-1,y-2,2,1,light);
}
static void rainPerformance(Screen s,const Panel *v){
    if(v->playing){
        rainClock=(rainClock+1)%1440;
        for(int i=0;i<9;i++){
            int a=(rainClock*2+i*13)%82,x=22+(scatter(i+81)%360)-a/9,y=47+a;
            linePx(s,x,y,x-1,y+3,0x445b61);
        }
    }
    for(int l=0;l<5;l++){
        MobilePiece *m=&chimeSwing[l];
        if(show.onsets&(1u<<l)){
            m->side=m->displacement>16?-1:m->displacement<-16?1:m->side>0?-1:1;
            m->velocity+=m->side*(l==2?32:40);
            m->clapper=m->side*(l==2?46:76);m->tipSpeed=-m->side*(l%2?33:26);m->strike=7;
        }else if(m->strike)m->strike--;
        spring(&m->displacement,&m->velocity,11,6,160);
        spring(&m->clapper,&m->tipSpeed,6,5,108);
        int shift=m->displacement/16,tilt=-m->displacement/36;
        ArtPoint a={knots[l].x+1,knots[l].y+5};
        int cx=a.x+shift,cy=a.y+dropCord[l]-abs(shift)/3;
        int topOffset=(int[]){20,15,26,17,14}[l];
        chimeCord(s,a,(ArtPoint){cx,cy-topOffset},-shift/5);
        chimeBead(s,cx,cy-topOffset-2,l==2?3:2,0x977758,0xe4c89a);
        if(l==1||l==3){
            int side=l==1?1:-1,d=m->clapper/12;
            int tx=cx+side*(l==1?18:18)+d,ty=cy+(l==1?10:12);
            chimeCord(s,(ArtPoint){a.x+side*4,a.y},(ArtPoint){tx,ty-8},d/3);
            tiltedArt(s,tx,ty,chimeMates[l==1?0:1],rainInk,tilt+side*d/2);
        }
        tiltedArt(s,cx,cy,chimeBodies[l],rainInk,tilt);
        int base=cy+(int[]){12,9,20,15,9}[l];
        int sway=m->clapper/10,qx=cx+sway;
        linePx(s,cx,base-2,qx,base+6,0xb4a383);
        chimeBead(s,qx,base+6,l==0||l==2?3:2,l==4?0xb36c55:0xd0a86b,0xf2d59d);
        if(l==4){
            int tagX=qx+m->clapper/15,tagY=base+11;
            linePx(s,qx,base+7,tagX,tagY+1,0xa99872);
            tiltedArt(s,tagX,tagY,tagSprite,rainInk,-tilt);
        }
        if(m->strike>=5){
            int hx=cx+(l==2?4:9)*m->side,hy=base-2;
            rect(s,hx,hy,2+(v->filterNow>60),1,0xf6dda6);
            if(v->resNow>50)rect(s,hx+1,hy-1,1,3,0xf7eac6);
        }
    }
}
static void rainThumbnail(Screen s,int x,int y){
    linePx(s,x+19,y+11,x+137,y+7,0xa88d69);linePx(s,x+19,y+12,x+137,y+8,0x735947);
    for(int i=0;i<3;i++){
        int cx=x+45+34*i,cy=y+28+(i==1?-2:1);
        chimeCord(s,(ArtPoint){cx-2,y+10},(ArtPoint){cx,cy-7},0);
        if(i==0)artSprite(s,cx,cy,chimeMates[1],rainInk);
        else if(i==1)artSprite(s,cx,cy,chimeMates[0],rainInk);
        else {ellipsePx(s,cx,cy,4,9,0xb58a61);rect(s,cx-1,cy-6,1,9,0xddb98b);}
        chimeBead(s,cx,cy+10,2,0xba8a68,0xe3c294);
    }
}
