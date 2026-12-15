static void slicePair(Screen s,int x,int y,const char *name,int active){
    button(s,x,y,160,33,name,0);
    type(s,x+8,y+13,"-",active?MINT:DIM,1);
    type(s,x+146,y+13,"+",active?MINT:DIM,1);
}
static int padEdited(SliceFX f){
    return f.reverse||f.pitch||f.attack||f.gate||f.filter||f.echo;
}
static void sliceScreen(Screen s,const Panel *v){
    char b[32];
    for(int j=0;j<16;j++){
        int x=40*(j%8),y=54+28*(j/8);
        SliceFX pad=v->p.sliceFX[j];
        snprintf(b,sizeof b,"%02d",j+1);
        button(s,x,y,40,28,b,v->cutPad==j+1);
        if(padEdited(pad))rect(s,x+4,y+4,5,3,pad.echo?AMB:DIM);
        if(v->remixLit==j+1)rect(s,x+6,y+22,28,3,AMB);
    }
    SliceFX f=v->p.sliceFX[v->cutPad>0?v->cutPad-1:0];
    button(s,0,110,80,34,"< Pads",0);
    button(s,80,110,80,34,f.reverse?"Reverse":"Forward",f.reverse);
    button(s,160,110,80,34,((const char*[]){"Echo off","Echo 1","Echo 2","Echo 3"})[f.echo],f.echo);
    snprintf(b,sizeof b,"Reset %02d",v->cutPad);button(s,240,110,80,34,b,0);
    snprintf(b,sizeof b,"Pitch %+d",f.pitch);slicePair(s,0,144,b,f.pitch);
    if(f.filter)snprintf(b,sizeof b,"%s %d",f.filter<0?"Low pass":"High pass",f.filter<0?-f.filter:f.filter);
    else strcpy(b,"Filter off");
    slicePair(s,160,144,b,f.filter);
    snprintf(b,sizeof b,"Attack %d ms",((int[]){1,8,20,45,90})[f.attack]);slicePair(s,0,177,b,f.attack);
    snprintf(b,sizeof b,"Gate %s",((const char*[]){"Full","75%","50%","25%","1/8"})[f.gate]);slicePair(s,160,177,b,f.gate);
}
static void textureScreen(Screen s,const Panel *v){
    const Project *p=&v->p;struct Texture t=p->texture;char b[40];
    for(int i=0;i<4;i++)button(s,80*i,23,80,31,((const char*[]){"Chords","Grains","Chops","Acid / AB"})[i],v->fxTab==i);
    if(v->fxTab==0){
        button(s,0,54,80,32,v->majorPad?"Major":"Minor",0);
        for(int i=0;i<5;i++)button(s,80+48*i,54,48,32,((const char*[]){"Triad","7th","9th","Sus4","6th"})[i],v->qualityPad==i);
        for(int i=0;i<7;i++){
            int x=(i*320+6)/7;
            moodLabel(b,p->key,moodCode(i,v->qualityPad,v->majorPad));
            button(s,x,86,((i+1)*320+6)/7-x,38,b,v->rootPad==i);
        }
        button(s,0,124,160,37,"Build 8 bars",0);button(s,160,124,80,37,"Draw",0);button(s,240,124,80,37,"Rhythm",0);
        for(int i=0;i<4;i++)button(s,i*80,161,80,50,((const char*[]){"Chord","Arp up","Arp down","Bounce"})[i],t.arp==i);
    }else if(v->fxTab==1){
        for(int i=0;i<3;i++){
            int y=54+i*34,a=((int[]){t.wet,t.size,t.scatter})[i];
            rect(s,1,y,318,33,WELL);type(s,6,y+12,((const char*[]){"Amount","Length","Scatter"})[i],TXT,1);
            rect(s,78,y+19,230,3,MID);rect(s,78,y+19,230*a/100,3,MINT);
            rect(s,77+230*a/100,y+14,3,13,TXT);
            snprintf(b,sizeof b,"%d",a);type(s,286,y+3,b,TXT,1);
            if(!i)for(int j=0;j<4;j++)if(v->grainDots[j])rect(s,78+(v->grainDots[j]*227/(1024+40*t.size))%228,y+4+3*j,4,2,AMB);
        }
        for(int i=0;i<4;i++)button(s,80*i,156,80,28,((const char*[]){"Unison","Oct up","Oct down","Fifth"})[i],t.shift==i);
        button(s,0,184,160,27,"Hold / Throw",v->punch);button(s,160,184,160,27,t.slices==2?"Hear pad":t.slices?"Hear slice":"Hear chord",0);
    }else if(v->fxTab==2){
        if(v->remix==2){sliceScreen(s,v);return;}
        if(v->remix){
            button(s,0,54,64,32,"< Steps",0);
            button(s,64,54,64,32,t.slices==3?"Smart":"Even",t.slices==3);
            button(s,128,54,64,32,v->remixWrite?"WRITE":"Jam",v->remixWrite);
            button(s,192,54,64,32,v->remixRate==2?"1/8":"1/16",0);
            button(s,256,54,64,32,"Edit >",1);
            for(int i=0;i<16;i++){
                int x=i%4*80,y=86+i/4*31;
                int hit=t.slices==3&&(v->attacks&(1u<<i));
                int hot=v->remixLit==i+1;
                snprintf(b,sizeof b,"%02d",i+1);
                button(s,x,y,80,31,b,hot);
                SliceFX f=p->sliceFX[i];
                if(padEdited(f))type(s,x+62,y+11,f.echo?"E":f.reverse?"R":f.pitch<0?"-":f.pitch?"+":"*",hot?BG:AMB,1);
                if(hit)rect(s,x+5,y+5,4,16,AMB);
                int len=v->cutLength[i];
                rect(s,x+9,y+24,len,2,hot?BG:DIM);
                if(v->remixPad==i+1)rect(s,x+2,y+1,76,3,AMB);
            }
            return;
        }
        button(s,0,54,64,32,"Load WAV",0);
        button(s,64,54,64,32,((const char*[]){"Off","Even","Pad","Smart"})[t.slices],t.slices);
        button(s,128,54,64,32,((const char*[]){"Normal","Reverse","Rotate","Swap"})[t.order],0);
        snprintf(b,sizeof b,"Bar %d >",v->fxBar+1);button(s,192,54,64,32,b,0);
        button(s,256,54,64,32,"Remix >",1);
        for(int i=0;i<16;i++){
            int x=i%8*40,at=16*v->fxBar+i;
            snprintf(b,sizeof b,"S%d",i+1);button(s,x,86+30*(i/8),40,30,b,v->cutPad==i+1);
            if(t.slices==3&&(v->attacks&(1u<<i)))rect(s,x+5,110+30*(i/8),30,2,AMB);
            int part=p->cuts[p->activePattern][at];
            if(part&&(p->grid[v->fxBar][3]&(1u<<i)))snprintf(b,sizeof b,"%d",part);else strcpy(b,"-");
            int y=146+33*(i/8);button(s,x,y,40,32,b,b[0]!='-');
            if(v->playing&&v->step==at)rect(s,x+2,y+27,36,3,AMB);
        }
    }else{
        for(int i=0;i<4;i++){
            button(s,i*80,54,80,44,((const char*[]){"Acid off","Offbeat","Skip","Drive"})[i],t.acid==i);
            snprintf(b,sizeof b,"Res %d",i);button(s,i*80,98,80,36,b,p->squelch==i);
        }
        for(int i=0;i<2;i++){
            button(s,i*160,134,160,38,i?"Save FX B":"Save FX A",0);
            button(s,i*160,172,160,39,i?"Recall B":"Recall A",p->stored&(1<<i));
        }
    }
}
