#include "album.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "folders.h"

typedef struct { char magic[4];uint32_t checksum;AlbumBook book; } AlbumRecord;
static uint32_t checksum(const AlbumBook *book){
    uint32_t value=2166136261u;
    const uint8_t *data=(const uint8_t*)book;
    for(size_t i=0;i<sizeof(*book);i++)value=(value^data[i])*16777619u;
    return value;
}
void initAlbums(AlbumBook *book){
    memset(book,0,sizeof(*book));
    for(int i=0;i<ALBUM_DRAFTS;i++)snprintf(book->plan[i].title,sizeof(book->plan[i].title),"Album %d",i+1);
}
static int validBook(const AlbumBook *book){
    if(book->active>=ALBUM_DRAFTS)return 0;
    for(int i=0;i<ALBUM_DRAFTS;i++){
        const AlbumPlan *p=&book->plan[i];
        if(!p->title[0]||!memchr(p->title,0,sizeof(p->title))||p->count>ALBUM_TRACKS)return 0;
        uint32_t used=0;
        for(int j=0;j<p->count;j++){
            if(p->slots[j]>=SONG_SLOTS)return 0;
            uint32_t bit=1u<<p->slots[j];
            if(used&bit)return 0;
            used|=bit;
        }
    }
    return 1;
}
static int readSide(const char *dir,int side,AlbumRecord *r){
    char path[300];snprintf(path,sizeof(path),"%s/albums%d.dpb",dir,side);
    FILE *f=fopen(path,"rb");if(!f)return 0;
    int ok=fread(r,sizeof(*r),1,f)==1;fclose(f);
    return ok&&!memcmp(r->magic,"DPA1",4)&&r->checksum==checksum(&r->book)&&validBook(&r->book);
}
static int newest(const char *dir,AlbumBook *out){
    AlbumRecord r;int found=-1;
    for(int side=0;side<2;side++){
        if(readSide(dir,side,&r)&&(found<0||r.book.revision>out->revision)){
            found=side;*out=r.book;
        }
    }
    return found;
}
int readAlbums(const char *dir,AlbumBook *book){
    initAlbums(book);return newest(dir,book)>=0;
}
int saveAlbums(const char *dir,AlbumBook *book){
    if(!validBook(book))return 0;
    AlbumBook old={0};int last=newest(dir,&old);
    if(last<0){
        for(int i=0;i<2;i++){
            struct stat st;char previous[300];snprintf(previous,sizeof(previous),"%s/albums%d.dpb",dir,i);
            if(stat(previous,&st)==0||errno!=ENOENT)return 0;
        }
    }
    AlbumRecord r={0};memcpy(r.magic,"DPA1",4);r.book=*book;
    r.book.revision=last<0?1:old.revision+1;r.checksum=checksum(&r.book);
    char path[300];snprintf(path,sizeof(path),"%s/albums%d.dpb",dir,last==0?1:0);
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fwrite(&r,sizeof(r),1,f)==1;
    if(fclose(f))ok=0;
    if(ok)book->revision=r.book.revision;
    return ok;
}
int addAlbumTrack(AlbumPlan *plan,int slot){
    if(slot<0||slot>=SONG_SLOTS)return -1;
    for(int i=0;i<plan->count;i++)if(plan->slots[i]==slot)return i;
    if(plan->count==ALBUM_TRACKS)return -1;
    int i=plan->count++;plan->slots[i]=(uint8_t)slot;return i;
}
int moveAlbumTrack(AlbumPlan *plan,int from,int to){
    if(from<0||to<0||from>=plan->count||to>=plan->count)return 0;
    uint8_t slot=plan->slots[from];
    if(from<to)memmove(plan->slots+from,plan->slots+from+1,to-from);
    if(from>to)memmove(plan->slots+to+1,plan->slots+to,from-to);
    plan->slots[to]=slot;return 1;
}
int removeAlbumTrack(AlbumPlan *plan,int at){
    if(at<0||at>=plan->count)return 0;
    memmove(plan->slots+at,plan->slots+at+1,plan->count-at-1);
    plan->slots[--plan->count]=0;return 1;
}
typedef struct {AlbumProgress report;void *context;int track;} TrackUpdate;
static int update(void *ptr,int done,int total){
    TrackUpdate *s=ptr;
    return !s->report||s->report(s->context,s->track,(int)(100.0*done/total));
}
static int needsVoice(const Project *p){
    if(p->mute&16)return 0;
    for(int i=0;i<p->sectionCount;i++){
        const Section *s=&p->sections[i];if(s->mutes&16)continue;
        const uint16_t *notes=s->pattern==p->activePattern?p->vocalGrid:p->patterns[s->pattern].vocalGrid;
        int bars=s->pattern==p->activePattern?p->bars:p->patterns[s->pattern].bars;
        for(int b=0;b<bars&&b<s->bars;b++)if(notes[b])return 1;
    }
    return 0;
}
int loadSongSoundsCancellable(const char *dir,const Project *p,Sample own[5],SpeechLoader speech,PreviewCancel cancel,char error[80]){
    for(int l=0;l<5;l++){
        if(cancel&&cancel())return 0;
        const char *name=l<4?p->file[l]:p->vocalFile;
        if(l<4&&(p->useFactory&(1<<l)))continue;
        if(l==4&&!needsVoice(p))continue;
        if(*name){
            char path[320];snprintf(path,sizeof(path),"%s/%s",dir,name);
            if(!loadWav(path,&own[l])){
                snprintf(error,80,"%.19s / missing or invalid %.36s",p->songName,name);return 0;
            }
            if(l==4)own[l].wordEnd=own[l].frames;
        }else if(l==4&&(!speech||!speech(p->phrase,p->speaker,p->whisper,&own[l]))){
            snprintf(error,80,"%.19s / voice could not render",p->songName);return 0;
        }
    }
    return 1;
}
int loadSongSounds(const char *dir,const Project *p,Sample own[5],SpeechLoader speech,char error[80]){
    return loadSongSoundsCancellable(dir,p,own,speech,NULL,error);
}
int renderAlbum(const char *exports,const char *samples,const AlbumPlan *plan,Project *songs,
                SpeechLoader speech,AlbumProgress progress,void *context,
                char resultName[48],char message[80]){
    resultName[0]=0;snprintf(message,80,"Album export failed / check SD space");
    if(!plan->count||plan->count>ALBUM_TRACKS||!songs)return 0;
    char name[48],final[320],partial[328];
    if(!reserveExportDir(exports,"Album",plan->title,name,final,partial))return 0;
    char playlistPath[360];snprintf(playlistPath,sizeof(playlistPath),"%s/playlist.m3u8",partial);
    FILE *list=fopen(playlistPath,"wb");
    char written[ALBUM_TRACKS][64];int count=0,ok=list&&fputs("#EXTM3U\n",list)!=EOF;
    for(int i=0;ok&&i<plan->count;i++){
        Project *p=&songs[i];Sample own[5]={0};
        TrackUpdate report={progress,context,i};
        ok=update(&report,0,1)&&loadSongSounds(samples,p,own,speech,message);
        char wavName[48]={0};
        if(ok)ok=exportTrackProgress(partial,*p,own,wavName,update,&report);
        for(int l=0;l<5;l++)free((void*)own[l].pcm);
        if(!ok)break;
        char from[392],to[392],slug[20];songSlug(slug,p->songName);
        snprintf(written[count],sizeof(written[count]),"%02d-%s-%03dBPM.wav",i+1,slug,p->bpm);
        snprintf(from,sizeof(from),"%s/%s",partial,wavName);
        snprintf(to,sizeof(to),"%s/%s",partial,written[count]);
        if(rename(from,to)){remove(from);ok=0;break;}
        count++;
        char title[20];snprintf(title,sizeof(title),"%s",p->songName);
        for(char *c=title;*c;c++)if((unsigned char)*c<32)*c=' ';
        double duration=240.0*trackBars(p)/p->bpm+(double)TAIL/SR;
        ok=fprintf(list,"#EXTINF:%.3f,%s\n%s\n",duration,title,written[count-1])>0;
    }
    if(list&&fclose(list))ok=0;
    if(ok)ok=rename(partial,final)==0;
    if(ok){snprintf(resultName,48,"%s",name);message[0]=0;return 1;}
    for(int i=0;i<count;i++){char path[392];snprintf(path,sizeof(path),"%s/%.63s",partial,written[i]);remove(path);}
    remove(playlistPath);dpRmdir(partial);return 0;
}
