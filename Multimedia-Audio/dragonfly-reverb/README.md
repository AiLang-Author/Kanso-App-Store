# Dragonfly Reverb

Four reverbs as VST3 plug-ins with native windows: Hall, Room, Plate and Early Reflections, by Michael Willis and Rob van den Berg.

- Upstream: https://github.com/michaelwillis/dragonfly-reverb, version 3.2.11, at the commit in `SOURCES`
- Licence: GPL 3 or later, file `LICENSE`
- Store category: Multimedia-Audio
- Status: works with gaps

## Build

```sh
App-Store-Scripts-Tools-Packager/fetch-sources.sh Multimedia-Audio/dragonfly-reverb
KANSO_OS_DIR=/path/to/Kanso-Operating-System Multimedia-Audio/dragonfly-reverb/build.sh
KPAC=/path/to/kpac Multimedia-Audio/dragonfly-reverb/pack-kpac.sh
```

`build.sh` uses the Kanso GCC 13. The four plug-ins are in one package.

## Dependencies

`kanso_base >= 2026.4`. Freeverb3 (GPL), KISS FFT (BSD) and the plug-in SDK (MIT) are linked in.

## Test

Open MediaWerks, add Dragonfly Hall Reverb to an audio track from FX, and double-click it. Play the song, choose Large Halls and then Great Hall, and turn Late Level up.

- Hall and Room: choose a group, then a preset. Presets leave the levels as they are.
- Knobs: drag up and down or use the wheel. Shift is for a fine turn, a double-click goes back to the value of the preset. A level bar goes to where it is clicked.
- Everything works from the keyboard too: Tab goes from control to control, the arrow keys turn or choose, and Space opens the credits when the question mark is marked.
- The graph shows how the reverb dies away, from low to high notes.

## What does not work

- Not tried yet: a live instrument through it, a real sound card.
- Two mixdowns with Hall or Room are never exactly the same, because their slow modulation keeps running. The original is the same in this.
- Settings saved by the original plug-ins on another system are not read. They count as different plug-ins.

## Notes

The original draws with OpenGL in an X11 window, through the DISTRHO Plugin Framework. This one has neither. The engines, upstream's `DSP.cpp` and Freeverb3, are compiled unchanged, and `src/shim` has the two small things they took from the framework. `src/ReverbView.cpp` draws the window with the Interface Kit, `src/Graph.cpp` works out the graph, and each folder in `src` such as `src/hall` says what is where in one window.

`src/Reverb.cpp` stands between the host and the engine, and differs from the original in three ways:

- Settings glide. In the original a level that jumps clicks loudly.
- Size, Predelay, the plate's reverb type and the reflection type empty the delays of the engine. The reverb fades out and in again around that.
- Bad samples are taken out, and below 44100 Hz the filters stay under the limit where the original's hall runs away.

With settings that stand still the sound is that of the original, built from the same commit: 108 dB or more below the signal is the difference, in all presets at 44.1, 48 and 96 kHz.

These parts of the plug-in SDK are off because the reverbs do not use them: `SMTG_ENABLE_VSTGUI_SUPPORT`, `SMTG_ENABLE_VST3_HOSTING_EXAMPLES`, `SMTG_ENABLE_VST3_PLUGIN_EXAMPLES`. `SMTG_CREATE_MODULE_INFO`, `SMTG_RUN_VST_VALIDATOR` and `SMTG_CREATE_PLUGIN_LINK` are off because they run the plug-in on the build machine or install it there.
