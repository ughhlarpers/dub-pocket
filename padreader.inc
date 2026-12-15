// Read the stored source directly. A note controls pitch while the scan
// moves independently. Three staggered windows overlap at steady state.
static void padStart(Engine *e,const Project *p,int step,int degree,float gain){
    Sample s=e->own[3];
    int note=degree?scaleSemitone(degree-1):0;
    if(e->noteEvent){e->noteEvent(e->noteContext,3,60+note,90);return;}
    if(s.frames<256)return;
    for(int i=0;i<24;i++){
        Voice *v=&e->voice[i];
        if(v->pad.left>0&&v->pad.left>SR/6)v->pad.left=SR/6;
    }
    Voice *v=start(e,step<0?5:3,s,1,gain);
    v->mixLane=3;
    struct PadReader *r=&v->pad;
    int part=step<0?0:p->cuts[p->activePattern][step];
    r->cursor=(part?part-1:0)*(s.frames/16.f);
    r->left=SR*240/p->bpm+SR/3;
    r->ratio=exp2f(note/12.f)*s.rate/SR;
    r->seed=(unsigned)(step+9)*2654435761u;
}
static void padRead(Voice *v,const struct Texture *t,float *left,float *right){
    struct PadReader *r=&v->pad;
    const Sample *s=&v->sample;
    if(--r->clock<=0){
        struct PadHead *h=&r->head[r->next];
        r->seed=1664525u*r->seed+1013904223u;
        h->length=1900+72*t->size;h->age=0;h->inv=1.f/h->length;
        float spread=((int)(r->seed>>16)-32768)*(1.f/32768);
        h->pos=r->cursor+spread*t->scatter*.0035f*s->frames;
        if(h->pos<0)h->pos+=s->frames;
        if(h->pos>=s->frames)h->pos-=s->frames;
        h->rate=r->ratio*(1+spread*.006f);
        h->pan=((r->seed>>9)&255)*.004f-.51f;
        r->cursor+=h->length*.048f;
        while(r->cursor>=s->frames)r->cursor-=s->frames;
        r->next=(r->next+1)%4;r->clock=h->length/3;
    }
    float l=0,rr=0;
    for(int j=0;j<4;j++){
        struct PadHead *h=&r->head[j];
        if(h->age>=h->length)continue;
        int at=(int)h->pos,to=at+1==s->frames?0:at+1;
        float f=h->pos-at,a=h->age++*h->inv,w=4*a*(1-a);
        int c=s->channels;
        const int16_t *u=s->pcm+at*c,*z=s->pcm+to*c;
        l+=(u[0]+f*(z[0]-u[0]))*w*w*(1-h->pan);
        rr+=(u[c-1]+f*(z[c-1]-u[c-1]))*w*w*(1+h->pan);
        h->pos+=h->rate;if(h->pos>=s->frames)h->pos-=s->frames;
    }
    r->env+=.00045f*(1-r->env);
    float level=.69f*r->env*fminf(1,r->left*(6.f/SR));
    *left=l*level;*right=rr*level;
    if(!--r->left)v->fade=0;
}
