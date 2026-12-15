#pragma once
#include "audio.h"

/* Two-bar, 16th-note arpeggios. Head 0 carries call and response alone.
   Head 1 answers in bar two, head 2 calls in bar one, and head 3 ornaments both.
   chordCode follows mood.inc. Code zero uses natural minor at rootDegree. */
static const char *const arpNames[8]={
    "TranceGate","DetroitArp","UK Garage","CumbiaKeys",
    "Vaporwave","DubPocket","Electro","Tidal"
};

enum {ARP17_REST=99};

/* An event is chord slot + 5*octave. Slots are root, third, fifth,
   seventh/sixth and ninth. Unused extensions fold into the next chord octave. */
static const signed char arp17Events[8][32]={
    {   /* Three-hit trance gates; a rising call and a falling answer. */
          0,  2,  1, 99,   3,  2,  6, 99,
          4,  7,  6, 99,   5,  4,  2, 99,
          0,  1,  2, 99,   3,  4,  8, 99,
          9,  8,  6, 99,   5,  3,  2, 99
    },
    {   /* Detroit machine soul: sparse sevenths and a syncopated reply. */
          0, 99,  2, 99,  99,  1, 99,  3,
         99, 99,  4, 99,  99,  2, 99,  1,
          5, 99,  4, 99,  99,  3, 99,  6,
         99, 99,  2, 99,   1, 99, 99,  0
    },
    {   /* UK garage skips the downbeat, then answers across the second bar. */
         99,  0, 99, 99,   2, 99, 99,  1,
         99, 99, 99,  4,  99, 99,  3, 99,
          5, 99, 99,  2,  99, 99,  1, 99,
         99, 99,  6, 99,  99,  4, 99,  2
    },
    {   /* Cumbia keyboard cells: short pushes, a turn, then a descending reply. */
          0, 99,  2,  1,  99, 99,  2, 99,
          5, 99,  2,  6,  99, 99,  4,  2,
          5, 99,  2,  6,  99, 99,  7, 99,
          4, 99,  3,  1,  99, 99,  0,  2
    },
    {   /* Vaporwave shimmer: wide ninths and octave flashes in open space. */
          0, 99, 99, 99,   4, 99,  8, 99,
         99, 99, 99,  6,  99, 99,  2, 99,
          5, 99, 99, 99,   9, 99, 99,  8,
         99, 99,  4, 99,  99,  1, 99,  0
    },
    {   /* Dub pockets leave long holes around low roots and late color tones. */
         99, 99, 99, -5,  99, 99, 99,  2,
         99, 99, -2, 99,  99, 99,  1, 99,
         99, 99, 99, -5,  99, 99,  4, 99,
         99, -3, 99,  3,  99, 99, -4, 99
    },
    {   /* Electro uses hard 3+3+2 cells and an exact octave-machine reply. */
          0, 99, 99,  2,  99, 99,  5, 99,
          1, 99, 99,  2,  99, 99,  3, 99,
          5, 99, 99,  2,  99, 99,  0, 99,
          4, 99, 99,  3,  99, 99,  1, 99
    },
    {   /* Tidal phrases cross barlines with an irregular nine-note wave. */
         -5, 99, 99, 99,  99,  0, 99,  1,
         99, 99, 99, 99,   2, 99, 99, 99,
         99,  3, 99, 99,   4, 99, 99, 99,
         99,  3, 99, 99,   2, 99, 99,  1
    }
};

static const unsigned char arp17Phase[8][4]={
    {0,4,8,12},{0,3,6,9},{0,2,5,9},{0,4,8,12},
    {0,3,7,11},{0,5,10,13},{0,1,6,10},{0,5,9,13}
};

static inline int arp17Tone(int chordCode,int root,int slot){
    int major=chordCode>35;
    int quality=chordCode?((chordCode-1)/7)%5:0;
    int tone=moodTone(root+2*slot,major);
    if(quality==3&&slot==1)tone=moodTone(root,major)+5;
    if(quality==4&&slot==3)tone=moodTone(root,major)+9;
    return tone;
}

static inline int arpNote(const Project *p,int chordCode,int rootDegree,int style,int head,unsigned t){
    if(chordCode<0||chordCode>70)chordCode=0;
    style%=8;if(style<0)style+=8;
    head%=4;if(head<0)head+=4;

    /* Bar ownership is based on t, not the rotated contour. */
    if(head==1&&!(t&16u))return 0;
    if(head==2&&(t&16u))return 0;
    unsigned at=(t&16u)|((t+arp17Phase[style][head])&15u);
    int event=arp17Events[style][at];
    if(event==ARP17_REST)return 0;
    if(head==1)event++;
    if(head==2)event-=5;
    if(head==3)event+=5;

    int root;
    if(chordCode)root=(chordCode-1)%7;
    else{
        root=rootDegree%7;
        if(root<0)root+=7;
    }
    int quality=chordCode?((chordCode-1)/7)%5:0;
    int count=!chordCode?5:quality==2?5:quality==1||quality==4?4:3;
    int slot=event%5,octave=event/5;
    if(slot<0){slot+=5;octave--;}
    while(slot>=count){slot-=count;octave++;}

    int note=60+p->key+arp17Tone(chordCode,root,slot)+12*octave;
    if(root>=4)note-=12;
    if(p->key>6)note-=12;
    while(note<36)note+=12;
    while(note>96)note-=12;
    return note;
}
