#pragma once
// Each outline and its accepted touch share the same bounds.
enum { OFF_GUIDE, INTRO_GUIDE, PAUSE_GUIDE, PLAY_GUIDE, HIT_GUIDE, UNDO_GUIDE,
    NOTES_GUIDE, PITCH_GUIDE, BASS_GUIDE, HITS_GUIDE, MUTE_GUIDE, RESTORE_GUIDE,
    RECORD_GUIDE, SAVE_GUIDE, EXPORT_GUIDE, WAIT_GUIDE, BONUS_GUIDE,
    TAKE_GUIDE, THROW_GUIDE, RELEASE_GUIDE, STOP_GUIDE, FLUSH_GUIDE, DONE_GUIDE };
typedef struct { const char *title,*action,*why; int x,y,w,h; } Lesson;
static const Lesson lessons[]={
    {0},
    {"Start a practice song","Press A to start or B to go back","Saves this song and uses a free slot for practice.",0,0,0,0},
    {"Your first loop","Tap STOP at the bottom left","Follow the white outline. Tap Skip to play now. START exits.",0,212,80,28},
    {"Start the beat","Tap PLAY in the same spot","A loop repeats. This one has two bars of 16 steps each.",0,212,80,28},
    {"Add a drum hit","Tap the outlined PERC square","Lit squares play. Rows are sounds. Time runs left to right.",166,90,17,28},
    {"Take it back","Tap UNDO at the bottom","The new hit disappears. Listen for the gap on the next pass.",80,212,80,28},
    {"Write a bass note","Tap NOTES above the grid","Each number picks a pitch that fits the song.",36,23,36,25},
    {"Pick a pitch","Tap 5 below the grid","This selects a note. Next you will place it in time.",160,182,40,28},
    {"Place your note","Tap the outlined BASS square","Listen for the higher bass note on step 8 of the first bar.",166,120,17,28},
    {"Back to the beat","Tap HITS above the grid","In Hits you can switch a square on or off with one tap.",0,23,36,25},
    {"Drop the kick","Tap KICK on the far left","The deep drum goes quiet. Its pattern stays in place.",2,60,42,28},
    {"Bring it back","Tap KICK again","Try it on the beat. You can mute any row this way.",2,60,42,28},
    {"Keep your music","Tap RECORD in the top row","This opens the save screen. Recording has not started.",213,0,53,22},
    {"Save the editable song","Tap SAVE PROJECT on the left","This keeps your notes and sounds. The last save opens at launch.",4,142,156,34},
    {"Make a sound file","Tap EXPORT LOOP","Your song is saved. Export writes both bars to a stereo WAV.",4,95,156,43},
    {"Writing your loop","Wait for the WAV filename","Keep the console on. Playback can continue.",0,0,0,0},
    {"Loop saved / bonus lesson","A to try live echo or B to end","SD /3ds/dub-pocket/exports/   B then GRID to keep playing.",0,0,0,0},
    {"Record a live take","Tap RECORD TAKE","This records the app mix including your effects. No mic needed.",4,48,312,43},
    {"Send sound to the echo","Hold the left shoulder button L","Press and hold until the next instruction. Watch the timer.",0,0,0,0},
    {"Hear the repeats","Release L when ready","The echo fades while the original beat keeps going.",0,0,0,0},
    {"Finish the recording","Tap SAVE TAKE below","This makes a separate WAV. The first loop stays on the card.",4,48,312,43},
    {"Saving your take","Wait for the WAV filename","The last two seconds capture the fading echo.",0,0,0,0},
    {"Your set is saved","Tap GRID to keep playing","Take WAV in /3ds/dub-pocket/exports/  START saves and exits.",0,0,53,22}
};
