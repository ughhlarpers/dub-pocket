# Working on Dub Pocket

The target is an offline music instrument for the New Nintendo 3DS and New Nintendo 3DS XL. The two physical LCDs have different widths. The lower touch display is 320 × 240, and the upper display is 400 × 240 in 2D.

Start with [CONTRIBUTING.md](CONTRIBUTING.md) for the source map, [PLAY.md](PLAY.md) for the player's path to a feature and [BUILD.md](BUILD.md) for commands. Reproduce an issue at the tempo, pattern length and transport state where the player heard it.

`audio.c` is shared between live playback and offline rendering. `storage.c` owns file compatibility. Disk writes, visual updates and voice synthesis have different timing needs from the audio refill. Keep those boundaries when choosing where a change belongs.

Host tests use disposable directories. Emulator input and console hardware input can differ, especially for touch, mic audio and sustained SD writes. Report the environment that produced each result. Use a personal project, recording or screenshot in a public issue or fixture only if the contributor intended to share it.

Factory assets include their source generators. Third-party speech code and data retain upstream notices. The public tree includes curated example song packs under `examples/`.
