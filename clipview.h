#pragma once
#include "audio.h"
enum {CLIP_COLUMNS=96};
typedef struct {
    uint8_t peak[CLIP_COLUMNS];
    int lastStart,lastEnd,hasGap;
} ClipView;
void analyzeClip(const Sample *sample,ClipView *view);
