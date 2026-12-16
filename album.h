#pragma once
typedef int (*PreviewCancel)(void);
#include "songbook.h"
enum {ALBUM_DRAFTS=4,ALBUM_TRACKS=32};
typedef struct {char title[28];uint8_t count,slots[ALBUM_TRACKS];} AlbumPlan;
typedef struct {uint32_t revision;uint8_t active;AlbumPlan plan[ALBUM_DRAFTS];} AlbumBook;
typedef int (*AlbumProgress)(void *context,int track,int percent);
typedef int (*SpeechLoader)(const char *phrase,int speaker,int mode,Sample *out);
void initAlbums(AlbumBook *book);
int readAlbums(const char *dir,AlbumBook *book);
int saveAlbums(const char *dir,AlbumBook *book);
int addAlbumTrack(AlbumPlan *plan,int slot);
int moveAlbumTrack(AlbumPlan *plan,int from,int to);
int removeAlbumTrack(AlbumPlan *plan,int at);
int loadSongSounds(const char *dir,const Project *p,Sample own[5],SpeechLoader speech,char error[80]);
int loadSongSoundsCancellable(const char *dir,const Project *p,Sample own[5],SpeechLoader speech,PreviewCancel cancel,char error[80]);
int renderAlbum(const char *exports,const char *samples,const AlbumPlan *plan,Project *songs,
                SpeechLoader speech,AlbumProgress progress,void *context,
                char resultName[48],char message[80]);
