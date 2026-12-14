# Dub Pocket

An offline groovebox for **New Nintendo 3DS and New Nintendo 3DS XL**. Tap a step to write it, play the bass in key with the directional pad, and turn a loop into a performance with both shoulder buttons. The factory sounds, sampler and three speech voices work on the handheld.

[Download the latest playable build](https://github.com/ughhlarpers/dub-pocket/releases/latest) · [Player guide](PLAY.md) · [Build from source](BUILD.md) · [Contribute](CONTRIBUTING.md)

New here? The first launch walks you through a beat, a bass note, an editable save and a stereo export. On an existing installation open **Record → Guide**. [Follow the lesson from installation to playback](PLAY.md#install).

![Four playable pixel-art stages: Rain Chimes, Night Orchid, Tide Pool and Tape Works.](docs/four-stages.png)

[**Watch Rain at the Quay, a four-stage live performance**](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.2/Rain-at-the-Quay-live-0.8.2.mp4)

[See the stages in motion](docs/stage-movement.gif) · [Listen to Orchid Room](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.1/Orchid-Room.wav) · [Compare the studio sound palettes](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.1/Studio-palette-comparison.wav) · [Watch Pocket Garage live](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.1/Pocket-Garage-live.mp4)

## Play a continuous set

Open **FX → DJ deck → Cue song** during a loop. Choose another saved song, then launch it on the next bar. Keep the current delay ringing or throw the last beat into it. SELECT captures both sides of the transition in a single stereo WAV.

## Make it yours

- **Kit → Look** is a playable two-screen gallery. Pick Rain Chimes, Night Orchid, Tide Pool or Tape Works, then tap the five instrument pads to play individual parts and set their mechanisms in motion. You can try them while the transport is stopped. [Watch the pixel stages move](docs/stage-movement.gif)

- **FX → DJ deck** puts Clean, Tape and Space echo on the shoulders. Set a beat division, send a hit, hold Echo Out to let the return take over, or use Slip Reverse over a moving groove. Release the control to land back on the song.

- **Grid → CUT / RES** gives the bass and chords a resonant low-pass filter. Drag either dial, or move the Circle Pad vertically for cutoff and horizontally for resonance. [Hear the same phrase with different settings](https://github.com/ughhlarpers/dub-pocket/releases/download/v0.8.1/Cutoff-Resonance-AB.wav)

- **Kit → Sound edit → New songs** opens playable arrangements such as **Pocket Garage** and **Slow Bloom**. Tap **As written** to switch to **Fresh mix** for a new key, envelopes and variation. Choose a different House, Garage, Vapor or Slush sound on each instrument lane and shape its attack, tone and length.

- **Pattern → Chord path** gives each bar an in-key chord. Pick a path by ear, or tap a bar and change that chord while the groove plays.

- **FX → Live XY** puts drive and room under the stylus. Write a movement, replay it with the pattern, or hold the D-pad to perform beat repeats. A live take captures the performance.

## What comes next

The next design priorities are bar-aligned transitions between different songs during a set, and non-destructive stereo sample trim and reverse. Both are proposals. Players can post a short example of how either would fit their set in [Issues](https://github.com/ughhlarpers/dub-pocket/issues).

## Play the first minute

1. Download the New3DS ZIP from Releases. On a console with the Homebrew Launcher set up, merge its `3ds/dub-pocket/` folder into `/3ds/dub-pocket/` on the SD card. For an upgrade, replace the executable and merge the bundled song folders under `imports/`. Your saved songs live under `projects/`.

2. Launch Dub Pocket. The starter plays immediately. Tap grid cells to change the groove. Hold a hit to set its velocity, repeats or the passes on which its echo sounds.

3. Go to **Grid → Song → Build family**. On **Stage**, launch the main, breakdown, answer and fill as you listen. **Write arrangement** remembers your bar changes.

4. Press **SELECT** to open a live stereo take and press it again to finish. The WAV appears under `/3ds/dub-pocket/exports/`. **Export loop** gives you an exact whole-bar sample.

**Grid → Song → Library → Song packs** lets you import editable copies of the bundled tracks. The interactive studio guide in the release opens offline on a computer.

## Inside the instrument

| Part | Where to play |

| --- | --- |

| Rhythm and melody | Four instrument lanes, in-key pads, per-step velocity and repeats, swing, acid slides, sample slices and lockable variation |

| Performance | Bar-quantized sections, shoulder throws, Circle Pad filtering, motion capture and momentary solo |

| Sampling and voice | Capture the built-in mic, trim a clip, type a phrase, automate breath and send a single word into the delay |

| Finishing a song | Editable arrangements, numbered stereo takes, exact loops and ordered WAV album exports |

The shared audio engine runs on the host for regression tests. Console mic tone, control response and SD throughput require hardware testing. See the [player guide](PLAY.md) for a short headphone test and the on-device Audio check.

## Licenses

The original Dub Pocket code, graphics, synthesized factory sounds and original song patterns are MIT licensed. The speech models, runtime libraries and toolchain components retain their respective licenses. [MIT license](LICENSE) · [Third-party notices](NOTICE.md)

