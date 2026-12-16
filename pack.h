#pragma once
#include "audio.h"
#include "album.h"
typedef struct {int count;char created[5][PATHLEN];} PackImport;
int writeSongPack(const char *exports,const char *samples,const Project *p,char name[48],char message[80]);
int loadSongPack(const char *folder,const char *samples,Project *p,PackImport *files,char message[80]);
int previewPack(const char *folder,Project *p,Sample own[5],SpeechLoader speech,char message[80]);
int previewPackCancellable(const char *folder,Project *p,Sample own[5],SpeechLoader speech,PreviewCancel cancel,char message[80]);
void undoPackImport(const char *samples,PackImport *files);
