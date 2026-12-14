#pragma once
#include "audio.h"
#define MIC_BINS 96
typedef struct {
    int16_t *pcm;
    int frames,first,last,recording,level;
    uint8_t peaks[MIC_BINS];
    char saved[48];
} MicClip;
// These calls run on the UI thread. The shared memory stays owned by MIC until stop.
int startMicrophone(MicClip *clip);
int updateMicrophone(MicClip *clip);
void stopMicrophone(MicClip *clip);
void closeMicrophone(MicClip *clip);
Sample trimmedMic(const MicClip *clip);
