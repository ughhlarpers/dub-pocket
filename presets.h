#ifndef PRESETS_H
#define PRESETS_H

/* Patch fields: on, wave, color, attack, decay, sweep. */
static const char *const toneName[2][12]={
    {"Garage","Dub Sub","Acid 303","House Org","Rave Saw","Bell Bass",
     "EP Bass","Slush Sub","Cumbia","Tech Pulse","Trance","Dub Acid"},
    {"Garage EP","Dub Chord","Acid Stab","Deep Pad","House Saw","Bell Keys",
     "Techno","Sub Chord","Cumbia Org","Slush Pad","Trance Saw","Dub Bell"}
};

static const Patch tonePatch[2][12]={
    {
        {1,1,64,1,20,38}, {1,4,28,4,48,10}, {1,5,70,0,17,92},
        {1,2,42,1,24,26}, {1,3,72,1,22,66}, {1,0,52,0,31,76},
        {1,6,46,1,34,42}, {1,7,61,18,58,30}, {1,4,52,0,14,28},
        {1,1,82,0,11,62}, {1,3,58,3,38,70}, {1,5,36,2,29,84}
    },
    {
        {1,6,62,1,26,52}, {1,2,38,3,45,24}, {1,5,78,0,13,96},
        {1,7,54,42,78,18}, {1,3,66,2,31,64}, {1,0,58,0,39,82},
        {1,1,74,0,12,58}, {1,4,32,8,52,12}, {1,2,68,0,16,36},
        {1,7,82,64,96,46}, {1,3,88,12,56,90}, {1,0,44,2,28,68}
    }
};

static inline int toneIndex(int lane,const Patch *p){
    int i;
    if(!p||p->on!=1||lane<0||lane>1)return -1;
    for(i=0;i<12;i++){
        const Patch *t=&tonePatch[lane][i];
        if(p->on==t->on&&p->wave==t->wave&&p->color==t->color&&
           p->attack==t->attack&&p->decay==t->decay&&p->sweep==t->sweep)
            return i;
    }
    return -1;
}

#endif
