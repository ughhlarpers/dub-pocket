#include "midi_writer.h"
typedef struct {int lane,key,velocity;} Note;
typedef struct {Note notes[12];int n;} StepNotes;
static void collectNote(void *context,int lane,int key,int velocity){
    StepNotes *s=context;
    for(int i=0;i<s->n;i++)if(s->notes[i].lane==lane&&s->notes[i].key==key)return;
    if(s->n<12)s->notes[s->n++]=(Note){lane,key,velocity};
}
typedef struct {unsigned at;int channel,key,velocity;} MidiEdge;
// Replay actual tick logic on an isolated copy. Simultaneous note-offs precede
// new attacks. Repeats fit inside the same swung sixteenth.
int writeMidi(FILE *fp,Project *p){
    MidiWriter m;
    if(!midiBegin(&m,fp,p->bpm))return 0;
    Engine *e=calloc(1,sizeof *e);
    if(!e)return 0;
    StepNotes notes={0};startTrack(e,p);e->noteEvent=collectNote;e->noteContext=&notes;
    int steps=trackBars(p)*16,ok=1;
    for(int step=0;step<steps&&ok;step++){
        notes.n=0;tick(e,p);
        unsigned start=(step/2)*240+((step&1)?(240*p->swing+50)/100:0);
        unsigned duration=(step&1)?240-(240*p->swing+50)/100:(240*p->swing+50)/100;
        MidiEdge events[80];int n=0;
        for(int j=0;j<notes.n;j++){
            Note hit=notes.notes[j];
            int lane=hit.lane;
            if(lane==5&&!p->air.on)continue;
            int ch=lane<2?9:lane-2;
            int repeats=lane!=5&&(e->rolling&(1<<lane))?e->rollParts[lane]:1;
            if(repeats<1||repeats>(80-n)/2){ok=0;break;}
            for(int k=0;k<repeats;k++){
                unsigned t=start+duration*k/repeats;
                int vel=hit.velocity*(100-12*k)/100;
                events[n++]=(MidiEdge){t,ch,hit.key,vel?vel:1};
                events[n++]=(MidiEdge){t+duration*(lane<2?5:9)/(10*repeats),ch,hit.key,0};
            }
        }
        for(int i=1;i<n;i++){
            MidiEdge v=events[i];int j=i;
            while(j&&(events[j-1].at>v.at||(events[j-1].at==v.at&&events[j-1].velocity&&!v.velocity))){
                events[j]=events[j-1];j--;
            }
            events[j]=v;
        }
        for(int i=0;i<n&&ok;i++)ok=midiNote(&m,events[i].at,events[i].channel,events[i].key,events[i].velocity);
    }
    stopTrack(e,p);free(e);
    return ok&&midiEnd(&m,steps*120u);
}
