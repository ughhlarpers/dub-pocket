# Dub Pocket 0.60.0 · Nintendo 3DS and 2DS

## Install

1. On a console already set up for the Homebrew Launcher, extract the package on your computer. Copy the included `3ds/dub-pocket/` folder into the SD card’s `3ds/` folder. The executable goes at `/3ds/dub-pocket/dub-pocket.3dsx`.
2. The console needs its DSP firmware available to libctru. If the app reports “Audio DSP unavailable,” use the console’s own DSP dump at `/3ds/dspfirm.cdc`.
3. Open **Dub Pocket** in the Homebrew Launcher. Deep Press starts playing at 126 BPM. Each kit, siren, speech model, and the English dictionary is embedded in the executable. Headphones make the stereo return easier to hear.

**For an existing installation**, replace `/3ds/dub-pocket/dub-pocket.3dsx` and merge the 78 supplied song folders into `/3ds/dub-pocket/imports/`. Keep your existing project, sample and export folders in place. **Record → Audio check** shows the installed version.

On your computer, open `PC/Studio-guide.html` from the full 0.60.0 release pack. It includes seven tracks and nine short demonstrations. The app itself only needs the 3ds folder.

## Overdub song effects

1. Open **Grid → Track**. Tap **Play** and then **Dub FX**. The button lights up as **Dub ON**. Tap **Sweep** for filter and resonance or **DJ deck** for rolls, reverses and echo.
2. Drag on Sweep, then lift. Switch to **DJ deck**. Choose **Roll** or **Reverse** and hold a beat pad. Hold **L** to send a hit to the delay or **R** to echo out. Drag Feedback while holding R. Let a beat play before your first roll or echo out.
3. Tap **Dub ON** to stop writing. In DJ deck, **Replay** queues the current section from its beginning at the next bar and switches writing off. **Song** returns to Arrange. Select a section and tap **Jump** for another pass.
4. Start another pass with **Dub FX**. New gestures replace only the controls you touch, at two positions per step. A new sweep leaves the previous rolls and echo alone. Pattern loops can still play underneath. Echo style and beat length apply to the whole project.
5. **Clear echo** removes throws, echo outs and feedback from the playing section. **Clear slip** removes rolls and reverses. **Clear part** on Sweep clears its sweeps. Y restores a previous edit and can stop playback. Leaving the song and DJ pages or stopping playback disarms writing.
6. Save the project. **Export track** prints the song with the overdubs. **Export loop** stays with the pattern. Duplicating or moving a section carries its FX with it. Writing a replacement arrangement in Stage replaces its overdubs too.

Try **Song packs → Reprise → Import a copy**. Listen at 2:03 and 3:08. The same four patterns recur with different transitions.

## Play chords by ear

1. Start a pattern and open **Grid → Harmony → Play chords**. Leave **Write** off. Tap **Home**, **Lift**, **Pull**, then **Home**. All eight pads use the same key. The upper keyboard shows the last notes played, including the octaves. The line below marks chord hits across the current bar.
2. Tap **Minor** to try Major. Choose **Plain** for three notes, **7th** for a softer extra note, **9th** for a wider chord, **Sus 4** for a suspended sound or **6th** for a different colour. These buttons change what you play next. **Home +** offers another version of Home.
3. Tap **X Write**. Play on the spaces between kicks. **Snap 1/8** gives you two landing places per beat. **Snap 1/16** gives you four. Both follow Swing. You hear a tap immediately. The timing correction applies when the eight-bar progression comes back around. The eight boxes show which bar is recording.
4. **Add hits** keeps your rhythm. Tap it for **New bar** if you want an empty rhythm to play into. The first successful tap replaces the hits in just that bar. Switching modes or rearming Write starts a new pass. Locked bars stay put. **Y** undoes one tap.
5. Tap **Write** again to disarm. **Draw** opens the same progression for exact edits. The bass follows its chord changes. **Moods → Original** brings the original chord grid back. The progression is shared across patterns.

For buttons alone, use **D-pad left, up, right, down** for the four upper pads in order. Hold **B** with the same directions for the lower pads. **X** toggles Write on this page. **A** starts and stops.

Write works in pattern playback. Leave Stage or Track and wait for a queued change. Unmute Chords and unlock the lane and bar. A keyboard note or slice already on the target step takes priority. Choose another step, or turn off the arpeggiator or slice playback if active.

## Change instruments between sections

Open **Kit → Synth → Presets**. Pick Bass or Chords. **Shared** edits every pattern that still uses the shared sound. Tap **Shared** once to copy it to the current pattern. **B only**, for example, means edits stay on B. Tap that button again to return to the shared sound. Tap **Shared** again to recall your local edits, even after reopening the song. Both rows have separate switches. The switches cover synth settings. Sample assignments and mixer levels still belong to the whole song.

Try **Avenida** at 96 BPM. Its Chords lane moves from paired strings in A to reeds, brass and organ in B, C and D. Open **Edit tone** to play with the bottom right slider.

| Sound | What to listen for |
| --- | --- |
| Palm | A muted electric string. Fret brings out the click. |
| Jangle | Octave adds a second string above the first. |
| Brass | Scoop bends up into each note. |
| Hollow | Breath adds vibrato after the attack. |
| Reese | Beat spreads two saws around a steady low note. |
| Vowel | Mouth shifts the resonant overtones. |
| Chime | Strike adds a short metallic attack. |
| Stack | Width detunes the two outer voices. |

## Throw one hit into space

1. Play **Relay Keys** at 120 BPM. Open **FX → Throws**. Tap a lane name to see its gestures. Amber shows echo. The second colour shows room.
2. Hold **Echo** on Chords just before a stab. Slide right for more, then lift. Only that lane gets the extra send. Existing mix effects still play. For dry drums, use individual sends and set Kick and Perc to zero. Word echo protects the voice lane from whole-phrase delay.
3. Tap **Write** and repeat. Lift to hear the gesture come back around. The loop follows pattern A, B, C or D. Write **Room** on the same lane without losing the echo. Each step stores two amounts for each effect.
4. Tap **Write** to return to live playing. **Loop** bypasses or restores the saved movements. **Clear** removes both sends on the selected lane in this pattern. Undo is available. Echo type and time in beats are shared with DJ deck.

## Perform a sweep

Open **FX → DJ deck → Sweep**. Start playback, choose Filter, Jet, Gate or Crush and hold the pad. Lift to hear the saved movement again. Empty parts of the loop return to the normal mix.

1. Tap **Write**. Drag from the center to the left, then back toward the center. Lift your stylus and wait for the pattern to come around. **Replay** follows the recorded position.
2. Tap **Write** again to disarm. Play a different effect over the loop, then lift to return to the recording. To replace only a few beats, arm Write again and touch those beats. A new gesture replaces the previous effect under your finger.
3. Tap **Loop** to bypass or restore the moves. **Clear** removes them from this pattern. **Undo** restores the previous edit. Each pattern stores a single effect at a time, with four positions per step. Changing patterns ends a write.
4. Save the project to keep the moves. Track and loop exports include enabled sweeps. **Select** captures a live take, including temporary overrides and D-pad rolls. Use **Write slip** on the DJ deck to save rolls and reverses alongside Sweep.

Try **Song packs → Repress → Import a copy → Grid → Track → Play**. A opens the filter, B cuts bass near the turnaround, C adds Jet and D gates the end of a breakdown. The Perc lane cuts an original disco sample into quarters. Voice carries a two-bar drum layer. The chord pads stay available.

| Pad | Left to right | Bottom to top |
| --- | --- | --- |
| Filter | Low pass through dry centre to high pass | Resonance |
| Jet | Slow to fast stereo flanging | More feedback and depth |
| Gate | Quarter, eighth, sixteenth, thirty-second | Deeper rhythmic cuts |
| Crush | Lower sample rate | Fewer bits, from 15 to 5 |

Choose Roll or Reverse on DJ deck first. On Sweep, hold a D-pad direction for a repeat while moving the stylus. The underlying song keeps time.

## Preview a song without a save slot

Open **Grid → Tools → Song → Library → Song packs**. Tap **Sort** to cycle name, tempo and duration. Choose a title and press **X Preview**. The D-pad browses one song up or down and one page left or right. Your song pauses when the preview is ready. Tap a section to jump on the next bar. **Next song** advances through the sorted list. During preview, D-pad left and right play the previous and next song. **B** or **Back** returns to your own session. Cancelling during loading may take until the current sample or speech phrase finishes.

Only **Import a copy** needs a free slot. It saves your current project and loads an editable copy. **Pack mine** exports your own project and its samples. Finish a recording, cue or export before previewing.

## Automatic performance

Use the same download for every 3DS and 2DS. **Record → Audio check** shows what Dub Pocket detected. Model detection runs at startup and needs no internet. Older models are experimental. Test on headphones before playing out.

| Console | Default | Audio queue | Display target at rest |
| --- | --- | --- | --- |
| New 3DS, New 3DS XL, New 2DS XL | Auto Full | 3 blocks | 30 fps |
| Original 3DS, 3DS XL, 2DS | Auto Lite | 4 blocks | 20 fps |

Both profiles keep 32,728 Hz stereo, 24 voice slots, four independent Heads and the same song format. The extra 256 frames give older systems about 7.8 ms more buffering. The queue size stays fixed for the session. A touch starts a redraw immediately. While dragging, Lite targets 30 fps when there is room.

If the model lookup fails, the app asks the system whether it has the faster CPU. If neither check works, it starts in Lite. On older models **FX → D-pad up/down** plays the selected siren rising or falling. **FX → D-pad left/right** changes chords. Use the touch buttons in Stage to queue harmony. L and R still throw echo and room.

**Leave Auto on** for most sessions. Under load the first step slows screen updates. If load stays high, **Guard** fades the live VHS cloud from four overlapping grains to two. A live take or resample captures what you hear. The four grains return automatically as load drops. Offline exports always use the full effect.

Tap the model row to cycle **Auto → Lite → Full → Auto** for this launch. Lite keeps the automatic protections and slows idle visuals. Full turns off the adaptive changes. Nothing here edits your song.

**Record the 30-minute test set.** Install the full SD pack with its original imports. Leave at least 300 MB free after installation. Plug in the console, keep the lid open and start at low volume. Under Record, open Audio check. Leave the profile on Auto. Tap **30 min set**, then **Start + Rec**. This saves the current song and resets the counters. It uses eight example songs directly from imports without taking up library slots.

Leave the controls alone for a comparable run. The set adds delay and room throws, changes tempo seven times and ends with Tracking. Wait for the recording to finish saving, then press B twice and save the report. If a song fails to load, press X to retry and note the time. Select ends recording early. The WAV and report are in the exports folder.

**Save a test report.** Open Record → Audio check → Reset. Play a song and record a take. Finish the take, wait for the WAV to save, then return and tap Save report. Find the next numbered `Audio-check-0001.txt` in `/3ds/dub-pocket/exports/`. It contains counters and the console model, without audio, project names or lyrics. It stays offline.

Seconds rendered measures delivered mix blocks, including silence. Seconds playing and recording count only their respective active blocks. A peak above 100% means one mix block took longer than the time it covers. A queued buffer can cover a slow block. Check Empty queue events and listen for interruptions. Note any audible problem even if all counters look fine. A take can stop early when the SD card falls behind. The report counts those stops separately.

**Older app and newer project.** If Library shows Update required, back up the card and use a build that supports that song. Check SD means Dub Pocket could not safely read the file. Both rotating saves stay protected. This protection starts in 0.57.1. Keep older versions away from newer projects.

**Quick check** — Play Tracking with VHS on. Reset in Audio check, let it run for 30 seconds, then look at Empty queue events. The target is zero. If you hear glitches, note the model, profile, Peak block and Empty queue events.

## VHS

Tap **FX → VHS → Worn VHS** while music plays. The top left button shows the active pattern. Tap it to switch the effects off and back on. The bottom row has four starting sounds. Tap a slider label for a hint and drag the bar to adjust it.

- **Reverse** plays overlapping pieces of the Room tail backwards. Listen for a swell after the note.
- **Clouds** scatters four short overlapping fragments from that same room. Some run backwards or at half speed. Turn up Room or the individual Room sends if these two effects sound quiet.
- **Cassette** softens loud peaks and rolls off the highs across the stereo mix.
- **Drift** moves the four Heads independently across the stereo field and spreads the reverse and granular returns. Keep kick and bass Room sends down for a steady center.
- **Wear** bends the pitch of Heads, adds faint hiss that follows the music, darkens the mix and introduces soft dips in volume.

In a live set the room tail carries across the song change. A held part catches a new note in the incoming song.

Each pattern saves its own settings. **Copy to all** replaces the VHS settings on A through D. **Reset** clears only the current pattern. **Y** undoes an edit. The separate Tape switch on each Head stacks with Wear.

Open **Song packs → Tracking → Import a copy**, then **Grid → Track → Play**. At 1:22 the nylon guitar and flute meet a held string part. At 2:03 the beat thins and the tape starts to buckle. The comparison plays a passage from 2:08 twice, with VHS off first and on at 0:12.5. The two excerpts are matched for loudness. Both full WAVs keep their original levels.

## Freeze a part and loop Shimmer

1. Start playback. Tap **Pattern → Heads**, then **Start four parts** if needed. Select a part and tap its sound name with the arrow.
2. Tap **Freeze** while a note rings. This sustains that part's current synth voices. If silent, it waits for a note. Two bars beside a name mark a held part. Tap **Release** to let the sound decay. The clock keeps moving, so the next notes land in time. **Tape** adds gentle pitch drift to this part across every pattern.
3. Open **FX → Master**. Make sure some sound reaches Room. Set the starting Shimmer level, then tap **Rec sweep**. Drag **Shimmer** while the beat plays. Lift to loop. Record for the full pattern to replace the whole curve or touch up just a few beats.
4. **Clear loop** returns to manual Shimmer. **Y** undoes your last edit. Each pattern remembers its own four holds and one shared Shimmer curve, sampled four times per step. Save the song to keep them. Stopping releases the actual voices. Restarting catches new notes.

**Still** is a 74 BPM slushwave track made with the built-in instruments. Open **Song packs → Still → Import a copy**, then **Grid → Track → Play**. Listen for sustained marimba in B, nylon in C and felt piano in D. A lets every phrase move freely. MIDI carries note events only. Use the WAV or editable pack to hear the sustains and effects.

## Master and freeze

Open **FX → Master**. Try it on **Inlet** from Song packs. Tap **Import a copy**, then **Grid → Track → Play**.

1. Send some sound to Room. Lift **Shimmer** to mix a soft octave above the room tail. Try a sparse piano note.
2. Tap **Freeze** as that note rings. The room holds indefinitely during playback while you play fresh notes over it. Tap **Release** to let the room follow the beat again. Freeze is saved per pattern. The held audio itself is temporary. Inlet uses D for the held sections.
3. Choose **Warm**, **Club** or **Air**. Drag **Low**, **Mid** and **High** for tone. **Width** spreads the stereo image while keeping the low end centered. **Glue** turns down peaks together in both channels. Watch the amber strip and use **Output** to balance the volume.
4. Tap **Master on** to bypass the final processing. Tap **Bypassed** to bring it back. Shimmer and Freeze stay active either way. **Reset** clears the mastering settings. These controls apply across the song.

For the new instruments open **Pattern → Heads**, pick a part and tap the sound name. Cycle through to Felt piano, Nylon, Marimba or Flute. Each is synthesized offline.

## Play four phrases

1. While your beat plays, tap **Pattern → Heads → Start four parts**. Four short melodies start in key. The top screen shows their positions. **Y** undoes an edit.
2. Tap a name along the top of the touch screen to select its row. Drag across the grid. Higher squares play higher notes from the current chord. Tap **Erase** and draw over notes to add rests. **New notes** replaces only the selected line.
3. Use **− Length** and **steps +** to choose 1–16 cells. Shortening hides the extra notes. Tap the direction to cycle Forward, Reverse, Bounce and Wander. Wander chooses a repeatable sequence of positions.
4. The speed number counts sixteenth notes. **1/1** moves every step. **1/4** moves once per beat. **1/16** moves once per bar. Each part keeps its own position across pattern changes.
5. Tap the sound name with the arrow, choose one of twelve sounds and drag Color, Attack, Decay or Width. New strikes use your changes. **Reset tone** centers those four sliders. Tap **Notes** to return.
6. Slide **Level** to balance each part. Tap **On** to mute one. The A–D buttons choose which patterns let that part through. A rest keeps the clock moving. Use the Air + sends for echo and room on the combined layer.
7. Save the project to keep the four phrases. **Loop** prints the chosen pattern length. **Cycle** normally captures at least 32 bars of evolution. Independent lengths and Wander can continue beyond that window. **Track** follows your arrangement. The four parts share the Air stem.

**Hear Tidal** in Song packs → Song-Tidal-114-00001 → Grid → Track → Play. Strings bounce through 13 cells, electric piano runs forward through 15, the pad reverses through seven, and Glass wanders across 11. Pattern A leaves space for the keys and pad. B adds strings. C and D allow all four.

## Record voice motion

1. Start playback, plug in headphones and open **Voice → Vocoder → Live mic**. Start the mic or choose **Words** or **Hold** with a typed phrase. Choose **Lead**.
2. Tap **Write**. When **Armed** changes to **Writing** at the pattern start, slide Formant and tap Trio or Choir. Recording lasts one pattern. The bar buttons set the length of the audio grab, independently of the motion.
3. With **Loop on**, sing something new. The saved movements repeat on the new input. They follow swing and belong to the current pattern. Tap **Loop** for manual control or to restore the move. Moving the slider or tapping a harmony also switches to manual.
4. Tap **Write** again to replace the gesture. Tap it during recording to cancel. Switching patterns before completion also cancels. Volume and Chord/Low/Pulse are manual.
5. Save the project to keep the controls. The app never restarts the mic automatically. To keep the actual performance, use **Grab voice** followed by **Chops > Chord**, or record a take. A live input must be active for the motion to sound. Offline export plays captured samples.

**Higher** uses the built-in voice twice. Pattern A contains a saved gesture. The Chord lane slices the replayed vocal. Voice carries the sustained vowel part. Open Song-Higher-130-00001 and use **Grid → Track → Play**. The first drop lands at 0:59.

## Stack your voice

1. Plug in headphones. Start the groove and open **Voice → Vocoder → Live mic**. Tap **Vol** to cycle levels. Start low.
2. Tap **Start mic** and sing a steady note. Switch from **Lead** to **Trio** to **Choir** while singing. Lead follows the nearest chord tone it detects. Trio adds two other tones. Choir adds an octave, detuned doubles and stereo spread. **Classic** uses the chord without tracking your pitch. The original voice stays in the blend for clarity.
3. Drag **Formant** toward **Deep** or **Light** to change the vowel color. Tap the center to reset. Moving the slider switches recorded motion to manual. Try **Low** for a lower synth layer or **Pulse** for a buzzy edge.
4. Tap **Grab voice** after a complete bar. This captures the sound of your changes. The slider moves are baked into the stereo sample. Tap **Chops > Chord** to replace the Chord sound and cut the grab into 16 pieces. **Y** undoes the assignment.

**No mic needed.** In Voice, apply a typed phrase. Back on Live mic, tap **Words** for one word per beat, or **Hold** for one stretched vowel per bar. Playback starts at the next downbeat. The text repeats. Tap the active source at the top to stop before switching inputs. Starting a new input clears unsaved history.

**Try Stay** in Song packs → Song-Stay-132-00001 → Grid → Track → Play. The Voice lane holds a choir made from “Oh, air, you, ah.” Chord plays slices of “Stay with me now. Move a little closer. All I want tonight. You and I, alone.” Both use the built-in speech engine. The demo runs on PC with scripted controls.

## Sing with the chords

1. Plug in headphones to prevent feedback. Start your groove. Choose **Voice → Vocoder → Live mic**. Tap **Start mic**. Sing or speak and watch the pink input meter. Try **Chord** to keep the words clear, **Low** for a deeper voice or **Pulse** for a sharper sound. Start at **Vol 25** and raise it to taste.
2. Pick **1, 2 or 4 bars** within the pattern length and eight seconds. Four bars need 120 BPM or faster. Sing from a downbeat. Once the next downbeat completes your phrase, tap **Grab voice** before another bar ends. It saves only the processed voice, before the shared filter, delay and reverb. Leave playback running until the grab starts.
3. Wait for **Chops > Chord** to light up. Tapping it replaces the shared Chord sound, resets slice settings and writes 16 cuts to the current pattern. **Y** undoes the edit. The WAV stays in the samples folder. Try **Chops** to rearrange the words.
4. Tap **MIC ON** to stop listening. Leaving this page also stops the mic. Starting it again clears the rolling history. Previously saved WAVs stay on disk.

Try **Song-Relay-136-00001** in Song packs, then **Grid → Track → Play**. The demo feeds built-in speech into the live processor on a PC. It uses a four-bar voice grab and resampled keys. Test on headphones before a performance.

## Turn a voice into chops

**Start with words.** Open **Voice**. If a recording is assigned, tap **Use synthesized phrase** first. Pick a speaker, tap **Edit**, enter some words and choose **Apply + hear**. Try *Hold me close tonight, feel the rush*. Choose **Clear** for crisp consonants. Tap **Vocoder**.

**Start with your mic.** Open **Voice > Vocoder > Mic**. Use headphones. Tap **Record microphone**, speak or sing with small pauses, then stop within eight seconds. Set **Trim start** and **Trim end** on the waveform. Tap **Vocoder** at the top right. This uses the raw trim, even when a stretch mode is selected. To keep the dry recording on SD, tap **Save WAV** before leaving the mic screen.

1. Pick **Bright**, **Low** for an octave down, or **Fifths** for an extra harmony. Tap **Wet** to step through the blend in tens. After 100 it wraps to zero. For *Pressure* try F minor, Bright and 60% wet.
2. Tap **Make WAV**. The background worker saves a new eight-second bank in `/3ds/dub-pocket/samples/`. It uses the current key and a minor melody, or major when the opening mood chord uses the major scale. Pitches stay fixed after rendering. Changing a setting or the source needs another **Make WAV**.
3. Tap any numbered pad or **Hear bank**. The 16 half-second pads use speech word boundaries or gaps in recorded audio. Short phrases cycle at different pitches. Long words may speed up. Closely connected syllables can land together. The amber marks show the first set of cuts.
4. **Use on Chord** asks before changing your project. **Yes / Replace** assigns the bank as the shared Chord sound, replaces the current pattern's chord steps, resets shared slice effects and mutes Voice. Press **Y** immediately to undo. Other patterns also use the new Chord sound. Save a copy first if you want to keep both versions.
5. Use **FX > Play FX > Chops** to rearrange the hits, reverse a slice or send a word to echo. Unmute Voice to hear the original lane again. Saving the song keeps the WAV assignment. Keep the sample with your song or export a song pack.

For the finished example, import **Pressure** from **Grid > New > Open saved songs > Song packs** and use **Grid > Track > Play**. The Voice lane holds resampled keys and Chord plays the vocoded words. The original text is still in the project. Restoring synthesized speech replaces the backing on Voice, so work on a copy to experiment.

## Record sirens

1. Start a loop. Open **FX** and tap **UKG** to select and hear it. Flick the C-stick up or down to try both directions.
2. Choose 1, 2, 4, 8 or 16 bars beside **Rec sirens**. This sets the length of the next recording. Each pattern has its own loop.
3. Tap **Rec sirens**. Wait for **REC** at the next bar. Tap any siren or flick the C-stick. The loop remembers the sound, direction and your timing within each swung step. Up to 64 hits fit, including several on one step.
4. At the end, let go and listen. The recording repeats automatically. **Pause** leaves the echoes ringing. **Replay** rejoins at the current beat. **Clear** removes this pattern's siren hits. Press **Y** immediately after clearing to undo.
5. A new pass replaces the old one only when you finish with at least one hit. **Cancel**, stopping early or changing pattern early keeps the previous recording. Save the song after recording. Use **Cycle** for a siren loop longer than the drum pattern. Loop export still follows the drum pattern length.

Try **Grid > New > Open saved songs > Song packs > Signal Mix**. Use **Grid > Track > Play** with the displayed time for the full mix. The Chord lane plays 16 vocoded syllables prepared on PC with Flite. The Voice lane plays the four-bar chord backing printed in Dub Pocket. Open **FX > Play FX > Chops** to rearrange the vocals. Each pattern has two siren gestures over 16 bars. Short sections play only the opening bars of that pattern.

## Try the new sounds

Open **Grid > New > Open saved songs > Song packs**. Pick **Signal** for a swinging garage loop. Open **FX**, tap **UKG**, then flick up and down between snare hits. Record a take to keep your siren performance. The project saves the selected sound.

- In **Kit > Drum steps**, tap **Machine kit** to switch to **Hand kit**. Pick a sound and tap steps. Lane keeps the usual percussion sound. For a güiro rhythm put Guiro on steps 1, 3 and 4. Set velocity to 92, 64 and 55. Values below 80 play short strokes. Leaving velocity unset alternates strokes. In **Calle Ocho** the Voice lane holds a resampled güiro and keyboard backing.
- In **Kit > Bass line**, tap **Full** twice for a five-step loop like **Offset**. The first five steps repeat across the bar. Keep tapping to return to Full. The rest of the notes stay intact.
- In **Kit > User WAVs > Tone FX**, tap the lane until it says Chord. Tap **FX off** to cycle through Phaser, Wow and Both. **7 sharp** raises keyboard note 7 a semitone, useful for a run into 8.

## Record and replay a morph

1. Load **Transfer**, **Teclas** or **Mist** from **Grid > New > Open saved songs > Song packs**. Use Track for the full performance. Use pattern playback to write moves. Pick two patterns of equal length.
2. Open **Grid > Live > Morph**. Choose a destination. Tap the **4 bars** button beside Write to cycle through 4, 8, 16 and 48 bars. The row above controls automatic sweeps separately.
3. Tap **Write**. If stopped, press Play. Wait for **WRITE** at the next pattern start. Move the Circle Pad left and right or drag the bar. Tap another valid destination during the pass to record that switch too. The original pattern button brings the amount to zero while writing.
4. At the end, release the pad and watch the graph repeat. **Cancel** during a pass keeps the previous recording. **Undo** restores the previous edit after completion. **Pause** holds the current setting. **Replay** starts the stored movement again. Moving the bar manually takes over without deleting the saved pass.
5. Save your song. Each source pattern remembers its own moves. Consecutive song sections playing the same pattern continue the pass. Switching source starts its pass from the beginning. For a full cycle try A to B, B to C, C to D and D to A.

Write captures the horizontal position and destination once per sixteenth on the song clock. Lane timing and FX settings remain editable. Vertical filter movement, individual button presses and the final sound are separate. Use **Record** for a stereo take.

## Morph between patterns

1. Open **Grid > New > Open saved songs > Song packs > Undertow**. Play pattern A and open **Grid > Live > Morph**. The saved trip takes 96 bars each way. For a quick listen tap **8 bars**. Automatic movement follows the song clock and rests briefly at each end.
2. Drag the wide bar or nudge the Circle Pad left or right to take over. **Hand** holds your position. Up and down still change the filter. Tap **Record** to capture the performance, then **Save take**.
3. Tap the timing under each lane to cycle through **Even**, **Early**, **Late** and **Hold**. Hold keeps the original lane. Locked lanes stay put. Try Bass early and Chord late. Shared notes can change decay, tuning, drive or filter settings smoothly between explicit values. Different notes swap on steps, one attack at a time.
4. **FX same** keeps your settings. **FX low**, **FX space** and **FX steel** move the existing FX control toward its low, spacious or driven end. Your voice, key, instrument patches and mixer stay shared. Use per-note Wave for contrasting synth sounds.
5. For your own song, write two patterns of equal length. Play the source, choose **To B** or another available destination and move the bar. A dash means unwritten or a different length. Tap the source marked **OFF** to clear the route. Each source saves its own route. Leaving Live keeps it running. Automatic timing and a held position save with the song. Use Write to loop freehand morph gestures.

## Make the groove evolve

Open **Grid > New > Open saved songs > Song packs > Rotor**. Start Track to hear all 210 bars. For hands-on edits, play pattern D in pattern playback. Choose **Grid > Hits**, hold a lit step, tap **Sound** and choose a lane.

- Tap **Drive >**. Draw more **Drive** on a few accents for grit. Choose **Evolve** and lift a few columns to move the filter on synth notes or stretch and shorten kicks and hats. Each lane follows a shared swell plus a slower independent cycle.
- Tap **Chance >**. Leave the main beats on Auto. Raise an extra hit halfway for a 50% chance on each visit. **Roll** fits two to four attacks inside that step. Chance decides once for the whole roll.
- On Bass and Chord tap **Wave >** to choose a different oscillator per synth note. Use an active synth patch. Samples keep their own sound. Tap **Tone >** to return.
- Drag to the bottom for Auto. Chance on Auto always passes the chance check. The timing rules still apply. Cycle export captures at least 32 bars with Chance or Evolve active. Loop keeps the original pattern length. Start the track from the beginning for repeatable variations.

## Draw sound per note

1. Open **Grid > New > Open saved songs > Song packs** and load **Contact**. Play pattern B. In **Grid** choose **Hits**, hold a lit step and tap **Sound**.
2. Tap **Bass > Resonance**. Drag up on one lit column for a sharper whistle. Drag across several notes to draw a shape. **Cutoff** changes the brightness separately. **Chord** has the same controls. Notes already ringing keep their sound.
3. Try **Kick > Kick decay**. Leave a long first hit and shorten the next to make room for bass. **Tune** shifts each drum hit by up to four semitones either way.
4. Select pattern C and try **Perc > Hat open**. **Rise all** spreads the opening over all four bars. Snare and clap hits stay put. Try **Fall all** to hear the opposite. Both skip pinned hits. Unlock a locked lane before editing.
5. Drag to the bottom for **Auto** on one step. **Clear bar** resets the selected control for this bar. **Undo** reverses the last edit. Return to pattern playback to edit if the arrangement is running.

## Edit a single hit

1. Open **Grid > New > Open saved songs > Song packs** and load **Same Side**. Use pattern playback. Open **FX > Play FX > Chops > Step FX**.
2. **05 S1** means step 5 plays slice 1. A dash marks an empty step. Use **< Chops** to add a slice there. Tap **Bar** to cycle through the pattern. The upper amber line marks edited hits and the lower one shows playback.
3. In pattern A, bar 1, select **05 S1**. Tap **Reverse** to turn it forward. Step 01 still plays the original. Tap Y to undo. Press A to stop if you want to audition each hit as you select it.
4. Select **09 S1**. Pitch is down 12 semitones. Tap the left or right half of Pitch, Filter, Attack or Gate to decrease or increase it. Step 13 uses Echo 3. Marking a hit for echo focuses automatic delay on tagged hits and pads for that pattern. Explicit throws and programmed sends can still sound.
5. **Clear** removes the edits from that step and keeps the note. Returning an individual control to its pad value releases just that control. Other controls follow pad changes. Edits stay on the step when you rotate or swap the order.
6. Writing a replacement slice in Chops or Remix clears the old hit settings. Jam leaves them intact. Unpin protected steps and unlock Chord before editing. Stop Track or leave Stage to edit the pattern. Save the project when you like the result.

Use **Grid > Track** for the full 127 BPM arrangement. **Chorus 113** and **Fifths** are the original sources.

## Edit one slice

1. Import **Double Back** from **Grid > New > Open saved songs > Song packs**. Start the groove. Tap **FX > Play FX > Chops > Remix > Edit**. On your own groove you can also start with **Record > Grab last 1 bar > Chops / Chord**.
2. Tap **06**. Switch Reverse to Forward and listen for the change. Edits apply at the next hit. Stop with A to audition individual pads.
3. Tap **10**. Tap the left half of Pitch to lower it or the right half to raise it. Pitch changes playback speed like a record. At −12 the pad plays an octave down at half speed. The next slice cuts it off.
4. Filter moves from four low-pass settings through Off to four high-pass settings. Attack fades the start in. Gate shortens the hit. Try **03** for a short filtered stab and **13** for a slower attack.
5. Tap **15**. Echo cycles through Off and three send levels. With a pad send enabled, automatic master and lane delay sends give way to the marked pads while Chops is active. Explicit step sends, word echo, live throws and existing tails can still sound. Echo time, style and feedback are shared. Turn off the last pad send to restore automatic delay routing.
6. **Reset** clears just the selected pad. **Y** undoes the last edit. **< Pads** returns to live playing. R marks reverse, E marks echo and + or − marks pitch changes. An asterisk marks other edits. Settings follow pad numbers across patterns, including Rotate and Swap. Replacing the Chord sample clears them.

**Double Back** uses the two-bar **Downstroke** capture at 104 BPM with a separate **Unison** line. The finished track plays at 124 BPM. Use **Grid > Track** to play the full arrangement.

## Remix a sample

1. Try **Grid > New > Open saved songs > Song packs > Offcut**. Keep the pattern playing. Or use **Record > Grab last 1 bar > Chops / Chord** on your own groove.
2. Open **FX > Play FX > Chops**. If the second button says **Even**, tap it for **Smart**. Amber marks show where the sampler found sharp attacks. It also divides longer tails to give you 16 pads. With fewer than two clear attacks, use Even. Tap Smart again to turn slicing off. This changes playback across patterns and leaves the original WAV intact.
3. Tap **Remix**. Tap a pad, hold for repeats or slide between pads. Each tap takes the next eighth note. Tap **1/8** to switch to sixteenths. The latest pad wins if you tap twice before the next division. The short line shows relative slice length. Stop with A to audition individual cuts.
4. **Jam** plays over the current pattern without writing steps. It replaces Chord hits on the divisions you play. The other steps continue. Try holding a pad and moving the Circle Pad together.
5. Tap **Jam** to arm **Write** during normal pattern playback. Play the pads again. Each hit replaces the slice and resets the accent, repeats, velocity and rule at that step. Locked Chord lanes and pinned steps are protected. **Y** undoes a stroke. Tap Write to return to Jam. Tap **< Steps** for detailed edits.
6. Save the project to keep the sequence. The app rebuilds the hit map from audio on import. Keep the WAV with the project. Earlier versions can reject Smart songs or load an earlier save. Back up songs and samples before updating.

**Offcut** uses a two-bar piano phrase from **Keys 110**. Smart found the attacks and four performances rearranged the phrase at 123 BPM. **Upper 123** supplies the strings. Choose **Grid > Track** for the full arrangement.

## Grab what just played

1. Start a groove. Move the Circle Pad and tap L for echo. After the next downbeat tap **Record > Grab last 1 bar**. Playback continues. The previous complete bar includes the stereo master, mutes, filter moves and effect returns. Any echo after that bar stays outside the cut.
2. For longer clips choose **Record > Resample > Live** and select 2 or 4 bars. The Record shortcut follows that length for this session. Tap **Grab last** after enough bars have played. The eight-second limit allows four bars from 120 BPM. Stopping, switching songs or changing tempo starts fresh history. The buffer runs in RAM during regular playback, outside the continuous Set player. Finish Save take and other file jobs before grabbing.
3. Wait for the new waveform marked **Live**. Tap **Chops / Chord** to get sixteen slices. Pick a slice and tap steps to move it. This replaces Chord and mutes the other parts to avoid doubling the mix. **Y** undoes that assignment. You can also use Pad or Layer. Layer keeps the original parts audible.
4. If the pattern is shorter than the grab, increase its length in Pattern before applying Chops or Layer. When playing Track, stop Track before assigning. An unsuccessful grab keeps the previous waveform.

Try **Relay Club** in Song packs. Play the arrangement from **Grid > Track**. Its Chord sample holds keys, bass and percussion. Voice holds the reeds. The two 108 BPM performances play at 125 BPM. The Rhodes and Reeds packs contain the source grooves before the live gestures.

## Resample a pattern

1. Open a groove. If Track is playing, stop it and select the pattern you want. For a quick test, import **Side A** or **Overtones** from **Grid > New > Open saved songs > Song packs**.
2. Open **Record > Resample**. Select **Chord** for just the keys, **Drums** for kick and percussion, **Music** for bass and chord, or **Full mix** for everything you left playing. Isolated groups turn on their selected lanes. Full mix keeps your mutes.
3. Choose 1, 2 or 4 bars. Each capture can last up to eight seconds. Four bars fit at 120 BPM or faster. A short pattern repeats if needed. To place a longer capture as cuts or a layer, first increase the destination pattern length.
4. Tap **Capture pattern**. It renders the current pattern from step one with saved automation and effects in the background. Play can continue. Live gestures after tapping are outside this snapshot. Use Save take to record a performance.
5. Tap **Hear** when the waveform appears. Stop the transport first to hear the capture alone. Check the source and tempo below the waveform. The capture stays available until replaced or the app closes. Change songs to carry a sound into another project.
6. Choose one destination below. **Y** undoes an assignment. Save a copy first if you want to keep both versions of a song. Capture writes a unique stereo Print WAV in the samples folder for song recall. Applying uses the audio already in memory. Keep these files with your projects.

### Three ways to play it

- **Chops / Chord** replaces the Chord sound and lays all 16 cuts in order across the selected number of bars. Tap an S pad, then a step to change its slice. Hold a D-pad direction for a temporary rearrangement.
- **Pad / Chord** turns the recording into a sustained texture. Each bar starts at a different position in the recording when the capture spans multiple bars. Try Length, Scatter and Oct up. Use **Pattern > Play pads > Keys** to play it at different pitches.
- **Layer / Voice** replaces Voice with the captured loop. It leaves the chord sound and chop map available for a second part. The loop triggers on step one and repeats at the chosen interval. Mute the original parts yourself if they double the layer.

Chops and Pad replace the active pattern's chord steps and the shared Chord instrument. They mute the original drums on a drum capture, bass on a Music capture and other parts on a Full mix capture. Unmute what you need. The **Clean** button cycles through Drive and Phase for applied captures. Phase adds an eight-bar stereo sweep. Chops and Layer follow tempo like a record, so faster playback raises pitch. Pad scans the sample independently.

### Inside the two arrangements

- **Refraction** starts with a two-bar Chord capture from **Overtones**. Try switching the grain pitch and recalling B. The finished track runs 4:43 including the tail.
- **Overtime** uses a two-bar Full mix capture of **Side A** with the kick muted plus a Chord capture of **Violas** on Voice. The captures move from 106 to 126 BPM. Listen for the string reply at 0:46. The finished track runs 4:21.

Import either finished song and use **Grid > Track > Play** with the displayed time for the full arrangement. Each comes with its own audio. You can import the source projects separately to make your own cuts.

## Play FX in two taps

Tap **FX > Play FX**. The four pages share one song. Use **Y** for Undo and **Select** to capture the performance. **Record > Save project** keeps your edits.

### Try the two new songs

1. Go to **Grid > New > Open saved songs > Song packs**. Import **Afterimage** or **Pressing**. The SD ZIP includes both and the original keyboard sample. Keep the Pressing samples folder beside session0.dp.
2. Use **Grid > Track > Play** with the displayed duration for the full arrangement. The regular transport loops a pattern. Track WAV adds two seconds of tail.
3. On **Afterimage**, open **FX > Play FX > Grains**. Try Amount at zero, then slide it up. Switch Fifth to Oct up. Hold Throw to maximize the octave layer, then release. Tap **Acid / AB > Recall B** for a bouncing arpeggio or **Recall A** to restore the texture.
4. On **Pressing**, open **FX > Play FX > Chops**. Hold D-pad left to mirror slice numbers, right to rotate four places, up to swap pairs, down for normal order. Release to return to the saved order. The song keeps running. Save a take to hear these temporary changes later.

### Make a progression

Choose **Chords**. Tap Minor or Major, select a chord type and audition the seven pads. Try **9th** for Afterimage. **Build 8 bars** writes an eight-bar chord path. Repeat to try another shape. Lock bars you like in Moods first. Bass notes follow the path. The original note grid stays editable. The chord path uses the current rhythm. **Rhythm** cycles timing and **Draw** opens individual steps. An explicit section harmony can override the chord path during a track.

**Arp up**, **Arp down** and **Bounce** play individual chord tones in eighths on active bars. **Chord** restores normal timing. Unlock the chord lane first. Build or Arp switches away from an active slice map. You can turn Chops back on to use it again.

### Shape the grains

Amount blends a layer of short overlapping fragments from the chord lane. Length adjusts each fragment from about 31 to 154 ms. Scatter spreads the read positions across recent sound. Pitch choices affect the grains only. The dots show the progress of the four windows. Allow a moment for the buffer to fill. The chord lane sends the result into its normal echo and room settings. Drums and bass bypass the granular stage.

### Chop a recording

1. Choose **Chops > Load WAV**. Preview and assign a recording to Chord, or use Mic sampler and Save + use on that lane. Open **Tone FX > Chops** to return. Try a two-bar phrase recorded at the project tempo. The sixteen equal slices play at their recorded speed.
2. Tap S1 through S16 to hear individual slices. Tap a lower square to place the selected slice. Tap the same square again with the same slice selected to erase. **Bar** moves through the pattern. Each new slice cuts the previous one short.
3. The order button cycles Normal, Reverse, Rotate and Swap. Reverse mirrors the order without reversing audio inside a slice. Chops uses the chord lane grid. Empty map positions are silent except for explicit four-way chops. Turning off Chops restores the instrument and retains the map.
4. Try **Tone FX** on Chord with 12 bit and a 150 Hz high pass. Raise Duck in **Grid > Mixer > Pulse** to give the kick more room.

### Add a reply and compare two settings

**Acid / AB** adds an upper acid line on the bass strip. Offbeat, Skip and Drive change its rhythm. Res changes the shared squelch control. Unlock Bass first. **Save FX A** and **Save FX B** store grain settings, arp direction, acid pattern and chop mode/order. Recall changes those controls immediately. The slots leave notes, mix, resonance and sample assignments alone. MIDI carries note events and slice numbers starting at note 60. Use WAV for the sound and effects.

## Six songs to take apart

Open **Grid > New > Open saved songs > Song packs**. Import a song, then use **Grid > Track > Play** with the displayed duration for its full arrangement.

- **Still Air** layers Cloud with a drone and moving notes. Slide Drift to change the motion between the left and right channels.
- **Patio** plays at 95 BPM. Pattern C plays fast runs over the same cumbia pulse. Try Bellows on the Reeds sound.
- **Half Light** uses swung drums and Tine keys. Hammer brings out the attack of accented notes.
- **Circuit** pairs a short Pluck with sliding acid bass. Pick brings out the initial attack.
- **Crossing** uses short Cloud attacks over a steady trance kick.
- **Palma** plays a four-slice percussion sample made for the song. Try its hits individually on the Perc lane.

## Play the controls

1. **Kit > Synth > Presets** has Tine, Reeds, Pluck and Cloud in row four. Choose Chords or Bass first. Tap a preset, then return to Synth to adjust the controls.
2. **Grid > Mixer > Pulse** keeps percussion level, Hits, swing and bass ducking together. Lower Hits to thin the percussion. Return it to 100 for the original pattern. Locks, pinned steps, slices, rules and written rolls are protected. Level changes loudness separately.
3. **Grid > Harmony > House > Draw** lets you tap a chord and place it on a step. Tap the chord type to cycle through five colors. Together, Strum up, Down and Slow change chord attacks across the song. Single notes stay on time. MIDI exports chord notes together. Use WAV for strum timing.
4. **Kit > User samples > Tone FX** works on each instrument lane, including the voice lane. Tap the lane name to change lanes. Try 12 bit for subtle grit or 8 bit for a stronger effect. High pass removes lows. Low pass softens highs. Tap Hear to audition the lane or Reset lane to clear just these effects. The settings save with the song and leave the WAV untouched.

## Play a continuous set

1. For the demo, import **01 After**, **02 Loop**, **03 Skip** and **04 North** through **Grid > New > Open saved songs > Song packs**. You can also use your own songs. Each plays its saved Track arrangement.
2. Open **Record > Album**. Choose an empty draft using the title at the top. Tap **Add songs** and tap the songs in order, then **Done**. Move the selected entry left or right if needed.
3. Tap **Set + Rec** to record from the first beat through the last song and its effects tail. Select ends the recording early. The SD meter shows audio waiting to be written. Red means the writer is falling behind. For playback alone, tap **Play set**. The first song loads, then the next song loads in the background. Read the next title and bars remaining on the touch screen. The player changes tempo on the incoming downbeat. The previous delay and room continue across the change. Echo on adds a throw over the last beat. Echo off skips that throw.
4. **A** holds the current arrangement section. Tap again to let it advance. **X** queues the loaded song for the next bar. Press X again to cancel before the downbeat. If loading runs late, the last section repeats. If loading fails, check the files and tap X to retry.
5. Hold **L** for echo or **R** for room. **Select** starts or finishes a stereo take. Press it before the first change to record across songs. The file uses the song and tempo at the start of recording. Wait for the take to finish saving. Press **B** twice to exit. Your original song stays in the editor.

The player changes songs at a bar boundary. For a smooth blend choose compatible tempos and leave room for the previous echo. It does not stretch audio or mix two full rhythm sections together. Export album still makes separate WAV files. Use Record in Play set for a single continuous WAV.

## Explore the new synth sounds

Open **Kit > Synth > Chords**. Tap **More** until you see Strings, Glass, Drawbar and Tape EP. Tap one and press Hear. Try longer attacks on Strings, a low Bright setting and high Sweep on Glass, or short Length on Drawbar. Variation changes the four knobs. Undo brings back the previous settings.

The Chords lane layers three oscillators. Bass uses a single centered oscillator. In Moods, lock a bar and tap **Another**. Each new progression uses the previous notes to pick its next path. Save a phrase you want to revisit. Repeats are possible.

## Arrange one groove automatically

1. Open a groove and leave the pattern you like selected. Tap **Grid > Track > Auto**. Choose 3 to 6 minutes. Auto starts at four minutes. Duration rounds to whole bars, up to 256 bars.
2. Tap **Build copy** once. The original saves first. A free song slot holds the new arrangement and playback starts. If a track is already running, stop it before building another copy.
3. Follow the top line. It counts down to the next change. Tap any of the 16 parts to jump there on the next bar. The playhead and drum, note and FX movement continue through section changes.
4. To edit, stop playback and tap a part. **Role** cycles the transition behavior. Intro and Outro shape the edges. Beat keeps a steady groove. Break darkens the sound. Build opens the filter and raises the sends. Faster builds can double percussion hits and leave a short gap for the Drop. Drop opens the sound and can play an answer after eight bars. Free turns off automatic gestures for that part.
5. **Edit part** changes the pattern, bar count and lanes. The generated lane switches are editable separately from Role. All parts initially use the pattern you chose. Changes to that pattern affect every part using it.
6. Use **Track WAV** to export the saved arrangement. **Save Take** also records your live jumps and throws. To listen again, tap the timed Play button. Build copy creates a fresh arrangement.

Try **Arc 128** from Song packs. Press **Grid > Track > Play 5:00**. The first drop lands at 1:30, the break starts at 2:15, and the second drop arrives at 3:15. The WAV adds a two-second tail.

## Add fills without rewriting your beat

1. Press Play and open **Grid > Mixer > Move > Drums**. If all six rows are off, tap **Try**. For a ready-made example load **Relay 120** instead.
2. Listen for eight bars. Amber flashes mark added hits. Tap the name of a row for help. Tap its bar count to choose 2, 4, 8, 16 or 32 bars. Depth at the left turns that row off.
3. **Kick** adds a soft pickup before an existing kick. **Hats** answer nearby hits. **Rim** adds taps midway through a phrase. **Open** looks for an empty offbeat. **Roll** doubles a late percussion hit. **Fill** decorates the last beat of the phrase. Higher depth can add more hits. For a subtle ending, turn off the other rows and set Fill to 25 at 8 bars.
4. Tap **Reset** to silence these additions. **Undo** brings back your settings. Save the project to keep the movement. Export **Cycle** for the full repeating phrase or record a take for live changes.

Try checks tempo, kick placement and percussion density. It skips kick pickups when the pattern lacks a four-on-the-floor pulse. Sparse grooves get a lighter starting point. Empty bars on a drum lane stay empty. Add a kick or percussion hit first if you want that lane to respond. Locks, pinned steps, slices, programmed repeats and rules take priority. Live variations and Gravity preview temporarily suspend automatic drum movement.

## Move notes, filters and effects

1. Load **Phase 112** and press Play. Open **Grid > Mixer > Move** and tap **Notes FX** in the top row. Tap **Levels** to return.
2. Tap a row name for help. Tap its bar count to cycle through 4, 8, 16, 32 and 64 bars. Drag Depth right for more movement. Left turns that row off. Amber marks show the current amount.
3. **Bass** picks other notes from the scale, leaving step one of each bar alone. **Chord** changes the final voice of each stab or the pitch of a single keys step. Locked lanes, pinned notes, manual pad hits and sample slices stay as played. The original notes remain editable.
4. **Cutoff** darkens the main filter. **Reso** raises resonance. Both start from your settings or recorded filter motion. For an obvious sweep, start with an open filter and low resonance.
5. **Echo** and **Room** dip the signal entering each effect. Set up audible sends first. Existing tails continue. Hold L or R to override that dip. Word echo and programmed echo throws keep their own sends.
6. Tap **Reset** to switch off the six rows on this page. Tap Undo to compare. Save the song to keep the settings. Cycle includes the longest clock. Save Take includes live gestures.

The Phase 112 demo begins with organ and keys. The supplied groove has the rhythm section on so you can try every row immediately. The video also includes scripted mutes, timbre changes and throws. These are performance choices outside the saved groove.

## Let each instrument fade at its own speed

1. Open **Contour 120** from the imports. Press Play. Tap **Grid > Mixer > Move**.
2. Watch the amber marks. Each shows how far the sound has faded. Tap the bars beside Perc to choose 4, 8, 16, 32 or 64 bars for a complete fade and return.
3. Slide Depth left to keep a part steady. At 50 it dips to half its usual level. At 100 it dips to silence. The kick starts at zero depth so the beat stays solid.
4. Try 8 bars for hats, 16 for bass, 32 for chords and 64 for Air +. The lanes start at different points so they take turns coming forward. Air + moves the whole ambience group together. For independent pitch motion, use Air's own Move control.
5. **Reset** clears all six depths. Undo restores them. Save the project to keep these settings. Use **Cycle** for the full movement or **Save Take** to include your live changes.

The Contour 120 pack holds the starting groove with all instruments available. The video performs the intro, breakdown, sound changes and outro live in a scripted host render.

## Send just the chords into echo

1. Load **Return 120** from the supplied imports. Press Play. Open **Grid > Live**. Tap **Recall A** for dry chords. Tap **Recall B** and listen for repeats between the hits. Give each change a bar.
2. Open **Mixer > Sends**. Slide **Chord / Echo** for repeats or **Chord / Room** for space. Leave Kick, Perc and Bass at zero. L and R boost the sends. For longer repeats adjust feedback in FX.
3. On older songs the whole mix goes to FX. Touching a slider switches to **By lane**. Tap **By lane** to go back to **Full mix** without losing the slider positions. Use **Live > Store A** or **Store B** to remember the routing and amounts with your mix.

These sliders feed the regular effects. Programmed throws, word echo, sirens and the DJ Echo Out effect have their own paths. If you still hear repeats, let old echoes fade and check those controls.

## Hold a chord beneath the beat

Open **Pattern > Bowl > Drone**. Choose **Organ**, **Strings** or **Choir**. The notes follow your chord changes even in the gaps between stabs. Raise **Level** to bring them forward. Slide **Color** right to brighten them. Tap **Off** to release them.

**FX sends** takes you straight to the mixer. The **Air +** row shares echo and room across Drone, Air, Ink, Bowl and weather. The drone sound belongs to the song. Mix A and B recall its shared sends. Use the sixth audio stem to take the sound into another studio. MIDI leaves the drone out.

## Add percussion with Gravity

1. Press Play. Open **Pattern > Grooves > Gravity**. For just the current bar, open **Kit > Drum steps > Gravity** instead. The original rhythm stays in place.
2. Drag across a row to choose where its first bounce lands. Tap the number on the right to cycle through one to eight hits. Tap the sound name on the left to silence or enable that row.
3. Look at the strip below the balls. White marks your existing beat. Color shows proposed additions. Dim landings lose to existing hits, pinned steps, step rules or another ball. Perc has room for one sound per step. The lower rows win ties.
4. Tap **Preview** to hear the original, then **Original** to hear the preview again. **Mix it up** changes the spacing and starting positions. **All bars** cycles through individual bars. The count on **Keep** covers all selected bars.
5. Tap **Keep** to add the colored hits. Edit them immediately in Drum steps. Press **Y** to undo the whole addition. Back or another page discards the preview. Save and export after Keep. Live takes include what you hear during preview.

If nothing changes, check Perc on Grid for mute and Pattern for a lane lock. A full bar has no gaps. Try a sparser bar. The **Gravity 120** song pack contains the editable result at 0:32 in the demo.

## Draw a melody with Ink

1. Start a groove and tap **Pattern > Ink**. Draw from left to right. Left is earlier, right is later. Higher means higher pitch. Each column holds one note. Each stroke gets one Undo.
2. Lift the stylus to leave a gap. Tap **Erase** and drag across columns to clear notes. Tap **Draw** to write again. Tap the sound name to cycle through Pluck, Glass and Pad. Slide **Level** to balance the melody.
3. Try **+** on a blank bar for a five-hit starting phrase. On an existing line, tap **−** or **+** to spread fewer or more hits across the bar. Tap the hit count to space the existing notes evenly. **Shift** moves every hit one step later, wrapping at the end.
4. Tap **Reply > 2** to write an answer into bar 2. This replaces that bar. Press **Y** to undo. **Bar 1** and **Bar 2** choose the bar to edit. **2 bars** switches back to looping just bar 1 without deleting bar 2.
5. Change chords. Your drawn heights pick notes from each new chord. The upper trace shows the last two bars of triggered pitches. **Ink on** mutes the part without erasing it.

Ink is one shared phrase per song. It plays alongside Air. For a two-bar phrase on a one-bar beat, export **Cycle**. Ink shares the sixth WAV stem with Air and Bowl and exports on MIDI channel 5. Save the project to keep editing.

To try the demo, import **Ink 120** from **Grid > New > Open saved songs > Song packs**. The pack holds the groove at 0:16. The video also performs live changes.

## Give bass notes room

With a groove playing, open **Kit > Bass line**. Tap a choice above the step grid. Listen for the change on the next bass hit.

- **One at a time** lets each note sustain until the next one takes over. New songs start here.
- **Short hits** leaves gaps between notes. Try this when bass covers the kick.
- **Let ring** allows notes to overlap. Try this for a flowing line with space between hits.

The choice applies to the whole bass lane across patterns. You can still draw a Pluck or Slide on a single step. Press **Y** to undo. Older projects keep their previous sound until you choose a mode. For less bass volume, use Grid > Mixer.

## Play House 120

Open **Grid > New > Open saved songs > Song packs**. Import **House 120** and press Play. The pack contains the editable groove. Round analog releases the previous bass note on each new hit. Try muting bass and percussion, then bring them back one at a time. The video adds live mutes, filter sweeps and throws.

- Tap **Pattern > Grooves**. Choose **Drums**, **Bass** or **Both**, then tap a rhythm. The bottom strip switches between all bars and a single bar. Locked lanes and pinned steps stay put. Press **Y** to undo.
- Open **Pattern > Air** and start Air. Tap the pattern name to cycle through Slow, Pulse, Drift and eight melodic rhythms. Try one head with Follow on. If a phrase is caught, release it with Evolve to hear a new pattern.
- Open **Pattern > Bowl**. Tap Rain, Wind or Shore and slide Weather level. Circle the rim with the stylus. Tap **Write 2 bars** and circle again. Replay starts after 32 steps. **Clear motion** erases the gesture. Dry turns off weather.
- A live take keeps at least two seconds of release and can extend to twelve seconds for long echoes. Loop length stays exact. Air, bowl and weather share the sixth stem.

## Catch a melody

1. Start a groove. Tap **Pattern > Air > Start Air**. The new part plays alongside your chords and drums. Tap **Pluck** to switch to Glass or Pad.
2. Watch the four rows. Each reads a shared melody at a different speed. Tap **Slow** for Pulse or Drift. Choose one to four parts. Tap the level strip to set volume. **Chance** changes how often notes play. **Follow** tracks chord changes and **Root** stays in the home key.
3. Like what you just heard? Tap **Catch 2 bars** after 32 steps. The last two bars repeat at their original positions with fixed pitches, even if you change chords. Effects and the chosen sound remain live.
4. Pick **Bar 1** or **Bar 2**. Tap a note to erase it. Tapping an empty step adds that row's default pitch in the project key. Use **Undo** to restore a removed pitch. Tap **Evolve** to generate again. The layer is shared across the song.
5. **Record > Save project** keeps the phrase. For one-bar patterns, use **Cycle** to include both bars. Loop exports exactly the chosen pattern length. With Air enabled, stems include **06-Air** and MIDI uses channel 4 for Air. MIDI captures note starts, not synth timbre or tails.

### Let a caught phrase change with the song

- Tap **Fixed** to switch to **Follow**. The captured notes move to fit each chord. Timing and rests stay put. Tap **Follow** to hear the original pitches again.
- Tap **Move** to choose 8, 16, 32 or 64 bars, then Off. Move switches on Follow. The notes spread out and come back over the selected span. The number on the left shows the current bar. The movement follows the song clock, so switching it on halfway through a cycle starts in the middle.
- The grid is your original phrase. The upper screen shows the pitches that actually play. After two full bars, tap **Keep sound** to replace the phrase with the latest two bars of notes. This returns to Fixed. Press **Y** to undo. Tone and effects stay editable.
- **Record > Cycle** includes the selected movement span. **Loop** keeps the pattern length. A full 64-bar cycle takes longer to render.

To recreate the comparison, import **Motion 120**. Open **Pattern > Air** and tap **Follow** to hear the fixed version. Toggle back to hear the melody adapt. The pack holds the main groove at 0:48. The performance video adds manual changes.

To try the example, open **Grid > New > Open saved songs > Song packs**. Import a copy of **Dub 120** from the Air pack. Press Play if stopped. Open **Pattern > Air** to change the caught notes.

## Delete a song

Open **Song > Library > Delete song**, tap the song, then check its number and name. Tap **Delete** to permanently free that slot. **Cancel** or B keeps it. Samples and exports stay on the SD card. If the song is in an album, remove it from the album first. Clear any loaded DJ cue before deleting. Deleting the open song switches to another saved song, or starts a fresh one if it was the last.

## Try the new sounds

1. Tap **Grid → New → House**. Open **Kit → Synth → Presets**. Choose **Bass**, tap **Dub Sub**, then try **Acid 303**. Each choice replaces that lane's sound. While playing, listen for the next note. When stopped, a tap plays a preview. **Hear** plays it again and **Undo** takes you back.
2. Switch to **Chords**. Try Garage EP, Dub Chord or Slush Pad. **Edit tone** opens the sliders. Tap **More >** to switch between two sets of four waves. Each tap also plays the corresponding wave in the other set.
3. Try **Kit → Sound edit → Kick**. Punch, Rumble, Snap and Sub are the new drums. Switch to **Perc** and try Shut, Metal, Shake and Ride. Painted percussion hits keep their own sound. **Kit** in the bank grid selects the factory voice for that lane. To hear a WAV again, assign it in User WAVs.

## Perform an arrangement

Import **D minor 126** from **Grid → New → Open saved songs → Song packs**. Choose **Import a copy**. Open **Grid → Track** and tap **Play** beside the time. Return to **Grid → Live**.

- **Break**, **Fill** and **Answer** take priority over the automatic move for one bar. Tap **Cancel** to clear a gesture. X can fill the current bar.
- **Previous**, **Restart** and **Next** jump on the next bar. Restart goes to the start of this part. **No jump** cancels the queued jump. A gesture can travel with a jump.
- The top screen shows what you hear. A part can silence a lane even if you enabled it on the bottom screen.
- **Select** starts a take. Try **DJ FX** and hold L for an echo. Press **Select** again to finish. Stop the arrangement to get the A/B mix buttons back.

## Take the parts into another studio

**Grid → Track → Stems → Grouped** exports five stereo WAVs, plus an Air file when active, in a newly numbered folder under `/3ds/dub-pocket/exports/`. Line up kick, percussion, bass, chords and voice at time zero in your DAW. All have the same length and two-second tail. Empty or muted lanes can be silent. Each pass runs the arrangement with its own effect returns. The sum can sound different from the stereo master because effects and compression react to their input.

If Heads are active, **Split Heads** creates ten files. File 06 contains Air without the Heads. Files 07 through 10 hold the four individual instruments. Import them at the same start time. Check the displayed size against the free space on your SD card. A four-minute split set takes about 317 MB. **Cancel export** removes the unfinished set.

Wait for the folder name before exiting. Stems render the saved musical structure and current edits. Use **Record take** to capture jumps, live gestures and manual playing.

## Turn a loop into a track

1. Open **Grid → New** and try House, Garage or Trance. Tap squares until you like the beat. To start with a finished example, use **Grid → New → Open saved songs → Song packs** and import a copy of F minor 120, Cumbia 96 or Trance 138. For an imported song, skip to step 3 and tap the timed Play button.
2. Tap **Grid → Track**. Pick **Club** for a build and return, **Two peaks** for two rises or **Ambient** for more space. Pick 3 to 6 minutes. **Build copy** saves the original and starts a new song in a free slot. These three shapes use related patterns. Use Auto to arrange just the selected pattern. Times round to whole bars, up to 256 bars. The timed Play button shows the actual length.
3. Follow the line on top. Width shows how many bars a part lasts. Height shows its Energy setting. Tap a numbered part while playing to go there on the next bar. The letter is the pattern it uses. The button with a time starts or stops the arrangement. Use **Play loop** for a single pattern when the arrangement is stopped.
4. Stop the arrangement. Tap a part, then **Energy** to cycle through automatic changes or Manual. **Edit part** lets you set its pattern, length and muted lanes. Go back with **Grid → Track**. Tap **Grid → Save** to keep changes.
5. Export **Track WAV** to hear the arrangement with its sounds and a two-second tail. Choose **MIDI** to edit bass on channel 1, chords on 2 and drums on 10 in another sequencer. MIDI uses approximate note lengths. Assign instruments there. Voice, FX, recorded audio and live gestures stay out of MIDI. Use a live take to capture your performance. Find exports in `/3ds/dub-pocket/exports/`.

## Shape a sound by ear

Open **Kit → Synth**, choose **Bass** or **Chords** and tap **Saw**. Press **Hear**. Drag **Attack** right and listen again. A short attack hits immediately. A longer one fades in. Watch the outline on top as you move **Length** to let the sound ring. **Bright** adds upper harmonics. **Sweep** makes the note start brighter and mellow as it plays. Try Bell, Pulse or Organ. **Variation** changes the settings. **Reset** restores the selected wave. Tap **Synth on** to hear your previous kit sound. Tap **Use synth** to switch back.

## Play a live set in one minute

Open **Grid → Live**. The top display follows what plays. The lower row of lit names shows which lanes you enabled. Tap a name to silence that lane. Tap again to bring it back.

1. Tap **Store A**. Mute Kick and turn the filter down with the Circle Pad. Tap **Store B**. Each button replaces its stored mix. Undo can reverse that edit.
2. Tap **Recall A**. When playing, the mix changes on the next bar. A stopped song changes immediately. The moving dots show your position. A and B remember mutes, levels, pan, EQ, compression, cutoff, resonance, delay amount, room and morph. Recorded movements still drive their controls.
3. Tap **Record** at bottom right. Tap **Fill** and listen to the last beats of the next bar. Try **Answer** to change the rhythm of bass and chords for one bar. Hold **L** for an echo, then release it and tap **Break** to drop kick and bass for one bar.
4. Tap **Recall B**, listen, then return to **Recall A**. Tap **Save take** and wait for the filename. Take audio includes performance gestures. The saved song retains the two mixes and the last recalled settings. The sequence of button presses lives in the audio recording.
5. Tap **Grid → Save**. To repeat the performance with the bundled example, open **Grid → Tools → Song → Library → Song packs**, select **Night Ferry Live**, then **Import a copy**. It already has two mixes.

**One queued action at a time.** Another tap replaces the pending action. **Cancel** clears the queue and ends a temporary gesture. Press **X** on Live for a percussion hit and a fill on the current bar when there is time. At the final step it queues the next bar. Stage and Arrange use their own section controls.

**Write a part** changes the editable song. Try **New bass**, **New perc** or **New stabs**. The generator listens for gaps between kick, chord and bass hits, leaving other lanes, locked rows and pinned cells alone. With a mood on, New stabs changes the rhythm across eight bars and preserves locked bars and the chord progression. Tap **Undo** if you preferred the previous part.

## Shape the sound

Open **Kit → Sound edit**, tap a lane and try any bank. Press has a hard kick, chrome hat, stacked sub and organ. Tine has a clap, FM bass and a stereo electric piano. Drift pairs chorus bass with a moving pad. Bite has a short kick, tick rim, square acid and a sharp stab. Each choice affects one lane. Try Press kick and hat, Bite bass and Tine chords together.

**Grid → Mixer** puts volume and pan under the stylus. Hold a lane name for solo. Tap **EQ** to drag the low and high bands and linked stereo compression independently for all five lanes. The two tone scales run from -10 through flat at zero to +10. Compression is off at the left. Try Low +2 and Comp 30 on the kick, then Low -3 on keys to leave room for bass. Tap **Mix** to return. Tap **Live** to store the mix.

## Recover an earlier song

Keep a separate copy of projects and samples before installing. On first save of an older song, Dub Pocket keeps its original project file as **pre15.dp** in the song folder. To recover it, open the upgraded song, then **Record → Audio check → Open backup**. Recovery needs a free slot and keeps the current song. If a different pre-upgrade file already exists, it is kept under a numbered name such as pre15-001.dp. The backup references existing samples. It does not contain the WAVs. New 0.15 songs use two rotating saves and have no pre-upgrade copy.

## Start playing in two taps

**Tap New, then a style.** If the first lesson is open, tap **Skip** at bottom right first. The current song is saved before the new one starts. Each choice uses a free slot. **Open saved songs** returns to the library. For another take on the same idea, try **Change** on the grid.

**Try one thing at a time.** Tap a square to add or remove a sound. Tap **Kick** on the left to silence it, then again to bring it back. **Undo** reverses an edit. **Change** varies the groove while leaving empty rows, hand edits, locks and programmed rules alone. **Mixer** controls loudness. **Save** keeps your editable song. **Record** makes audio files.

**Find your way back.** Tap **Grid** at the upper left to return to the simple controls. **Tools** shows the note numbers, accents, repeat rules, filter dials and **Song** button. The guided lesson opens these tools for you. Restart it from **Record → Guide**.

**Read the upper screen.** A white column marks the playing step. The five little instruments move when triggered. The bars estimate peak voice levels before the master effects. The green trace shows recent output and amber shows the echo. The top follows the playing bar while you choose the bar to edit below. **Kit → Colors** changes only the palette.

**Choose a sound.** Tap the arrows on **Kit** to hear each preset. In **Sound edit**, choose a row and tap **08** for a deep kick or tight hat, **09** for a shorter punch, open hat or acid bass, or **Reed** for a skin drum, scraper, plucked bass or reed organ. Percussion steps with an individual painted sound keep it. Choose **Lane** in Drum steps to use your new sound on those steps. In **Kit → Bass line**, **Try acid** selects Acid drive. Tap **Squelch** to change its bite. The six sirens on FX now repeat by themselves, even with word-only echo.

**Keep a backup before upgrading.** This version reads older projects. New saves use DP52. Older builds can open a stale version or fail to read the song. Never save over a newer project from an older build. Copy both projects and samples before changing versions.

## First loop from start to finish

**Before you start** Turn the volume low, open Dub Pocket and turn it up slowly. No samples, Wi-Fi or music theory are needed. Read the upper screen. Tap the white outline on the lower screen with the stylus. A, B, L and START mean physical buttons. Take as long as you like. The guide ignores stray taps.

**Already have songs?** Open **Record → Guide** between Audio check and Recover takes. Finish any recording or export first. Press **A** to save the current song and make a separate Practice song in a free slot. Press **B** to cancel. If all 32 slots are full, follow these instructions on a song you want to edit instead. You can follow the pictures in PC/Studio-guide.html.

1. **Listen.** Deep Press plays automatically on a fresh install. Tap **Stop** at bottom left. Tap **Play** in the same place. If it stays quiet, check the console volume and headphone connection. If a DSP message appears, follow Install above.

2. **Change one beat.** A row is one sound. Kick is the low drum, Perc adds rhythm, Bass plays low notes and Chord plays several notes together. The 16 squares run left to right. A bright square plays. The grid stays on bar 1 while the song plays both bars. Tap the outlined empty square in **Perc**, directly left of the column marked 9. Let both bars pass, then tap **Undo** at the bottom. The square goes dark again.

3. **Add a note.** Tap **Notes** above the grid. Tap **5** below it. Tap the outlined square on the **Bass** row immediately left of 9. You should see a 5. Listen for the new note every time bar 1 comes round. Tap **Hits** above the grid to return to switching sounds on and off.

4. **Make a break.** Tap the **Kick** label itself. Red means muted. Let the beat thin out, then tap **Kick** again. All the drum hits come back.

5. **Keep the song.** Tap **Record** in the top row, then **Save project** on the left. Look for **Project saved**. This stores the editable song on the SD card. Record is a page name. Opening it does not start recording.

6. **Make a file to share.** Tap **Export loop**. Wait for a filename beginning with Loop and ending in .wav. This is a stereo audio file of both bars. You can press **B** now, then tap **Grid** to keep editing. For a live performance instead, continue with the bonus below.

7. **Optional live recording.** Press **A** at the bonus prompt. Tap **Record take**. Once the timer starts, hold the left shoulder button **L** for a few beats, release it and listen to the echo fade. Tap **Save take**. Wait for the Take filename, then tap **Grid**. This second file contains your performance, including the echo. It leaves your Loop file intact.

8. **Exit and return.** Wait for writing to finish. Press **START** to save and exit. Launch Dub Pocket again to resume the last saved song. To find another one, tap **Grid → New → Open saved songs**, use the bottom shelf arrows and tap its name.

9. **Listen elsewhere.** After exiting, power down before removing the card. On a computer open **3ds → dub-pocket → exports**. Copy the Loop or Take WAV to the computer and open it in a music player. Leave the projects folder in place for editing on the 3DS.

**If you get stuck** Press **B** to end the guide. It keeps edits and finishes an active lesson take. To restart, use **Record → Guide**. Each confirmed replay uses a new song slot. On a save or export error, read the bottom line of the upper screen. Retry the outlined action if available. If the card is full, wait for writing to finish, exit and power down before making space. A .part file is unfinished. Use **Record → Recover takes** after making space.

**Try your own idea** On Grid, tap a dark square once to add a hit, tap it again to remove it or use **Undo**. Tap **Bar >** at bottom right to edit bar 2. Tap **Tools → Song A → Rename** to name your song, then **Record → Save project**.

## House chords in a minute

1. Open **Grid → Harmony → House**. Try **Piano bounce**, **Garage skip** and **Dub pockets** over the same drums. Each tile shows two bars. Taller marks indicate an answering chord or a pickup.
2. Tap **Draw**. Choose a bar at the top. The underline follows playback while the selected bar stays put. Tap **Clear bar** to start empty or keep the existing hits.
3. Pick a chord from the second row. Tap **3, 7, 11, 15** under the little dashes. These hits sit halfway between four steady kicks. Tap the same chord on the same square to erase it. Pick another chord and tap an occupied square to replace just that hit.
4. From bar 1 tap **Copy to bar 2**. Pick another chord and tap step 15 for a different ending. Try moving the last hit to 16 for a push into the next bar. Bar 8 copies back to bar 1. **Undo** reverses a copy.
5. **Major / Minor** and **Triad / 7th / 9th / Sus4 / 6th** change what you paint next. Tap **Moods** and tap a bar to protect it. **Another** changes the chords over your timing. **Rhythm** replaces unlocked timing. **Original** lets you hear the underlying song.
6. **Grid → Save** keeps the editable song. **Record → Cycle** captures all eight bars. Back up projects before updating. Older builds cannot read songs saved with House or Draw timing.

To skip presets, go straight to **Grid → Harmony → Draw**. On a song without a mood, the first edit starts a progression on the home chord using the existing grid rhythm. Clear removes attacks from that bar. The bass still has a root to follow. On the main grid, toggling a drawn hit changes just that displayed bar. Use Draw to reach all eight.

## Pick a mood

**Try this first.** Tap **Grid → Harmony** under the squares. Tap **Deep**, listen for a few bars, then tap **Euphoric**. The notes change while your instruments and drum pattern stay put. Use **Original** to compare, then **Hear mood** to return. If you hear no chords, check that the Chord row is audible and has hits, or choose a Rhythm.

**Another** gives you another eight-bar version of the selected mood. The bass follows the new chord roots, keeping your programmed scale degrees in the song. The engine chooses inversions that keep the notes close as chords change. Some phrases use the last existing chord hit in a bar as a passing chord. Try **Nostalgic**, **Hypnotic**, **Dark**, **Floating**, **Funky** and **Tropical**.

**Rhythm** cycles through Grid, Offbeat, Skip, Sparse, Push, Pulse, Tresillo and Answer. Grid uses your own hits. The seven alternatives replace the timing of chord hits while the mood plays. Pinned grid cells and manually added chord strikes still count. The small marks on each bar show its rhythm. A different rhythm can make a passing chord silent if no note falls on it.

**Tap a bar to keep it.** The highlighted bar keeps its progression and rhythm when you try another mood or rhythm. Tap again to unlock. The moving underline follows the playing bar. Use **Undo** to go back. The top monitor shows what you hear. The lower grid shows the first pass of the pattern, which can differ on later locked bars.

**Edit one chord.** Tap **Edit steps**, choose a bar and one of the sixteen steps, then tap a note name. It sounds immediately and repeats on that step. Tap Major or Minor to switch scales for that change. Cycle the chord button through triad, seventh, ninth, suspended fourth and sixth. Clear change removes a manual change and its extra strike. Grid hits remain. Step one always needs a starting chord. Use Lock bar before generating again.

**Keep the whole phrase.** Use **Save** for the editable song. Tap **Record** and choose **Cycle** for audio of all eight bars. A four-pass rule on a four-bar pattern extends the cycle to sixteen bars. **Export loop** still prints only the current one, two or four bars. Home, Lift, Tension and the back triggers switch to held harmony. Tap the mood again to resume. Stage and Arrange sections with an explicit chord override the mood, so choose Follow to let the progression play.

**Play the demo.** Open **Grid → New → Open saved songs → Song packs**, tap **Evening Swim**, then **Import a copy**. Tap **Harmony**. The demo starts with Deep. Tap **Another** to explore new answers. Older listening clips used the earlier chord generator. The listening clips use a common level and short fades at the boundaries.

## Shape the groove while playing

On **Grid → Tools**, the two dials beside the step tools are **CUT** (filter cutoff) and **RES** (resonance). Touch a dial and drag up or right to raise it, down or left to lower it. You can cross the grid while dragging. The Circle Pad does both at once: up/down for cutoff and right/left for resonance. Raising resonance emphasizes the cutoff frequency on the bass and chords while the drum hits stay present.

Tap **Tools → Write** on the grid, play a sweep, then tap **Write** again to loop both gestures. The saved movement follows the sequence through playback and export. Moving the cutoff manually takes control back from the recorded sweep. You can re-enable it in **FX → Replay motion**. **Home**, **Lift** and **Tension** on Grid switch a cycling song to a held chord. Re-enable its stored progression in **Pattern → Chord path**.

## Switch songs during a take

Start a pattern, then open **FX → DJ deck → Cue song**. The current song is saved on entry. Choose a second saved song from any shelf. Its samples and vocal load in the background. The launch button shows both tempos when the cue is ready. Missing files leave the playing song in place.

Press **SELECT** to record the set. Choose **Echo throw** to feed the last part of the outgoing beat into the current delay, or **Straight cut** to skip that extra send. Tap **Launch**. The new loop starts on the next bar at its own saved tempo. Existing effect tails continue. Tap **Cancel launch** before the boundary to keep the cue ready. For a full beat of echo, launch at least one beat ahead. The new loop starts on its saved pattern. Finish Arrange playback before entering Cue song.

Press SELECT again to finish a single stereo take. The WAV name uses the first song and its starting tempo. A live transition changes the tempo inside that file. The editable songs keep their own tempos.

## Perform a DJ transition

Open **FX → DJ deck**. Tap **Echo** to cycle through Classic, Clean, Tape and Space. Tap **Time** to cycle through the four beat lengths. Clean keeps the repeats distinct, Tape darkens them and Space uses multiple stereo taps. The **Feedback** strip sets how long repeats last in Clean, Tape and Space, with an internal 80% ceiling. **Classic** recalls the morph-dependent delay, or the selected-word feedback when word echo is active.

Hold **L** or **Hold echo** to send the mix into the return. Release it to let the repeats decay. For an echo-out, let a beat play on the deck, then hold **R** or **Echo out**. It catches the preceding quarter note and takes the dry mix out while the echo rings. Release to bring the song back at its current position.

Select **Roll** or **Reverse**. Hold one of the four subdivision pads or use the D-pad. Roll repeats for as long as you hold it. Reverse plays that slice backward once. Early release returns to the current beat. **SELECT** records the performance, including the slip and echo-out gestures, into a stereo take. Track and loop exports include enabled slip and sweep loops.

## Loop Echo Out and feedback

1. Start playback, open **FX → DJ deck**, choose Clean and let one beat play. Tap **Write echo**.
2. Hold **R** to drop the dry mix and echo the last beat. Drag **Feedback** to the right for a longer tail. Release R to bring the groove back in time. The **Echo out** pad also works.
3. Lift and listen as the pattern repeats. You can record the hold first and draw the feedback on the next pass. The slider and hold keep separate data. Each records four positions per step. Playback starts at the beginning of the recorded position, so a live tap can replay slightly earlier. If you start a song with an echo-out, it needs a beat of history before it can capture sound.
4. Tap **Write echo** again to disarm before improvising. **Echo loop** bypasses or restores both moves. **Clear echo** removes only these two moves in this pattern. Tap **Undo** to restore them. Leaving the deck disarms writing. Slip and Sweep keep their own loops.
5. Save the project to keep your moves. Track and loop WAVs include all three enabled lanes. **Select** records temporary live overrides too. Feedback returns to the underlying mix where no slider movement was recorded. Recorded values also control Classic while the curve is active.

Try **Song packs → Minuit → Import a copy → Grid → Track → Play**. Around 0:55, pattern C thins the groove, repeats the last beat and raises feedback as the rolls get shorter. Pattern D brings the bass back at 1:03. Try bypassing Echo loop during C to hear the same passage with Slip and Sweep alone.

## Record rolls and reverses

1. Start a groove and let at least one beat play so the deck has audio to catch. Open **FX → DJ deck**. Tap **Write slip**.
2. Choose **Roll** and hold a subdivision pad. Lift, select **Reverse**, then hold a different pad. Both gestures repeat when the pattern comes around. A reverse plays once per hold. Switch Write slip off to jam over the recording.
3. To play both effects with two hands, leave Write slip armed and go directly to **Sweep**. Use the D-pad for the selected slip mode while dragging the stylus. Down plays a quarter note, left an eighth, right a sixteenth and up an eighth-note triplet. Tap **Write** on Sweep if you want to record that movement too.
4. **Slip loop** bypasses or restores only the slip recording. **Clear slip** erases this pattern's rolls and reverses. **Undo** restores the previous edit. Sweep has separate controls. Save the project before leaving.

Each pattern records four positions per sixteenth note. A live hold overrides the saved subdivision. The underlying beat keeps moving and the sweep processes the result. A slip at the very start of a cold launch needs a little history and can be silent on its first pass. Echo Out has a separate recording lane.

Try **Song packs → Cutback → Import a copy → Grid → Track → Play**. Watch pattern C build and D drop. Listen at 1:01 and 2:32. The Chords lane rearranges 16 cuts from an original sample. The Perc lane adds four accent cuts and Voice plays the drum layer.

## Make something beyond the starter groove

Open **Kit → Sound edit → Quick start**. The right column holds four original playable songs. **Glass House** pairs a four-on-the-floor kick with syncopated bass. **Pocket Garage** starts with a swung two-step beat. **Faded Lobby** uses wide stereo keys and a sparse backbeat. **Slow Bloom** leaves space for long chords. Tap **As written** in the header to switch to **Fresh mix** before choosing a song. This makes a new version with a different key, instrument envelopes, ghost notes and bass answers while keeping its kick and arrangement. Choosing a song opens a new editable library slot. All 44 studio instruments are embedded.

**Kit → Sound edit** lets you mix banks one lane at a time. Select a lane, choose a bank and drag **Soft attack**, **Damping** or **Shorten**. Tap **Audition** to hear the envelope. These controls shape the next triggered note, including imported samples. **Reset shape** restores the original envelope. Y undoes a drag.

**Pattern → Chord path** gives each of four bars its own chord. Tap a numbered bar, then audition any chord in the current minor key. Try **Float**, **Climb** or **Return** as a starting point. Bass follows the progression and the chord voicings stay close together. The cycle advances even on a one-bar drum loop. Explicit Home, Lift or Tension choices in Stage or Arrange take priority. Use Follow there to hear the path. **Export cycle** captures the complete progression.

**FX → Live XY pad** puts tone on the horizontal axis and room on the vertical axis. Start playback, tap **Write XY**, draw a gesture and tap **Finish writing**. It loops with your pattern. **Replay XY** bypasses or restores the gesture. Touching the pad while replaying takes manual control. Write again to overdub onto the saved curve. XY motion is shared across the song's A–D patterns, like filter motion.

On the XY page, hold the D-pad to repeat a slice of the recent stereo mix. Down takes a quarter note, left an eighth, right a sixteenth, and up an eighth-note triplet. The transport continues underneath. Release to return to the song. Press SELECT to print the performance, including the repeats, into a live stereo take.

## Build your first arrangement

1. Let Deep Press run. Tap **Grid → Tools → Song → Build family**. A is your groove, B the breakdown, C the answer and D the fill.
2. Tap **Stage → Write arrangement**. Tap B, C or D as you listen. The underlined pad is playing. The lit pad is queued. Try muting Kick for one bar before returning to A.
3. Tap **Finish on next bar > Keep + play**. Edit a cut in **Mute grid** or use **Export track** to print the song.

For a finished piece to take apart, open **Grid → Tools → Song → Library → Song packs**, select **Night Ferry** or **Chrome Relay**, then **Import a copy**. **Underpass** includes an offline-synthesized phrase saved as an ordinary vocal WAV. All three open in new editable slots. A fresh instrument, an imported pack and a saved song all work offline.

## Play notes straight into the loop

Open **Pattern → Play pads**, or use the **Play pads** footer on FX or Record. **Kit** has kick, percussion colors, bass, chord and voice. **Bass** has eight degrees of the current harmony. **Keys** plays eight notes of the minor scale in the song key. It uses the Chord sound. Overdub replaces the chord on that step with a single note. Use the Kit chord pad to put a chord back. Try Grid > New > Cumbia for a four-bar keyboard phrase at 96 BPM. **Chops** plays four slices of the selected instrument. Tap **Overdub** and play a pass. You hear each tap immediately. Dub Pocket writes its nearest swung sixteenth or eighth, including accented hits, selected percussion sounds, slices and bass degrees. Early taps sound once. Tap **Overdub** again to keep the pass, or **Undo** to undo it. Leaving the pads ends overdub. X toggles accent on this page.

For a ghost hit or ratchet, hold its grid cell and tap **Edit >**. Drag **Velocity** from 1% to 127%. **Repeat 2, 3 or 4** divides that particular swung step into equal intervals with a diminishing level. Different lanes can roll independently. The hit and echo conditions still apply. Use the lane and step strips to move directly to another hit. **Reset shape** restores the ordinary velocity, single attack and default hit/echo rules.

## Let the pattern write with you

Open **Pattern → Composer**. Choose Groove, Bass, Drums, or Chords. Pick Sparse, Rolling, or Driving, then **New idea**. Each choice writes ordinary grid steps. The bass repeats an in-key motif around the kick and chord rhythm, with phrase endings that can change across bars. **Keep** protects a whole lane. Use it for parts you want to keep from older projects.

Notes and rests you tap in Grid, Drum steps, or Bass line are pinned automatically. **Follow my edits** lets the other free steps in the chosen scope adapt as you edit. Turn it off to finish by hand. A new idea keeps the pins until you tap **Release pins**. Undo rolls back a generation or a hand edit together with its automatic responses.

**Make answer** puts a related version in the next unused A–D slot. It keeps the first three beats of each bar and reworks the last beat. While playing, the answer launches at the next bar. Use the Song bank to return to the original, or put both into Arrange. If all four slots are occupied, the Composer leaves them intact.

## Build a pattern family and give a stab its own echo

In **Grid → Tools → Song**, tap **Build family**. A keeps the main groove, B thins it into a breakdown, C answers its rhythm, and D adds a last-beat fill. Locked lanes, pinned cells and programmed step rules are protected. If other pattern slots already contain work, Dub Pocket makes the family in a free song slot and keeps the original song. The new song opens with the four sections in order.

In **Grid**, hold a hit for about a third of a second, or tap **Tools → Rules** and select its cell. The Hit and Echo controls are independent. **Hit** plays the note on all, every second, or every fourth pattern pass. **Echo** sends it on all, every second, every fourth, or no passes. For a chord that plays every time and echoes only on the fourth pass, leave **Hit / All** and select **Echo / Every 4**. R marks a programmed rule. A pass is the entire current pattern, including all its bars. Transport restart, a new pattern launch and a new arrangement section reset the cycle. **Record → Cycle / 4 passes** captures the full cycle as one seamless stereo WAV. **Export loop** always prints one pattern. A sufficiently long arrangement section or live take also includes the fourth pass.

A pattern with an active step echo routes those steps into the delay. The main shoulder throw and the selected vocal word still work. Shared room reverb is controlled separately on FX.

## Capture the form live

**Grid > Track > Stage** puts the four patterns, five lane switches and harmony on one page. Tap a pattern or harmony before the downbeat. **Follow** uses the pattern's chord. **Reset queue** cancels a pending change. D-pad down, left, right and up launch A, B, C and D. ZL and ZR cycle harmony.

Lit lanes play. **Mute 1/16** cuts or brings a lane back on the next step, with swing. Try cutting Kick just before beat four, then bring it back on the downbeat. The pattern keeps its place. Tap **Mute 1/16** to queue lane changes by bar instead.

**Write arrangement** or X arms capture at the next bar. **Finish on next bar** includes the current complete bar. Up to 16 sections fit, each up to 16 bars. Step cuts use no extra sections. **Keep + play** replaces your arrangement and starts it from the beginning. **Keep** stores it without starting playback. Y undoes the replacement. Save the project to keep your changes. Existing pattern motion plays along. Use **Record take** for audio of live throws and pad hits.

In Arrange, amber marks show lanes with recorded cuts. Choose a section, open **Mute grid**, pick the lane and bar, and tap a step. Amber means muted. **Play part** plays from that section onward.

**Loop part** repeats the selected section. During playback a different section jumps in at the next bar. Drag from a lit ON step to cut a run of hits, or from an amber OFF step to bring them back. Slide along one row at a time. Y undoes a whole stroke without stopping playback. **Exit loop** lets the current section finish, then continues the song. Leaving Mute grid also releases the loop. Save the project to keep the cuts. The loop is temporary. Adding bars copies the last bar's cuts. Undo a shortening to get the original bars back.

Try **Song packs > No Vacancy > Import a copy**, then **Grid > Track > Play**. Listen at 1:08 for the bass and sample trading places. The 120 bars fit in 12 sections.

## Build a track

Open **Grid → Tools → Song → Arrange**. Press **Play 8 bars** to hear a starter arrangement built from your current pattern. The four sections introduce the drums, bring in the full groove, thin it to a break, then return to the full groove. Press **Stop** to edit the arrangement.

Tap a numbered slot to select a section. **Pat** cycles through the patterns you have created in this song. **Bar − / Bar +** sets its length from 1 to 16 bars. The chord button cycles through Pattern chord, Home, Lift, and Tension. Tap a lane to include it in that section. Lit lanes play, and a song-level mute still applies. Each section starts its pattern at step 1 and repeats or cuts it to fit. Sections can share the same pattern, so editing its grid updates every section that uses it.

**Duplicate** inserts a copy after the selection. **Remove** deletes it. **Move < / >** swaps it with a neighbor. Use up to 16 sections or 256 bars. **Undo** rolls back an edit. The filled pad shows your selection and the underline follows playback. Playback ends after the final section and returns to your original pattern.

Open **Grid → Mixer** and slide the level or pan for kick, percussion, bass, chord, or voice while listening. Tap a lane name to mute it, or hold it for a momentary solo. Release to hear the previous mix again. **Kick duck** lets the kick briefly lower the bass and chords with a Light or Deep setting. The five levels and pan positions apply across the song. **Export track** in Arrange or Record writes the whole arrangement to a numbered stereo WAV with a two-second fading tail. It includes programmed vocals, motion, lane mixes and FX. For live gestures during arrangement playback, use Save Take.

## Make a loop

Tap cells to toggle hits. Tap a lane name to mute it. Muted lanes turn coral. The upper playhead follows playback while **< Bar / Bar >** selects the bar you edit. Tap **Home**, **Lift**, or **Tension** and leave it there as long as you like. Chord hits follow immediately and the bass changes root at the next bar line. **A** pauses or restarts from the downbeat.

In **Pattern**, choose 1, 2, or 4 bars. Set tempo from 70–180 BPM and swing from 50–70%. **Snap** sets live hits to immediate, next swung sixteenth, or next eighth. Stopped pads always play immediately. **Feel** adds repeatable small changes to the timing and volume of sequenced percussion, bass, and chords. Kick timing stays fixed. Tap lane locks before **Variation**, and press **Y** to walk back up to 12 edits. Shortening a pattern preserves its hidden bars.

## Build a kit and bass line

**Kit** has six complete sound sets. Pressure pairs the Piston kick with a wire snare, Iron Yard has a shorter knock and a layered clap, and Night Wire has a deep thud and metallic hat. Choose a kit, then tap the arrows on any lane to swap its sound. Tap the name to audition and press **Y** to undo. Kit changes preserve your swing and feel. A full kit recalls assigned user WAVs. Selecting a factory sound on one lane overrides that WAV until the next kit selection or WAV assignment.

**Drum steps** puts eight brushes above the 16 percussion steps. Choose a sound and tap its steps. Put claps on 5 and 13 and hats between them. **Lane** follows the percussion lane sound, including imported WAVs. **Erase** removes a hit. Step sounds belong to each pattern and copy with it.

**Bass line** works the same way. Choose a scale degree from 1 to 8, choose **Normal**, **Pluck**, or **Slide**, then tap a step. Pluck gives a short gate with a fade. Slide sweeps from the previous bass pitch into this one. The footer changes the edit bar. Tap the bass patch name to hear the next of eleven sounds. Try Rubber for a rounded sweep, Twin Coil for a detuned bass, or Acid Saw and Acid Square for a resonant line. On the two acid patches, cycle **Squelch** from 0 to 3 while playing. An accented bass hit opens the envelope further. Project saves include the current setting and Save Take captures live changes.

Tap Home, Lift, or Tension on the Grid to hear your chord choice immediately. In **FX → Chord voice**, Open lifts the middle note an octave for a wider stab.

## Write a second section or a new song

Tap **Tools → Song A >** at the right edge of the Grid toolbar. Each song has four patterns. **Library** holds 32 songs on four shelves. **Save a copy** creates another version in a free slot. **Quick start** offers Low Current, Fuse Line, Afterimage and Cold Iron, each with its own editable 32-bar arrangement, plus a blank song. Tap **New** in another slot for an empty one-bar grid. The current song saves before switching. **Rename** gives the open song a title, and the last saved song resumes on launch.

Tap **B +** to copy the playing pattern into B. While running, the launch happens at the next bar line and B starts at its first step. While stopped, switching is immediate. Wait for B to light up, then use **Fill** for an end-of-pattern turnaround or **Dub break** to thin the drums and bass. Both respect lane locks on the Pattern page. Tap A to return to the original. A through D each keep their own hits, bar count, chord choice, accents, bass pitches, chops, and vocal triggers. Sound assignments, tempo, key, FX and recorded motion are shared across the song. Save Take captures live pattern launches; Export Loop renders the active pattern.

On **Grid → Tools → Notes**, pick a scale degree from 1 to 8, then tap steps in the bass row to place it. 1 is the chord root, 5 is a fifth, and 8 is an octave. Every pitch stays in the song key as chords change. Use **Hits** to erase a hit. In **Accents**, tap any step for a stronger hit; a plus marks the accent. Tap it again to return to normal strength.

## Play the hardware

| Control | Action |
| --- | --- |
| D-pad down / left / right / up | Fire kick / percussion / bass / chord. On the Samples page, play chops 1 / 2 / 3 / 4 of the selected lane. |
| A / B | Transport / fire vocal phrase |
| X / Y | Variation / undo |
| Circle Pad up or down | Open or close the filter. Push farther for a faster sweep. |
| L / R | Hold to send the mix into echo / room. Releases leave the return ringing. |
| ZL / ZR | Select and audition the previous / next in-key chord |
| C-stick up / down | Play selected siren rising / falling |
| C-stick left / right | Echo / room throw |
| SELECT | Begin a live take / save the current take |
| START | Finish the take if needed, save the project, and exit |

## FX and speech

Slide the **Clean / Dub / Steel** strip. The middle raises the stereo delay and room. The right blends driven drums with an emphasis on transients. Tap either send to cycle its base level. The dotted-eighth ping-pong delay filters successive repeats and caps feedback. **Chord voice** cycles through triads, ninths, and open triads. In C minor the extended set is Cm9, Fm9, and Gm7 with a flat ninth.

Tap **Write motion**, move the Circle Pad through the pattern, then tap **Write motion** again to loop that movement. Recording writes one filter value per step. **Replay motion** toggles playback and the top display shows the contour. Circle Pad adjustments control the manual filter when replay is off. Tap **Rise**, **Dive**, **Alarm**, **UKG**, **Zap** or **Wave** to select and hear it. Flick the C-stick up for a rising sweep or down for a falling sweep. Release between hits. Each gesture fires once and leaves the private echo ringing. Down no longer changes presets.

In **Voice**, tap the speaker button to cycle through US male, US female, and Scottish male. Tap **Edit** to type an English phrase up to 80 characters on the touch screen. Tap the text to move the cursor. **Clear** empties the draft. **Cancel** or B keeps the original. **Apply + hear** renders the new phrase in the background. The old voice stays available while you wait. Applying the same phrase plays it immediately. Select **Deep**, **Whisper**, or **Clear**. In Whisper, slide Breath from 0 to 100 while a phrase plays. The left end keeps just the softened speech. The right end adds the most air. Start at 25, sweep toward 70 for more atmosphere, and press B or place vocal steps to hear another phrase. Save Take captures the sweep. To repeat a sweep, sequence a vocal hit, start the loop, then tap **Write breath**. The button shows **Armed** until bar 1, then **Writing** for one pattern. Move Breath as the words play. Replay starts automatically on the following downbeat. The curve stores four points per sixteenth and follows swing and tempo. **Replay** toggles the saved curve. Dragging the strip during replay switches to manual control. Filter motion runs independently. Save Project keeps the curve and Export Loop renders it when Replay is on. A new phrase renders in the background and auditions when ready. Tap vocal steps to sequence it, or fire it with B. The text, speaker, treatment, and vocal steps are part of the project.

Tap a word directly on **Voice** to echo it and open the feedback strip. **Word echo** or **More words** opens the full phrase in speaking order. Tap one to enable vocal-only echo. Repeated words have separate buttons, and the arrows page through longer phrases. Numbers can appear as several spoken words. Press B to audition. Slide **Feedback** from 0% (one delay repeat) toward 85% for a longer, fading tail. Dragging also shapes repeats already ringing. The tap interval follows the tempo. The send includes the vocal’s current breath treatment. Drums, other lanes, and unselected words stay dry. Tap **Word echo on** to switch back to full-mix sends. Projects remember the selection and feedback. Replacing the phrase starts the selection at its final word.

## Record your microphone or import a vocal

Open **Record → Mic sampler → Record microphone**. Tap Stop after speaking, tapping an object, or singing, or let the eight-second buffer finish. The waveform shows the captured sound. Choose **Trim start** or **Trim end** and drag in the waveform. **Preview** auditions the selection. **Save WAV** keeps a numbered mono PCM file under `samples/`. **Save + use** also assigns the selected portion. Voice is the initial destination. Cycle **Lane** for kick, percussion, bass or chord. Each new capture stays in memory until you save it or record another. To include it in a live stereo take, fire the assigned clip after saving it.

After recording, pick a sound above the waveform. **Raw** plays your trim. **2x time** and **4x time** stretch it by overlapping tiny slices. The result is capped at eight seconds. **Hold** turns the center of the trim into a four-second texture. Move the trim to hear another part. OUT shows the result length. Very short trims need widening.

Try recording a single sung note. Select **Hold**, tap **Preview**, then choose **Lane / Chord** and **Save + use**. Start with one chord hit every two bars. For pitched playback set the sample root in User WAVs to match the recorded note. Hold follows the sample's pitch, so a noisy recording will remain noisy.

The waveform always shows the original recording. Save Raw separately before making a new recording if you want to keep it. Switching mode or trim resets the filename for the next save. The effect is baked into a new mono WAV. Imported vocal files do not pass through these mic controls.

For an existing vocal, choose **Mic sampler → Vocal WAV >** and assign a WAV. Press B or program Voice steps. On **Voice → Word echo**, the recorded clip has its own waveform. Tap **Last gap** to find the final phrase after a pause, or choose **Set in / Set out** and drag either edge yourself. **Full** sends the whole clip. The feedback strip controls the repeats. The original dry vocal plays from the beginning, and drum hits stay out of the word delay. For typed lyrics, **Use synthesized phrase** restores the word buttons and the three speech treatments.

## Put together a release

In **Record → Album**, tap **Add songs**, choose saved songs in listening order, then tap **Done**. Select a track to move or remove it. **Undo album** restores the last draft edit. Cycle the header to keep up to four named drafts. Each can reference as many as 32 distinct songs. Make a separate song copy for an alternate mix. Opening an existing song later lets you revise its place in the release by editing its arrangement.

**Export album** snapshots the saved projects and renders from their arrangements, including their voices and samples. A completed `Album-Title-00001/` folder appears inside `exports/` with numbered stereo WAVs and `playlist.m3u8`. Tap the progress button to cancel. Repeat exports get a fresh folder. A missing referenced WAV is reported on screen.

**Library → Song packs → Pack current song** makes a `Song-Title-00001/` folder in `exports/`. Its project and referenced WAVs travel together. Copy that folder into another Dub Pocket installation’s `imports/`, choose **Rescan**, then **Import a copy**. Imported songs take a free slot. Matching sample bytes are reused, and filename collisions preserve existing samples.

## Wi-Fi file transfers

On trusted local Wi-Fi, save and exit Dub Pocket with START. Launch [ftpd for Nintendo 3DS](https://github.com/mtheall/ftpd) separately in Homebrew Launcher. The official project supplies the ftpd.3dsx download. On a computer with Python 3 and Tk, run `python transfer.py` from the ZIP’s `PC` folder. **Send samples** uploads selected WAVs. **Get exports** copies loop, cycle, track and take WAVs, ordered albums and portable song packs. **Back up library** saves all project shelves, album drafts and local sample WAVs to a fresh ZIP on the computer. **Send song pack** uploads an exported song folder into `imports/`. Matching export filenames are skipped. You can also use an FTP client and the address and port shown on the handheld. Use regular FTP with the credentials configured in ftpd.

Upload compatible WAVs to `/3ds/dub-pocket/samples/`. Download rendered WAVs from `/3ds/dub-pocket/exports/`. To back up an editable session, copy both `projects/` and `samples/`. Finish transfers, exit ftpd, reopen Dub Pocket, and tap **Kit → User samples** to preview and assign a WAV. Homebrew Launcher and ftpd run independently of the instrument.

## Samples and chops

Put WAVs directly in `/3ds/dub-pocket/samples/`. Open **Kit → User samples** to scan the folder. Choose a lane and file, then **Preview** or **Assign**. Supported input is uncompressed PCM, mono or stereo, 8 or 16 bit, 4–96 kHz, up to eight seconds and 384,000 source frames per file. Use filenames shorter than 128 bytes. High-rate inputs are low-pass filtered and resampled on import.

Drum lanes keep the original speed. For bass or chord lanes, set **Root** to the WAV’s MIDI note number (60 is middle C). Single sustained notes work well as chord sources. Keep assigned files on the card so the project can reopen them.

Four chop pads divide the assigned sound into equal time slices. Tap a chop to audition it. Tap **Stamp to step**, then tap a step in the selected lane. Its number identifies the slice. Toggling the cell off clears its chop. The same controls work on the built-in sounds.

## Record and reopen

**Record → Record take**, or SELECT, captures the live stereo mix including pad hits, vocals, sirens, mutes, filter movement, and returns. Press SELECT again or tap **Save take**. The mixer streams stereo PCM to an SD writer through an eight-second buffer. The per-take limit is one hour, about 7.9 MB per minute. Finishing adds two to twelve seconds for effects to fade. If the card stalls long enough to fill the buffer, recording ends at the last complete mix block and saves that continuous portion. An SD write failure keeps pending audio in memory for **Retry save take**. After an interrupted shutdown, **Recover takes** can finalize complete PCM frames already on the card. **Audio check** shows mix time as a percentage of a block, empty queue events and the SD backlog. Reset the counters before a hardware run.

**Export loop** renders exactly the current 1, 2, or 4 bars at the project tempo, rounded to the nearest whole audio frame. It includes sequenced chops, vocals, motion, mutes, and project FX. The renderer warms up the returns and joins the endpoints over the last 72 samples. Use Save Take for improvised hits and throws.

WAVs are stereo 16-bit PCM at **32,728 Hz** in `/3ds/dub-pocket/exports/`. Each gets a fresh filename such as `Loop-Deep-Press-126BPM-00001.wav`. Wait for the filename on the top screen before powering off. On a take write error, free space and tap **Save take** to retry while the instrument is still open.

Edits autosave after a short idle period. Use **Save project** for an explicit save or press START to exit. Each slot has two alternating checksummed saves in `/3ds/dub-pocket/projects/` or its numbered song subfolder. The latest editable song resumes on launch. Back up that folder together with your sample WAVs.

## First hardware check

With headphones on and a groove playing, press SELECT, record a short phrase in **Record → Mic sampler**, tap **Save + use** with Voice selected, press B and hold L, then press SELECT again. Listen for the phrase and its tail in the new Take WAV. This checks real microphone sound, pad response and SD recording in one short pass.

## Recorder and editor roadmap

Live stereo takes capture pad hits, manual beat repeats and the effect returns. XY movement can also be recorded to the pattern and replayed step by step. The microphone sampler trims a recording before saving it. The studio editor changes the attack, tone and duration of a lane's sound.

The next priorities are switching between separate songs on a bar boundary during a live set and keeping an imported stereo sample intact while editing its trim and playback direction. These are proposed additions. If you perform with Dub Pocket, describe the transition or sample edit you need in the project's [issue tracker](https://github.com/ughhlarpers/dub-pocket/issues).
