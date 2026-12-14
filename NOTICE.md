# Credits and redistribution

Dub Pocket is an independent homebrew project. [LICENSE](LICENSE) covers its original application code, original graphical assets, kit synthesis recipes, factory sound designs and original song patterns. The files listed below retain their upstream terms.

- Offline English speech uses CMU Flite and the KAL16, SLT and AWB voice data. The source archive includes the compiled subset of [Flite at 6c9f20d](https://github.com/festvox/flite/tree/6c9f20dc915b17f5619340069889db0aa007fcdc). See [Flite COPYING](vendor/flite/COPYING), [acknowledgements](vendor/flite/ACKNOWLEDGEMENTS) and individual file headers. The Underpass example contains speech synthesized with Flite.
- The 3DS executable links devkitPro's libctru. Its license and credits are included in [notices/libctru.md](notices/libctru.md). Its audio streaming example informed the NDSP playback design. [Streaming example](https://github.com/devkitPro/3ds-examples/tree/master/audio/streaming)
- The executable also includes 3DSX startup code from devkitPro, licensed under MPL 2.0. [License](notices/MPL-2.0.txt) · [Startup source](https://github.com/devkitPro/devkitarm-crtls/blob/master/3dsx_crt0.s)
- Original percussion, bass, chords and sirens are generated in the project. The SDK and console DSP firmware are supplied by the developer or console owner.
