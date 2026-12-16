// Momentary FX pads share the existing delay and room. The return continues
// after release. No persistent changes to strip levels or regular send routing.
static int throwPoint(const Engine *e){
    return e->step<0?0:e->step*2+e->breathSub/2;
}
static uint8_t replaceSend(int old,const ThrowRun *t){
    return (uint8_t)(t->room?(old&15)|(t->amount<<4):(old&240)|t->amount);
}
int holdThrow(Engine *e,Project *p,int lane,int room,int amount,int write){
    ThrowRun *t=&e->toss;
    if((unsigned)lane>=6||(unsigned)room>1||(unsigned)write>1||amount<1||amount>15||
       (write&&!e->playing)||(lane==4&&!room&&p->lastEcho))return 0;
    t->owner=p->activePattern+1;t->lane=lane;t->room=room;t->amount=amount;t->writing=write;
    if(write){
        ThrowLoop *a=&p->throws[p->activePattern];
        a->on=1;
        uint8_t *b=&a->points[lane][throwPoint(e)];
        *b=replaceSend(*b,t);
    }
    return 1;
}
static void prepareThrows(Engine *e,Project *p,int n){
    ThrowRun *t=&e->toss;
    ThrowLoop *a=&p->throws[p->activePattern];
    if(t->owner!=p->activePattern+1||(t->writing&&!e->playing))t->owner=0;
    int replay=e->playing&&a->on;
    if(!replay&&!t->owner&&!t->mask)return;
    int pos=throwPoint(e);
    t->mask=0;
    for(int k=0;k<6;k++){
        int v=replay?a->points[k][pos]:0;
        if(t->owner&&k==t->lane){
            v=replaceSend(v,t);
            if(t->writing)a->points[k][pos]=(uint8_t)v;
        }
        if(k==4&&p->lastEcho)v&=240;
        t->value[k]=(uint8_t)v;
        if(v||t->gain[k][0]+t->gain[k][1]>.00001f)t->mask|=1u<<k;
        else t->gain[k][0]=t->gain[k][1]=0;
    }
    if(t->mask)memset(t->bus,0,n*sizeof t->bus[0]);
}
static inline void feedThrow(ThrowRun *t,int k,int i,float mono){
    int v=t->value[k];
    float *g=t->gain[k];
    g[0]+=.014f*((v&15)*(.98f/15)-g[0]);
    g[1]+=.014f*((v>>4)*(.86f/15)-g[1]);
    t->bus[i][0]+=mono*g[0];t->bus[i][1]+=mono*g[1];
}
