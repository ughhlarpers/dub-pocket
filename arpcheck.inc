#include <assert.h>

static void checkArps(void){
    static const int expected[8]={72,42,33,54,33,27,36,27};
    Project p={0};
    p.key=0;

    for(int style=0;style<8;style++){
        int count=0;
        for(int head=0;head<4;head++)
            for(unsigned t=0;t<32;t++)
                count+=arpNote(&p,1,0,style,head,t)!=0;
        assert(count==expected[style]);
    }

    for(int code=0;code<=70;code++)for(int root=0;root<7;root++){
        int major=code>35;
        int quality=code?((code-1)/7)%5:0;
        for(int slot=0;slot<5;slot++){
            int expectedTone=moodTone(root+2*slot,major);
            if(quality==3&&slot==1)expectedTone=moodTone(root,major)+5;
            if(quality==4&&slot==3)expectedTone=moodTone(root,major)+9;
            assert(arp17Tone(code,root,slot)==expectedTone);
        }
    }

    for(int code=0;code<=70;code++)for(int rootDegree=-7;rootDegree<=7;rootDegree++){
        int major=code>35;
        int quality=code?((code-1)/7)%5:0;
        int root=code?(code-1)%7:rootDegree%7;
        if(root<0)root+=7;

        unsigned chord=0;
        for(int slot=0;slot<5;slot++){
            int tone=moodTone(root+2*slot,major);
            if(quality==3&&slot==1)tone=moodTone(root,major)+5;
            if(quality==4&&slot==3)tone=moodTone(root,major)+9;
            int pc=tone-moodTone(root,major);
            pc%=12;
            if(pc<0)pc+=12;
            chord|=1u<<pc;
        }

        for(int style=0;style<8;style++)for(int head=0;head<4;head++)
            for(unsigned t=0;t<32;t++){
                int note=arpNote(&p,code,rootDegree,style,head,t);
                if(!note)continue;
                assert(note>=36&&note<=96);
                int base=60+moodTone(root,major);
                int pc=(note-base)%12;
                if(pc<0)pc+=12;
                assert(chord&(1u<<pc));
            }
    }

    for(int key=0;key<=12;key++)for(int code=-2;code<=72;code++)
        for(int root=-1;root<=7;root++)for(int style=-1;style<=8;style++)
            for(int head=-1;head<=4;head++)for(unsigned t=0;t<32;t++){
                p.key=(uint8_t)key;
                int note=arpNote(&p,code,root,style,head,t);
                if(!note)continue;
                assert(note>=36&&note<=96);
            }

    p.key=0;
    for(int style=-1;style<=8;style++)for(int head=-1;head<=4;head++)
        for(unsigned t=0;t<32;t++)
            assert(arpNote(&p,1,0,style,head,t)==
                   arpNote(&p,1,0,(style%8+8)%8,(head%4+4)%4,t));
}
