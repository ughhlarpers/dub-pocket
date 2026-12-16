#pragma once
#include "audio.h"
#include "performance.h"
#include "phrase_edit.h"
#include "micclip.h"
#include "clipview.h"
#include "album.h"
enum {GRID,KIT,PATTERN,FX,REC,VOICE,SAMPLES,WORD_ECHO,SONGS,ARRANGE,MIXER,DRUMS,BASSLINE,LOOK,COMPOSE,MIC_PAGE,LIBRARY,QUICK_START,ALBUM_PAGE,ALBUM_PICK,STAGE_PAGE,PADS,STEP_PAGE,PACKS,HEALTH,STUDIO_PAGE,XY_PAGE,HARMONY_PAGE,DJ_PAGE,CUE_PAGE,STYLE_PAGE,MOOD_PAGE,MOOD_EDIT,HOUSE_PAGE,DRAW_PAGE,LIVE_PAGE,TRACK_PAGE,SYNTH_PAGE,TONES_PAGE,SET_PAGE,CUT_PAGE,PULSE_PAGE,PLAY_FX,PRINT_PAGE,VOCODER_PAGE,LIVE_VOX,MASTER_PAGE,VHS_PAGE,STEMS_PAGE,THROWS_PAGE,CHORD_PADS,SWEEP_PAGE,MUTE_GRID};
static inline int hasBarButtons(int page){
    return page==GRID||page==VOICE||page==DRUMS||page==BASSLINE||page==STEP_PAGE;
}
typedef struct {
    uint8_t airGrid[32][4];int airAt,airCount,airBar,airProgress;int inkBar,inkAt,inkErase;uint8_t inkHeard[32];
    uint8_t airGlow[4],airPitch[4];
    int checkConfirm,setIndex,setCount,setReady,setJump,setHold,setEcho,setEnd;char setNext[20];
    int droneNotes[3],dronePhase[3];
    Gravity gravity;int gravityBar;float gravityPhase;
    int grooveTarget,grooveBar,bowlForce,bowlPhase,bowlWriting,bowlSteps;
    PhraseEdit draft;int editingText,voiceBusy,deleteMode,deleteSlot;
    int vocStyle,vocWet,vocReady,vocCount,vocPad,vocMic,vocConfirm,vocMajor;
    int masterMeter,shineArm,shineSub,shineWrite,shineInput;
    int singWrite,singLoop,singSource,singStack,singFormant,singOn,singLevel,singStyle,singBars,singPeak,singReady;
    int liveReady,printLive,printFrom,printBars,printReady,printLength,printSource,printTempo;
    uint8_t printPeaks[96];
    int remix,remixWrite,remixRate,remixPad,remixLit;uint16_t attacks;uint8_t cutLength[16];
    int fxTab,rootPad,qualityPad,majorPad,cutPad,hitStep,fxBar,grainDots[4],punch;
    int planStyle,planMin,synthLane,nextPart;
    uint8_t keyCount,keyNotes[5],keyCode;
    int chordWrite,chordShift,chordSnap,chordMajor,chordQuality,chordFresh,chordLit;
    int sweepMode,sweepPoints,sweepArm,sweepPlay,sweepEffect;uint8_t sweepX[12],sweepY[12];
    int throwArm,throwLane,throwPos;uint8_t throwValue[6];
    int callWrite,callBars,callStep,callFlash,callVoice,callCount;
    int blendView,blendNow,rideState,rideBars,rideAt,rideTarget;RidePoint hand;
    int liveNext,liveNow,liveBeat,mixEQ,reduction[6];
    int chordBrush,housePick,moodBar,moodStep,moodEdit;int lesson,tools;uint8_t meters[5];int16_t scope[96],stereo[2][96];
    const WordMap *words;int wordPage,brush,bassBrush;uint8_t flash[5],pitch[64];
    char songs[SONG_PAGE_SIZE][20];int shelf;
    Performance perf;unsigned soloMask;int mixPct,mixPeak,queueEmpty,bufferMs,bufferPeak,maxVoices;
    int packBpm[4],packTime[4],packOrder,packListen;
    char packNames[4][20];int packCount,packSelected,packPage;
    ClipView clipView;int clipEdge;
    int cueSlot,cueBpm,cueArmed,cueReady,cueEcho;
    int filterNow,resNow,soundingDegree,djThrow,djOut;
    int songWrite,slipArm,slipReplay,echoArm,feedbackRead;
    int freshMode,repeatDivision,chordSlot,chordBar,studioLane,xyWrite,xyMorph,xyRoom;
    int headShape,headPick,headErase,headAt[4];
    int padMode,padWrite,padAccent,padEighth,padLane,padIndex,padLight;
    Stage stage;AlbumPlan album;char albumNames[8][20];
    int albumSlot,albumPage,albumSelected,albumSeconds,albumJob,jobTrack,jobPercent,jobTracks;int loopPart,muteBar,muteLane,selected,trackIndex,sectionBar;int song,gridMode,degree,queued,ruleLane,ruleStep,pass,soundView,soundHigh;
    Project p; int breathWrite,airValue,slice,stamp;int page,bar,step,playing,recording,seconds,writing,lane,undo,motionWrite;
    float peak[2],echo[64];
    char file[PATHLEN],status[52];
    int takeState,micTexture,micLane,micRecording,micFrames,micFirst,micLast,micEdge,micLevel;uint8_t micPeaks[MIC_BINS];
} Panel;
void drawTop(uint8_t *fb,const Panel *v);
void drawBottom(uint8_t *fb,const Panel *v);
extern const char *kits[6],*chords[3],*notes[12],*lanes[4];

