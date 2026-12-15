// Included by storage.c after its WAV and export-directory helpers.
// A pass owns its Project and Engine state; caller samples remain read-only.
static const char *const stemFileTypes[6]={
    "01-Kick","02-Percussion","03-Bass","04-Chords","05-Voice","06-Air"
};

int exportStems(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context){
    char final[320],partial[328],files[6][48]={{0}};
    if(!reserveExportDir(dir,"Stems",p.songName,name,final,partial))return 0;

    int ok=1,done=0,lanes=hasAir(&p)?6:5;
    for(int lane=0;lane<lanes&&ok;lane++){
        ok=renderPass(partial,p,own,files[lane],progress,context,lane+1,stemFileTypes[lane]);
        if(ok)done++;
    }
    if(ok){
        struct stat st;
        // Publish only a complete set, and never replace an earlier export.
        if(stat(final,&st)==0||errno!=ENOENT)ok=0;
        else ok=rename(partial,final)==0;
    }
    if(ok)return 1;

    for(int lane=0;lane<done;lane++){
        char path[sizeof partial+sizeof files[lane]];
        int length=snprintf(path,sizeof path,"%s/%s",partial,files[lane]);
        if(length>=0&&(size_t)length<sizeof path)remove(path);
    }
    dpRmdir(partial);
    return 0;
}
