#pragma once
#include "audio.h"

typedef struct {
    FILE *file;
    char final[320],partial[328];
} WaveOutput;
typedef struct {
    WaveOutput wav;
    int frames;
    char name[48];
} TakeFile;

int openTakeFile(TakeFile *take,const char *dir,const char *title,int bpm);
int resumeTakeFile(TakeFile *take);
int appendTakeFile(TakeFile *take,const int16_t *pcm,int frames);
int commitTakeFile(TakeFile *take);
void closeTakeFile(TakeFile *take);
int recoverTakeFile(const char *dir,const char *partial,char name[48]);
