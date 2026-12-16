# Dub Pocket roadmap

The first test for every instrument is simple. Can a new player hear something useful, change it, and keep it without knowing the name of a scale?

## Release checks for 1.0

The first target is New 3DS XL. Keep separate results for New 3DS, New 2DS XL and original-family hardware. A host pass alone cannot qualify a console.

**Current evidence.** 0.57.0 adds Stage, section mute editing and song FX overdubs to the published app. 0.57.1 protects future saves and exports an offline audio report. Host coverage includes 78 song imports, interrupted writes, project migration, 256 bars of stereo export, a 32-song album and arrangement FX replay.

**Proposed hardware checks**

1. Back up projects and samples. Test both a clean install and an upgrade on spare media. Make a song, add a mic chop, reopen after shutdown and compare the saved arrangement and samples.
2. Reset Audio check. Play Reprise, record a take and use Dub FX through both drops. Save the take and report. Repeat with Tracking, four Heads, VHS and live mic. Listen back to the saved files.
3. Run a 30-minute continuous set twice. Use different cards if available. Aim for zero queue drains, audible gaps, shortened takes, crashes and lost edits. Include sleep and resume in a separate test.
4. Ask a first-time player to make a groove, save, reopen and export it without coaching. Log the first control they cannot find.
5. Fix reproducible failures and retest the exact candidate. Track a failure by model, version, setup, action, timestamp, audible result and Audio check report.

Hold major feature additions until the save, playback and recording checks pass. Keep original-model support experimental until it has equivalent results.

## Playable in 0.51.0

Play chords by ear and see each voicing on a keyboard. Record the rhythm into Draw, choose a different synth per pattern, then overdub echo and room sends. Filter, Jet, Gate and Crush are live effects. The pack browser auditions songs without a save slot and the export screen can separate all four Heads.

## Playable in 0.50.0

One executable detects all six console models. Measure queue drains, touch response, peak block use and long take stability on original and New hardware with Tracking and a live mic. The thresholds in performance.h are provisional until those tests.

Pattern → Heads now has four drawable in-key phrases, six rates, four traversal modes, twelve sounds, independent tone and levels, and A–D participation. Check playback on a New 3DS XL with all four at maximum rate while recording a take. Listen for glitches when drawing and switching patterns.

## Earlier priorities after 0.51.0

The [Hiroshi feature overview](https://www.thekyotoconnection.com/hiroshi/) is a useful reference for how separate instruments can share harmony. Dub Pocket already has Air, Ink, Gravity, a bowl and drone, chord-following bass, evolving parts, resampling, pattern morphs and a continuous set mode.

1. **Sound and timing.** Compare recorded and synthesized voices at matched levels. Measure missed audio buffers, mic response and gesture timing on New 3DS XL while capturing stereo. Keep a clear lead above the choir. Expand the playable acoustic and pad sounds.
2. **Independent playheads.** Test VHS, individual holds and Tape with all four parts. Explore printing them separately. The first version shares a stereo stem with the other ambient layers.
3. **Performance mixer.** Bring send levels and a few return controls onto one screen. Test recorded shimmer sweeps, room freeze and master EQ during pattern changes and long takes. Check the cost on the console before adding more simultaneous effects.
4. **Explore later.** Camera-derived notes, movement-controlled tempo, breath instruments, SoundFonts and a project journal. These are proposals.

## Playable in 0.31.0

- Internal stereo pattern capture, 16 tempo-linked chops, pitched granular playback, a second sample on Voice and print-only saturation and phasing.
- Check playback during background capture, SD write stalls, repeated Undo after changing samples and simultaneous Voice and Chord layers on a New 3DS XL.

## Playable in 0.30.0

- Play FX brings in-key progression pads, three arpeggio directions, four granular windows, sixteen sample slices, D-pad overrides, an upper acid reply and two texture snapshots.
- Hardware checks still needed on New 3DS XL include sustained grain playback while recording to SD, rapid slice retriggers and section changes under load.

## Playable in 0.29.0

- Four expressive synth voices, independent lane filters and bit reduction, percussion density and strum timing. Six new full-length projects.

## Next performance studies

- Compare the [FM-1 firmware catalog](https://thefirmwarehub.com/) and [CoralFlower](https://github.com/FicusFicusov/CoralFlower) with a stylus workflow. Prototype holding a chord color while playing roots, a separate bass latch and a synchronized note pattern. Check that a novice can hear each change before committing it.
- Test space and motion macros against independent chord sends, leaving drums dry. Try an 85 BPM live keyboard part and a sliced French house loop. Measure audio deadlines on New 3DS XL.

## Playable in 0.28.0

- **Play set** follows the album order and preloads the next arrangement. Hold a section or jump on the next downbeat. Hardware checks should cover large samples, speech and take recording together.
- **Layered synth voices** add Strings, Glass, Drawbar and Tape EP. Another uses the last phrase to choose new notes.

- **Auto** turns one groove into a saved, editable track with section roles, a transition countdown and next-bar jumps. Arc 128 plays from the saved arrangement.

- **Drum movement** adapts to tempo, kick placement and percussion density. Six clocks add pickups, hats, rims, rolls and fills while preserving the source grid.

- **Notes FX** gives bass, chord notes, filter cutoff, resonance, echo and room independent clocks. Hear them in Phase 112.

- **Mixer movement** gives each lane its own depth and 4 to 64 bar level cycle. The Contour 120 pack demonstrates staggered fades against a steady kick.

- **Mixer sends** separate echo and room for each of the five lanes and a shared Air group. Store routing in live mixes A and B.
- **Drone** sustains organ, strings or choir through chord changes. Shape the tone and level while playing.

- **Mic textures** stretch a trim or sustain its center. Preview, save and assign the baked WAV. Hardware tests should cover long clips alongside speech, delay and recording.

- **Gravity** adds bouncing percussion to open steps. Compare with the original, then keep the rhythm and edit it in Drum steps.

- **Draw** a line in Ink. The notes follow harmony while the rhythm stays put. Spread the hits, shift them or write an answer. Play over the existing sequencer and Air.
- **Catch** two bars from the Air generator. Edit individual steps or return to evolving playback. Switch between fixed pitches and chord following. Move spans 8 to 64 bars. Keep sound captures the last two bars.
- **Perform** with live effects, weather, bowl motion, microphone samples and speech. Export a performance or separate parts.

## Next experiments

These are proposals. Each needs a playable prototype and a test on a New 3DS XL.

1. **Shared harmony.** Explore independent note ranges and inversions for sustained chords.
2. **Slow changes.** Build a longer arrangement from selected passes and add independent tone and pan movement.
3. **Performance and production.** Prototype separate return meters, mono checks, transition effects and independent automation. Compare live playback with stems and MIDI.
4. **Play and personalization.** Explore Orbit, Garden, tilt and microphone control, custom startup sets and favorites. Keep common gestures visible and explain each control while playing.

## Hardware checks

For each experiment, compare audio underruns, voice use and recording backlog against the same project with the feature disabled. Check simultaneous touch, playback and SD recording. Prefer fewer visual updates before compromising audio. Verify old saves, timing and exports on the host. Check sound and responsiveness on hardware before promoting a prerelease.
