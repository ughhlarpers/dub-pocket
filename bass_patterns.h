#pragma once
#include "audio.h"

static const char *const bassNames[12]={
    "Detroit","Industrial","Dub","Minimal","Breaks","Garage",
    "House","Cumbia","Electro","Trance","Ambient","Jungle"
};

/* Bass templates, one bar per call. Each bar is 16 cells:
 * '.' rest; '1'..'8' plain note (scale degree, 1 root, 5 fifth, 8 octave);
 * 'a'..'h' short gated note, same degree order;
 * 'A'..'H' slide note, same degree order. Bars develop: statement,
 * answer, lift, turnaround. */
static inline void bassPattern(Project *p,int pattern,int bar){
    static const char *const line[12][4]={
        {"1..5" "1..8" "1..5" "1...","1..5" "1..8" "1..5" "A...",
         "1..5" "1..8" "a..b" "1...","1..5" "A..8" "1..5" "c..."},
        {"a.a." "a.a." "a.a." "a.b.","a.a." "a.a." "a.b." "a.c.",
         "a.a." "a.a." "e.a." "a.a.","a.a." "b.a." "a.a." "a.B."},
        {"1..." "..5." "..1." "....","1..." "..5." "..E1" "....",
         "...." "..1." "...." "5...","1..." "..4." "..A." ".1.."},
        {"a..." "...." "a..." "a...","a..." "...." "a..a" ".a..",
         "a..." "a..." "a..." "a...","a..." "...." "a..." "b..."},
        {"1..." "..a1" "...5" "..8.","1..." "..a1" "...5" "..b.",
         "1..5" "..1." "..a5" "..8.","1..." "..a1" "...5" "..A."},
        {"1..1" "a..." "5..." "1...","1..1" "a..." "5..F" "1...",
         "1..1" "a..." "5..." "1..b","1..1" "a..." "E..." "G..."},
        {"1..a" "1..a" "1..a" "1..a","1..a" "1..a" "5..a" "1..a",
         "1..a" "1..a" "5..a" "5..a","1..a" "1..a" "5..a" "1..C"},
        {"1..5" "..1." "1..5" "..1.","1..5" "..1." "1..5" "..b.",
         "1..5" "..1." "4..5" "..1.","1..5" "..1." "4..5" "..A."},
        {"1..." "1.5." "1..." "8...","1..." "1.5." "1..." "F...",
         "a..a" "1.5." "a..a" "8...","1..." "1.5." "1..." "H..."},
        {"..1." "..1." "..1." "..1.","..1." "..1." "..5." "..1.",
         "..1." "..1." "..5." "..5.","..1." "..1." "..5." "..H"},
        {"1..." "...." "...." "....","1..." "...." "5..." "....",
         "...." "...." "1..." "...5","1..." "...." "8..." "5..."},
        {"a..a" "..a1" "..a." "..b.","a..a" "..a1" "..a." "..C.",
         "a.a." "..a1" "a..b" "....","a..a" "..a1" "a.a." "..D."}
    };
    static const uint8_t baseVelocity[12]={
        96,100,92,82,94,90,96,92,96,98,70,94
    };
    if(!p||pattern<0||pattern>=12||bar<0||bar>=4)return;
    if(p->lock&4)return; /* Bass lane locked. */
    int slot=p->activePattern;
    uint16_t pinned=p->composer[slot].pinned[bar][2];
    for(int step=0;step<16;step++){
        uint16_t bit=(uint16_t)(1u<<step);
        if(pinned&bit)continue;
        int at=16*bar+step;
        char code=line[pattern][bar][step];
        p->grid[bar][2]&=(uint16_t)~bit;
        p->accent[bar][2]&=(uint16_t)~bit;
        p->chop[2][at]=0;
        p->shape[slot][2][at]=(StepShape){0};
        p->bass[at]=0;
        p->bassStyle[slot][at]=0;
        if(code=='.')continue;
        int slide=code>='A'&&code<='H';
        int gated=code>='a'&&code<='h';
        int degree=slide?code-'A'+1:gated?code-'a'+1:code-'1'+1;
        if(degree<1||degree>8)continue; /* Keep inside the scale. */
        p->grid[bar][2]|=bit;
        p->bass[at]=(uint8_t)degree;
        p->bassStyle[slot][at]=(uint8_t)(slide?2:gated?1:0);
        int velocity=baseVelocity[pattern]+(5*step+3*bar+2*pattern)%9-4;
        if(velocity<1)velocity=1;
        if(velocity>120)velocity=120;
        p->shape[slot][2][at].velocity=(uint8_t)velocity;
        if(step==0)p->accent[bar][2]|=bit;
    }
}
