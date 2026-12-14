/* Original portable open-reel recorder. The tape winds between the hubs at
   constant linear speed, so the empty spindle rotates faster than the full one. */
#include "tape_pixels.inc"
static const int8_t tapeCircle[64][2]={
{64,0},{64,6},{63,12},{61,19},{59,24},{56,30},{53,36},{49,41},{45,45},{41,49},{36,53},{30,56},{24,59},{19,61},{12,63},{6,64},{0,64},{-6,64},{-12,63},{-19,61},{-24,59},{-30,56},{-36,53},{-41,49},{-45,45},{-49,41},{-53,36},{-56,30},{-59,24},{-61,19},{-63,12},{-64,6},{-64,0},{-64,-6},{-63,-12},{-61,-19},{-59,-24},{-56,-30},{-53,-36},{-49,-41},{-45,-45},{-41,-49},{-36,-53},{-30,-56},{-24,-59},{-19,-61},{-12,-63},{-6,-64},{0,-64},{6,-64},{12,-63},{19,-61},{24,-59},{30,-56},{36,-53},{41,-49},{45,-45},{49,-41},{53,-36},{56,-30},{59,-24},{61,-19},{63,-12},{64,-6}
};
static void tapePolygon(Screen s,const int pts[][2],int count,int inkColor){
    int min=pts[0][1],max=min;
    for(int j=1;j<count;j++){if(pts[j][1]<min)min=pts[j][1];if(pts[j][1]>max)max=pts[j][1];}
    for(int y=min;y<=max;y++){
        int left=2000,right=-2000;
        for(int j=0,k=count-1;j<count;k=j++){
            int a=pts[j][1],b=pts[k][1];
            if((a<=y&&y<b)||(b<=y&&y<a)){
                int x=pts[j][0]+(y-a)*(pts[k][0]-pts[j][0])/(b-a);
                if(x<left)left=x;
                if(x>right)right=x;
            }
        }
        if(right>=left)rect(s,left,y,right-left+1,1,inkColor);
    }
}
static void tapeBackground(Screen s){
    for(size_t i=0;i<sizeof(tapeSpans)/sizeof(tapeSpans[0]);i++){
        rect(s,tapeSpans[i].x,32+tapeSpans[i].y,1,tapeSpans[i].n,tapeInks[tapeSpans[i].ink]);
    }
    type(s,293,91,"FIELD 07",0x636253,1);
    type(s,264,69,"LO",0x857452,1);type(s,314,69,"HI",0x857452,1);
}
static void tapeReel(Screen s,int cx,int y,int radius,int phase,int side){
    static const int spoke[][2]={{5,-5},{11,-7},{21,-10},{26,-9},{28,-6},{25,-3},{18,-3},{11,0},{7,5}};
    ellipsePx(s,cx,y,radius,radius*9/10,0x473b41);
    ellipsePx(s,cx,y,radius-1,(radius-1)*9/10,0x765445);
    for(int k=12;k<radius-1;k+=2){
        for(int i=0;i<30;i++){
            int a=(i+5)&63,b=(i+6)&63;
            linePx(s,cx+k*tapeCircle[a][0]/64,y+k*tapeCircle[a][1]*9/640,
                     cx+k*tapeCircle[b][0]/64,y+k*tapeCircle[b][1]*9/640,k%4?0x67463e:0x865d49);
        }
        for(int i=2;i<=15;i++){
            int a=(i+33)&63,b=(i+34)&63;
            linePx(s,cx+k*tapeCircle[a][0]/64,y+k*tapeCircle[a][1]*9/640,
                     cx+k*tapeCircle[b][0]/64,y+k*tapeCircle[b][1]*9/640,0x9c775a);
        }
    }
    for(int j=0;j<8;j++){
        const int8_t *d=tapeCircle[(phase+8*j)&63];
        rect(s,cx+29*d[0]/64,y+26*d[1]/64,1,1,j==0?0xf4c488:0xb1b4a2);
    }
    static const int beige[]={0x504d49,0xc5bea2,0xeee0b9};
    static const int green[]={0x314b51,0x80a8a1,0xb8d0b8};
    const int *metal=side?green:beige;
    for(int k=0;k<3;k++){
        const int8_t *cs=tapeCircle[(phase+21*k)&63];
        int shape[9][2];
        for(int i=0;i<9;i++){
            shape[i][0]=cx+(spoke[i][0]*cs[0]-spoke[i][1]*cs[1])/64;
            shape[i][1]=y+2+(spoke[i][0]*cs[1]+spoke[i][1]*cs[0])*9/640;
        }
        tapePolygon(s,shape,9,metal[0]);
        for(int i=0;i<9;i++)shape[i][1]-=2;
        tapePolygon(s,shape,9,metal[1]);linePx(s,shape[1][0],shape[1][1],shape[3][0],shape[3][1],metal[2]);
        int x=cx+21*cs[0]/64,sy=y+21*cs[1]*9/640;
        rect(s,x,sy,2,1,metal[0]);
    }
    ellipsePx(s,cx,y,9,8,metal[0]);ellipsePx(s,cx,y-1,8,7,metal[1]);ellipsePx(s,cx,y-1,5,4,metal[2]);
    ellipsePx(s,cx,y,3,3,0x495751);rect(s,cx-1,y-2,2,1,0xe3d9bc);
}
static void tapeGuide(Screen s,int x,int y,int r){
    ellipsePx(s,x+1,y+1,r+1,r,0x455850);
    ellipsePx(s,x,y,r,r-1,0xbec1a6);ellipsePx(s,x,y,r-2,r-2,0x586f65);
    rect(s,x-1,y-2,2,1,0xece7cb);
}
static void tapePerformance(Screen s,const Panel *v){
    static int last=-1,angle[2],fill;
    static float needle[2];
    int moved=show.tick!=last;
    if(moved){
        last=show.tick;fill=show.tick%2400;
        int fraction=fill<=1200?fill:2400-fill;
        int dir=fill<1200?1:-1;
        for(int i=0;i<2;i++){
            int amount=i?fraction:1200-fraction;
            int radius=(int)sqrtf(121.f+amount*620.f/1200);
            angle[i]=(angle[i]+dir*(1600/radius)+16384)&16383;
        }
    }
    char footage[6];snprintf(footage,sizeof footage,"%03d",(show.tick/12)%1000);
    for(int i=0;i<3;i++){char digit[2]={footage[i],0};type(s,126+8*i,69,digit,0xe0dbc1,1);}
    int fraction=fill<=1200?fill:2400-fill;
    int left=(int)sqrtf(121.f+(1200-fraction)*620.f/1200);
    int right=(int)sqrtf(121.f+fraction*620.f/1200);
    int bend=v->flash[0]/3;
    int y=80,guide=70+bend;
    /* Guides wrap oxide from the bottom of the left pack to the head and right pack. */
    linePx(s,85-left/2,y+left*8/10,guide-5,111+bend,0x644a41);
    linePx(s,guide-5,111+bend,guide,117+bend,0x493a35);
    linePx(s,guide,117+bend,108,121,0x66473e);linePx(s,108,121,167,121,0x4b3d39);
    linePx(s,167,121,209,112,0x624638);linePx(s,209,112,189+right/2,y+right*8/10,0x513d37);
    tapeReel(s,85,y,left,angle[0]>>8,0);tapeReel(s,189,y,right,angle[1]>>8,1);
    linePx(s,83,111,guide,111+bend,0xb9bba1);tapeGuide(s,guide,111+bend,5);tapeGuide(s,207,108,5);
    if(v->flash[1]){
        int x=164+(10-v->flash[1])*4;
        linePx(s,x,121-(x-167)*9/42,x+3,120-(x-167)*9/42,0xf1c98c);
    }
    /* Two independently damped meter movements; viewed through amber glass. */
    for(int i=0;i<2;i++){
        float pk=v->peak[i];if(pk>1)pk=1;if(pk<0)pk=0;
        float target=pk*11+v->flash[i?3:2]*.75f;
        if(target>17)target=17;
        if(moved||v->playing||v->flash[i?3:2]||needle[i]>.05f)needle[i]+=(target-needle[i])*(target>needle[i]?.65f:.17f);
        int a=(39+(int)needle[i])&63,x=274+51*i,cy=78;
        linePx(s,x,cy,x+20*tapeCircle[a][0]/64,cy+20*tapeCircle[a][1]/64,0x91483e);
        ellipsePx(s,x,cy,2,1,0x7b765e);
    }
    ellipsePx(s,339,118,2,2,v->flash[4]?0xffa377:0x875448);
}
static void tapeThumbnail(Screen s,int x,int y){
    rect(s,x+6,y+4,146,43,0x4a3637);
    rect(s,x+19,y+9,118,34,0x784f40);rect(s,x+22,y+11,111,29,0x91a396);
    for(int i=0;i<2;i++){
        int cx=x+40+35*i,cy=y+25;
        ellipsePx(s,cx,cy,13,11,0xc7c3a7);ellipsePx(s,cx,cy,11,9,0x674e41);
        for(int k=0;k<3;k++){
            const int8_t *a=tapeCircle[(9+i*5+21*k)&63];
            linePx(s,cx,cy,cx+11*a[0]/64,cy+10*a[1]/64,i?0x9fc2ae:0xe9d7ad);
        }
        ellipsePx(s,cx,cy,3,2,0x53695e);
    }
    rect(s,x+94,y+15,15,11,0xe9d6ab);rect(s,x+112,y+15,15,11,0xe9d6ab);
    linePx(s,x+102,y+24,x+98,y+18,0x916655);linePx(s,x+120,y+24,x+122,y+17,0x916655);
    for(int j=0;j<5;j++)rect(s,x+94+j*7,y+32,5,4,j<4?0xd6c7a6:0xb66d62);
}
