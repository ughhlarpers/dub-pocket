// Included by storage.c after its WAV and export-directory helpers.
// A pass owns its Project and Engine state; caller samples remain read-only.
static const char *const stemFileTypes[6]={
    "01-Kick","02-Percussion","03-Bass","04-Chords","05-Voice","06-Air"
};
static const char *const stemHeadTones[12]={
    "Strings","Tines","Pad","Organ","Cello","Glass",
    "Halo","Reed","Felt","Nylon","Marimba","Flute"
};

static int exportStemSet(const char *dir,const Project *p,const Sample own[5],char *name,
                         RenderProgress progress,void *context,
                         const char *const labels[],int lanes){
    if(lanes<1||lanes>10)return 0;
    char final[320],partial[328],files[10][48]={{0}};
    if(!reserveExportDir(dir,"Stems",p->songName,name,final,partial))return 0;

    int ok=1,done=0;
    for(int lane=0;lane<lanes&&ok;lane++){
        ok=renderPass(partial,*p,own,files[lane],progress,context,lane+1,labels[lane],lanes);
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

int exportStems(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context){
    return exportStemSet(dir,&p,own,name,progress,context,stemFileTypes,hasAir(&p)?6:5);
}

int exportSplitStems(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context){
    if(!headsOn(&p))
        return exportStemSet(dir,&p,own,name,progress,context,stemFileTypes,hasAir(&p)?6:5);

    char splitTypes[10][48]={{0}};
    const char *labels[10];
    for(int lane=0;lane<6;lane++)labels[lane]=stemFileTypes[lane];
    for(int k=0;k<4;k++){
        unsigned tone=(unsigned)p.heads[k].tone;
        const char *toneName=tone<12u?stemHeadTones[tone]:"Unknown";
        snprintf(splitTypes[6+k],sizeof splitTypes[6+k],"%02d-H%d-%s",7+k,k+1,toneName);
        labels[6+k]=splitTypes[6+k];
    }
    return exportStemSet(dir,&p,own,name,progress,context,labels,10);
}
