# Contributing

Musicians can open a [GitHub issue](https://github.com/ughhlarpers/dub-pocket/issues) with a sequence of taps, a recording, a sketch, or a description of what would make a performance easier. A small, repeatable musical example helps someone else hear the same thing.

## Report something you heard

- Give the console model and the version shown under **Record → Audio check**. If you used an emulator, give its name and version.
- Describe your starting kit or song, the page you opened and the controls you touched. Include what you expected to hear and what happened.
- For timing or recording trouble, reset **Audio check**, play the shortest example that reproduces it, then report mix time, empty queue events and SD backlog. Attach a short WAV or a song pack you are comfortable publishing.

## Work on a change

1. Build the instrument with the instructions in [BUILD.md](BUILD.md). `python host_checks.py` compiles the shared engine, renders test WAVs and checks them in a temporary directory. `python host_checks.py --stress` also renders a maximum-length track and a 32-song album.
2. Check the edited path through a player's normal controls. For an audio change, include the affected kit, tempo, onsets or sample range. For an interface change, include captures of both LCDs at their native proportions.
3. Submit a focused pull request with the change, the musical reason for it and the checks you ran. Identify which observations came from a host test, emulator or physical console. Preserve older editable songs when extending the project format.

## Source map

| Files | Responsibility |
| --- | --- |
| `main.c`, `rack.c`, `rack.h` | Console input, UI pages and framebuffer drawing |
| `audio.c`, `audio.h`, `kits.py`, `studio_bank.py` | Sequencing, voice allocation, DSP and original sound generation |
| `studio.inc`, `studio_control.inc`, `theatre.inc`, `*_art.inc`, `*_pixels.py` | Original stage sprite generators, sound-shaping and performance controls, reactive pixel stages |
| `storage.c`, `recorder.c`, `micclip.c` | Project files, stereo recording, sample input and recovery |
| `songbook.c`, `pack.c`, `album.c` | Song slots, portable projects and album exports |
| `host_test.c`, `host_checks.py` | Regression cases and independent WAV checks |
| `speech.c`, `vendor/flite/` | Offline speech and word boundaries |

Audio refill runs on a higher-priority thread. Keep SD operations and visual work off that path. Changes to live playback should reach file exports through the shared engine. A sound contribution should include its source or synthesis recipe and redistribution terms.
