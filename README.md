# JAEL · 0.0.1alpha

[Hear the four voices and open the installer](https://stemar694.github.io/jael/)

A monophonic jazz horn for the standalone M-VAVE FM-1. A woman takes the
solo on the instrument display. The horn pulses while she plays and as
the JAEL loader receives an update. The first update uses the loader
already on the device. The progress animation is silent.

Play detached notes for a tongued attack with a small pitch scoop. Hold
one key and play another for a slur. Release the top note to return to
the previous held key. Hold FX to fall and let go to return to pitch.

| Control | Function |
|---|---|
| PRESETS | Open, Flugel, Cup Mute, Lead. Selecting one resets sound controls. |
| Knobs 1–4 | Breath, edge, vibrato, room |
| SELECT / ALGORITHM | Attack / glide |
| SAVE | Store the current sound in the JAEL bank |
| MIDI | Note velocity, pressure, pitch bend, CC1 vibrato, CC2 or CC11 breath |

## Installing

Experimental full firmware replacement. Only use the standalone FM-1.
Back up sounds and have the correct recovery firmware available first.
Use a USB data cable, connect one instrument and approve SysEx in Chrome
or Edge. Check device identity and confirm manually. Keep USB connected
through restart. The installer runs locally in the browser. The development
identity FM-1_997 is not a manufacturer allocation.

Host tests, a simulated Web MIDI transfer and FM-1 emulation passed.
Physical flash, recovery, timing and live sound remain unverified.

## Corresponding source and builds

GPL-3.0-only. The host, SDK, loader and Web MIDI libraries come from
[FM1-Dock at f3c45e8](https://github.com/joakimeriksson/fm1-dock/tree/f3c45e82b2a9b1ee9456b381b9f5246a480d0b5c).
See its LICENSING.md for credits including Joakim Eriksson and Felucca.
The loader and Web MIDI interface adapt the GPL installer and progress
display previously developed for [MineSynth](https://github.com/stemar694/minesynth-installer/tree/6c1123c).
JAEL has its own sound engine, artwork, package, settings and release site.

Clone the pinned SDK into build/sdk. Follow its toolchain instructions
for the Jieli compiler and AC79 SDK, then set JIELI_TOOLCHAIN and AC79_SDK
or put them at build/jieli and build/ac79. Use a C99 compiler, Python 3.9+,
Node and esbuild 0.25.0 on Linux. Run from this repository.

    ./test.sh
    ./build.sh
    python3 tests/page.py

The build stages SDK changes in build/ and verifies the board and product.
The SDK embeds a build revision, so rebuilds can differ. For a new release,
update the version and manifest including the resulting package SHA-256,
then run python3 build-web.py and python3 tests/web.py. Only docs/index.html
is served. The four isolated C4 previews use the same DSP as the module.
