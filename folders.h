#pragma once
#include "audio.h"
#ifdef _WIN32
#include <direct.h>
#define dpMkdir(path) _mkdir(path)
#define dpRmdir(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define dpMkdir(path) mkdir(path,0777)
#define dpRmdir(path) rmdir(path)
#endif
int reserveExportDir(const char *dir,const char *kind,const char *title,char name[48],char final[320],char partial[328]);
