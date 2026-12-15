// Half-rate room history. Two crossfaded backwards windows and four overlapping
// grains read the same audio. No return path into feedback or the frozen tank.
static float filmTap(const VideoRun *r,unsigned delay){
    if(delay>=r->age)return 0;
    return r->ring[((r->time>>1)-delay)&32767]*(1.f/16384);
}
static void filmRoom(VideoRun *r,const Video *v,float input,float fx[2]){
    if(!v->on&&!r->active)return;
    r->dc+=.017f*(input-r->dc);
    r->pre+=.52f*(input-r->dc-r->pre);
    r->pre2+=.52f*(r->pre-r->pre2);
    if(!(r->time&1)){
        int alive=v->on;
        for(int i=0;i<5;i++){
            float wanted=v->on?.01f*v->amount[i]:0;
            r->level[i]+=.002f*(wanted-r->level[i]);
            if(r->level[i]>.00005f)alive=1;
            else if(!wanted)r->level[i]=0;
        }
        r->active=alive;
        if(!alive){
            // Invalidate history in constant time. Never replay the previous take.
            r->age=r->time=r->seed=0;r->dc=r->pre=r->pre2=r->gate=0;
            for(int j=0;j<4;j++)r->grain[j].speed=0;
            for(int j=0;j<2;j++)r->smooth[j]=r->wet[j]=r->tint[j]=0;
            return;
        }
        unsigned at=r->time>>1;
        r->ring[at&32767]=(int16_t)(16384*fmaxf(-1.99f,fminf(1.99f,r->pre2)));
        if(r->age<32768)r->age++;
        float left=0,right=0;
        if(r->level[0]){
            // Reading two samples farther behind per tick reverses at original pitch.
            unsigned i=at&8191,j=(i+4096)&8191;
            float x=(i&4095)*(1.f/4096);
            float w=x*x*(3-2*x);if(i>=4096)w=1-w;
            float a=w*filmTap(r,24+2*i),b=(1-w)*filmTap(r,24+2*j);
            float pan=.51f*r->level[3]*headSin(at*63189u);
            left=r->level[0]*1.36f*(a*(1+pan)+b*(1-pan));
            right=r->level[0]*1.36f*(a*(1-pan)+b*(1+pan));
        }
        // Live overload guard. Fade out alternate grains over 125 ms. Always
        // advance their clocks so recovery never reads a stale position.
        if(r->guard&&r->thinning<1)r->thinning+=1.f/2048;
        if(!r->guard&&r->thinning>0)r->thinning-=1.f/2048;
        if(r->level[1]){
            for(int k=0;k<4;k++){
                unsigned phase=(at+1024*k)&4095;
                if(!phase){
                    unsigned s=r->seed=airHash(r->seed+513241u);
                    // Delay increments in Q16. Rates include a half-speed octave
                    // and slightly detuned forward and reverse fragments.
                    r->grain[k].at=(1024+(s&16383))<<16;
                    r->grain[k].speed=((unsigned[]){32768,131072,639,98304})[k];
                    r->grain[k].pan=((s>>17)-16384.f)*(1.f/16384);
                }
                if(!r->grain[k].speed)continue;
                if((k&1)&&r->thinning==1){
                    r->grain[k].at+=r->grain[k].speed;continue;
                }
                unsigned pos=r->grain[k].at,ix=pos>>16;
                float a=filmTap(r,ix),b=filmTap(r,ix+1);
                float u=1-fabsf(phase*(1.f/2048)-1);
                float amp=(a+(b-a)*((pos&65535)*(1.f/65536)))*u*u*(3-2*u);
                if(r->thinning)amp*=k&1?1-r->thinning:1+.38f*r->thinning;
                float pan=r->grain[k].pan*(.22f+.7f*r->level[3]);
                left+=amp*(1-pan)*r->level[1];
                right+=amp*(1+pan)*r->level[1];
                r->grain[k].at+=r->grain[k].speed;
            }
        }else for(int k=0;k<4;k++)r->grain[k].speed=0;
        r->wet[0]=left;r->wet[1]=right;
    }
    r->time++;
    for(int ch=0;ch<2;ch++){
        r->smooth[ch]+=.43f*(r->wet[ch]-r->smooth[ch]);
        fx[ch]+=r->smooth[ch];
    }
}
// Drive before the final EQ/limiter. Hiss and tracking loss follow the music
// so that muting or ending a take still returns to silence.
static void filmPrint(VideoRun *r,const float src[2],float out[2]){
    float drive=r->level[2],wear=r->level[4];
    float jitter=0,dip=0;
    if(wear){
        float peak=fabsf(src[0])+fabsf(src[1]);
        r->gate+=(peak-r->gate)*(peak>r->gate?.005f:.00025f);
        unsigned bits=r->time*747796405u+2891336453u;
        bits^=bits>>16;bits*=2246822519u;
        jitter=((bits>>16)-32768.f)*(.00000016f*wear)*fminf(1,5*r->gate);
        float u=fmaxf(0,10.f*headSin(r->time*18937u)-9.f);
        dip=.25f*wear*u*u;
    }
    for(int ch=0;ch<2;ch++){
        float x=src[ch];
        if(drive){
            float color=x*(1+.65f*drive)/(1+2.55f*drive*fabsf(x));
            x+=drive*(color-x);
        }
        r->tint[ch]+=.28f*(x-r->tint[ch]);
        x+=(.4f*drive+.53f*wear)*(r->tint[ch]-x);
        out[ch]=x*(1-dip)+(ch?-.63f:1.f)*jitter;
    }
    // Linked soft knee for coincident wet peaks, even with the master bypassed.
    if(r->level[0]||r->level[1]||drive||wear){
        float peak=fmaxf(fabsf(out[0]),fabsf(out[1]));
        if(peak>1.05f){
            float over=peak-1.05f;
            float scale=(1.05f+over/(1+2*over))/peak;
            out[0]*=scale;out[1]*=scale;
        }
    }
}
