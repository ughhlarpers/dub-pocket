#pragma once
#include "audio.h"

static const char *const grooveNames[12]={
    "Detroit","Industrial","Dub","Minimal","Breaks","Garage",
    "House","Cumbia","Electro","Trance","Ambient","Jungle"
};

static inline void groovePattern(Project*p,int pattern,int bar){
    /* Four groups of four steps. Dots are rests; 1..6 select percussion.
     * Uppercase A..F select the same sounds with an accent. Lane 0 uses 1/A. */
    static const char *const rhythm[12][2]={
        {"A..." "1..." "A..." "1...", "..1." "D.23" "..1." "D.21"},
        {"A..1" "..1." "A..1" "..1.", ".1.3" "E1.2" ".3.1" "E1.2"},
        {"A..." "...." "..1." "....", "..1." "C.2." "..1." "C.21"},
        {"A..." "...." "1..." "..1.", "...3" "..1." "...3" ".1.2"},
        {"A..." "..1." "..1." "..1.", "..1." "E..5" "1.E." "E.15"},
        {"A..." "...1" "..1." "....", "..11" "E.21" "..13" "E.21"},
        {"A..." "1..." "A..." "1...", "1.2." "D121" "1.2." "D121"},
        {"A..." "1..." "A..." "1...", "1313" "C131" "1313" "C131"},
        {"A..1" "..1." "..1." ".1..", "..1." "E.13" "1.1." "E.13"},
        {"A..." "1..." "A..." "1...", "6.2." "D.2." "6.2." "D.2."},
        {"1..." "...." "..1." "....", "...." "..6." "...3" "..2."},
        {"A..1" "...1" "..1." "....", "1.1." "E115" "51E1" "E551"}
    };
    static const uint8_t baseVelocity[12][2]={
        {100,76},{108,84},{88,66},{86,58},{102,80},{96,72},
        {104,78},{90,70},{106,82},{108,80},{58,48},{102,82}
    };
    if(!p||pattern<0||pattern>=12||bar<0||bar>=4)return;
    int slot=p->activePattern;
    for(int lane=0;lane<2;lane++){
        if(p->lock&(1u<<lane))continue;
        uint16_t pinned=p->composer[slot].pinned[bar][lane];
        for(int step=0;step<16;step++){
            uint16_t bit=(uint16_t)(1u<<step);
            if(pinned&bit)continue;
            int at=16*bar+step;
            char code=rhythm[pattern][lane][step];
            int accented=code>='A'&&code<='F';
            int hit=code!='.';
            p->grid[bar][lane]&=(uint16_t)~bit;
            p->accent[bar][lane]&=(uint16_t)~bit;
            p->chop[lane][at]=0;
            p->shape[slot][lane][at]=(StepShape){0};
            if(lane==1)p->percHit[slot][at]=0;
            if(!hit)continue;
            p->grid[bar][lane]|=bit;
            if(accented)p->accent[bar][lane]|=bit;
            int velocity=baseVelocity[pattern][lane]+(int)((5*step+3*pattern+2*lane)%9)-4;
            if(accented)velocity+=14;
            if(velocity>120)velocity=120;
            p->shape[slot][lane][at].velocity=(uint8_t)velocity;
            if(lane==1)p->percHit[slot][at]=(uint8_t)(accented?code-'A'+1:code-'0');
        }
    }
}
