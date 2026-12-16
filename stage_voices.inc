// Called from express(). The common tail updates phase and centers bass.
if(w==16){
    // Palm damping stops upper harmonics before the body. The initial fret
    // click is an inharmonic partial whose pitch drops as the string settles.
    float tap=env*hit*depth;
    d*=1.f+.023f*tap;
    a=waveAt(w,fminf(8,color*(.22f+.64f*env)+tap*2),v->phase);
    b=cycleAt(v->phase4)*tap*.32f*v->shadeMax;
    c=cycleAt(v->phase2)*.14f*(.4f+env);
    l=a+b+c;r=a+.72f*b+.49f*c;
    v->phase4=wrapped(v->phase4+d*(6.023f+.7f*env));
    v->phase2=wrapped(v->phase2+d*2.014f);
    v->strike*=.9984f;
}else if(w==17){
    // A second course, slightly sharp and one octave above the player.
    float pick=hit*env;
    a=waveAt(w,fminf(8,color*(.52f+.42f*v->releaseGain)+2*pick),v->phase);
    b=waveAt(w,color*.49f,v->phase2)*depth;
    c=cycleAt(v->phase3)*pick*.18f;
    l=.91f*a+.18f*b+c;r=.65f*a+.51f*b+.51f*c;
    v->phase2=wrapped(v->phase2+d*(2.004f+.004f*lfo));
    v->phase3=wrapped(v->phase3+d*4.063f);
    v->strike*=.99922f;
}else if(w==18){
    // Air pressure opens the upper harmonics as the lips find the pitch.
    d*=1.f+depth*(.0034f*lfo*(1-env)-.038f*env);
    float bright=fminf(8,color*(.97f-.76f*env*depth)+.82f*hit);
    a=waveAt(w,bright,v->phase);
    b=waveAt(w,bright*.76f,v->phase2);
    l=.81f*a+.23f*b;r=.58f*a+.51f*b;
    v->phase2=wrapped(v->phase2+d*1.005f);v->strike*=.99949f;
}else if(w==19){
    // Closed pipe with quiet breath and delayed vibrato.
    d*=1.f+.007f*depth*(1-env)*lfo;
    a=waveAt(w,color,v->phase);
    b=cycleAt(v->phase2)*(.038f+depth*.11f);
    c=cycleAt(v->phase3)*.09f*env*hit;
    l=a+b+c;r=a-.5f*b+c;
    v->phase2=wrapped(v->phase2+d*2.003f);
    v->phase3=wrapped(v->phase3+d*3.57f);v->strike*=.99951f;
}else if(w==20){
    // Moving saw pair around a stable mono fundamental.
    float spread=.002f+.029f*depth;
    a=cycleAt(v->phase);
    b=waveAt(w,color,v->phase2);c=waveAt(w,color,v->phase3);
    l=.47f*a+.39f*b+.11f*c;r=.47f*a+.11f*b+.39f*c;
    v->phase2=wrapped(v->phase2+d*(1+spread));
    v->phase3=wrapped(v->phase3+d*(1-.83f*spread));
}else if(w==21){
    // Articulation sweeps the resonant partials independently of pitch.
    float vowel=fminf(8,fmaxf(0,color+depth*(5*env+2.6f*lfo-1.4f)));
    a=waveAt(w,vowel,v->phase);
    b=waveAt(w,8-vowel,v->phase2);
    l=.91f*a+.14f*b;r=.68f*a+.39f*b;
    v->phase2=wrapped(v->phase2+d*1.003f);v->strike*=.99965f;
}else if(w==22){
    // Inharmonic attack recedes, leaving two slowly beating sine tones.
    float ring=depth*env*hit*v->shadeMax;
    a=waveAt(w,color*.64f,wrapped(v->phase+52*ring*cycleAt(v->phase2)));
    b=cycleAt(v->phase3)*.22f;
    c=cycleAt(v->phase4)*.23f*ring;
    l=.83f*a+b+c;r=.62f*a+1.78f*b-.32f*c;
    v->phase2=wrapped(v->phase2+d*2.71f);
    v->phase3=wrapped(v->phase3+d*1.0017f);
    v->phase4=wrapped(v->phase4+d*4.34f);v->strike*=.99964f;
}else{
    float wide=.001f+.013f*depth;
    a=waveAt(w,color,v->phase);
    b=waveAt(w,color,v->phase2);c=waveAt(w,color,v->phase3);
    l=.55f*a+.49f*b+.09f*c;r=.55f*a+.09f*b+.49f*c;
    v->phase2=wrapped(v->phase2+d*(1+wide+.002f*lfo));
    v->phase3=wrapped(v->phase3+d*(1-.89f*wide+.001f*lfo));
}
