#pragma once
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#define SR 32728
typedef struct {int8_t pitch,filter; uint8_t reverse,attack,gate,echo;} SliceFX;
struct Texture {uint8_t wet,size,scatter,shift,arp,acid,slices,order;};
#define STEPS 64
#include "air_sound.h"
#include "weather.h"
#include "bowl.h"
typedef struct {
    uint8_t texture,volume,degree,repeat,curve[32];
} Nature;
typedef struct {
    uint8_t notes[32],on,tone,level,two;
} Ink;
typedef struct { AirSound sound; float gain; uint8_t heard[32]; } InkRun;
typedef struct {
    float phase[6],rate[6],gain,last[2];
    int note[3],mode;
} DroneChord;
typedef struct {
    DroneChord chord[2];
    float spill[2];
    int current,code,key;
    float color;
} DroneRun;
typedef struct {
    uint8_t count[4],offset[4],enabled,preview,slot,bar;
} Gravity;
typedef struct {
    Weather weather;
    Bowl bowl;
    int input,writing,steps,playing,decay,linger;
} NatureRun;
typedef struct {
    uint32_t seed;
    uint8_t on,tone,level,chance,heads,caught,follow,layout;
    uint8_t loop[32][4];
} Air;
typedef struct {
    AirSound sound;
    uint32_t time;
    uint8_t history[32][4],count,lit[4];
    float gain;
} AirRun;
#define BREATH_POINTS 4
enum {BREATH_IDLE,BREATH_ARMED,BREATH_WRITING};
#define PATHLEN 128
#define TAIL (SR*2)
typedef struct {
    uint16_t grid[4][4],accent[4][4],vocalGrid[4];
    uint8_t chop[4][STEPS],bass[STEPS],bars,chord;
} Pattern;
typedef struct {uint8_t pattern,bars,harmony,mutes;} Section;
enum {RIDE_BARS=48, SIREN_HITS=64};
typedef struct {uint8_t step,phase,voice;} SirenHit;
typedef struct {uint8_t notes[16],length,speed,direction,tone,level,patterns,on,seed;int8_t shape[4];} Playhead;
typedef struct {
    unsigned phase,second,partial,rate,detune,overtone,mod,slow,noise;
    float hue,width,sway;
    float attack,step,decay,tail,strike,pan,drift,oldL,oldR,lastL,lastR;
    int tone;
} HeadVoice;
typedef struct { HeadVoice pair[2]; int slot,cell,note; float gain; int frozen; unsigned reel,spin; } HeadRun;
typedef struct {uint8_t on,shimmer,freeze,glue;int8_t eq[3],width,trim;} Master;
typedef struct {uint8_t held[4],replay[4],sweep[4][STEPS*BREATH_POINTS],tape;} Ambience;
typedef struct { uint8_t amount[5],on; } Video;
// Two 4-bit sends, sampled twice per step for each pattern.
typedef struct { uint8_t on,points[6][STEPS*2]; } ThrowLoop;
typedef struct {uint8_t effect,x,y;} SweepPoint;
// Two positions per sixteenth. Low slip nibble = roll/reverse, bit 4 = send.
// Echo stores Out in bit 7 and feedback + 1 in the remaining bits.
typedef struct {uint16_t sweep;uint8_t slip,echo;} SongPoint;
typedef struct {uint8_t on;SweepPoint point[STEPS*BREATH_POINTS];} SweepRide;
// 0 dry, 1..4 roll, 5..8 reverse. Each pattern has its own bypass.
typedef struct {uint8_t on,point[STEPS*BREATH_POINTS];} SlipRide;
// Independent overdubs in each cell. Bit 7 holds Echo Out, lower bits
// store feedback + 1 so a zero setting differs from an untouched slider.
typedef struct {uint8_t on,point[STEPS*BREATH_POINTS];} EchoRide;
typedef struct {
    int owner,lane,room,amount,writing;
    unsigned mask;
    uint8_t value[6];
    float gain[6][2],bus[128][2];
} ThrowRun;
typedef struct {
    int mode,x,y,down,active,position,hold;
    float wet,amount,phase,gain,last[2],s1[2],s2[2],delay[256][2];
} Sweep;
typedef struct {
    int16_t ring[32768];
    unsigned time,age,seed;
    struct { unsigned at,speed; float pan; } grain[4];
    float level[5],dc,pre,pre2,wet[2],smooth[2],tint[2],gate;
    int active,guard;
    float thinning;
} VideoRun;
typedef struct {
    float ring[2048],tank[1151],hold,shine,pre,pre2,high,post;
    int pos,tap,warm;
    float bass[2],treble[2],env,limiter,wet,params[6],reduction;
} MasterRun;
typedef struct {uint8_t bars,on,point[STEPS*BREATH_POINTS];} VocalRide;
typedef struct {uint8_t bars,on,count;SirenHit hit[SIREN_HITS];} SirenLoop;
typedef struct {uint8_t amount,target;} RidePoint;
typedef struct {
    uint8_t bars,on;
    RidePoint point[RIDE_BARS*16];
} Ride;
typedef struct {uint8_t target,amount,cycle,curve[5],fx;} Blend;
static inline int blendSpan(int cycle){return ((int[]){0,8,16,32,96})[cycle];}
static inline int blendLane(int pos,int curve){
    if(curve==3)return 0;
    int bend=(pos*(100-pos)+50)/100;
    return pos+(curve==1?bend:curve==2?-bend:0);
}
typedef struct {uint8_t velocity,repeats;} StepShape;
typedef struct {
    uint32_t seed;
    uint16_t pinned[4][4];
    uint8_t feel,scope,follow;
} Composer;
typedef struct {
    int8_t low,high;
    uint8_t squeeze;
} Strip;
typedef struct {
    uint8_t stored,mute,filter,resonance,delay,room,morph,level[5],pan[5];
    Strip strip[5];
} Snapshot;
enum {LIVE_NONE,LIVE_BREAK,LIVE_FILL,LIVE_ANSWER,LIVE_A,LIVE_B};
typedef struct {
    uint8_t on,wave,color,attack,decay,sweep;
} Patch;
typedef struct {
    uint16_t grid[4][4];
    uint8_t bpm,bars,swing,kit,key,chord,mute,lock,filter,delay,room;
    uint8_t motionOn,motion[STEPS],root[4];
    char file[4][PATHLEN];
    char phrase[81];uint8_t whisper;uint16_t vocalGrid[4];
    uint8_t chop[4][64],snap,feel,siren,morph,ninth,speaker,breath;
    uint8_t breathReplay,breathCurve[STEPS*BREATH_POINTS];
    uint8_t lastEcho;
    uint16_t echoWord;uint8_t feedback;
    uint16_t accent[4][4];uint8_t bass[STEPS],activePattern,patternMask;
    Pattern patterns[4];char songName[20];uint32_t revision;
    Section sections[16];uint8_t sectionCount,level[5],pan[5];
    _Alignas(4) uint8_t source[4];uint8_t useFactory,percHit[4][STEPS],bassStyle[4][STEPS],squelch,palette,character;
    Composer composer[4];
    uint8_t rule[4][4][STEPS],familyMade;
    _Alignas(4) char vocalFile[PATHLEN];
    _Alignas(4) StepShape shape[4][4][STEPS];
    uint16_t clipEchoStart,clipEchoEnd;
    _Alignas(4) uint8_t ducking;
    _Alignas(4) uint8_t timbre[4],softness[4],damping[4],shortening[4];
    uint8_t padMotionOn,padMorph[STEPS],padRoom[STEPS],padMotionStored;
    uint8_t chordCycleOn,chordPath[4];
    _Alignas(4) uint8_t resonance;
    uint8_t resMotionOn,motionRes[STEPS];
    uint8_t djEchoMode,djBeat,djSlip;
    _Alignas(4) uint8_t mood,moodOn,moodTake,moodLocks,changes[128];
    uint16_t strum[8];
    uint8_t rhythm[8],rhythmChoice;
    _Alignas(4) Strip strip[5];
    Snapshot snaps[2];
    _Alignas(4) Patch synth[2];
    uint8_t energy[16],formStyle,formMinutes;
    uint32_t formSeed;
    uint8_t keys[4][STEPS]; // 0 chord, 1..8 keyboard
    Air air;
    Nature nature;
    _Alignas(4) uint8_t bassMode;
    // Former DP23/24 reserved bytes. Zero preserves exact captured pitches.
    uint8_t airLink,airMove,reserved;
    _Alignas(4) Ink phraseInk;
    _Alignas(4) uint8_t byLane,echoSend[6],roomSend[6];
    uint8_t drone,droneLevel,droneColor;
    struct {uint8_t saved,byLane,echo[6],room[6];} sendMix[2];
    _Alignas(4) uint8_t swell[6],period[6];
    _Alignas(4) uint8_t drift[6],driftPeriod[6];
    _Alignas(4) uint8_t rhythmDepth[6],rhythmPeriod[6];

    _Alignas(4) uint8_t crush[5];
    _Alignas(4) uint8_t highCut[5];
    _Alignas(4) uint8_t lowCut[5];
    uint8_t thinning,strumMode;
    _Alignas(4) struct Texture texture;
    struct Texture snapshots[2];
    uint8_t stored;
    uint8_t cuts[4][64];
    _Alignas(4) uint8_t printBpm;
    uint8_t layerBpm,printColor;
    _Alignas(4) SliceFX sliceFX[16];
    uint32_t stepFX[4][STEPS];
    // Low nibble: kick decay / hat opening / resonance. High: tune / cutoff.
    // Zero inherits the instrument. Explicit levels run from 1 through 9.
    uint8_t sound[4][4][STEPS];
    uint16_t detail[4][4][STEPS]; // drive, evolve, chance, wave
    Blend blend[4];
    _Alignas(4) Ride ride[4];
    uint8_t handKit,bassSpan,chordFX,leading;
    SirenLoop calls[4];
    _Alignas(4) VocalRide vocalRide[4];
    _Alignas(4) Playhead heads[4];
    _Alignas(4) Master master;
    _Alignas(4) Ambience ambience;
    _Alignas(4) Video video[4];
    _Alignas(4) ThrowLoop throws[4];
    Patch localTone[4][2];
    uint8_t localMask[4];
    _Alignas(4) SweepRide rides[4];
    _Alignas(4) SlipRide slips[4];
    _Alignas(4) EchoRide echoes[4];
    _Alignas(4) uint8_t muteSteps[16][256]; // additional mutes per section, bar and sixteenth
    _Alignas(4) SongPoint songFX[16][512];
} Project;
static inline int localPatch(const Project *p,int row){
    return (p->localMask[p->activePattern]>>row)&1;
}
static inline const Patch *currentPatch(const Project *p,int row){
    return localPatch(p,row)?&p->localTone[p->activePattern][row]:&p->synth[row];
}
static inline Patch *editPatch(Project *p,int row){
    return localPatch(p,row)?&p->localTone[p->activePattern][row]:&p->synth[row];
}
static inline void togglePatchScope(Project *p,int row){
    int k=p->activePattern,active=1<<row,stored=active<<2;
    // Bits 0/1 are active patches, bits 2/3 remember bypassed ones.
    // A second tap restores the custom tone even after a save/reload.
    int mask=p->localMask[k];
    if(!(mask&(active|stored)))p->localTone[k][row]=p->synth[row];
    p->localMask[k]=(uint8_t)((mask&~(active|stored))|(mask&active?stored:active));
}
static inline int shimmerValue(const Project *p,int step,int sub,int playing,int writing){
    int k=p->activePattern;
    if(!playing||writing==k+1||!p->ambience.replay[k]||step<0||step>=STEPS)return p->master.shimmer;
    return p->ambience.sweep[k][step*BREATH_POINTS+sub];
}
#include "stepfx.h"
#include "soundsteps.h"
enum { BASS_LEGACY, BASS_SHORT, BASS_SINGLE, BASS_RING };
static inline int bassPlayback(const Project *p){
    if(p->bassMode)return p->bassMode;
    // DP22 and earlier only released successive Round analog notes.
    return p->timbre[2]==12&&!currentPatch(p,0)->on&&
        (!p->file[2][0]||(p->useFactory&4))?BASS_SINGLE:BASS_RING;
}
void startHeads(Project *p);
void varyHead(Playhead *h,unsigned seed);
static inline int headStride(int speed){return ((const int[]){1,2,3,4,8,16})[speed];}
static inline int headsOn(const Project *p){
    for(int i=0;i<4;i++)if(p->heads[i].on)return 1;
    return 0;
}
static inline int hasAir(const Project *p){
    return headsOn(p)||p->drone||p->air.on||p->phraseInk.on||p->nature.texture||p->nature.repeat;
}
#define LAST_WORD UINT16_MAX
typedef struct {int start,end;char label[81];} WordSpan;
typedef struct {int count;WordSpan span[];} WordMap;
typedef struct {const int16_t *pcm; int frames,rate,channels,wordStart,wordEnd;const WordMap *words;
    uint16_t start8[16],attacks; // positions in eight-frame units, regenerated from PCM
} Sample;
void findAttacks(Sample *s);
static inline int sliceFrame(const Sample *s,int i,int smart){
    if(i>=16)return s->frames;
    return smart&&s->attacks?s->start8[i]*8:s->frames*i/16;
}
extern const Sample hands[12];
extern const Sample factory[6][4];
typedef struct {Sample sample; int pos;float delta,gain,fade; int lane,wait,drum;float frac,airMix;int whisperLayers,mixLane;float mixL,mixR,targetDelta,glideStep;int glideFrames,gateFrames,acid;float acidEnv,acidLow,acidBand;int stepEcho,sirenVoice;float meter;float lastLeft,lastRight;
    float noteDamp,noteCut,noteSweep,noteLow[2],noteBand[2];
    int openHat;
    int cutFirst,backwards;float sliceLow,sliceL,sliceR,sliceSend;
    struct PadReader {
        struct PadHead {float pos,rate,pan,inv;int age,length;} head[4];
        int clock,next,left;
        unsigned seed;
        float cursor,ratio,env;
    } pad;
    int oscillator;
    float phase,phase2,phase3,waveColor,waveSweep;
    float hpL,hpR,lpL,lpR;
    float phase4,modPhase,modRate,pressure,strike,hit,shadeMax;
    float hitDrive,attackGain,attackStep,releaseGain,releaseMultiplier,toneLeft,toneRight;} Voice;
enum {STAGE_OFF,STAGE_JAM,STAGE_ARMED,STAGE_WRITE,STAGE_FINISH,STAGE_READY};
typedef struct {
    Section current,next,form[16];int mode,origin,count,bars,quick;
} Stage;
typedef struct {uint8_t lane,degree,drum,slice,accent;} PadNote;
enum {REPEAT_HISTORY=32768,REPEAT_EDGE=64,REPEAT_MAX=SR*60/70+1};
typedef struct {float lo[2],mid[2],env,low,high,amount;} StripState;
typedef struct {
    AirRun air;
    NatureRun nature;
    InkRun inkRun;
    HeadRun heads[4];
    MasterRun output;
    VideoRun film;
    int shineInput,shineWrite; // 1..4 while touching the armed pattern
    DroneRun droneRun;
    Gravity gravity;
    void (*noteEvent)(void *,int,int,int);
    void *noteContext;
    int liveNext,liveNow,recallCount,nextPart,loopPart;
    StripState fx[5];
    unsigned swellStep,detailClock;
    float formGain;
    uint8_t rhythmPulse[6];
    float reduction[6],driftNow[6],echoDip,roomDip;
    float laneBuf[6][128][2];
    ThrowRun toss;
    Sweep sweep;
    int songWrite;
    SongPoint songRead;
    unsigned songEdits;
    int sweepWrite; // armed pattern + 1 while the stylus is down
    SweepPoint sweepDisplay;
    float sends[128][3],sendGain[6][2];
    int16_t repeatHistory[REPEAT_HISTORY][2],repeatLoop[REPEAT_MAX+REPEAT_EDGE][2];
    int repeatReady,repeatDivision,repeatPlaying,repeatAt,repeatValid;
    int repeatLength,repeatPre,repeatPhase,repeatWet;
    int repeatMode,repeatPlayingMode,repeatSpent;
    int slipWrite,slipTarget;
    int echoOutActive,echoOutWet,echoOutAt,echoOutLeft;
    int echoPressed,echoWrite,feedbackTouch,feedbackWrite,feedbackRead,echoOwner;
    int echoDelay,echoPreviousDelay,echoRetime,echoWasCustom;
    float echoThrow,echoColor[2],echoDC[2],echoStyle[3];
    uint8_t skipPad[5],skipPattern[5],rollParts[4],rollLeft[4];
    unsigned rolling,soloMask;int stemOnly,headStem;float duckTrigger,duckLevel,duckDepth;
    Stage stage;
    uint8_t stageMutes[16][256];
    Voice voice[24];int alloc,stealPos,stealLeft;float steal[2][32][2];
    // Dotted eighth at 70 BPM is the longest interval. Only active after a trigger.
    float sirenLine[SR*45/70+2],sirenLow;
    int sirenTime,sirenAt,sirenValid,sirenLeft;
    SirenLoop draft;
    int callWrite,callSource,callOwner,callStep,callIndex,callEnd,callDone;
    int callFlash,callVoice;
    float delay[2][SR],roomA[1949],roomB[2659],roomC[3163];
    int dp,ra,rb,rc; float dark[2],drumLevel[2],low[2],cut,peak[2],echo;
    float resBand[2],resLow[2],resG,resDamping,resTrim,resWet;
    struct {int pad,held,pending,write,stride,pattern,last;unsigned edits;} remix;
    struct LiveVox *liveVox;
    int barEdge; // frame offset of downbeat in latest device block, or -1
    int pass,selectiveDelay;unsigned hitSerial[5],slideSerial;int bassVoice,bassNote;float bassTargetRate;int previousBass;int trackIndex,sectionBar,homePattern;int queuedPattern;int step,bassChord,playing,writeMotion,throwD,throwR;
    double remaining,breathQuarter;
    int breathWrite,breathSub;
    uint8_t keyCount,keyNotes[5],keyCode;
    int led[5],ledCount,moodBar;unsigned noise;int padMotionWrite,chordBar,cycleDegree;
    struct GrainBus {
        float ring[16384],gain;
        struct Grain {float pos,rate,pan,inv; int age,length;} grain[4];
        unsigned head,seed,valid;
        int slot,clock,punch,holdOrder;
    } grains;
    struct Vinyl {float state[2][4],previous[2],phase,drive,mix;} vinyl[2];
    Sample own[5];unsigned pending;uint8_t queuedSlice[5];
    // Scratch score at the current tick. No allocation or second synth.
    Project blended;
    int blending,blendNow,blendFx,blendMask;
    Ride scratch;
    RidePoint hand;
    uint8_t handCounter[6];
    int rideState,rideSource,rideCount,rideDone,rideAt,rideTarget,rideOwner;
    float phaseMemory[2][4],tapeLine[2][512],fxPhase,phMix,wowMix;
    unsigned tapeHead;
} Engine;
int holdThrow(Engine *e,Project *p,int lane,int room,int amount,int write);
int armRide(Engine *e,const Project *p,int bars);
typedef struct {
    Engine engine;
    Project song,next;
    Sample incoming[5],retired[5];
    int index,count,ready,landed,hold,jump,echo,fade;
} SetRun;
void beginSet(SetRun *s,const Project *first,const Sample own[5],int count);
void renderSet(SetRun *s,int16_t *out,int frames);
const char *timbreName(int bank,int lane);
/* Freeze the last automated position in the render copy before the export tail. */
static inline void holdTailPad(const Engine *e,Project *p){
    if(p->motionOn&&!e->writeMotion&&e->step>=0&&e->step<STEPS){
        p->filter=p->motion[e->step];
        if(p->resMotionOn)p->resonance=p->motionRes[e->step];
    }
    if(p->padMotionOn&&!e->padMotionWrite&&e->step>=0&&e->step<STEPS){
        p->morph=p->padMorph[e->step];p->room=p->padRoom[e->step];
    }
}
int liveHits(const Project *p,int gesture,int lane,int bar,int path,int bits);
const char *partName(const Project *p,int index);
void buildForm(Project *p,int style,int minutes,unsigned seed);
float oscShape(int wave,int color,float phase);
void initPatch(Patch *patch,int lane,int wave);
int writeMidi(FILE *fp,Project *p);
int exportMidi(const char *dir,Project p,char name[48]);
void storeMix(Project *p,int slot);
void queueLive(Engine *e,Project *p,int action);
void accompany(Project *p,int lane,unsigned seed,int firstBar);
void arrangeDefaults(Project *p);
void enterStage(Engine *e,Project *p);
void leaveStage(Engine *e,Project *p);
void armStage(Engine *e);
static inline void editMuteStep(Project *p,int part,int bar,int lane,int step){
    if((unsigned)part>=p->sectionCount||(unsigned)bar>=p->sections[part].bars||
       (unsigned)lane>=5||(unsigned)step>=16)return;
    int bit=1<<lane;
    if(p->sections[part].mutes&bit){
        // Open a hole in a whole-section mute without changing other bars.
        for(int i=0;i<16*p->sections[part].bars;i++)p->muteSteps[part][i]|=bit;
        p->sections[part].mutes&=~bit;
    }
    p->muteSteps[part][bar*16+step]^=bit;
}
static inline int partMutes(const Project *p,int part,int bar,int step){
    if((unsigned)part>=16)return 0;
    int mask=p->sections[part].mutes;
    if((unsigned)bar<16&&step>=0)mask|=p->muteSteps[part][16*bar+(step&15)];
    return mask;
}
static inline void resizePart(Project *p,int part,int bars){
    if((unsigned)part>=p->sectionCount||bars<1||bars>16)return;
    int old=p->sections[part].bars;
    if(old<1||old>16)return;
    for(int i=old;i<bars;i++)
        memcpy(p->muteSteps[part]+16*i,p->muteSteps[part]+16*(i-1),16);
    if(bars<old)memset(p->muteSteps[part]+16*bars,0,16*(old-bars));
    // Extending keeps the new bars free of one-off effects.
    if(old!=bars)memset(&p->songFX[part][32*(bars<old?bars:old)],0,32*(old>bars?old-bars:bars-old)*sizeof(SongPoint));
    p->sections[part].bars=bars;
}
// A stroke sets an absolute state. Interpolate skipped cells on the same row.
static inline void paintMute(Project *p,int part,int bar,int lane,int from,int to,int off){
    if((unsigned)part>=p->sectionCount||(unsigned)bar>=p->sections[part].bars||
       (unsigned)lane>=5||(unsigned)from>=16||(unsigned)to>=16)return;
    if(from/8!=to/8)from=to;
    for(int i=from;;i+=to>from?1:-1){
        if(!!(partMutes(p,part,bar,i)&(1<<lane))!=!!off)editMuteStep(p,part,bar,lane,i);
        if(i==to)break;
    }
}
int keepStage(Engine *e,Project *p);
void startTrack(Engine *e,Project *p);
void stopTrack(Engine *e,Project *p);
int trackBars(const Project *p);
typedef int (*RenderProgress)(void *context,int done,int total);
enum {PRINT_CHORD,PRINT_DRUMS,PRINT_MUSIC,PRINT_MIX};
// Retrospective stereo output, with four seconds of writer headroom.
#define HISTORY_FRAMES (12*SR)
typedef struct {
    int16_t pcm[2*HISTORY_FRAMES];
    uint64_t head,edge[5];
    int marks,bpm;
} MixHistory;
typedef struct {uint64_t first;int frames,bpm;} LiveRange;
void rememberMix(MixHistory *h,const int16_t *out,int frames,int edge,int bpm);
LiveRange lastMix(const MixHistory *h,int bars);
int copyMix(const MixHistory *h,LiveRange r,int offset,int count,int16_t *dst);
int saveMix(const char *dir,LiveRange r,int16_t *pcm,Sample *out,char name[48]);
int printLoop(const char *dir,Project p,const Sample own[5],int source,int bars,Sample *out,char name[48],RenderProgress progress,void *context);
void layerPrint(Project *p,const char *name,int tempo,int bars);
void usePrint(Project *p,const char *name,int pad,int source,int bars);
int exportSplitStems(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context);
int exportStems(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context);
int exportTrackProgress(const char *dir,Project p,const Sample own[5],char *name,RenderProgress progress,void *context);
int exportTrack(const char *dir,Project p,const Sample own[5],char *name);
extern const char *const moods[8],*const rhythms[8];
enum { DRAWN_RHYTHM=8 };
typedef struct {const char *name,*path,*reply,*steps[2];int mood,quality;} House;
extern const House house[8];
void housePattern(Project *p,int index);
void drawBar(Project *p,int bar);
void setRhythm(Project *p,int rhythm);
uint16_t chordHits(const Project *p,int bar,int pathBar);
int moodCode(int degree,int quality,int major);
int moodAt(const Project *p,int bar,int step);
void airDefaults(Air *a);
int airCatch(Engine *e,Project *p);
int airKeep(Engine *e,Project *p);
static inline int airSpan(const Project *p){
    return p->air.caught&&p->airLink&&p->airMove>=1&&p->airMove<=4?(4<<p->airMove):0;
}
int moodTone(int degree,int major);
void moodLabel(char *out,int key,int code);
void generateMood(Project *p,int mood,int another);
void buildAnswer(Project *p,int root,int quality,int major,int variant);
void remixPress(Engine *e,const Project *p,int pad,int stride,int write);
void hearStep(Engine *e,const Project *p,int at);
void playCut(Engine *e,const Project *p,int cut);
int chordPadSpot(const Engine *e,const Project *p,int eighth,int *early);
int chordPadCheck(const Engine *e,const Project *p,int spot);
int stampChord(Engine *e,Project *p,int code,int eighth,int freshMask);
static inline int padHarmony(int cell,int q,int major){
    const int degree[]={0,3,4,5,2,6,1,0};
    return moodCode(degree[cell],cell==7?(q==3?2:3):q,major);
}
void previewMood(Engine *e,const Project *p,int code);
void starter(Project *p);
void switchPattern(Project *p,int target);
void launchPattern(Engine *e,Project *p,int target);
void varySection(Engine *e,Project *p,int kind,unsigned seed);
void shapePattern(Project *p,int fill);
void compose(Project *p,int answer);
void pinEdit(Project *p,int bar,int lane,int step);
void makeFamily(Project *p);
void variation(Project *p,unsigned seed);
int loopFrames(const Project *p);
void resetEngine(Engine *e);
int vocode(const Sample *s,int key,int major,int style,int wet,Sample *out,int *pieces);
int saveVocoder(const char *dir,const Sample *s,char name[48]);
void useVocoder(Project *p,const char *name);
int makeSpeech(const char *phrase,int speaker,int mode,Sample *s);
int playPad(Engine *e,Project *p,PadNote pad,int writing,int eighth);
void padHit(Engine *e,const Project *p,int lane,int slice);
int armCalls(Engine *e,const Project *p,int bars);
void playCall(Engine *e,const Project *p,int mode,int direction);
void fireSiren(Engine *e,int mode);
void bendSiren(Engine *e,int mode,int direction);
void playLane(Engine *e,const Project *p,int lane);
void auditionDegree(Engine *e,const Project *p,int degree);
void setRepeatReady(Engine *e,int active);
void setBeatRepeat(Engine *e,int division);
void setRepeatMode(Engine *e,int reverse);
int setEchoOut(Engine *e,const Project *p,int held);
void previewVocoder(Engine *e,Sample s,int pad);
void preview(Engine *e,Sample s);
int effectiveBreath(const Engine *e,const Project *p);
void render(Engine *e,Project *p,int16_t *out,int frames);
void tryRhythm(Project *p);
int patternPasses(const Project *p);
int exportPattern(const char *dir,Project p,const Sample own[5],int cycle,char *name,RenderProgress progress,void *context);
int exportLoop(const char *dir,Project p,const Sample own[5],char *name);
void songSlug(char out[20],const char *title);
int writeMicClip(const char *dir,const int16_t *pcm,int frames,char name[48]);
int writeSongTake(const char *dir,const char *title,int bpm,const int16_t *pcm,int frames,char *name);
int writeTake(const char *dir,int bpm,const int16_t *pcm,int frames,char *name);
int loadWav(const char *path,Sample *s);
enum { SONG_UNREADABLE=0, SONG_OK=1, SONG_NEWER=-2, SONG_IO=-3 };
int projectStatus(const char *dir,Project *p);
int saveProject(const char *dir,const Project *p);
int readBackup(const char *dir,Project *p);
int deleteSongFiles(const char *dir,unsigned expectedRevision);
int readProject(const char *dir,Project *p);

