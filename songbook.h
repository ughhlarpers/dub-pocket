#pragma once
#include "audio.h"
enum {SONG_SLOTS=32,SONG_PAGE_SIZE=8,QUICK_STARTS=8};
extern const char *const quickNames[QUICK_STARTS];
extern const char *const quickDescriptions[QUICK_STARTS];
void quickStart(Project *p,int style);
void arrangeFamily(Project *p);
void freshPressing(Project *p,uint32_t seed);
extern const char *const styles[10],*const styleTip[10];
void styleStart(Project *p,int style);
