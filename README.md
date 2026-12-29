# JAEL · 0.1.0

[Hear the four voices and open the installer](https://stemar694.github.io/jael/)

A jazz horn with a monophonic lead and two loop layers for the standalone M-VAVE FM-1. A woman takes the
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

## Tempo looper

Tap REC (Shift+Space in fm1-live) and wait for four clicks. Play for two
bars of 4/4 at 100 BPM. Playback starts at the end of bar two. Tap REC
during the first take to finish at the next bar line instead. Tap it during
count-in to cancel.

Tap REC during playback to queue a second layer. DUB NEXT means you have
until the loop wraps. Tap again to disarm, or play when OVERDUB appears.
A second tap while overdubbing leaves the rest of that layer silent.
PLAY DUET means both layers are occupied. You can still solo over them.

- PLAY (Space) pauses or resumes. Hold REC for at least 0.9 seconds and
  release to erase both layers.
- SEQ toggles settings. SELECT sets the internal tempo from 40 to 220 BPM.
  ALGORITHM chooses 1–8 bars while empty. Knob 1 chooses count-in only,
  click during recording (default), or click throughout playback.
- The vinyl marker takes one turn per bar. Four lights show the beat and
  the thin strip tracks progress through the whole loop.
- The loop captures the lead at 64 ticks per quarter note, including
  velocity, slurs, pressure, pitch bend and FX falls. The current patch
  and modulation wheel affect all layers. Tempo changes preserve pitch.
- Loops and tempo are temporary. SAVE stores the patch only. There is no
  external MIDI clock sync in this version.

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


## Release history

0.1.0 adds the tempo looper. Host tests cover a minute at 137 BPM,
early close, pause, overdub and clear. The emulator test at 180 BPM
confirmed two recorded notes and a live third voice in the USB output.
Physical performance remains unverified.

[0.0.1alpha source](https://github.com/stemar694/jael/tree/17775f7)
corresponds to the original package still available in the installer.
