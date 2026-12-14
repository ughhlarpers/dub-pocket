# Dub Pocket

An offline groovebox for **New Nintendo 3DS and New Nintendo 3DS XL**. Tap a step to write it, play the bass in key with the directional pad, and turn a loop into a performance with both shoulder buttons. The factory sounds, sampler and three speech voices work on the handheld.

[Download the latest playable build](https://github.com/ughhlarpers/dub-pocket/releases/latest) Â· [Player guide](PLAY.md) Â· [Build from source](BUILD.md) Â· [Contribute](CONTRIBUTING.md)

![Four original pixel-art performance stages drawn by the 3DS renderer.](docs/four-stages.png)

[See the stages in motion](docs/stage-movement.gif) Â· [Listen to Orchid Room](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.0/Orchid-Room.wav) Â· [Compare the studio sound palettes](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.0/Studio-palette-comparison.wav) � [Watch Pocket Garage live](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.0/Pocket-Garage-live.mp4)

## Make it yours

- **Kit â†’ Sound edit â†’ New songs** opens playable arrangements such as **Pocket Garage** and **Slow Bloom**. Tap **As written** to switch to **Fresh mix** for a new key, envelopes and variation. Choose a different House, Garage, Vapor or Slush sound on each instrument lane and shape its attack, tone and length.
- **Pattern â†’ Chord path** gives each bar an in-key chord. Pick a path by ear, or tap a bar and change that chord while the groove plays.
- **FX â†’ Live XY** puts drive and room under the stylus. Write a movement, replay it with the pattern, or hold the D-pad to perform beat repeats. A live take captures the performance.

## What comes next

The next design priorities are bar-aligned transitions between different songs during a set, and non-destructive stereo sample trim and reverse. Both are proposals. Players can post a short example of how either would fit their set in [Issues](https://github.com/ughhlarpers/dub-pocket/issues).

## Play the first minute

1. Download the New3DS ZIP from Releases. On a console with the Homebrew Launcher set up, merge its `3ds/dub-pocket/` folder into `/3ds/dub-pocket/` on the SD card. For an upgrade, replace the executable and merge the bundled song folders under `imports/`. Your saved songs live under `projects/`.
2. Launch Dub Pocket. The starter plays immediately. Tap grid cells to change the groove. Hold a hit to set its velocity, repeats or the passes on which its echo sounds.
3. Go to **Grid â†’ Song â†’ Build family**. On **Stage**, launch the main, breakdown, answer and fill as you listen. **Write arrangement** remembers your bar changes.
4. Press **SELECT** to open a live stereo take and press it again to finish. The WAV appears under `/3ds/dub-pocket/exports/`. **Export loop** gives you an exact whole-bar sample.

**Grid â†’ Song â†’ Library â†’ Song packs** lets you import editable copies of the bundled tracks. The interactive studio guide in the release opens offline on a computer.

## Inside the instrument

| Part | Where to play |
| --- | --- |
| Rhythm and melody | Four instrument lanes, in-key pads, per-step velocity and repeats, swing, acid slides, sample slices and lockable variation |
| Performance | Bar-quantized sections, shoulder throws, Circle Pad filtering, motion capture and momentary solo |
| Sampling and voice | Capture the built-in mic, trim a clip, type a phrase, automate breath and send a single word into the delay |
| Finishing a song | Editable arrangements, numbered stereo takes, exact loops and ordered WAV album exports |

The shared audio engine runs on the host for regression tests. Console mic tone, control response and SD throughput require hardware testing. See the [player guide](PLAY.md) for a short headphone test and the on-device Audio check.

## Licenses

The original Dub Pocket code, graphics, synthesized factory sounds and original song patterns are MIT licensed. The speech models, runtime libraries and toolchain components retain their respective licenses. [MIT license](LICENSE) Â· [Third-party notices](NOTICE.md)
