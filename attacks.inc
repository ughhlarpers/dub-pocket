// One streaming pass on import, never on the audio thread. Compare short
// windows to a slower envelope. First differences bring out quieter hats.
void findAttacks(Sample *s){
    s->attacks=0;
    if(!s->pcm||s->frames<1024||s->rate<4000||s->frames>384000)return;
    int pos[16]={0},weight[16]={0},used=0;
    int win=s->rate/300,gap=s->frames/36;
    if(gap>s->rate/12)gap=s->rate/12;
    if(gap<win*2)gap=win*2;
    int slow=0,prev[2]={0},maxScore=0;
    for(int i=0;i+win<=s->frames;i+=win){
        int sum=0,peak=0,first=-1;
        for(int k=i;k<i+win;k++){
            int amp=0;
            for(int c=0;c<s->channels;c++){
                int x=s->pcm[k*s->channels+c],v=abs(x)+3*abs(x-prev[c]);
                prev[c]=x;if(v>amp)amp=v;
            }
            if(amp>peak)peak=amp;
            if(first<0&&amp>slow*2+96)first=k;
            sum+=amp;
        }
        int energy=(sum/win*3+peak)/4,score=energy-slow-slow/2;
        slow+=(energy-slow)/(energy>slow?4:9);
        if(first<0||score<150)continue;
        if(score>maxScore)maxScore=score;
        int at=first-win/2;if(at<0)at=0;
        if(s->frames-at<gap)continue;
        int j=used;
        if(used&&at-pos[used-1]<gap){
            j--;if(weight[j]>=score)continue;
            // Preserve the start of a rising transient.
            if(at-pos[j]<win*2)at=pos[j];
        }else if(used==16){
            int weak=0;
            for(int z=1;z<16;z++)if(weight[z]<weight[weak])weak=z;
            if(score<=weight[weak])continue;
            for(int z=weak;z<15;z++){pos[z]=pos[z+1];weight[z]=weight[z+1];}
            j=15;
        }else used++;
        pos[j]=at;weight[j]=score;
    }
    int n=0;
    for(int j=0;j<used;j++)if(weight[j]>=maxScore/12){
        pos[n]=pos[j];weight[n++]=weight[j];
    }
    if(n<2||s->frames-pos[0]<512)return;
    // Keep real hits in time order. Divide long tails for the extra pads.
    while(n<16){
        int best=0,len=0;
        for(int j=0;j<n;j++){
            int span=(j+1<n?pos[j+1]:s->frames)-pos[j];
            if(span>len){best=j;len=span;}
        }
        for(int j=n;j>best+1;j--){pos[j]=pos[j-1];weight[j]=weight[j-1];}
        pos[best+1]=pos[best]+len/2;weight[best+1]=0;n++;
    }
    for(int j=0;j<16;j++){
        s->start8[j]=pos[j]/8;
        if(weight[j])s->attacks|=1u<<j;
    }
}
