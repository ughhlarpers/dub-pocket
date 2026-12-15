// The room becomes a lossless four-line network at full hold. The normalized
// Hadamard transform preserves energy. Keep the pitch shifter outside that loop.
static void bloom(Engine *e,const Master *m,int shimmer,int pattern,float excite,float a,float b,float c,float fx[2]){
    MasterRun *r=&e->output;
    int hold=e->playing&&(m->freeze&(1<<pattern));
    if(r->warm<8192)r->warm++;
    r->hold+=hold&&r->warm>=8192?1.f/1024:-1.f/4096;
    r->hold=fminf(1,fmaxf(0,r->hold));
    r->shine+=.001f*(.01f*shimmer-r->shine);
    float d=r->tank[r->tap],amount=r->hold;
    if(amount>0){
        float input=excite*(1-amount);
        e->roomA[e->ra]=input+(1-amount)*.67f*b+amount*.5f*(a+b+c+d);
        e->roomB[e->rb]=input+(1-amount)*.63f*c+amount*.5f*(a-b+c-d);
        e->roomC[e->rc]=input-(1-amount)*.61f*a+amount*.5f*(a+b-c-d);
        r->tank[r->tap]=amount*.5f*(a-b-c+d);
        fx[0]+=amount*(.28f*a+.19f*d);
        fx[1]+=amount*(.28f*b-.19f*d);
    }else r->tank[r->tap]=0;
    if(++r->tap==1151)r->tap=0;
    if(r->shine<.0001f&&!shimmer)return;
    // Two overlapping 62 ms windows read the diffused return at double speed.
    float in=.31f*(a+b-c);
    r->high+=.019f*(in-r->high);
    r->pre+=.48f*(in-r->high-r->pre);
    r->pre2+=.48f*(r->pre-r->pre2);
    int i=r->pos;
    r->ring[i]=r->pre2;
    float t=1-fabsf(i/1024.f-1);
    float w=t*t*(3-2*t);
    float shifted=w*r->ring[(2*i)&2047]+(1-w)*r->ring[(2*i+1024)&2047];
    r->pos=(i+1)&2047;
    r->post+=.53f*(shifted-r->post);
    float halo=r->shine*r->post;
    float side=r->shine*.27f*r->ring[(2*i+617)&2047];
    fx[0]+=halo+side;fx[1]+=halo-side;
    e->roomA[e->ra]+=(1-amount)*.31f*halo;
}
static float dbGain(int db){
    static const float gain[]={.35481f,.39811f,.44668f,.50119f,.56234f,.63096f,.70795f,.79433f,.89125f,
        1,1.12202f,1.25893f,1.41254f,1.58489f,1.77828f,1.99526f,2.23872f,2.51189f,2.81838f};
    return gain[db+9];
}
// Linked gain keeps stereo placement still. Narrow the low end independently
// of the side control. The limiter attacks on the current sample, no lookahead.
static void finishMix(MasterRun *r,const Master *m,const float dry[2],int16_t *out){
    float goal[6]={dbGain(m->eq[0])-1,dbGain(m->eq[1])-1,dbGain(m->eq[2])-1,
                   .01f*m->width,dbGain(m->trim)-1,.01f*m->glue};
    for(int j=0;j<6;j++)r->params[j]+=.002f*(goal[j]-r->params[j]);
    float *g=r->params,y[2];
    for(int j=0;j<2;j++){
        r->bass[j]+=.029f*(dry[j]-r->bass[j]);
        r->treble[j]+=.48f*(dry[j]-r->treble[j]);
        y[j]=dry[j]+g[0]*r->bass[j]+g[1]*(r->treble[j]-r->bass[j])+g[2]*(dry[j]-r->treble[j]);
    }
    float lowSide=.5f*(1+g[0])*(r->bass[0]-r->bass[1]);
    float side=g[3]*(.5f*(y[0]-y[1])-lowSide)-.52f*lowSide;
    y[0]+=side;y[1]-=side;
    float peak=fmaxf(fabsf(y[0]),fabsf(y[1]));
    r->env+=(peak-r->env)*(peak>r->env?.0038f:.00019f);
    float squeeze=g[5]*fmaxf(0,r->env-.17f)*2.7f;
    float gain=(1+g[4])*(1+.33f*g[5])/(1+squeeze);
    float excess=fmaxf(0,peak*gain-1.24f);
    r->limiter=fmaxf(excess,r->limiter*.99968f);
    gain*=1.24f/(1.24f+r->limiter);
    r->reduction=1-1/((1+squeeze)*(1+r->limiter/1.24f));
    r->wet+=.002f*(m->on-r->wet);
    for(int j=0;j<2;j++)out[j]=pcm(dry[j]+r->wet*(gain*y[j]-dry[j]));
}
