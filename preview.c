#include "rack.h"
#include <stdlib.h>
#include <string.h>
static void screen(const char *path,unsigned char *buf,int width){
    FILE *f=fopen(path,"wb");fprintf(f,"P6\n%d 240\n255\n",width);
    for(int y=0;y<240;y++)for(int x=0;x<width;x++){
        unsigned char *p=buf+3*(240*x+239-y);fputc(p[2],f);fputc(p[1],f);fputc(p[0],f);
    }fclose(f);
}
int main(int argc,char **argv){
    Panel v={0};starter(&v.p);Engine *e=calloc(1,sizeof(*e));resetEngine(e);
    int16_t out[512];v.playing=1;strcpy(v.status,"L echo  /  R room     X variation  /  Y undo");
    for(int i=0;i<68;i++){render(e,&v.p,out,256);memmove(v.echo,v.echo+1,63*sizeof(float));v.echo[63]=e->echo;}
    v.step=e->step;memcpy(v.peak,e->peak,sizeof(v.peak));
    unsigned char buf[400*240*3];if(argc>1)v.page=atoi(argv[1]);
    if(v.page==VOICE){v.p.whisper=1;v.p.breath=65;v.airValue=65;}
    drawTop(buf,&v);screen("top.ppm",buf,400);drawBottom(buf,&v);screen("bottom.ppm",buf,320);free(e);
}

