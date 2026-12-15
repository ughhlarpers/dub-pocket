#include "performance.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void checkPerformance(void) {
    static const char *const names[]={"3DS","3DS XL","New 3DS","2DS","New 3DS XL","New 2DS XL"};
    static const int fast[]={0,0,1,0,1,1};
    for(int i=0;i<6;i++){
        Performance p=detectProfile(i,0);
        assert(p.model==i&&p.fast==fast[i]);
        assert(!strcmp(modelName(i),names[i]));
        assert(queueDepth(&p)==(fast[i]?3:4));
    }
    Performance u=detectProfile(6,1);
    assert(u.model==-1&&u.fast==1&&queueDepth(&u)==3);
    assert(!detectProfile(-1,0).fast&&queueDepth(&(Performance){.fast=0})==4);
    assert(!strcmp(modelName(u.model),"Unknown")&&!strcmp(modelName(6),"Unknown"));
    Performance p=(Performance){0};
    assert(liteMode(&p)&&drawPeriod(&p,0)==3&&drawPeriod(&p,1)==2);
    p=detectProfile(2,0);
    assert(!liteMode(&p)&&drawPeriod(&p,0)==2&&drawPeriod(&p,1)==2);
    p.choice=1;
    assert(liteMode(&p));
    p=detectProfile(2,0);
    for(int i=0;i<15;i++)observeLoad(&p,82,0);
    assert(p.stage==0&&p.hot==15);
    observeLoad(&p,81,0); assert(p.stage==0&&p.hot==14);
    observeLoad(&p,82,0); observeLoad(&p,82,0);
    assert(p.stage==1&&p.hot==0&&drawPeriod(&p,0)==4);
    for(int i=0;i<16;i++)observeLoad(&p,82,0);
    assert(p.stage==2&&p.hot==0);
    for(int i=0;i<16;i++)observeLoad(&p,82,0);
    assert(p.stage==2&&p.hot==0&&drawPeriod(&p,0)==5&&drawPeriod(&p,1)==3);
    observeLoad(&p,64,0);
    for(int i=0;i<511;i++)observeLoad(&p,63,0);
    assert(p.stage==2&&p.cool==511);
    observeLoad(&p,64,0);
    assert(p.stage==2&&p.cool==0);
    for(int i=0;i<512;i++)observeLoad(&p,63,0);
    assert(p.stage==1&&p.cool==0&&p.hot==0);
    for(int i=0;i<512;i++)observeLoad(&p,63,0);
    assert(p.stage==0&&p.cool==0&&p.hot==0);
    p.stage=2;p.hot=3;p.cool=5;p.choice=0;
    cycleProfile(&p);
    assert(p.choice==1&&p.stage==0&&p.hot==0&&p.cool==0);
    cycleProfile(&p);
    assert(p.choice==2&&!liteMode(&p)&&drawPeriod(&p,0)==2);
    observeLoad(&p,82,1);
    assert(p.stage==0&&p.hot==0&&p.cool==0);
    for(int i=0;i<600;i++)observeLoad(&p,90,0);
    assert(p.stage==0&&p.hot==0&&p.cool==0);
    cycleProfile(&p);
    assert(p.choice==0&&p.stage==0&&p.hot==0&&p.cool==0);
    observeLoad(&p,12,1);assert(p.stage==1);
    observeLoad(&p,12,1);assert(p.stage==2);
    puts("PASS all six model profiles, APT fallback, queue, redraw, overload and recovery");
}
