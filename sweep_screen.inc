static void sweepBottom(Screen s,const Panel *v){
    const char *names[]={"Filter","Jet","Gate","Crush"};
    const char *from[]={"Low pass","Slow","1/4","Full rate"};
    const char *to[]={"High pass","Fast","1/32","1/24 rate"};
    const char *axis[]={"Resonance","Feedback","Depth","Bit loss"};
    int m=v->sweepMode;
    for(int i=0;i<4;i++)button(s,i*80,23,80,32,names[i],m==i);
    rect(s,2,57,316,153,WELL);
    for(int i=0;i<17;i++)for(int j=0;j<9;j++){
        int x=10+299*i/16,y=66+134*j/8;
        rect(s,x,y,2,2,MID);
    }
    if(!m)rect(s,159,66,2,134,MID);
    if(m==2)for(int i=1;i<=3;i++)rect(s,10+75*i,66,1,134,MID);
    type(s,12,66,axis[m],MINT,1);type(s,12,194,from[m],TXT,1);
    type(s,308-6*(int)strlen(to[m]),194,to[m],TXT,1);
    if(!v->sweepPoints){
        rect(s,80,116,160,34,BG);type(s,91,122,"HOLD AND SLIDE",TXT,1);
        type(s,91,136,"LIFT TO RETURN TO DRY",AMB,1);
        return;
    }
    int x=v->sweepX[0],y=v->sweepY[0];
    char label[32];
    if(!m)snprintf(label,sizeof label,"%s %d   Q %d",x==50?"Dry":x<50?"LP":"HP",abs(x-50)*2,y);
    if(m==1)snprintf(label,sizeof label,"Speed %d   Depth %d",x,y);
    if(m==2)snprintf(label,sizeof label,"1/%d   Depth %d",4<<(x*4/101),y);
    if(m==3)snprintf(label,sizeof label,"%d BIT   %d HZ",15-y*10/100,SR/(1+x*23/100));
    type(s,308-6*(int)strlen(label),66,label,AMB,1);
    x=10+299*x/100;y=200-134*y/100;
    for(int j=0;j<4;j++){
        airArc(s,x,y,7+v->sweepY[0]/40,j*3,AMB);
    }
    for(int i=v->sweepPoints-1;i>0;i--){
        int a=10+299*v->sweepX[i]/100,b=200-134*v->sweepY[i]/100;
        int c=10+299*v->sweepX[i-1]/100,d=200-134*v->sweepY[i-1]/100;
        linePx(s,a,b,c,d,i>7?DIM:MINT);
        ellipsePx(s,a,b,i>6?1:2,i>6?1:2,i>7?DIM:MINT);
    }
    ellipsePx(s,x,y,4,4,TXT);
}
