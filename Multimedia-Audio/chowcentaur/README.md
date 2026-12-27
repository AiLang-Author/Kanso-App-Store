# ChowCentaur

A guitar overdrive as a VST3 plug-in: Jatin Chowdhury's model of the Klon Centaur, with a native window.

- Upstream: https://github.com/jatinchowdhury18/KlonCentaur, version 1.4.0, at the commit in `SOURCES`
- Licence: BSD 3-Clause, file `LICENSE`
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/chowcentaur
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/chowcentaur/build.sh
KPAC=/path/to/kpac Multimedia-Audio/chowcentaur/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13. It needs Python 3 on the build machine, for `tools/models.py`, which turns upstream's trained networks into source.

## Dependencies

`kanso_base >= 2026.4`. The plug-in SDK and chowdsp_wdf (BSD) are linked in.

## Test

Open MediaWerks, add ChowCentaur to an audio track from FX, and double-click it. Turn Gain up, press the footswitch, and listen to the song with it on and off. Try Neural against Traditional.

- Gain, Treble and Level: drag up and down or use the wheel. Shift is for a fine turn, a double-click goes back to 5.
- Everything works from the keyboard too: Tab goes from control to control, the arrow keys turn, Space switches.
- Traditional works the circuit out part by part. Neural is a network trained on the circuit.
- Mono makes one channel of two and needs half the work.

## What does not work

- Not tried yet: playing a guitar through it live.
- The oscilloscope of the original window is left out.
- Settings saved by the original plug-in on another system are not read. The two count as different plug-ins.

## Notes

The original is made with JUCE and draws in an X11 window. This one has no JUCE in it. `src/CentaurDsp.h` has the circuit and the networks from upstream, on the circuit solver chowdsp_wdf by the same author. The filters, the oversampling and the knob smoothing are written new. `src/CentaurView.cpp` draws the pedal with the Interface Kit.

It was compared with the original, built from the same commit: guitar-like test signals at 44.1, 48 and 96 kHz, 14 settings in both modes. The difference is 69 dB or more below the signal.

These parts of the plug-in SDK are off because the pedal does not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
