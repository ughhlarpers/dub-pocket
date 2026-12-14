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
static void rail(Screen s,int x,int y,int w){
    /* A cutaway spring bed, in isometric projection. */
    for(int i=0;i<7;i++)rect(s,x+7-i,y+i,w,1,paint[i==0?6:i==6?5:3]);
    rect(s,x,y+7,w,3,paint[1]);rect(s,x+1,y+7,w-2,1,paint[7]);
    rect(s,x+2,y+10,w-3,3,paint[2]);
    for(int i=3;i<w-2;i+=5)rect(s,x+i,y+10,2,1,paint[4]);
    linePx(s,x+w-1,y+7,x+w+6,y,paint[4]);
    rect(s,x+5,y+13,3,7,paint[4]);rect(s,x+w-8,y+13,3,7,paint[3]);
}
static const int seats[5]={53,121,196,269,342},radii[5]={12,8,15,10,7};
static void arcadeBackdrop(Screen s){
    for(int i=0;i<9;i++)rect(s,0,THEATRE_Y+i*11,400,11,paint[i<4?0:i<7?1:2]);
    /* Recessed cabinet windows and suspended filaments. */
    for(int i=0;i<5;i++){
        int x=seats[i],rim=x-25;
        linePx(s,rim,47,rim+5,42,paint[3]);rect(s,rim+6,42,42,1,paint[3]);
        linePx(s,rim+48,42,rim+53,47,paint[3]);rect(s,rim,48,1,48,paint[2]);
        rect(s,rim+53,48,1,48,paint[2]);rect(s,rim+6,45,15,1,paint[4]);
        for(int k=0;k<5;k++){rect(s,x-20,60+k*7,2+k%2,1,paint[3]);rect(s,x+20,60+k*7,2,1,paint[2]);}
        for(int k=0;k<7;k++)rect(s,x-10+k*3,50,1,2,paint[k<2?5:2]);
    }
    for(int i=0;i<26;i++){unsigned u=scatter(i+9);int x=u%399,y=53+(u>>9)%47;rect(s,x,y,1,1,paint[3]);}
    /* The fan of perspective lines converges below the brushed background. */
    rect(s,0,118,400,35,paint[1]);rect(s,0,118,400,1,paint[3]);
    for(int i=-12;i<=12;i++)linePx(s,200+i*22,119,200+i*36,152,paint[2]);
    for(int y=120,step=3;y<153;y+=step,step+=2)rect(s,0,y,400,1,paint[2]);
    for(int i=0;i<5;i++)rail(s,seats[i]-23,119,44);
    for(int i=0;i<18;i++){int x=8+i*22;rect(s,x,146,8,1,paint[i%4?3:9]);}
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
/* Each blossom is built from five folded sepals and a lit throat. */
static void bloom(Screen s,int x,int y,int scale,int open){
    static const char *rows[]={
        "  345    665   "," 34455  67765  "," 34565 677765  ","  3456567765   ",
        "  345667765  55","   456777655675","234456788667765"," 3456788867765 ",
        "  45678667765  ","   567868765   ","    6578875    ","    566875     ",
        "     65765     ","      765      ","       5       "};
    static const unsigned char map[]={0,0,3,9,10,11,12,13,8};
    for(int j=0;j<15;j++)for(int i=0;i<15;i++){
        int v=rows[j][i]-'0';if(v<2)continue;
        int px=x+(i-7)*scale,py=y+(j-7)*scale;
        rect(s,px,py,scale,scale,paint[open||v!=8?map[v]:12]);
    }
}
static void gardenBackdrop(Screen s){
    for(int k=0;k<10;k++)rect(s,0,32+k*12,400,13,paint[k<3?0:k<6?1:2]);
    /* A low moon reflected in the basin below the branches. */
    ellipsePx(s,106,83,28,28,paint[2]);ellipsePx(s,105,82,26,26,paint[4]);
    for(int i=0;i<18;i++){int y=61+(int)(scatter(i+55)%44),x=94+(int)(scatter(i+77)%18);
        rect(s,x,y,3+i%5,1,paint[i%3?5:3]);}
    for(int x=0;x<400;x+=3){
        unsigned u=scatter((unsigned)x/3);int rise=(int)(u%6);
        int hills=8+abs((x+44)%146-73)/5+abs((x+20)%76-38)/4;
        rect(s,x,136-hills-rise,3,hills+rise,paint[2]);rect(s,x,135-hills-rise,3,1,paint[3]);
    }
    rect(s,0,132,400,21,paint[1]);rect(s,0,133,400,1,paint[3]);
    for(int i=0;i<53;i++){
        unsigned u=scatter(i+14);int x=u%395,y=135+(u>>11)%16;
        rect(s,x,y,2+(u>>17)%15,1,paint[x>72&&x<132?5:3]);
    }
    for(int i=0;i<46;i++){unsigned u=scatter(i+90);int x=u%398,y=36+(u>>10)%60;
        if((x-106)*(x-106)+(y-83)*(y-83)>800)rect(s,x,y,1,1,paint[3+(i%3==0)]);}
    glint(s,51,57,paint[5]);glint(s,175,68,paint[4]);glint(s,255,46,paint[5]);
    sprig(s,400,40,338,54,5,3);sprig(s,339,54,285,81,4,4);
    sprig(s,285,81,233,86,3,4);sprig(s,233,86,195,79,2,4);sprig(s,195,79,174,83,1,4);
    sprig(s,334,58,316,79,2,4);sprig(s,316,79,313,97,2,4);
    sprig(s,280,83,264,100,2,4);sprig(s,235,85,222,102,1,4);
    sprig(s,365,50,340,38,2,3);leaf(s,323,65,-1,-1,17);leaf(s,313,78,1,-1,24);
    leaf(s,286,80,-1,-1,22);leaf(s,226,86,-1,-1,16);leaf(s,190,80,-1,-1,13);
    leaf(s,353,52,1,1,25);leaf(s,262,98,1,-1,17);
    bloom(s,177,84,1,1);bloom(s,224,101,2,1);bloom(s,266,99,1,1);
    bloom(s,314,97,2,1);bloom(s,342,56,1,1);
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
typedef struct {int x,y,vx,vy,age,kind;} Petal;
typedef struct {
    int position[5],speed[5],lastFlash[5],cursor,tick;
    Petal falling[16];
} Theatre;
static Theatre show;
static void animateTheatre(const Panel *v,int palette){
    for(int l=0;l<5;l++){
        int flash=v->flash[l],hit=flash>show.lastFlash[l]||(flash>=9&&flash==show.lastFlash[l]);
        show.lastFlash[l]=flash;
        if(hit){
            /* A regular kick completes an arc in roughly half a second.
               Fast hat retriggers light the ball without pinning it at the ceiling. */
            if(show.position[l]<64)show.speed[l]=123+3*flash+(l==2?13:0);
            else if(show.speed[l]>0)show.speed[l]+=5;
            if(palette==1||palette==2){
                Petal *p=&show.falling[show.cursor++%16];unsigned n=scatter(show.cursor);
                static const int budsX[]={177,224,266,314,342},budsY[]={88,109,105,106,61};
                p->x=(palette==1?budsX[l]:seats[l])*16;p->y=(palette==1?budsY[l]:127)*16;
                p->vx=(palette==1?-8:0)+(int)(n%11)-5;p->vy=palette==1?5+(int)(n%6):-8-(int)(n%14);
                p->kind=l;p->age=1;
            }
        }
        show.position[l]+=show.speed[l];show.speed[l]-=20;
        if(show.position[l]>16*60){show.position[l]=16*60;show.speed[l]=-6;}
        if(show.position[l]<=0){show.position[l]=0;show.speed[l]=show.speed[l]<-47?-show.speed[l]/3:0;}
    }
    for(int i=0;i<16;i++)if(show.falling[i].age){
        Petal *p=&show.falling[i];p->age++;p->x+=p->vx+((p->age/10+i)%2?3:-3);p->y+=p->vy;
        if(palette==1&&p->age%6==0&&p->vy<16)p->vy++;
        if(p->y>=149*16||p->y<36*16||p->age>=150)p->age=0;
    }
    if(v->playing)show.tick=(show.tick+1)%12000;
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
    if(palette==1||palette==2){
        for(int i=0;i<16;i++)if(show.falling[i].age){
            Petal *p=&show.falling[i];int x=p->x/16,y=p->y/16;
            if(palette==1){int lean=(p->age/8+i)%3-1;rect(s,x,y,3,2,paint[11]);rect(s,x+lean+1,y-1,2,2,paint[13]);}
            else {int r=2+p->kind%3;ellipsePx(s,x,y,r,r,paint[5]);ellipsePx(s,x,y,r-1,r-1,paint[2]);rect(s,x-1,y-r+1,2,1,paint[8]);}
        }
        for(int l=0;l<5;l++){
            if(palette==2){
                int x=seats[l],r=radii[l],y=104-show.position[l]/30;
                ellipsePx(s,x,y,r,r,paint[5]);ellipsePx(s,x,y-1,r-2,r-2,paint[1]);rect(s,x-r/2,y-r+2,r/2,2,paint[7]);
                rect(s,x+2,y+r-3,r/2,1,paint[9]);glint(s,x-r/2,y-r/2,paint[v->flash[l]?8:6]);
            }else if(v->flash[l]>1){
                int x=(int[]){177,224,266,314,342}[l],y=(int[]){84,101,99,97,56}[l];
                glint(s,x,y,paint[13]);
            }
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
        int x=seats[l],r=radii[l],height=show.position[l]/16,y=122-r-height;
        int shadow=r-height/8;if(shadow<3)shadow=3;
        ellipsePx(s,x+2,123,shadow,2,paint[1]);
        if(height>7){rect(s,x-1,y+r+3,1,4,paint[4]);rect(s,x+2,y+r+4,1,7,paint[3]);}
        marble(s,x,y,r,palette==3);
        if(v->flash[l]>=7)glint(s,x+r/2,y-r+1,paint[8]);
    }
}
