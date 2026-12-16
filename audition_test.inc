#include "audition.h"
static int cancelProbe(void){return 1;}
static void checkAudition(void){
    PackEntry sameA={"alpha","Same",120,30},sameB={"beta","Same",120,30};
    assert(packCompare(&sameA,&sameA,0)==0&&packCompare(&sameA,&sameA,1)==0&&packCompare(&sameA,&sameA,2)==0);
    assert(packCompare(&sameA,&sameB,0)<0);
    PackEntry titleA={"z","Alpha",120,30},titleB={"a","Beta",120,30};
    assert(packCompare(&titleA,&titleB,1)<0);
    PackEntry secA={"z","Alpha",999,30},secB={"a","Beta",1,30};
    assert(packCompare(&secA,&secB,2)<0);

    PreviewEdge edge={{-1000,2000},1};
    int16_t fade[8]={400,600,800,1000,1200,1400,1600,1800};
    previewEdge(&edge,fade,4);
    assert(fade[0]==-1000&&fade[1]==2000);
    assert(fade[6]==950&&fade[7]==1850);
    assert(!edge.switching&&edge.sample[0]==950&&edge.sample[1]==1850);
    int16_t pass[4]={7,8,9,10};
    previewEdge(&edge,pass,2);
    assert(pass[0]==7&&pass[1]==8&&pass[2]==9&&pass[3]==10);
    assert(edge.sample[0]==9&&edge.sample[1]==10);
    edge.switching=1;edge.sample[0]=11;edge.sample[1]=-22;
    int16_t one[2]={33,44};
    previewEdge(&edge,one,1);
    assert(one[0]==11&&one[1]==-22&&edge.sample[0]==11&&edge.sample[1]==-22&&!edge.switching);

    char root[32]="audition-tmp-0",name[48],msg[80],reason[80];
    int made=0;
    for(int i=0;i<1000;i++){
        snprintf(root,sizeof root,"audition-tmp-%d",i);
        if(!dpMkdir(root)){made=1;break;}
    }
    assert(made);
    char path[128],missing[128],file[160];
    Project p,original;starter(&p);
    p.mute=16;p.bpm=120;p.bars=1;p.sectionCount=2;strcpy(p.songName,"Audition");
    assert(writeSongPack(root,root,&p,name,msg));
    snprintf(path,sizeof path,"%s/%s",root,name);
    snprintf(missing,sizeof missing,"%s/missing",root);
    assert(!openAudition(missing,NULL,reason));

    assert(!openAuditionCancellable(path,NULL,cancelProbe,reason));
    Audition *au=openAudition(path,NULL,reason);
    assert(au);
    original=p;
    int16_t audio[512];
    render(&au->engine,&au->song,audio,256);
    assert(!memcmp(&p,&original,sizeof p));
    au->engine.nextPart=2;
    for(int spin=0;au->engine.nextPart&&spin<4096;spin++)render(&au->engine,&au->song,audio,256);
    assert(!au->engine.nextPart&&au->engine.trackIndex==2);
    closeAudition(au);

    for(int k=0;k<2;k++){
        snprintf(file,sizeof file,"%s/session%d.dp",path,k);
        remove(file);
    }
    snprintf(file,sizeof file,"%s/samples",path);
    assert(!dpRmdir(file)&&!dpRmdir(path)&&!dpRmdir(root));
    puts("PASS preview open, missing pack, sorting, next-bar jump, release and transition ramp");
}
