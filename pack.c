#include "pack.h"
#include "folders.h"
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char *assignment(Project *p,int lane){return lane<4?p->file[lane]:p->vocalFile;}
static const char *const aliases[]={"Kick.wav","Perc.wav","Bass.wav","Chord.wav","Voice.wav"};
static int join(char path[512],const char *dir,const char *name){return snprintf(path,512,"%s/%s",dir,name)<512;}
static int availablePath(const char *path){
    struct stat st;if(!stat(path,&st))return 0;
    return errno==ENOENT?1:-1;
}
static int validWav(const char *path){
    Sample sample={0};if(!loadWav(path,&sample))return 0;
    free((void*)sample.pcm);return 1;
}
static int copyFile(const char *source,const char *target){
    if(availablePath(target)!=1)return 0;
    FILE *input=fopen(source,"rb");if(!input)return 0;
    FILE *output=fopen(target,"wb");int ok=output!=NULL;
    if(output){
        unsigned char block[8192];size_t n;
        while((n=fread(block,1,sizeof(block),input)))if(fwrite(block,1,n,output)!=n){ok=0;break;}
        if(ferror(input))ok=0;
        if(fclose(output))ok=0;
        if(!ok)remove(target);
    }
    fclose(input);return ok;
}
int writeSongPack(const char *exports,const char *samples,const Project *p,char name[48],char message[80]){
    char final[320],partial[328],audioDir[512],to[512];name[0]=0;
    strcpy(message,"Song pack failed / check SD space");
    if(!reserveExportDir(exports,"Song",p->songName,name,final,partial))return 0;
    Project packed=*p;int ok=join(audioDir,partial,"samples")&&dpMkdir(audioDir)==0;
    int copied[5]={0};packed.revision=1;
    for(int i=0;i<5&&ok;i++){
        char *file=assignment(&packed,i);if(!*file)continue;
        const char *src=i<4?p->file[i]:p->vocalFile;
        int duplicate=-1;
        for(int j=0;j<i;j++)if(!strcmp(src,j<4?p->file[j]:p->vocalFile)){duplicate=j;break;}
        if(duplicate>=0){snprintf(file,PATHLEN,"%s",aliases[duplicate]);continue;}
        char from[512];ok=join(from,samples,src)&&join(to,audioDir,aliases[i])&&validWav(from)&&copyFile(from,to);
        if(ok){copied[i]=1;snprintf(file,PATHLEN,"%s",aliases[i]);}
        else snprintf(message,80,"Pack could not include %.44s",src);
    }
    if(ok)ok=saveProject(partial,&packed)&&rename(partial,final)==0;
    if(ok){message[0]=0;return 1;}
    for(int i=0;i<5;i++)if(copied[i]&&join(to,audioDir,aliases[i]))remove(to);
    if(join(to,partial,"session0.dp"))remove(to);
    dpRmdir(audioDir);dpRmdir(partial);name[0]=0;return 0;
}
static int inspectFile(const char *path,uint32_t *hash){
    FILE *f=fopen(path,"rb");if(!f)return 0;
    uint32_t h=2166136261u;unsigned char block[8192];size_t n;
    while((n=fread(block,1,sizeof(block),f)))for(size_t i=0;i<n;i++)h=(h^block[i])*16777619u;
    int ok=!ferror(f);fclose(f);*hash=h;return ok;
}
static int sameFile(const char *a,const char *b){
    FILE *fa=fopen(a,"rb"),*fb=fopen(b,"rb");int same=fa&&fb;
    if(same){
        unsigned char ba[4096],bb[4096];size_t na,nb;
        do{
            na=fread(ba,1,sizeof(ba),fa);nb=fread(bb,1,sizeof(bb),fb);
            if(na!=nb||memcmp(ba,bb,na)){same=0;break;}
        }while(na);
        if(ferror(fa)||ferror(fb))same=0;
    }
    if(fa)fclose(fa);
    if(fb)fclose(fb);
    return same;
}
void undoPackImport(const char *samples,PackImport *files){
    char path[512];for(int i=0;i<files->count;i++)if(join(path,samples,files->created[i]))remove(path);
    files->count=0;
}
static int importWav(const char *src,const char *samples,char dest[PATHLEN],PackImport *files){
    uint32_t hash;if(!validWav(src)||!inspectFile(src,&hash))return 0;
    for(int i=0;i<1000;i++){
        if(!i)snprintf(dest,PATHLEN,"Pack-%08lX.wav",(unsigned long)hash);
        else snprintf(dest,PATHLEN,"Pack-%08lX-%d.wav",(unsigned long)hash,i);
        char target[512],temp[520];if(!join(target,samples,dest))return 0;
        int free=availablePath(target);if(free<0)return 0;
        if(!free){if(sameFile(src,target))return 1;continue;}
        snprintf(temp,sizeof(temp),"%s.part",target);
        int open=availablePath(temp);if(open<0)return 0;if(!open)continue;
        if(!copyFile(src,temp))return 0;
        if(rename(temp,target)){remove(temp);return 0;}
        snprintf(files->created[files->count++],PATHLEN,"%s",dest);return 1;
    }
    return 0;
}
// Pack references use fixed lane names. Shared samples can reference an earlier lane.
static int validAlias(const char *name){
    for(int j=0;j<5;j++)if(!strcmp(name,aliases[j]))return 1;
    return 0;
}
int loadSongPack(const char *folder,const char *samples,Project *p,PackImport *files,char message[80]){
    *files=(PackImport){0};
    if(!readProject(folder,p)){strcpy(message,"Unreadable song pack");return 0;}
    char dir[512],src[512];if(!join(dir,folder,"samples"))return 0;
    for(int i=0;i<5;i++){
        char *name=assignment(p,i);if(!*name)continue;
        char local[PATHLEN];
        if(!validAlias(name)||!join(src,dir,name)||!importWav(src,samples,local,files)){
            snprintf(message,80,"Could not import %.42s",name);undoPackImport(samples,files);return 0;
        }
        snprintf(name,PATHLEN,"%s",local);
    }
    message[0]=0;return 1;
}
// Loads a pack's project and sample assets for preview without writing files.
// Caller provides zeroed own[5], must free own[].pcm with free() on both success and failure.
int previewPackCancellable(const char *folder,Project *p,Sample own[5],SpeechLoader speech,PreviewCancel cancel,char message[80]){
    message[0]=0;
    if(cancel&&cancel())goto fail;
    if(!readProject(folder,p)){strcpy(message,"Unreadable song pack");return 0;}
    if(cancel&&cancel())goto fail;
    char dir[512];if(!join(dir,folder,"samples")){strcpy(message,"Unreadable song pack");return 0;}
    for(int i=0;i<5;i++){
        const char *name=assignment(p,i);if(!*name)continue;
        if(!validAlias(name)){snprintf(message,80,"Could not load %.44s",name);goto fail;}
    }
    if(!loadSongSoundsCancellable(dir,p,own,speech,cancel,message))goto fail;
    if(cancel&&cancel())goto fail;
    message[0]=0;return 1;
fail:
    for(int i=0;i<5;i++){free((void*)own[i].pcm);own[i]=(Sample){0};}
    return 0;
}
int previewPack(const char *folder,Project *p,Sample own[5],SpeechLoader speech,char message[80]){
    return previewPackCancellable(folder,p,own,speech,NULL,message);
}
