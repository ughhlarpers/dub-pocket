// Eight timbres for the live synth. Brightness tables are built at startup.
// Pitch deviations use independent phase increments, never a second Voice.
static void stageTables(void){
    for(int k=0;k<=8;k++)for(int i=0;i<256;i++){
        float t=i*.0245436926f,b=k*.125f;
        float s=cycleSine[i],o=cycleSine[(i*2)&255],f=cycleSine[(i*3)&255];
        float h4=cycleSine[(i*4)&255],h5=cycleSine[(i*5)&255],h7=cycleSine[(i*7)&255];
        // Short scale electric, octave course, horn, wooden pipe.
        shapes[16][k][i]=.66f*s+.19f*o+b*(.28f*f-.19f*h4+.075f*h7);
        shapes[17][k][i]=.57f*s+.23f*o+.13f*f+b*(.13f*h4-.16f*h5+.09f*h7+.06f*sinf(9*t));
        shapes[18][k][i]=.67f*s+.14f*o+b*(.32f*o+.23f*f+.14f*h4+.09f*h5+.07f*h7);
        shapes[19][k][i]=.79f*s+b*(.22f*f-.11f*h5+.06f*h7);
        // Moving saw, formant crossfade, struck FM, wide stack.
        float saw=0;
        for(int n=2;n<=12;n++)saw+=cycleSine[(i*n)&255]/n;
        shapes[20][k][i]=.7f*s+b*.56f*saw;
        shapes[21][k][i]=.58f*s+.1f*o+(1-b)*(.28f*f+.15f*h4)+b*(.23f*h5+.14f*h7+.085f*sinf(8*t));
        shapes[22][k][i]=.69f*s+.15f*o+b*(.12f*h4+.09f*h7);
        shapes[23][k][i]=.63f*s+.08f*o+.52f*b*saw;
    }
    for(int w=16;w<24;w++)for(int k=0;k<9;k++)shapes[w][k][256]=shapes[w][k][0];
}
static void stagePatch(Patch *p,int lane,int wave){
    static const Patch preset[]={
        {1,16,64,1,34,76},{1,17,58,3,68,68},{1,18,72,26,74,76},{1,19,46,19,80,56},
        {1,20,64,4,70,54},{1,21,47,7,56,78},{1,22,61,0,81,69},{1,23,58,36,85,54}
    };
    *p=preset[wave-16];
    if(lane==2){
        p->attack=wave==16?1:3;p->decay=wave==16?26:47;
        if(wave==20||wave==23)p->color=51;
    }
}
static void stageStart(Voice *v,int w,int note,int stereo,float *time){
    static const float rate[]={3.11f,.44f,4.57f,5.24f,.39f,1.55f,.62f,.23f};
    static const float sustain[]={.85f,1.11f,1.48f,1.37f,1.12f,1.17f,1.61f,2.03f};
    v->modRate=256.f/SR*(rate[w-16]+.006f*(note%7));
    v->phase2=v->phase3=0;
    if(stereo){
        *time*=sustain[w-16];
        v->gain*=w==18||w==20?.94f:1.12f;
        if(w==23||w==20){v->phase2=(note*29)&255;v->phase3=(note*47)&255;}
    }
}
