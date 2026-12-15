# Dub Pocket 0.10.0 playability audit

## The first minute

The test route was to find a groove, change one part, hear the result and save it. A first-time player previously had to find Quick start under Sound edit or Library. The main editing row also placed abbreviations, two dials and a motion recorder ahead of basic actions. The default row now reads New song, Change, Mixer, Save and Tools. Grid returns from Tools. The first lesson waits for each action and offers a visible Skip.

| Task | Earlier friction | Current behavior |
| --- | --- | --- |
| Make a beat | A style was hidden behind a song title | Eight named styles show speed and a sound clue |
| Try a variation | A random flip could undo a deliberate rest or add drums to ambient | Empty rows, pinned notes and rests, conditional events, kick downbeats and locked rows are protected |
| Find the bass | Squelch appeared on sounds without an acid filter | Try acid switches to Acid drive and then becomes Squelch |
| Choose drum sounds | Kit arrows missed the studio banks | The arrows audition both factory and studio sounds. Sound edit has 08, 09 and Reed |
| Follow the music | Palette and full-screen animation shared one setting | The same monitor follows every palette. Five small instruments react to their own triggers. The playing column follows the upper bar |
| Hear an echo | Word and step selection could exclude sirens | The siren feeds its own filtered dotted-eighth repeat. It holds its initial tempo until the tail clears |
| Avoid hard stops | A chopped sample could end away from zero. The recorder faded only 256 frames | Long sources get a 96-source-frame edge taper. The final half second of the existing two-second take tail eases to silence. Very short clicks keep their full transient |

## Reference points

The [Korg drumlogue panel](https://cdn.korg.com/us/support/download/files/80a6d5b73745d72446e2a6bf06f0a569.pdf#page=5) puts common part controls within reach. That informed the direct Mixer shortcut. [Ableton Drum Racks](https://downloads.ableton.com/manuals/70/ableton_live_7_le_manual_en.pdf#page=214) pair individual audition with returns. The Kit arrows play their selection, and the siren keeps its own return. The [Roland TR editor](https://static.roland.com/assets/media/pdf/TR_Editor_eng02_W.pdf#page=3) exposes decay shaping. Shorten, Damping and Soft attack remain available across all seven studio banks. The new voices come from original oscillators and seeded noise in studio_bank.py.

## Checks and limits

The host tests cover the eight styles, 28 studio sounds, protected edits, all three siren tails with word-only routing, timing, short impulses, project storage and stereo WAV lengths. The emulator route covers the guided first loop, Skip, Cumbia, Change, Undo, Mixer, Tools, Save, Try acid, Techno and firing a siren. The comparison WAV uses Dive with word-only echo, first in 0.9.1 and then in 0.10.0. The style reel uses the host renderer with playback levels balanced between excerpts.

The two grids can display different bars by design. A lane meter is the strongest individual voice before the final mix, not a calibrated loudness meter. A take has a fixed two-second tail, so leave recording on until a long echo has faded. Styles create new songs in the 32-slot library. Older builds reject projects with the new banks.

## Still to verify

- On a New 3DS, record for several minutes with dense chords and repeated sirens. Check Record → Audio check for empty queue events and listen for gaps. Compare stylus response at high voice counts.
- Observe a new player trying New song, Change, Undo and Save without coaching. Measure wrong taps and whether they can find their song again.
- Sample trim and album management still take multiple steps. Test those tasks separately before adding more buttons to the grid.
